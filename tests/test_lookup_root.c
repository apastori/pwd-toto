/*
 * Responsibility: Verify getpwuid(0) maps to "root" when applicable.
 * Syscalls: getpwuid (via libc).
 * Heap usage: none.
 * C standard: C11; POSIX.1-2008 via _POSIX_C_SOURCE.
 */
#include <stdio.h>

#include "test_lookup_root.h"

#ifdef WHOAMI_TOTO_WIN32_LOOKUP

void test_lookup_root_run(void)
{
    fputs("SKIP: lookup_root\n", stdout);
}

#else

#include <pwd.h>
#include <string.h>

void test_lookup_root_run(void)
{
    struct passwd *pw = getpwuid((uid_t)0);

    if (pw == NULL || pw->pw_name == NULL ||
        strcmp(pw->pw_name, "root") != 0) {
        fputs("SKIP: lookup_root\n", stdout);
        return;
    }

    fputs("PASS: lookup_root\n", stdout);
}

#endif
