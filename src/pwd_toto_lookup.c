/*
 * pwd_toto_lookup.c — directory resolution and path output for pwd-toto.
 *
 * Responsibility: resolve CWD (logical or physical) and emit one write().
 * Syscalls (success path): Linux -P: getcwd + write (2); -L valid $PWD:
 *   stat x2 + write (3); native Win -P: GetFinalPathNameByHandleA + write;
 *   native Win -L: $PWD via MSYSTEM or GetCurrentDirectoryA + write.
 * Heap: none on success path — all buffers on the stack.
 * Standard: ISO C11.
 */

#include "pwd_toto_lookup.h"
#include "pwd_toto_emit.h"

#include <ctype.h>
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

/*
 * pwd_toto_running_under_msys — true when launched from Git Bash / MSYS2.
 */
static int pwd_toto_running_under_msys(void)
{
    const char *msystem = getenv("MSYSTEM");

    return msystem != NULL && msystem[0] != '\0';
}

/*
 * pwd_toto_is_abs_win — true for C:\ or C:/ or \\server\share paths.
 */
static int pwd_toto_is_abs_win(const char *path)
{
    if (path[0] == '\0') {
        return 0;
    }
    if (path[0] == '\\' && path[1] == '\\') {
        return 1;
    }
    return ((path[0] >= 'A' && path[0] <= 'Z')
            || (path[0] >= 'a' && path[0] <= 'z'))
        && path[1] == ':'
        && (path[2] == '\\' || path[2] == '/' || path[2] == '\0');
}

/*
 * pwd_toto_normalize_win_slashes — replace / with \\ in place.
 */
static void pwd_toto_normalize_win_slashes(char *path)
{
    size_t i;

    for (i = 0; path[i] != '\0'; i++) {
        if (path[i] == '/') {
            path[i] = '\\';
        }
    }
}

/*
 * msys_path_to_win — convert /c/foo to C:\foo.
 *
 * Returns 0 on success, -1 on unsupported input.
 */
static int msys_path_to_win(const char *msys, char *win, size_t win_sz)
{
    size_t i;
    size_t pos = 0;

    if (msys[0] != '/' || msys[1] == '\0') {
        return -1;
    }
    if (msys[2] != '\0' && msys[2] != '/') {
        return -1;
    }

    if (pos + 3 >= win_sz) {
        return -1;
    }
    win[pos++] = (char)toupper((unsigned char)msys[1]);
    win[pos++] = ':';
    win[pos++] = '\\';

    for (i = 3; msys[i] != '\0'; i++) {
        char c = msys[i];

        if (pos + 1 >= win_sz) {
            return -1;
        }
        win[pos++] = (c == '/') ? '\\' : c;
    }
    while (pos > 3 && win[pos - 1] == '\\') {
        pos--;
    }
    win[pos] = '\0';
    return 0;
}

/*
 * emit_logical_msys_pwd — trust Git Bash $PWD for logical mode on Windows.
 *
 * Returns 1 when $PWD was converted and printed; 0 to fall through.
 */
static int emit_logical_msys_pwd(void)
{
    const char *pwd;
    char buf[PWD_TOTO_WIN_LONG_PATH];
    size_t pathlen;

    if (!pwd_toto_running_under_msys()) {
        return 0;
    }

    pwd = getenv("PWD");
    if (pwd == NULL || pwd[0] == '\0') {
        return 0;
    }

    if (pwd[0] == '/') {
        if (msys_path_to_win(pwd, buf, sizeof(buf)) != 0) {
            return 0;
        }
    } else if (pwd_toto_is_abs_win(pwd)) {
        if (strlen(pwd) >= sizeof(buf)) {
            return 0;
        }
        memcpy(buf, pwd, strlen(pwd) + 1);
        pwd_toto_normalize_win_slashes(buf);
    } else {
        return 0;
    }

    pathlen = strlen(buf);
    buf[pathlen] = '\n';
    try_write_all(STDOUT_FILENO, buf, pathlen + 1);
    return 1;
}

/*
 * emit_logical_path_native_win — logical CWD (may traverse symlink names).
 *
 * Precondition: none.
 * Postcondition: logical path printed, or process exits ERR.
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
 * On Linux uses getcwd via emit_physical_path; on native Windows uses
 * GetCurrentDirectoryA (logical path, symlink names preserved).
 */
static void emit_logical_fallback(void)
{
#if defined(PWD_TOTO_HAS_NATIVE_WIN_PHYSICAL)
    emit_logical_path_native_win();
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

#if defined(PWD_TOTO_HAS_NATIVE_WIN_PHYSICAL)
    if (emit_logical_msys_pwd()) {
        return;
    }
#endif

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

    if (emit_logical_msys_pwd()) {
        return;
    }

    emit_logical_path_native_win();
}

#endif /* PWD_TOTO_WIN32_LOOKUP */
