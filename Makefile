# pwd-toto — GNU Make build
# Probes for unistd.h at compile time; falls back to Win32 lookup when absent.
#
# Artefacts live under build/ (objects + binaries). Tests under build/tests/.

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

BUILD_DIR := build
TEST_BUILD_DIR := $(BUILD_DIR)/tests

SRCS := src/main.c src/pwd_toto_emit.c src/pwd_toto_lookup.c src/pwd_toto_cli.c
HDRS := include/pwd_toto.h include/pwd_toto_emit.h include/pwd_toto_cli.h \
    include/pwd_toto_lookup.h

TEST_SRCS := tests/test_runner.c tests/test_cwd_getcwd.c \
    tests/test_cwd_logical.c tests/test_cwd_physical.c \
    tests/test_cwd_win_symlink_physical.c

TEST_HDRS := $(wildcard tests/*.h)

MAIN_OBJS := $(patsubst src/%.c,$(BUILD_DIR)/%.o,$(SRCS))
TEST_OBJS := $(patsubst tests/%.c,$(TEST_BUILD_DIR)/%.o,$(TEST_SRCS))

PWD_TOTO := $(BUILD_DIR)/pwd-toto
PWD_TOTO_DEBUG := $(BUILD_DIR)/pwd-toto-debug
TEST_CORE := $(TEST_BUILD_DIR)/test_core

.PHONY: all debug test clean install

all: $(PWD_TOTO)

$(PWD_TOTO): $(MAIN_OBJS) $(HDRS) | $(BUILD_DIR)
	$(CC) $(CFLAGS) -o $@ $(MAIN_OBJS)

debug: $(PWD_TOTO_DEBUG)

# Debug/sanitizer binary: compile+link from sources with DEBUG_CFLAGS
# (must not reuse release .o files built with -O2).
$(PWD_TOTO_DEBUG): $(SRCS) $(HDRS) | $(BUILD_DIR)
	$(CC) $(DEBUG_CFLAGS) -o $@ $(SRCS)

$(TEST_CORE): $(TEST_OBJS) $(HDRS) $(TEST_HDRS) | $(TEST_BUILD_DIR)
	$(CC) $(CFLAGS) -o $@ $(TEST_OBJS)

test: $(TEST_CORE)
	./$(TEST_CORE)

$(BUILD_DIR)/%.o: src/%.c $(HDRS) | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c -o $@ $<

$(TEST_BUILD_DIR)/%.o: tests/%.c $(HDRS) $(TEST_HDRS) | $(TEST_BUILD_DIR)
	$(CC) $(CFLAGS) -c -o $@ $<

$(BUILD_DIR) $(TEST_BUILD_DIR):
	mkdir -p $@

clean:
	rm -f $(MAIN_OBJS) $(TEST_OBJS) $(PWD_TOTO) $(PWD_TOTO_DEBUG) $(TEST_CORE)
	rm -f $(PWD_TOTO).exe $(PWD_TOTO_DEBUG).exe $(TEST_CORE).exe

install: $(PWD_TOTO)
	install -m 755 $(PWD_TOTO) /usr/local/bin
