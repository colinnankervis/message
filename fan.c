#include "fan.h"
#include "message/bus.h"
#include "view/view.h"

#include <stddef.h>
#include <string.h>

uint32_t msg_others(const struct msg_member *in, uint32_t n, uint32_t team,
		    uint32_t source_type, uint64_t source_id,
		    struct msg_member *out, uint32_t cap)
{
	uint32_t i;
	uint32_t wrote = 0;

	if (in == NULL || (out == NULL && cap != 0))
		return 0;
	for (i = 0; i < n; i++) {
		if (in[i].team_id != team)
			continue;
		if (in[i].login_type == source_type && in[i].login_id == source_id)
			continue;
		if (in[i].login_type != 1u && in[i].login_type != 2u)
			continue;
		if (in[i].login_id == 0)
			continue;
		if (wrote >= cap)
			continue;
		out[wrote++] = in[i];
	}
	return wrote;
}

int msg_subscribe(struct msg_member *in, uint32_t *n, uint32_t cap,
		  uint32_t login_type, uint64_t login_id, uint32_t team_id)
{
	uint32_t i;
	uint32_t count;

	if (n == NULL || (in == NULL && cap != 0))
		return -1;
	if (login_id == 0 || (login_type != 1u && login_type != 2u))
		return -1;
	count = *n;
	if (count > cap)
		return -1;
	for (i = 0; i < count; i++) {
		if (in[i].login_type != login_type || in[i].login_id != login_id)
			continue;
		if (team_id == 0) {
			in[i] = in[count - 1u];
			memset(&in[count - 1u], 0, sizeof in[0]);
			*n = count - 1u;
			return 0;
		}
		in[i].team_id = team_id;
		return 0;
	}
	if (team_id == 0)
		return 0;
	if (count >= cap || in == NULL)
		return -1;
	memset(&in[count], 0, sizeof in[0]);
	in[count].team_id = team_id;
	in[count].login_type = login_type;
	in[count].login_id = login_id;
	*n = count + 1u;
	return 0;
}

static uint32_t put_dest(struct msg_member *out, uint32_t cap, uint32_t wrote,
			 uint32_t login_type, uint64_t login_id)
{
	if (wrote >= cap || out == NULL)
		return wrote;
	out[wrote].team_id = 0;
	out[wrote].login_type = login_type;
	out[wrote].login_id = login_id;
	return wrote + 1u;
}

uint32_t msg_chat_dests(uint8_t scope, uint32_t team, uint64_t target,
			const struct msg_member *members, uint32_t member_n,
			struct msg_member *out, uint32_t cap, uint32_t *total)
{
	uint32_t matched = 0;
	uint32_t wrote = 0;
	uint32_t i;

	if (total != NULL)
		*total = 0;
	if (out == NULL && cap != 0)
		return 0;
	if (scope == PROTO_CHAT_WORLD) {
		matched = 1;
		wrote = put_dest(out, cap, wrote, 0, 0);
	} else if (scope == PROTO_CHAT_WHISPER) {
		if (target != 0) {
			matched = 1;
			wrote = put_dest(out, cap, wrote, 1, target);
		}
	} else if (scope == PROTO_CHAT_TEAM) {
		if (members == NULL)
			member_n = 0;
		for (i = 0; i < member_n; i++) {
			if (members[i].team_id != team)
				continue;
			/* Player logins only. A caste is login_type 2. */
			if (members[i].login_type != 1u)
				continue;
			if (members[i].login_id == 0)
				continue;
			matched++;
			wrote = put_dest(out, cap, wrote, members[i].login_type,
					 members[i].login_id);
		}
	}
	if (total != NULL)
		*total = matched;
	return wrote;
}

int msg_envelope(int inspect, const void *payload, uint32_t length, const char **detail)
{
	struct proto_msg_chat_dest dest;
	const unsigned char *rec;
	uint32_t rec_n;
	uint64_t id;

	if (detail != NULL)
		*detail = "bad length";
	if (payload == NULL || length < sizeof dest)
		return MSG_ENVELOPE_BAD_LENGTH;
	memcpy(&dest, payload, sizeof dest);
	rec = (const unsigned char *)payload + sizeof dest;
	rec_n = length - (uint32_t)sizeof dest;
	if (inspect) {
		struct proto_inspect_view view;

		if (!proto_inspect_open(rec, rec_n, &view))
			return MSG_ENVELOPE_BAD_LENGTH;
		id = view.to_account;
		if (detail != NULL)
			*detail = "unreachable account";
	} else {
		struct proto_desire_view view;

		if (!proto_desire_open(rec, rec_n, &view))
			return MSG_ENVELOPE_BAD_LENGTH;
		id = view.to_actor_id;
		if (detail != NULL)
			*detail = "unreachable actor";
	}
	if (id == 0 || (dest.dest_type == 0 && dest.dest_id == 0))
		return MSG_ENVELOPE_UNREACHABLE;
	return MSG_ENVELOPE_FORWARD;
}

int msg_inspect_request(const void *payload, uint32_t length, const char **detail)
{
	struct proto_msg_chat_dest dest;
	const unsigned char *rec;
	uint32_t rec_n;
	uint64_t from_account;
	uint64_t actor_id;

	if (detail != NULL)
		*detail = "bad length";
	if (payload == NULL || length < sizeof dest)
		return MSG_ENVELOPE_BAD_LENGTH;
	memcpy(&dest, payload, sizeof dest);
	rec = (const unsigned char *)payload + sizeof dest;
	rec_n = length - (uint32_t)sizeof dest;
	if (!proto_inspect_request_ok(rec, rec_n) ||
	    !proto_inspect_request_ids(rec, rec_n, &from_account, &actor_id))
		return MSG_ENVELOPE_BAD_LENGTH;
	if (detail != NULL)
		*detail = "unreachable actor";
	if (from_account == 0 || actor_id == 0 || (dest.dest_type == 0 && dest.dest_id == 0))
		return MSG_ENVELOPE_UNREACHABLE;
	return MSG_ENVELOPE_FORWARD;
}
