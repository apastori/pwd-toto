/*
 * Responsibility: Resolve effective user to a username and emit one line
 *     to stdout with a single write(2).
 * Syscalls: geteuid, getpwuid, write (POSIX); GetUserNameA (Windows).
 * Heap usage: none on the success path (stack buffer only).
 * C standard: C11; POSIX.1-2008 via _POSIX_C_SOURCE where available.
 */
#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "whoami_toto.h"
#include "whoami_toto_emit.h"

#ifdef WHOAMI_TOTO_WIN32_LOOKUP
#include <windows.h>
#include <lmcons.h>
#ifndef LOGIN_NAME_MAX
#define LOGIN_NAME_MAX UNLEN
#endif
#else
#include <pwd.h>
#include <sys/types.h>
#endif

/*
 * Precondition: buf != NULL, len > 0.
 * Postcondition: all len bytes written, or process exits with status 1.
 */
static void try_write_all(int fd, const void *buf, size_t len)
{
    const char *p = (const char *)buf;
    size_t remaining = len;

    while (remaining > 0) {
        ssize_t n = write(fd, p, remaining);

        if (n < 0) {
            if (errno == EINTR) {
                continue;
            }
            whoami_toto_emit_error("write");
            exit(WHOAMI_TOTO_EXIT_ERR);
        }
        if (n == 0) {
            whoami_toto_emit_error("write");
            exit(WHOAMI_TOTO_EXIT_ERR);
        }
        p += (size_t)n;
        remaining -= (size_t)n;
    }
}

static void emit_username_line(const char *name, size_t namelen)
{
    char buf[LOGIN_NAME_MAX + 1];

    if (namelen == 0 || namelen > (size_t)LOGIN_NAME_MAX) {
        exit(WHOAMI_TOTO_EXIT_ERR);
    }

    memcpy(buf, name, namelen);
    buf[namelen] = '\n';
    try_write_all(STDOUT_FILENO, buf, namelen + 1);
}

#ifdef WHOAMI_TOTO_WIN32_LOOKUP

void whoami_toto_run(void)
{
    char name[UNLEN + 1];
    DWORD size = (DWORD)sizeof(name);
    size_t namelen;

    if (!GetUserNameA(name, &size)) {
        whoami_toto_emit_error("GetUserNameA");
        exit(WHOAMI_TOTO_EXIT_ERR);
    }

    namelen = strlen(name);
    if (namelen == 0) {
        whoami_toto_emit_error("GetUserNameA");
        exit(WHOAMI_TOTO_EXIT_ERR);
    }

    emit_username_line(name, namelen);
}

#else

void whoami_toto_run(void)
{
    uid_t uid = geteuid();
    struct passwd *pw = getpwuid(uid);
    size_t namelen;

    if (pw == NULL || pw->pw_name == NULL) {
        whoami_toto_emit_no_name((unsigned int)uid);
        exit(WHOAMI_TOTO_EXIT_ERR);
    }

    namelen = strlen(pw->pw_name);
    if (namelen == 0 || namelen > (size_t)LOGIN_NAME_MAX) {
        whoami_toto_emit_no_name((unsigned int)uid);
        exit(WHOAMI_TOTO_EXIT_ERR);
    }

    emit_username_line(pw->pw_name, namelen);
}

#endif
