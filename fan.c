#include "fan.h"
#include "view/view.h"

#include <stddef.h>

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
			if (members[i].login_type != 1u && members[i].login_type != 2u)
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
