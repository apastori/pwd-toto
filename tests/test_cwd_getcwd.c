/*
 * test_cwd_getcwd.c — verify getcwd returns a non-empty absolute path.
 *
 * Responsibility: POSIX getcwd sanity check for the test harness.
 * Syscalls: getcwd only when POSIX build is active.
 * Heap: none — stack buffer only.
 * Standard: ISO C11.
 */

#include "test_cwd_getcwd.h"
#include "test_path.h"

#include <stdio.h>

#ifndef PWD_TOTO_WIN32_LOOKUP

#include <assert.h>
#include <limits.h>
#include <unistd.h>

#ifndef PATH_MAX
#define PWD_TOTO_PATH_BUF 4096
#define PWD_TOTO_PATH_MAX PWD_TOTO_PATH_BUF
#else
#define PWD_TOTO_PATH_MAX PATH_MAX
#endif

void test_cwd_getcwd_run(void)
{
    char buf[PWD_TOTO_PATH_MAX + 1];

    assert(getcwd(buf, sizeof(buf)) != NULL);
    assert(buf[0] != '\0');
    assert(test_path_is_absolute(buf));

    puts("PASS: cwd_getcwd");
}

#else

void test_cwd_getcwd_run(void)
{
    puts("SKIP: cwd_getcwd");
}

#endif /* PWD_TOTO_WIN32_LOOKUP */
