# Message. Protocol headers come from the protocol repo.
CC := cc
CFLAGS := -std=c11 -D_GNU_SOURCE -Wall -Wextra -Werror -I../protocol -I.
MYSQL_CFLAGS := $(shell pkg-config --cflags libmariadb)
MYSQL_LIBS := $(shell pkg-config --libs libmariadb)

.PHONY: all test clean

all: build/message

test: build/fan_test build/ring_test
	./build/fan_test
	./build/ring_test

build:
	mkdir -p build

build/fan_test: fan_test.c fan.c fan.h | build
	$(CC) $(CFLAGS) -o $@ fan_test.c fan.c

build/ring_test: ring_test.c ../protocol/message/bus.h | build
	$(CC) $(CFLAGS) -o $@ ring_test.c

build/message: message.c fan.c fan.h ../protocol/message/bus.h | build
	$(CC) $(CFLAGS) $(MYSQL_CFLAGS) -o $@ message.c fan.c $(MYSQL_LIBS) -lpthread

clean:
	rm -rf build
