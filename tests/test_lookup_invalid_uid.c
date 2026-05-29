/*
 * Responsibility: Verify getpwuid returns NULL for an unmapped UID.
 * Syscalls: getpwuid (via libc).
 * Heap usage: none.
 * C standard: C11; POSIX.1-2008 via _POSIX_C_SOURCE.
 */
#include <assert.h>
#include <stdio.h>

#include "test_lookup_invalid_uid.h"

#ifdef WHOAMI_TOTO_WIN32_LOOKUP

void test_lookup_invalid_uid_run(void)
{
    fputs("SKIP: lookup_invalid_uid\n", stdout);
}

#else

#include <pwd.h>
#include <sys/types.h>

void test_lookup_invalid_uid_run(void)
{
    struct passwd *pw = getpwuid((uid_t)0xFFFFFF00U);

    assert(pw == NULL);
    fputs("PASS: lookup_invalid_uid\n", stdout);
}

#endif
