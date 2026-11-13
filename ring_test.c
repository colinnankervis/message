#include "message/bus.h"

#include <stdio.h>
#include <stdlib.h>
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
	unsigned char *ring;
	unsigned char payload[32];
	unsigned char got[32];
	uint32_t type = 0;
	uint32_t team = 0;
	uint32_t length = 0;
	uint32_t i;
	int rc;

	ring = calloc(1, PROTO_MSG_BYTES);
	expect("alloc", ring != NULL);
	if (ring == NULL)
		return 1;
	((struct proto_msg_ring *)ring)->magic = PROTO_MSG_MAGIC;
	((struct proto_msg_ring *)ring)->slot_count = PROTO_MSG_SLOTS;
	((struct proto_msg_ring *)ring)->slot_bytes = PROTO_MSG_SLOT;

	expect("empty", proto_msg_pull(ring, &type, &team, got, sizeof got, &length) == 0);

	memset(payload, 0x5a, sizeof payload);
	expect("post", proto_msg_post(ring, PROTO_MSG_TYPE_VIEWPORT, 4, payload,
				      (uint32_t)sizeof payload) == 0);
	rc = proto_msg_pull(ring, &type, &team, got, sizeof got, &length);
	expect("pull", rc == 1 && type == PROTO_MSG_TYPE_VIEWPORT && team == 4 &&
			       length == sizeof payload && memcmp(got, payload, sizeof payload) == 0);
	expect("drained", proto_msg_pull(ring, &type, &team, got, sizeof got, &length) == 0);

	for (i = 0; i < PROTO_MSG_SLOTS; i++) {
		if (proto_msg_post(ring, PROTO_MSG_TYPE_VIEWPORT, i, payload, 4) != 0) {
			expect("fill", 0);
			break;
		}
	}
	expect("full", proto_msg_post(ring, PROTO_MSG_TYPE_VIEWPORT, 1, payload, 4) != 0);
	expect("after full", proto_msg_pull(ring, &type, &team, got, sizeof got, &length) == 1);
	expect("one free", proto_msg_post(ring, PROTO_MSG_TYPE_VIEWPORT, 9, payload, 4) == 0);

	expect("too big", proto_msg_post(ring, 1, 1, payload, PROTO_MSG_SLOT) != 0);

	free(ring);
	if (fails != 0)
		return 1;
	return 0;
}
