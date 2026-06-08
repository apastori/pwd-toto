# pwd-toto — GNU Make build
# Probes for unistd.h at compile time; falls back to Win32 lookup when absent.

ifeq ($(OS),Windows_NT)
    UCRT64_GCC := C:/msys64/ucrt64/bin/gcc
    ifneq ($(wildcard $(UCRT64_GCC)),)
        CC := $(UCRT64_GCC)
    else
        CC := $(shell command -v gcc >/dev/null 2>&1 && echo gcc || echo clang)
    endif
else
    CC := $(shell command -v gcc >/dev/null 2>&1 && echo gcc || echo clang)
endif

UNISTD_PROBE := $(shell echo '#include <unistd.h>' | $(CC) -E -x c - \
    -D_POSIX_C_SOURCE=200809L >/dev/null 2>&1 && echo yes || echo no)

CFLAGS := -std=c11 -Wall -Wextra -Wpedantic -Werror \
    -D_POSIX_C_SOURCE=200809L -Iinclude -O2

ifneq ($(UNISTD_PROBE),yes)
    CFLAGS += -DPWD_TOTO_WIN32_LOOKUP
endif

DEBUG_CFLAGS := $(CFLAGS) -g -O1 -fsanitize=address,undefined \
    -fno-omit-frame-pointer

SRCS := src/main.c src/pwd_toto_emit.c src/pwd_toto_lookup.c src/pwd_toto_cli.c
HDRS := include/pwd_toto.h include/pwd_toto_emit.h include/pwd_toto_cli.h \
    include/pwd_toto_lookup.h

TEST_SRCS := tests/test_runner.c tests/test_cwd_getcwd.c \
    tests/test_cwd_logical.c tests/test_cwd_physical.c \
    tests/test_cwd_win_symlink_physical.c

.PHONY: all debug test clean install

all: pwd-toto

pwd-toto: $(SRCS) $(HDRS)
	$(CC) $(CFLAGS) -o $@ $(SRCS)

pwd-toto-debug: $(SRCS) $(HDRS)
	$(CC) $(DEBUG_CFLAGS) -o $@ $(SRCS)

debug: pwd-toto-debug

tests/test_core: $(TEST_SRCS) $(HDRS) $(wildcard tests/*.h)
	$(CC) $(CFLAGS) -o $@ $(TEST_SRCS)

test: tests/test_core
	./tests/test_core

clean:
	rm -f pwd-toto pwd-toto.exe pwd-toto-debug pwd-toto-debug.exe \
	    tests/test_core tests/test_core.exe

install: pwd-toto
	install -m 755 pwd-toto /usr/local/bin
