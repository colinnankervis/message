/* Message process. Pure fan-out. It stores no map and writes no map.
 *
 * The master passes two memfds. --read-fd is comm → message.
 * --write-fd is message → comm. One router thread owns both rings.
 * It reads team_id from the slot header, copies the viewport to
 * every other current member, and drops a copy the outbound ring
 * will not take. A chat slot is routed by the scope in its payload.
 * Say is not a scope. This process does not record positions.
 * One logging thread inserts message_log and samples the ring
 * this process posts. A forward row is written
 * only when a copy is dropped. The main thread waits for signals.
 * SIGHUP asks the router to re-read team and team_member.
 */

#include "fan.h"
#include "message/bus.h"

#include <errno.h>
#include <fcntl.h>
#include <inttypes.h>
#include <mysql.h>
#include <pthread.h>
#include <signal.h>
#include <stdarg.h>
#include <stdatomic.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/prctl.h>
#include <time.h>
#include <unistd.h>

static const char *msg_cnf = "/etc/gamed/message.cnf";
#define MEMBER_CAP 4096u
#define LOG_CAP 256u

struct log_item {
	char kind[32];
	int have_team;
	uint64_t team_id;
	char detail[255];
};

static const char *game_database;
static void *read_ring;
static void *write_ring;
static struct msg_member members[MEMBER_CAP];
static uint32_t member_n;
static struct log_item log_q[LOG_CAP];
static uint32_t log_head;
static uint32_t log_count;
static pthread_mutex_t log_mu = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t log_cv = PTHREAD_COND_INITIALIZER;
static atomic_int msg_stop;
static atomic_int msg_reload;

static void note(const char *fmt, ...)
{
	char stamp[32];
	time_t now = time(NULL);
	struct tm tm;
	va_list ap;

	if (localtime_r(&now, &tm) == NULL ||
	    strftime(stamp, sizeof stamp, "%Y-%m-%d %H:%M:%S", &tm) == 0)
		snprintf(stamp, sizeof stamp, "0000-00-00 00:00:00");
	flockfile(stderr);
	fprintf(stderr, "%s message", stamp);
	if (game_database != NULL && game_database[0] != '\0')
		fprintf(stderr, " %s", game_database);
	fprintf(stderr, ": ");
	va_start(ap, fmt);
	vfprintf(stderr, fmt, ap);
	va_end(ap);
	funlockfile(stderr);
}

static int ident_ok(const char *name)
{
	size_t i;

	if (name == NULL || name[0] < 'A' ||
	    (name[0] > 'Z' && name[0] < 'a') || name[0] > 'z')
		return 0;
	for (i = 1; name[i] != '\0'; i++) {
		char c = name[i];

		if (i >= 32)
			return 0;
		if (c >= '0' && c <= '9')
			continue;
		if (c >= 'A' && c <= 'Z')
			continue;
		if (c >= 'a' && c <= 'z')
			continue;
		if (c == '_')
			continue;
		return 0;
	}
	return name[1] == '\0' || i > 1;
}

static int log_post(const char *kind, int have_team, uint64_t team_id, const char *detail)
{
	struct log_item *item;

	if (kind == NULL)
		return -1;
	pthread_mutex_lock(&log_mu);
	if (log_count >= LOG_CAP) {
		pthread_mutex_unlock(&log_mu);
		return -1;
	}
	item = &log_q[(log_head + log_count) % LOG_CAP];
	memset(item, 0, sizeof *item);
	snprintf(item->kind, sizeof item->kind, "%s", kind);
	item->have_team = have_team;
	item->team_id = team_id;
	if (detail != NULL)
		snprintf(item->detail, sizeof item->detail, "%s", detail);
	log_count++;
	pthread_cond_signal(&log_cv);
	pthread_mutex_unlock(&log_mu);
	return 0;
}

static MYSQL *open_db(void)
{
	MYSQL *db;

	db = mysql_init(NULL);
	if (db == NULL)
		return NULL;
	mysql_options(db, MYSQL_READ_DEFAULT_FILE, msg_cnf);
	mysql_options(db, MYSQL_SET_CHARSET_NAME, "utf8mb4");
	if (mysql_real_connect(db, NULL, NULL, NULL, game_database, 0, NULL, 0) == NULL) {
		note("database: errno %u\n", mysql_errno(db));
		mysql_close(db);
		return NULL;
	}
	return db;
}

static int load_members(MYSQL *db)
{
	char sql[192];
	MYSQL_RES *res;
	MYSQL_ROW row;
	uint32_t n = 0;
	int truncated = 0;
	int nw;

	nw = snprintf(sql, sizeof sql,
		      "SELECT team_id, login_type, login_id FROM `%s`.team_member",
		      game_database);
	if (nw < 0 || (size_t)nw >= sizeof sql || mysql_query(db, sql) != 0)
		return -1;
	res = mysql_store_result(db);
	if (res == NULL)
		return -1;
	while ((row = mysql_fetch_row(res)) != NULL) {
		char *end = NULL;
		unsigned long long team;
		unsigned long long login;
		unsigned long type_n;
		struct msg_member m;

		if (row[0] == NULL || row[1] == NULL || row[2] == NULL)
			continue;
		errno = 0;
		team = strtoull(row[0], &end, 10);
		if (errno != 0 || end == row[0] || *end != '\0' || team == 0 ||
		    team > UINT32_MAX)
			continue;
		type_n = strtoul(row[1], &end, 10);
		if (end == row[1] || *end != '\0' || (type_n != 1 && type_n != 2))
			continue;
		errno = 0;
		login = strtoull(row[2], &end, 10);
		if (errno != 0 || end == row[2] || *end != '\0' || login == 0)
			continue;
		if (n >= MEMBER_CAP) {
			truncated = 1;
			break;
		}
		memset(&m, 0, sizeof m);
		m.team_id = (uint32_t)team;
		m.login_type = (uint32_t)type_n;
		m.login_id = login;
		members[n++] = m;
	}
	mysql_free_result(res);
	member_n = n;
	if (truncated)
		note("member table truncated\n");
	return 0;
}

static int team_known(uint32_t team)
{
	uint32_t i;

	for (i = 0; i < member_n; i++) {
		if (members[i].team_id == team)
			return 1;
	}
	return 0;
}

static void forward_one(const unsigned char *payload, uint32_t length, uint32_t team)
{
	struct proto_msg_route route;
	struct msg_member dest[64];
	unsigned char copy[PROTO_MSG_SLOT];
	uint32_t n;
	uint32_t i;
	uint32_t delivered = 0;
	uint32_t dropped = 0;
	/* Worst case is 76 characters plus NUL: uint32 type, uint64 id, two counts. */
	char detail[96];
	size_t need;

	if (length < sizeof route || length > sizeof copy) {
		log_post("drop", 1, team, "bad viewport");
		return;
	}
	memcpy(&route, payload, sizeof route);
	if (route.nobj > PROTO_VIEW_MAX_OBJECTS) {
		log_post("drop", 1, team, "bad viewport");
		return;
	}
	need = sizeof route + (size_t)route.nobj * sizeof(struct proto_map_object) +
	       (size_t)route.nobj * sizeof(struct proto_msg_name);
	if (need != length) {
		log_post("drop", 1, team, "bad viewport");
		return;
	}
	if (!team_known(team)) {
		log_post("drop", 1, team, "unknown team");
		return;
	}
	n = msg_others(members, member_n, team, route.source_type, route.source_id, dest, 64);
	if (n == 64) {
		uint32_t all = 0;
		uint32_t k;

		for (k = 0; k < member_n; k++) {
			if (members[k].team_id != team)
				continue;
			if (members[k].login_type == route.source_type &&
			    members[k].login_id == route.source_id)
				continue;
			all++;
		}
		if (all > n)
			dropped += all - n;
	}
	for (i = 0; i < n; i++) {
		memcpy(copy, payload, length);
		memcpy(&route, copy, sizeof route);
		route.dest_type = dest[i].login_type;
		route.dest_id = dest[i].login_id;
		memcpy(copy, &route, sizeof route);
		if (proto_msg_post(write_ring, PROTO_MSG_TYPE_VIEWPORT, team, copy, length) != 0)
			dropped++;
		else
			delivered++;
	}
	/* A clean delivery, including a team with no other member, is not a row. */
	if (dropped == 0)
		return;
	snprintf(detail, sizeof detail,
		 "from %" PRIu32 "/%" PRIu64 " delivered %u dropped %u",
		 route.source_type, route.source_id, delivered, dropped);
	log_post("forward", 1, team, detail);
}

static void post_chat(const unsigned char *chat, uint32_t chat_n, uint32_t team,
		      const struct msg_member *dest, uint32_t *delivered, uint32_t *dropped)
{
	struct proto_msg_chat_dest hdr;
	unsigned char copy[sizeof hdr + sizeof(struct proto_chat) + PROTO_CHAT_MAX];
	uint32_t length;

	if (chat_n > sizeof(struct proto_chat) + PROTO_CHAT_MAX) {
		(*dropped)++;
		return;
	}
	memset(&hdr, 0, sizeof hdr);
	hdr.dest_type = dest->login_type;
	hdr.dest_id = dest->login_id;
	length = (uint32_t)sizeof hdr + chat_n;
	memcpy(copy, &hdr, sizeof hdr);
	memcpy(copy + sizeof hdr, chat, chat_n);
	if (proto_msg_post(write_ring, PROTO_MSG_TYPE_CHAT, team, copy, length) != 0)
		(*dropped)++;
	else
		(*delivered)++;
}

/* Scope selects the destinations. The chat record is copied unchanged.
 * A clean delivery is not a row.
 */
static void forward_chat(const unsigned char *payload, uint32_t length, uint32_t team)
{
	struct proto_chat chat;
	struct msg_member dest[64];
	uint32_t n;
	uint32_t total = 0;
	uint32_t i;
	uint32_t delivered = 0;
	uint32_t dropped = 0;
	char detail[96];

	if (length < sizeof chat || length > sizeof chat + PROTO_CHAT_MAX) {
		log_post("drop", team != 0, team, "bad chat");
		return;
	}
	memcpy(&chat, payload, sizeof chat);
	if ((uint32_t)sizeof chat + (uint32_t)chat.text_len != length || chat.text_len == 0 ||
	    chat.reserved1 != 0 || chat.reserved2 != 0 ||
	    (chat.scope != PROTO_CHAT_TEAM && chat.scope != PROTO_CHAT_WORLD &&
	     chat.scope != PROTO_CHAT_WHISPER)) {
		log_post("drop", team != 0, team, "bad chat");
		return;
	}
	n = msg_chat_dests(chat.scope, team, chat.target, members, member_n, dest, 64, &total);
	if (total > n)
		dropped += total - n;
	for (i = 0; i < n; i++)
		post_chat(payload, length, team, &dest[i], &delivered, &dropped);
	if (dropped == 0)
		return;
	snprintf(detail, sizeof detail,
		 "from %" PRIu32 "/%" PRIu64 " delivered %u dropped %u",
		 1u, chat.from_account, delivered, dropped);
	log_post("forward", 1, team, detail);
}

/* One copy. The record after the address header is not interpreted.
 * A clean copy writes no row. A full outbound ring uses the same
 * detail as an unknown id.
 */
static void forward_envelope(const unsigned char *payload, uint32_t length, uint32_t team,
			     int inspect)
{
	const char *detail = "bad length";
	int decision = msg_envelope(inspect, payload, length, &detail);
	uint32_t type = inspect ? PROTO_MSG_TYPE_INSPECT : PROTO_MSG_TYPE_DESIRE;

	if (decision == MSG_ENVELOPE_FORWARD) {
		if (proto_msg_post(write_ring, type, team, payload, length) != 0)
			log_post("drop", team != 0, team,
				 inspect ? "unreachable account" : "unreachable actor");
		return;
	}
	log_post("drop", team != 0, team, detail);
}

/* Same drop rule as a desire. Kind and the token are not read.
 * A full outbound ring uses the unreachable detail.
 */
static void forward_inspect_request(const unsigned char *payload, uint32_t length, uint32_t team)
{
	const char *detail = "bad length";
	int decision = msg_inspect_request(payload, length, &detail);

	if (decision == MSG_ENVELOPE_FORWARD) {
		if (proto_msg_post(write_ring, PROTO_MSG_TYPE_INSPECT_REQUEST, team, payload,
				   length) != 0)
			log_post("drop", team != 0, team, "unreachable actor");
		return;
	}
	log_post("drop", team != 0, team, detail);
}

static void *router_main(void *unused)
{
	MYSQL *db = NULL;
	unsigned char payload[PROTO_MSG_SLOT];

	(void)unused;
	mysql_thread_init();
	db = open_db();
	if (db == NULL)
		note("membership was not read\n");
	else if (load_members(db) != 0)
		note("membership was not read\n");
	while (!atomic_load(&msg_stop)) {
		uint32_t type = 0;
		uint32_t team = 0;
		uint32_t length = 0;
		int rc;

		if (atomic_exchange(&msg_reload, 0) != 0) {
			if (db == NULL)
				db = open_db();
			if (db == NULL || mysql_ping(db) != 0) {
				if (db != NULL)
					mysql_close(db);
				db = open_db();
			}
			if (db == NULL || load_members(db) != 0) {
				note("membership was not read\n");
				log_post("drop", 0, 0, "membership was not read");
			} else {
				log_post("reload", 0, 0, "team tables");
			}
		}
		rc = proto_msg_pull(read_ring, &type, &team, payload, sizeof payload, &length);
		if (rc == 0) {
			struct timespec pause;

			pause.tv_sec = 0;
			pause.tv_nsec = 1000000L;
			nanosleep(&pause, NULL);
			continue;
		}
		if (rc < 0) {
			log_post("drop", 0, 0, "bad slot");
			continue;
		}
		if (type == PROTO_MSG_TYPE_CHAT) {
			forward_chat(payload, length, team);
			continue;
		}
		if (type == PROTO_MSG_TYPE_DESIRE) {
			forward_envelope(payload, length, team, 0);
			continue;
		}
		if (type == PROTO_MSG_TYPE_INSPECT) {
			forward_envelope(payload, length, team, 1);
			continue;
		}
		if (type == PROTO_MSG_TYPE_INSPECT_REQUEST) {
			forward_inspect_request(payload, length, team);
			continue;
		}
		if (type != PROTO_MSG_TYPE_VIEWPORT || team == 0) {
			log_post("drop", team != 0, team, "unused type");
			continue;
		}
		forward_one(payload, length, team);
	}
	if (db != NULL)
		mysql_close(db);
	mysql_thread_end();
	return NULL;
}

static int insert_log(MYSQL *db, const struct log_item *item)
{
	char sql[256];
	MYSQL_STMT *st;
	MYSQL_BIND in[3];
	unsigned long kind_len;
	unsigned long detail_len;
	uint64_t team;
	char team_null;
	int nw;

	nw = snprintf(sql, sizeof sql,
		      "INSERT INTO `%s`.message_log (event_kind, team_id, detail) VALUES (?,?,?)",
		      game_database);
	if (nw < 0 || (size_t)nw >= sizeof sql)
		return -1;
	st = mysql_stmt_init(db);
	if (st == NULL)
		return -1;
	if (mysql_stmt_prepare(st, sql, (unsigned long)strlen(sql)) != 0) {
		note("log: errno %u\n", mysql_stmt_errno(st));
		mysql_stmt_close(st);
		return -1;
	}
	memset(in, 0, sizeof in);
	kind_len = (unsigned long)strlen(item->kind);
	detail_len = (unsigned long)strlen(item->detail);
	team = item->team_id;
	team_null = item->have_team ? 0 : 1;
	in[0].buffer_type = MYSQL_TYPE_STRING;
	in[0].buffer = (void *)item->kind;
	in[0].buffer_length = kind_len;
	in[0].length = &kind_len;
	in[1].buffer_type = MYSQL_TYPE_LONGLONG;
	in[1].buffer = &team;
	in[1].is_unsigned = 1;
	in[1].is_null = &team_null;
	in[2].buffer_type = MYSQL_TYPE_STRING;
	in[2].buffer = (void *)item->detail;
	in[2].buffer_length = detail_len;
	in[2].length = &detail_len;
	if (mysql_stmt_bind_param(st, in) != 0 || mysql_stmt_execute(st) != 0) {
		note("log: errno %u\n", mysql_stmt_errno(st));
		mysql_stmt_close(st);
		return -1;
	}
	mysql_stmt_close(st);
	return 0;
}

static uint32_t admin_threshold(uint32_t max_occ, uint32_t cap)
{
	uint32_t pct;

	if (cap == 0)
		return 0;
	pct = max_occ * 100u / cap;
	if (pct >= 100u)
		return 100u;
	if (pct >= 95u)
		return 95u;
	if (pct >= 90u)
		return 90u;
	if (pct >= 75u)
		return 75u;
	if (pct >= 50u)
		return 50u;
	if (pct >= 25u)
		return 25u;
	if (pct >= 10u)
		return 10u;
	if (pct >= 5u)
		return 5u;
	return 0;
}

static MYSQL_STMT *admin_stmt;
static MYSQL *admin_db;
static int admin_told;

static void admin_fail(void)
{
	if (!admin_told) {
		note("admin_log was not written\n");
		admin_told = 1;
	}
}

static void admin_detach(void)
{
	if (admin_stmt != NULL)
		mysql_stmt_close(admin_stmt);
	admin_stmt = NULL;
	admin_db = NULL;
}

static int admin_insert(MYSQL *db, uint32_t current, uint32_t max_occ, uint32_t thr)
{
	char sql[256];
	MYSQL_BIND b[5];
	unsigned long plen;
	unsigned long rlen;
	char process[] = "message";
	char region[] = "message-to-comm";
	uint32_t cur;
	uint32_t mx;
	unsigned char pct;
	int n;

	if (admin_db != db) {
		admin_detach();
		admin_db = db;
	}
	if (admin_stmt == NULL) {
		n = snprintf(sql, sizeof sql,
			     "INSERT INTO `%s`.admin_log "
			     "(process_name, region_name, current_occ, max_occ, threshold_pct) "
			     "VALUES (?,?,?,?,?)",
			     game_database);
		if (n < 0 || (size_t)n >= sizeof sql)
			return -1;
		admin_stmt = mysql_stmt_init(db);
		if (admin_stmt == NULL)
			return -1;
		if (mysql_stmt_prepare(admin_stmt, sql, (unsigned long)strlen(sql)) != 0) {
			mysql_stmt_close(admin_stmt);
			admin_stmt = NULL;
			admin_db = NULL;
			return -1;
		}
	}
	plen = (unsigned long)strlen(process);
	rlen = (unsigned long)strlen(region);
	cur = current;
	mx = max_occ;
	pct = (unsigned char)thr;
	memset(b, 0, sizeof b);
	b[0].buffer_type = MYSQL_TYPE_STRING;
	b[0].buffer = process;
	b[0].buffer_length = plen;
	b[0].length = &plen;
	b[1].buffer_type = MYSQL_TYPE_STRING;
	b[1].buffer = region;
	b[1].buffer_length = rlen;
	b[1].length = &rlen;
	b[2].buffer_type = MYSQL_TYPE_LONG;
	b[2].buffer = &cur;
	b[2].is_unsigned = 1;
	b[3].buffer_type = MYSQL_TYPE_LONG;
	b[3].buffer = &mx;
	b[3].is_unsigned = 1;
	b[4].buffer_type = MYSQL_TYPE_TINY;
	b[4].buffer = &pct;
	b[4].is_unsigned = 1;
	if (mysql_stmt_bind_param(admin_stmt, b) != 0 ||
	    mysql_stmt_execute(admin_stmt) != 0) {
		mysql_stmt_close(admin_stmt);
		admin_stmt = NULL;
		admin_db = NULL;
		return -1;
	}
	return 0;
}

/* Quiet reconnect. open_db notes every refusal, and this wakes
 * every 200 ms, so a down database is noted once.
 */
static int admin_live(MYSQL **db)
{
	MYSQL *next;

	if (*db != NULL && mysql_ping(*db) == 0)
		return 0;
	admin_detach();
	if (*db != NULL)
		mysql_close(*db);
	*db = NULL;
	next = mysql_init(NULL);
	if (next == NULL)
		return -1;
	mysql_options(next, MYSQL_READ_DEFAULT_FILE, msg_cnf);
	mysql_options(next, MYSQL_SET_CHARSET_NAME, "utf8mb4");
	if (mysql_real_connect(next, NULL, NULL, NULL, game_database, 0, NULL, 0) == NULL) {
		mysql_close(next);
		return -1;
	}
	*db = next;
	return 0;
}

static void admin_sample(MYSQL **db)
{
	struct proto_msg_ring *head = write_ring;
	uint32_t post;
	uint32_t pull;
	uint32_t cur;
	uint32_t mx;
	uint32_t last;
	uint32_t thr;

	if (head == NULL)
		return;
	post = atomic_load_explicit((_Atomic uint32_t *)&head->post, memory_order_acquire);
	pull = atomic_load_explicit((_Atomic uint32_t *)&head->pull, memory_order_acquire);
	mx = atomic_load_explicit((_Atomic uint32_t *)&head->max_occupancy, memory_order_acquire);
	last = atomic_load_explicit((_Atomic uint32_t *)&head->last_threshold, memory_order_acquire);
	cur = post - pull;
	if (cur > PROTO_MSG_SLOTS)
		cur = PROTO_MSG_SLOTS;
	thr = admin_threshold(mx, PROTO_MSG_SLOTS);
	if (thr == 0 || thr <= last)
		return;
	if (admin_live(db) != 0 || admin_insert(*db, cur, mx, thr) != 0) {
		admin_fail();
		return;
	}
	atomic_store_explicit((_Atomic uint32_t *)&head->last_threshold, thr,
			      memory_order_release);
}

static void *logger_main(void *unused)
{
	MYSQL *db = NULL;

	(void)unused;
	mysql_thread_init();
	db = open_db();
	if (db == NULL)
		note("message_log was not opened\n");
	else {
		struct log_item start;

		memset(&start, 0, sizeof start);
		snprintf(start.kind, sizeof start.kind, "start");
		if (insert_log(db, &start) != 0)
			note("message_log was not opened\n");
	}
	for (;;) {
		struct log_item item;
		int stopping;
		int timed_out = 0;

		pthread_mutex_lock(&log_mu);
		while (log_count == 0 && !atomic_load(&msg_stop)) {
			struct timespec ts;
			int wr;

			if (clock_gettime(CLOCK_REALTIME, &ts) != 0) {
				if (pthread_cond_wait(&log_cv, &log_mu) != 0) {
					pthread_mutex_unlock(&log_mu);
					goto logger_out;
				}
				continue;
			}
			ts.tv_nsec += 200000000L;
			if (ts.tv_nsec >= 1000000000L) {
				ts.tv_sec++;
				ts.tv_nsec -= 1000000000L;
			}
			wr = pthread_cond_timedwait(&log_cv, &log_mu, &ts);
			if (wr == ETIMEDOUT) {
				if (log_count == 0 && !atomic_load(&msg_stop)) {
					timed_out = 1;
					break;
				}
				continue;
			}
			if (wr != 0) {
				pthread_mutex_unlock(&log_mu);
				goto logger_out;
			}
		}
		stopping = log_count == 0 && atomic_load(&msg_stop);
		if (!stopping && !timed_out) {
			item = log_q[log_head];
			log_head = (log_head + 1u) % LOG_CAP;
			log_count--;
		}
		pthread_mutex_unlock(&log_mu);
		if (timed_out) {
			admin_sample(&db);
			continue;
		}
		if (stopping)
			break;
		if (db == NULL || mysql_ping(db) != 0) {
			admin_detach();
			if (db != NULL)
				mysql_close(db);
			db = open_db();
		}
		if (db == NULL || insert_log(db, &item) != 0)
			note("log row was not written\n");
		admin_sample(&db);
	}
logger_out:
	if (db != NULL) {
		struct log_item stop;

		memset(&stop, 0, sizeof stop);
		snprintf(stop.kind, sizeof stop.kind, "stop");
		if (insert_log(db, &stop) != 0)
			note("log row was not written\n");
		admin_detach();
		mysql_close(db);
	}
	mysql_thread_end();
	return NULL;
}

static void *map_ring(int fd, const char *which)
{
	void *p;
	struct proto_msg_ring head;

	if (fd < 0) {
		note("%s ring is missing\n", which);
		return NULL;
	}
	p = mmap(NULL, PROTO_MSG_BYTES, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
	if (p == MAP_FAILED) {
		note("%s ring: %s\n", which, strerror(errno));
		return NULL;
	}
	memcpy(&head, p, sizeof head);
	if (head.magic != PROTO_MSG_MAGIC || head.version != PROTO_MSG_VERSION ||
	    head.slot_count != PROTO_MSG_SLOTS || head.slot_bytes != PROTO_MSG_SLOT) {
		note("%s ring is not a message ring\n", which);
		munmap(p, PROTO_MSG_BYTES);
		return NULL;
	}
	return p;
}

static int need_fd(const char *text)
{
	char *end = NULL;
	long n;

	errno = 0;
	n = strtol(text, &end, 10);
	if (errno != 0 || end == text || *end != '\0' || n < 0 || n > 1023)
		return -1;
	if (fcntl((int)n, F_GETFD) < 0)
		return -1;
	return (int)n;
}

int main(int argc, char **argv)
{
	sigset_t block;
	sigset_t wait;
	pthread_t router;
	pthread_t logger;
	int read_fd = -1;
	int write_fd = -1;
	int i;

	setvbuf(stderr, NULL, _IOLBF, 0);
	sigemptyset(&block);
	sigaddset(&block, SIGHUP);
	sigaddset(&block, SIGTERM);
	sigaddset(&block, SIGINT);
	if (pthread_sigmask(SIG_BLOCK, &block, NULL) != 0) {
		note("cannot block signals\n");
		return 1;
	}
	if (prctl(PR_SET_PDEATHSIG, SIGTERM) != 0) {
		note("PDEATHSIG: %s\n", strerror(errno));
		return 1;
	}
	if (getppid() == 1) {
		note("parent is gone\n");
		return 1;
	}
	signal(SIGPIPE, SIG_IGN);
	for (i = 1; i < argc; i++) {
		if (strcmp(argv[i], "--database") == 0 && i + 1 < argc)
			game_database = argv[++i];
		else if (strcmp(argv[i], "--cnf") == 0 && i + 1 < argc)
			msg_cnf = argv[++i];
		else if (strcmp(argv[i], "--read-fd") == 0 && i + 1 < argc)
			read_fd = need_fd(argv[++i]);
		else if (strcmp(argv[i], "--write-fd") == 0 && i + 1 < argc)
			write_fd = need_fd(argv[++i]);
		else {
			note("usage: message --database NAME [--cnf PATH] --read-fd N --write-fd N\n");
			return 2;
		}
	}
	if (game_database == NULL || !ident_ok(game_database) || read_fd < 0 || write_fd < 0) {
		note("usage: message --database NAME [--cnf PATH] --read-fd N --write-fd N\n");
		return 2;
	}
	read_ring = map_ring(read_fd, "inbound");
	write_ring = map_ring(write_fd, "outbound");
	if (read_ring == NULL || write_ring == NULL)
		return 1;
	if (mysql_library_init(0, NULL, NULL) != 0) {
		note("mysql init failed\n");
		return 1;
	}
	if (pthread_create(&logger, NULL, logger_main, NULL) != 0 ||
	    pthread_create(&router, NULL, router_main, NULL) != 0) {
		note("thread failed\n");
		return 1;
	}
	sigemptyset(&wait);
	sigaddset(&wait, SIGHUP);
	sigaddset(&wait, SIGTERM);
	sigaddset(&wait, SIGINT);
	for (;;) {
		int sig = 0;

		if (sigwait(&wait, &sig) != 0)
			continue;
		if (sig == SIGHUP) {
			atomic_store(&msg_reload, 1);
			continue;
		}
		break;
	}
	atomic_store(&msg_stop, 1);
	pthread_cond_broadcast(&log_cv);
	pthread_join(router, NULL);
	pthread_join(logger, NULL);
	mysql_library_end();
	return 0;
}
