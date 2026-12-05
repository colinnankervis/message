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

/* Live logins. One row per login, not per seat. */
#define MSG_SUBSCRIBER_CAP 64u

/* team_id 0 removes the login. Any other id inserts or replaces.
 * 0 the list changed or already matched. -1 the login is not a
 * player or agent, the id is 0, or a new login does not fit in cap.
 * A remove of a login that is absent is 0.
 */
int msg_subscribe(struct msg_member *in, uint32_t *n, uint32_t cap,
		  uint32_t login_type, uint64_t login_id, uint32_t team_id);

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

/* Desire (inspect == 0) or inspect (inspect == 1).
 * payload is the chat address header and then the public record.
 * FORWARD is one copy. UNREACHABLE and BAD_LENGTH are drops.
 * *detail is a string literal on a drop. A forward leaves it unchanged.
 * The goal, the constraints, and the body are not read as text.
 */
#define MSG_ENVELOPE_FORWARD 0
#define MSG_ENVELOPE_UNREACHABLE 1
#define MSG_ENVELOPE_BAD_LENGTH 2

int msg_envelope(int inspect, const void *payload, uint32_t length, const char **detail);

/* Inspect request. Same three results. Kind and the token are not read
 * as text. A zero id or dest 0/0 is unreachable actor. A walker failure
 * is bad length.
 */
int msg_inspect_request(const void *payload, uint32_t length, const char **detail);

#endif
