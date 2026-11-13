#include "fan.h"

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
