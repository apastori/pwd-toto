# whoami-toto — GNU Make build
# Prefer gcc, fall back to clang.

CC := $(shell command -v gcc >/dev/null 2>&1 && echo gcc || echo clang)

CFLAGS := -std=c11 -Wall -Wextra -Wpedantic -Werror \
	-D_POSIX_C_SOURCE=200809L -Iinclude -O2

DEBUG_CFLAGS := -g -O1 -fsanitize=address,undefined -fno-omit-frame-pointer

SRCS := src/main.c src/whoami_toto_emit.c src/whoami_toto_lookup.c \
	src/whoami_toto_cli.c

TEST_SRCS := tests/test_runner.c tests/test_lookup_root.c \
	tests/test_lookup_nobody.c tests/test_lookup_invalid_uid.c

HDRS := $(wildcard include/*.h)

.PHONY: all debug test clean install

all: whoami-toto

whoami-toto: $(SRCS) $(HDRS)
	$(CC) $(CFLAGS) -o $@ $(SRCS)

debug: whoami-toto-debug

whoami-toto-debug: $(SRCS) $(HDRS)
	$(CC) $(CFLAGS) $(DEBUG_CFLAGS) -o $@ $(SRCS)

tests/test_core: $(TEST_SRCS) $(HDRS) $(wildcard tests/*.h)
	$(CC) $(CFLAGS) -o $@ $(TEST_SRCS)

test: tests/test_core
	./tests/test_core

clean:
	rm -f whoami-toto whoami-toto-debug tests/test_core
	rm -f whoami-toto.exe whoami-toto-debug.exe tests/test_core.exe

install: whoami-toto
	install -m 755 whoami-toto /usr/local/bin
