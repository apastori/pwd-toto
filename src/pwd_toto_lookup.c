/*
 * pwd_toto_lookup.c — directory resolution and path output for pwd-toto.
 *
 * Responsibility: resolve CWD (logical or physical) and emit one write().
 * Syscalls (success path): -P: getcwd + write (2); -L valid $PWD: stat x2
 *   + write (3); Win32: GetCurrentDirectoryA + write (2).
 * Heap: none on success path — all buffers on the stack.
 * Standard: ISO C11.
 */

#include "pwd_toto.h"
#include "pwd_toto_emit.h"

#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

#ifndef PATH_MAX
#define PWD_TOTO_PATH_BUF 4096
#define PWD_TOTO_PATH_MAX PWD_TOTO_PATH_BUF
#else
#define PWD_TOTO_PATH_MAX PATH_MAX
#endif

#ifdef PWD_TOTO_WIN32_LOOKUP

#include <io.h>
#include <windows.h>

#ifndef STDOUT_FILENO
#define STDOUT_FILENO 1
#endif

static ssize_t pwd_toto_raw_write(int fd, const void *buf, size_t len)
{
    return _write(fd, buf, (unsigned int)len);
}

#else

#include <sys/stat.h>
#include <unistd.h>

static ssize_t pwd_toto_raw_write(int fd, const void *buf, size_t len)
{
    return write(fd, buf, len);
}

#endif

/*
 * try_write_all — write all bytes to fd, retrying on EINTR.
 *
 * Precondition: buf != NULL, len > 0.
 * Postcondition: all len bytes written, or process exits with ERR.
 */
static void try_write_all(int fd, const char *buf, size_t len)
{
    size_t off = 0;

    while (off < len) {
        ssize_t n = pwd_toto_raw_write(fd, buf + off, len - off);

        if (n < 0) {
            if (errno == EINTR) {
                continue;
            }
            pwd_toto_emit_error("write");
            exit(PWD_TOTO_EXIT_ERR);
        }
        off += (size_t)n;
    }
}

#ifndef PWD_TOTO_WIN32_LOOKUP

/*
 * emit_physical_path — getcwd into buf, append newline, single write.
 *
 * Precondition: none.
 * Postcondition: physical path printed to stdout, or process exits ERR.
 */
static void emit_physical_path(void)
{
    char buf[PWD_TOTO_PATH_MAX + 2];
    size_t pathlen;

    if (getcwd(buf, PWD_TOTO_PATH_MAX + 1) == NULL) {
        pwd_toto_emit_error("getcwd");
        exit(PWD_TOTO_EXIT_ERR);
    }

    pathlen = strlen(buf);
    buf[pathlen] = '\n';
    try_write_all(STDOUT_FILENO, buf, pathlen + 1);
}

/*
 * pwd_toto_run — resolve and print the current working directory.
 *
 * Precondition: mode is LOGICAL or PHYSICAL.
 * Postcondition: path line on stdout, or process exits ERR.
 *   Logical mode uses $PWD when stat-valid; never calls getcwd then.
 */
void pwd_toto_run(pwd_toto_mode_t mode)
{
    char buf[PWD_TOTO_PATH_MAX + 2];

    if (mode == PWD_TOTO_MODE_PHYSICAL) {
        emit_physical_path();
        return;
    }

    {
        const char *env = getenv("PWD");
        struct stat st1;
        struct stat st2;
        size_t pathlen;

        if (env == NULL || env[0] == '\0' || env[0] != '/') {
            goto fallback;
        }

        pathlen = strlen(env);
        if (pathlen > (size_t)PWD_TOTO_PATH_MAX) {
            goto fallback;
        }

        if (stat(env, &st1) != 0 || stat(".", &st2) != 0) {
            goto fallback;
        }

        if (st1.st_dev != st2.st_dev || st1.st_ino != st2.st_ino) {
            goto fallback;
        }

        memcpy(buf, env, pathlen);
        buf[pathlen] = '\n';
        try_write_all(STDOUT_FILENO, buf, pathlen + 1);
        return;
    }

fallback:
    emit_physical_path();
}

#else /* PWD_TOTO_WIN32_LOOKUP */

/*
 * pwd_toto_run — Win32 CWD lookup; -L and -P behave identically.
 *
 * Precondition: mode ignored on Win32 path.
 * Postcondition: path line on stdout, or process exits ERR.
 */
void pwd_toto_run(pwd_toto_mode_t mode)
{
    char buf[MAX_PATH + 2];
    DWORD len;

    (void)mode;

    len = GetCurrentDirectoryA(MAX_PATH + 1, buf);
    if (len == 0 || len >= MAX_PATH + 1) {
        pwd_toto_emit_error("GetCurrentDirectoryA");
        exit(PWD_TOTO_EXIT_ERR);
    }

    buf[len] = '\n';
    try_write_all(STDOUT_FILENO, buf, (size_t)len + 1);
}

#endif /* PWD_TOTO_WIN32_LOOKUP */
