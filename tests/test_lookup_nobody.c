/*
 * Responsibility: Verify getpwuid(geteuid()) returns a non-empty name.
 * Syscalls: geteuid, getpwuid (via libc).
 * Heap usage: none.
 * C standard: C11; POSIX.1-2008 via _POSIX_C_SOURCE.
 */
#include <assert.h>
#include <stdio.h>

#include "test_lookup_nobody.h"

#ifdef WHOAMI_TOTO_WIN32_LOOKUP

void test_lookup_nobody_run(void)
{
    fputs("SKIP: lookup_nobody\n", stdout);
}

#else

#include <pwd.h>
#include <string.h>
#include <unistd.h>

void test_lookup_nobody_run(void)
{
    uid_t uid = geteuid();
    struct passwd *pw = getpwuid(uid);

    assert(pw != NULL);
    assert(pw->pw_name != NULL);
    assert(strlen(pw->pw_name) > 0);
    fputs("PASS: lookup_nobody\n", stdout);
}

#endif
