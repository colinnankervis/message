#include "fan.h"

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
		uint32_t total = 0;

		n = msg_chat_dests(1, 1, 0, in, 4, out, 4, &total);
		expect("team includes speaker", n == 3 && total == 3);
		expect("team speaker", out[0].login_id == 2);
		expect("team player", out[1].login_id == 3);
		expect("team agent", out[2].login_id == 7 && out[2].login_type == 2);

		n = msg_chat_dests(1, 1, 0, in, 4, out, 1, &total);
		expect("team cap", n == 1 && total == 3);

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

	if (fails != 0)
		return 1;
	return 0;
}
