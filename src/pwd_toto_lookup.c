/*
 * pwd_toto_lookup.c — directory resolution and path output for pwd-toto.
 *
 * Responsibility: resolve CWD (logical or physical) and emit one write().
 * Syscalls (success path): Linux -P: getcwd + write (2); -L valid $PWD:
 *   stat x2 + write (3); native Win -P: CreateFile + GetFinalPathNameByHandleA
 *   + write; native Win -L: getcwd/GetCurrentDirectoryA + write.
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

#if defined(PWD_TOTO_WIN32_LOOKUP) \
    || (defined(_WIN32) && !defined(__CYGWIN__) && !defined(__MSYS__))
#define PWD_TOTO_HAS_NATIVE_WIN_PHYSICAL 1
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

#if defined(PWD_TOTO_HAS_NATIVE_WIN_PHYSICAL)
#include <windows.h>
#endif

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

#if defined(PWD_TOTO_HAS_NATIVE_WIN_PHYSICAL)

#define PWD_TOTO_WIN_LONG_PATH 32768

/*
 * pwd_toto_map_last_error — set errno from GetLastError for emit_error.
 */
static void pwd_toto_map_last_error(void)
{
    DWORD err = GetLastError();

    switch (err) {
    case ERROR_ACCESS_DENIED:
        errno = EACCES;
        break;
    case ERROR_FILE_NOT_FOUND:
    case ERROR_PATH_NOT_FOUND:
        errno = ENOENT;
        break;
    case ERROR_NOT_ENOUGH_MEMORY:
    case ERROR_OUTOFMEMORY:
        errno = ENOMEM;
        break;
    case ERROR_INVALID_PARAMETER:
        errno = EINVAL;
        break;
    default:
        errno = EIO;
        break;
    }
}

/*
 * pwd_toto_strip_win_prefix — remove \\?\ long-path prefix when present.
 */
static void pwd_toto_strip_win_prefix(char *path)
{
    if (strncmp(path, "\\\\?\\", 4) == 0) {
        size_t rest = strlen(path + 4);

        memmove(path, path + 4, rest + 1);
    }
}

/*
 * emit_physical_path_native_win — canonical CWD via directory handle.
 *
 * Precondition: none.
 * Postcondition: physical path (symlinks resolved) printed, or exit ERR.
 */
static void emit_physical_path_native_win(void)
{
    HANDLE h;
    char buf[PWD_TOTO_WIN_LONG_PATH];
    DWORD n;
    size_t pathlen;

    h = CreateFileA(".", GENERIC_READ,
        FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
        NULL, OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS, NULL);
    if (h == INVALID_HANDLE_VALUE) {
        pwd_toto_map_last_error();
        pwd_toto_emit_error("CreateFile");
        exit(PWD_TOTO_EXIT_ERR);
    }

    n = GetFinalPathNameByHandleA(h, buf, PWD_TOTO_WIN_LONG_PATH,
        FILE_NAME_NORMALIZED | VOLUME_NAME_DOS);
    CloseHandle(h);

    if (n == 0 || n >= PWD_TOTO_WIN_LONG_PATH) {
        pwd_toto_map_last_error();
        pwd_toto_emit_error("GetFinalPathNameByHandleA");
        exit(PWD_TOTO_EXIT_ERR);
    }

    pwd_toto_strip_win_prefix(buf);
    pathlen = strlen(buf);
    buf[pathlen] = '\n';
    try_write_all(STDOUT_FILENO, buf, pathlen + 1);
}

#ifdef PWD_TOTO_WIN32_LOOKUP

/*
 * emit_logical_path_native_win — logical CWD (may traverse symlink names).
 *
 * Precondition: none.
 * Postcondition: logical path printed, or exit ERR.
 */
static void emit_logical_path_native_win(void)
{
    char buf[MAX_PATH + 2];
    DWORD len;

    len = GetCurrentDirectoryA(MAX_PATH + 1, buf);
    if (len == 0 || len >= MAX_PATH + 1) {
        pwd_toto_map_last_error();
        pwd_toto_emit_error("GetCurrentDirectoryA");
        exit(PWD_TOTO_EXIT_ERR);
    }

    buf[len] = '\n';
    try_write_all(STDOUT_FILENO, buf, (size_t)len + 1);
}

#endif /* PWD_TOTO_WIN32_LOOKUP */

#endif /* PWD_TOTO_HAS_NATIVE_WIN_PHYSICAL */

#ifndef PWD_TOTO_WIN32_LOOKUP

/*
 * emit_physical_path — physical CWD into buf, append newline, single write.
 *
 * Precondition: none.
 * Postcondition: physical path printed to stdout, or process exits ERR.
 */
static void emit_physical_path(void)
{
#if defined(PWD_TOTO_HAS_NATIVE_WIN_PHYSICAL)
    emit_physical_path_native_win();
#else
    char buf[PWD_TOTO_PATH_MAX + 2];
    size_t pathlen;

    if (getcwd(buf, PWD_TOTO_PATH_MAX + 1) == NULL) {
        pwd_toto_emit_error("getcwd");
        exit(PWD_TOTO_EXIT_ERR);
    }

    pathlen = strlen(buf);
    buf[pathlen] = '\n';
    try_write_all(STDOUT_FILENO, buf, pathlen + 1);
#endif
}

/*
 * emit_logical_fallback — logical CWD when $PWD is unavailable or invalid.
 *
 * On Linux getcwd matches physical; on native Windows getcwd keeps the
 * logical path (symlink components preserved).
 */
static void emit_logical_fallback(void)
{
#if defined(PWD_TOTO_HAS_NATIVE_WIN_PHYSICAL)
    char buf[PWD_TOTO_PATH_MAX + 2];
    size_t pathlen;

    if (getcwd(buf, PWD_TOTO_PATH_MAX + 1) == NULL) {
        pwd_toto_emit_error("getcwd");
        exit(PWD_TOTO_EXIT_ERR);
    }

    pathlen = strlen(buf);
    buf[pathlen] = '\n';
    try_write_all(STDOUT_FILENO, buf, pathlen + 1);
#else
    emit_physical_path();
#endif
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
    emit_logical_fallback();
}

#else /* PWD_TOTO_WIN32_LOOKUP */

/*
 * pwd_toto_run — Win32 CWD lookup; -P resolves symlinks via handle path.
 *
 * Precondition: mode is LOGICAL or PHYSICAL.
 * Postcondition: path line on stdout, or process exits ERR.
 */
void pwd_toto_run(pwd_toto_mode_t mode)
{
    if (mode == PWD_TOTO_MODE_PHYSICAL) {
        emit_physical_path_native_win();
        return;
    }

    emit_logical_path_native_win();
}

#endif /* PWD_TOTO_WIN32_LOOKUP */
