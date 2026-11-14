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

/* Writes chat destinations into out, at most cap.
 * *total is how many match, which may be greater than the return.
 * World writes one destination, login_type 0 and login_id 0.
 * Whisper writes login_type 1 and the target account.
 * Team writes every current member of team, including the speaker.
 * A scope this process does not route yields nothing.
 */
uint32_t msg_chat_dests(uint8_t scope, uint32_t team, uint64_t target,
			const struct msg_member *members, uint32_t member_n,
			struct msg_member *out, uint32_t cap, uint32_t *total);

#endif
