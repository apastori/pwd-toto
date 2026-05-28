/*
 * Responsibility: Resolve effective UID to username via getpwuid and
 *     emit one line to stdout with a single write(2).
 * Syscalls: geteuid, getpwuid, write.
 * Heap usage: none on the success path (stack buf[LOGIN_NAME_MAX + 1] only).
 * C standard: C11; POSIX.1-2008 via _POSIX_C_SOURCE.
 */
#include <errno.h>
#include <limits.h>
#include <pwd.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "whoami_toto.h"
#include "whoami_toto_emit.h"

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

void whoami_toto_run(void)
{
    uid_t uid = geteuid();
    struct passwd *pw = getpwuid(uid);
    char buf[LOGIN_NAME_MAX + 1];
    size_t namelen;

    if (pw == NULL || pw->pw_name == NULL) {
        whoami_toto_emit_no_name(uid);
        exit(WHOAMI_TOTO_EXIT_ERR);
    }

    namelen = strlen(pw->pw_name);
    if (namelen == 0 || namelen > (size_t)LOGIN_NAME_MAX) {
        whoami_toto_emit_no_name(uid);
        exit(WHOAMI_TOTO_EXIT_ERR);
    }

    memcpy(buf, pw->pw_name, namelen);
    buf[namelen] = '\n';
    try_write_all(STDOUT_FILENO, buf, namelen + 1);
}
