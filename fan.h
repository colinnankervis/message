/* Which other team members receive one viewport copy.
 * The message process stores no map. This list is the fan-out.
 */
#ifndef MESSAGE_FAN_H
#define MESSAGE_FAN_H

#include <stdint.h>

struct msg_member {
	uint32_t team_id;
	uint32_t login_type;
	uint64_t login_id;
};

/* Copies members of team other than the source login into out.
 * Returns how many were written, at most cap. A member whose
 * login matches the source is not a destination.
 */
uint32_t msg_others(const struct msg_member *in, uint32_t n, uint32_t team,
		    uint32_t source_type, uint64_t source_id,
		    struct msg_member *out, uint32_t cap);

#endif
