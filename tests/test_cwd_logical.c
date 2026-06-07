/*
 * test_cwd_logical.c — verify $PWD is set and absolute when present.
 *
 * Responsibility: POSIX logical-mode precondition check.
 * Syscalls: getenv only (no syscall); skipped when $PWD unset.
 * Heap: none.
 * Standard: ISO C11.
 */

#include "test_cwd_logical.h"
#include "test_path.h"

#include <stdio.h>
#include <stdlib.h>

#ifndef PWD_TOTO_WIN32_LOOKUP

#include <assert.h>

void test_cwd_logical_run(void)
{
    const char *pwd = getenv("PWD");

    if (pwd == NULL) {
        puts("SKIP: cwd_logical");
        return;
    }

    assert(test_path_is_absolute(pwd));

    puts("PASS: cwd_logical");
}

#else

void test_cwd_logical_run(void)
{
    puts("SKIP: cwd_logical");
}

#endif /* PWD_TOTO_WIN32_LOOKUP */
