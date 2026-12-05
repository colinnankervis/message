#include "fan.h"
#include "message/bus.h"
#include "view/view.h"

#include <stdio.h>
#include <string.h>

static int fails;

static void expect(const char *name, int cond)
{
	if (cond)
		return;
	fprintf(stderr, "fail: %s\n", name);
	fails++;
}

int main(void)
{
	struct msg_member in[4];
	struct msg_member out[4];
	uint32_t n;

	memset(in, 0, sizeof in);
	in[0].team_id = 1;
	in[0].login_type = 1;
	in[0].login_id = 2;
	in[1].team_id = 1;
	in[1].login_type = 1;
	in[1].login_id = 3;
	in[2].team_id = 1;
	in[2].login_type = 2;
	in[2].login_id = 7;
	in[3].team_id = 9;
	in[3].login_type = 1;
	in[3].login_id = 4;

	n = msg_others(in, 4, 1, 1, 2, out, 4);
	expect("two others", n == 2);
	expect("player 3", n >= 1 && out[0].login_id == 3 && out[0].login_type == 1);
	expect("agent 7", n >= 2 && out[1].login_id == 7 && out[1].login_type == 2);

	n = msg_others(in, 4, 9, 1, 2, out, 4);
	expect("other team", n == 1 && out[0].login_id == 4);

	n = msg_others(in, 4, 1, 1, 2, out, 1);
	expect("cap", n == 1);

	n = msg_others(in, 4, 3, 1, 2, out, 4);
	expect("missing team", n == 0);

	n = msg_others(NULL, 1, 1, 1, 2, out, 4);
	expect("no table", n == 0);

	{
		struct msg_member live[2];
		uint32_t live_n = 0;

		memset(live, 0, sizeof live);
		expect("subscribe", msg_subscribe(live, &live_n, 2, 1, 2, 5) == 0 && live_n == 1 &&
					    live[0].team_id == 5 && live[0].login_id == 2);
		expect("replace team", msg_subscribe(live, &live_n, 2, 1, 2, 8) == 0 && live_n == 1 &&
					       live[0].team_id == 8);
		expect("second login", msg_subscribe(live, &live_n, 2, 2, 7, 8) == 0 && live_n == 2 &&
					       live[1].login_type == 2 && live[1].login_id == 7);
		expect("full table", msg_subscribe(live, &live_n, 2, 1, 3, 8) != 0 && live_n == 2);
		expect("remove", msg_subscribe(live, &live_n, 2, 1, 2, 0) == 0 && live_n == 1 &&
					 live[0].login_id == 7);
		expect("remove is absent", msg_subscribe(live, &live_n, 2, 1, 2, 0) == 0 && live_n == 1);
		expect("id 0", msg_subscribe(live, &live_n, 2, 1, 0, 1) != 0 && live_n == 1);
		expect("room after remove", msg_subscribe(live, &live_n, 2, 1, 3, 4) == 0 &&
						      live_n == 2 && live[1].team_id == 4);
	}

	{
		uint32_t total = 0;

		n = msg_chat_dests(1, 1, 0, in, 4, out, 4, &total);
		expect("team includes speaker", n == 2 && total == 2);
		expect("team speaker", out[0].login_id == 2 && out[0].login_type == 1);
		expect("team player", out[1].login_id == 3 && out[1].login_type == 1);
		expect("team skips the caste", out[0].login_id != 7 && out[1].login_id != 7);

		n = msg_chat_dests(1, 1, 0, in, 4, out, 1, &total);
		expect("team cap", n == 1 && total == 2);

		n = msg_chat_dests(2, 0, 0, in, 4, out, 4, &total);
		expect("world", n == 1 && total == 1 && out[0].login_type == 0 &&
				       out[0].login_id == 0);

		n = msg_chat_dests(3, 1, 15, in, 4, out, 4, &total);
		expect("whisper", n == 1 && total == 1 && out[0].login_type == 1 &&
					 out[0].login_id == 15);

		n = msg_chat_dests(3, 1, 0, in, 4, out, 4, &total);
		expect("whisper without a target", n == 0 && total == 0);

		n = msg_chat_dests(0, 1, 0, in, 4, out, 4, &total);
		expect("unused scope", n == 0 && total == 0);
	}

	{
		unsigned char rec[64];
		unsigned char slot[128];
		struct proto_msg_chat_dest dest;
		struct proto_desire_view desire;
		struct proto_inspect_view inspect;
		const char *detail = NULL;
		const uint8_t *sym;
		uint16_t sym_len;
		uint32_t nrec;

		memset(rec, 0, sizeof rec);
		memset(&dest, 0, sizeof dest);
		dest.dest_type = 2;
		dest.dest_id = 9;
		/* token "go", goal empty, one symbol "a\\0b" */
		rec[16] = 0;
		rec[17] = 2;
		rec[18] = 0;
		rec[19] = 'g';
		rec[20] = 'o';
		rec[21] = 0;
		rec[22] = 0;
		rec[23] = 1;
		rec[24] = 0;
		rec[25] = 3;
		rec[26] = 0;
		rec[27] = 'a';
		rec[28] = 0;
		rec[29] = 'b';
		nrec = 30;
		memcpy(rec, &(uint64_t){4}, 8);
		memcpy(rec + 8, &(uint64_t){99}, 8);
		expect("desire open", proto_desire_open(rec, nrec, &desire) == 1);
		expect("constraint keeps a zero byte",
		       proto_desire_symbol(&desire, 0, &sym, &sym_len) == 1 && sym_len == 3 &&
			       sym[0] == 'a' && sym[1] == 0 && sym[2] == 'b');
		memcpy(slot, &dest, sizeof dest);
		memcpy(slot + sizeof dest, rec, nrec);
		expect("live desire forwards once",
		       msg_envelope(0, slot, (uint32_t)sizeof dest + nrec, &detail) ==
			       MSG_ENVELOPE_FORWARD);

		dest.dest_type = 0;
		dest.dest_id = 0;
		memcpy(slot, &dest, sizeof dest);
		expect("dest 0/0 is unreachable",
		       msg_envelope(0, slot, (uint32_t)sizeof dest + nrec, &detail) ==
				       MSG_ENVELOPE_UNREACHABLE &&
			       detail != NULL && strcmp(detail, "unreachable actor") == 0);

		dest.dest_type = 2;
		dest.dest_id = 9;
		memset(rec + 8, 0, 8);
		memcpy(slot, &dest, sizeof dest);
		memcpy(slot + sizeof dest, rec, nrec);
		expect("actor 0 is unreachable",
		       msg_envelope(0, slot, (uint32_t)sizeof dest + nrec, &detail) ==
				       MSG_ENVELOPE_UNREACHABLE &&
			       strcmp(detail, "unreachable actor") == 0);

		expect("short buffer is bad length",
		       msg_envelope(0, slot, 8, &detail) == MSG_ENVELOPE_BAD_LENGTH &&
			       strcmp(detail, "bad length") == 0);

		rec[16] = 9;
		memcpy(slot + sizeof dest, rec, nrec);
		expect("compulsion is bad length",
		       msg_envelope(0, slot, (uint32_t)sizeof dest + nrec, &detail) ==
			       MSG_ENVELOPE_BAD_LENGTH);

		memset(rec, 0, sizeof rec);
		rec[16] = 1;
		rec[17] = 0;
		rec[18] = 0;
		rec[19] = 4;
		rec[20] = 0;
		memcpy(rec + 21, "body", 4);
		nrec = 25;
		memcpy(rec + 8, &(uint64_t){15}, 8);
		memcpy(rec, &(uint64_t){99}, 8);
		dest.dest_type = 1;
		dest.dest_id = 15;
		memcpy(slot, &dest, sizeof dest);
		memcpy(slot + sizeof dest, rec, nrec);
		expect("inspect open",
		       proto_inspect_open(rec, nrec, &inspect) == 1 && inspect.to_account == 15 &&
			       inspect.kind == 1 && inspect.body_len == 4);
		expect("live inspect forwards once",
		       msg_envelope(1, slot, (uint32_t)sizeof dest + nrec, &detail) ==
			       MSG_ENVELOPE_FORWARD);

		memset(rec + 8, 0, 8);
		memcpy(slot + sizeof dest, rec, nrec);
		expect("account 0 is unreachable",
		       msg_envelope(1, slot, (uint32_t)sizeof dest + nrec, &detail) ==
				       MSG_ENVELOPE_UNREACHABLE &&
			       strcmp(detail, "unreachable account") == 0);

		dest.dest_type = 0;
		dest.dest_id = 0;
		memcpy(rec + 8, &(uint64_t){15}, 8);
		memcpy(slot, &dest, sizeof dest);
		memcpy(slot + sizeof dest, rec, nrec);
		expect("inspect dest 0/0 is the drop",
		       msg_envelope(1, slot, (uint32_t)sizeof dest + nrec, &detail) ==
				       MSG_ENVELOPE_UNREACHABLE &&
			       strcmp(detail, "unreachable account") == 0);
	}
	{
		unsigned char rec[64];
		unsigned char slot[128];
		struct proto_msg_chat_dest dest;
		uint64_t from_account = 4;
		uint64_t actor_id = 99;
		uint16_t token_n = 6;
		uint32_t nrec;
		const char *detail = NULL;

		memset(rec, 0, sizeof rec);
		memcpy(rec, &from_account, 8);
		memcpy(rec + 8, &actor_id, 8);
		rec[16] = 0;
		memcpy(rec + 17, &token_n, 2);
		memcpy(rec + 19, "token1", 6);
		nrec = 25;
		expect("request ok", proto_inspect_request_ok(rec, nrec) == 1);
		expect("request ids",
		       proto_inspect_request_ids(rec, 16, &from_account, &actor_id) == 1 &&
			       from_account == 4 && actor_id == 99);
		expect("short prefix is not ids",
		       proto_inspect_request_ids(rec, 15, &from_account, &actor_id) == 0);
		memset(&dest, 0, sizeof dest);
		dest.dest_type = 2;
		dest.dest_id = 9;
		memcpy(slot, &dest, sizeof dest);
		memcpy(slot + sizeof dest, rec, nrec);
		expect("live request forwards once",
		       msg_inspect_request(slot, (uint32_t)sizeof dest + nrec, &detail) ==
			       MSG_ENVELOPE_FORWARD);

		dest.dest_type = 0;
		dest.dest_id = 0;
		memcpy(slot, &dest, sizeof dest);
		expect("request dest 0/0 is unreachable",
		       msg_inspect_request(slot, (uint32_t)sizeof dest + nrec, &detail) ==
				       MSG_ENVELOPE_UNREACHABLE &&
			       detail != NULL && strcmp(detail, "unreachable actor") == 0);

		dest.dest_type = 2;
		dest.dest_id = 9;
		memset(rec + 8, 0, 8);
		memcpy(slot, &dest, sizeof dest);
		memcpy(slot + sizeof dest, rec, nrec);
		expect("request actor 0 is unreachable",
		       msg_inspect_request(slot, (uint32_t)sizeof dest + nrec, &detail) ==
				       MSG_ENVELOPE_UNREACHABLE &&
			       strcmp(detail, "unreachable actor") == 0);

		memcpy(rec + 8, &actor_id, 8);
		memset(rec, 0, 8);
		memcpy(slot + sizeof dest, rec, nrec);
		expect("request account 0 is unreachable",
		       msg_inspect_request(slot, (uint32_t)sizeof dest + nrec, &detail) ==
				       MSG_ENVELOPE_UNREACHABLE &&
			       strcmp(detail, "unreachable actor") == 0);

		expect("request short buffer is bad length",
		       msg_inspect_request(slot, 8, &detail) == MSG_ENVELOPE_BAD_LENGTH &&
			       strcmp(detail, "bad length") == 0);

		memcpy(rec, &from_account, 8);
		rec[16] = 9;
		memcpy(slot + sizeof dest, rec, nrec);
		expect("request kind is bad length",
		       msg_inspect_request(slot, (uint32_t)sizeof dest + nrec, &detail) ==
			       MSG_ENVELOPE_BAD_LENGTH &&
			       strcmp(detail, "bad length") == 0);

		rec[16] = 0;
		rec[17] = 0;
		rec[18] = 0;
		nrec = 19;
		memcpy(slot + sizeof dest, rec, nrec);
		expect("request empty token is bad length",
		       msg_inspect_request(slot, (uint32_t)sizeof dest + nrec, &detail) ==
			       MSG_ENVELOPE_BAD_LENGTH);
	}

	if (fails != 0)
		return 1;
	return 0;
}
