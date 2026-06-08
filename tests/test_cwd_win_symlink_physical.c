/*
 * test_cwd_win_symlink_physical.c — native Windows -P symlink resolution.
 *
 * Responsibility: verify GetFinalPathNameByHandleA resolves a directory
 *   symlink to its target while GetCurrentDirectoryA keeps the logical path.
 * Syscalls: CreateSymbolicLink, SetCurrentDirectory, GetCurrentDirectory,
 *   CreateFile, GetFinalPathNameByHandleA on native Windows only.
 * Heap: none — stack buffers only.
 * Standard: ISO C11.
 */

#include "test_cwd_win_symlink_physical.h"
#include "pwd_toto_lookup.h"

#include <stdio.h>
#include <string.h>

#if defined(PWD_TOTO_HAS_NATIVE_WIN_PHYSICAL)

#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0600
#endif

#include <assert.h>
#include <windows.h>

#define PWD_TOTO_TEST_WIN_LONG_PATH 32768

static void test_strip_win_prefix(char *path)
{
    if (strncmp(path, "\\\\?\\", 4) == 0) {
        size_t rest = strlen(path + 4);

        memmove(path, path + 4, rest + 1);
    }
}

static int test_get_physical_cwd(char *buf, size_t buf_sz)
{
    HANDLE h;
    DWORD n;

    h = CreateFileA(".", GENERIC_READ,
        FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
        NULL, OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS, NULL);
    if (h == INVALID_HANDLE_VALUE) {
        return -1;
    }

    n = GetFinalPathNameByHandleA(h, buf, (DWORD)buf_sz,
        FILE_NAME_NORMALIZED | VOLUME_NAME_DOS);
    CloseHandle(h);
    if (n == 0 || n >= buf_sz) {
        return -1;
    }

    test_strip_win_prefix(buf);
    return 0;
}

void test_cwd_win_symlink_physical_run(void)
{
    char temp[PWD_TOTO_TEST_WIN_LONG_PATH];
    char real_dir[PWD_TOTO_TEST_WIN_LONG_PATH];
    char link_dir[PWD_TOTO_TEST_WIN_LONG_PATH];
    char saved_cwd[PWD_TOTO_TEST_WIN_LONG_PATH];
    char logical[PWD_TOTO_TEST_WIN_LONG_PATH];
    char physical[PWD_TOTO_TEST_WIN_LONG_PATH];
    DWORD temp_len;
    DWORD saved_len;
    DWORD logical_len;
    DWORD pid = GetCurrentProcessId();

    temp_len = GetTempPathA((DWORD)sizeof(temp), temp);
    if (temp_len == 0 || temp_len >= sizeof(temp)) {
        puts("SKIP: cwd_win_symlink_physical");
        return;
    }

    if (snprintf(real_dir, sizeof(real_dir), "%spwd_toto_real_%lu",
            temp, (unsigned long)pid) < 0
        || snprintf(link_dir, sizeof(link_dir), "%spwd_toto_link_%lu",
            temp, (unsigned long)pid) < 0) {
        puts("SKIP: cwd_win_symlink_physical");
        return;
    }

    if (!CreateDirectoryA(real_dir, NULL)) {
        puts("SKIP: cwd_win_symlink_physical");
        return;
    }

    if (!CreateSymbolicLinkA(link_dir, real_dir, SYMBOLIC_LINK_FLAG_DIRECTORY)) {
        RemoveDirectoryA(real_dir);
        puts("SKIP: cwd_win_symlink_physical");
        return;
    }

    saved_len = GetCurrentDirectoryA((DWORD)sizeof(saved_cwd), saved_cwd);
    if (saved_len == 0 || saved_len >= sizeof(saved_cwd)
        || !SetCurrentDirectoryA(link_dir)) {
        RemoveDirectoryA(link_dir);
        RemoveDirectoryA(real_dir);
        puts("SKIP: cwd_win_symlink_physical");
        return;
    }

    logical_len = GetCurrentDirectoryA((DWORD)sizeof(logical), logical);
    assert(logical_len > 0 && logical_len < sizeof(logical));
    assert(test_get_physical_cwd(physical, sizeof(physical)) == 0);

    assert(strstr(logical, "pwd_toto_link_") != NULL);
    assert(strstr(physical, "pwd_toto_real_") != NULL);
    assert(_stricmp(logical, physical) != 0);

    SetCurrentDirectoryA(saved_cwd);
    RemoveDirectoryA(link_dir);
    RemoveDirectoryA(real_dir);

    puts("PASS: cwd_win_symlink_physical");
}

#else

void test_cwd_win_symlink_physical_run(void)
{
    puts("SKIP: cwd_win_symlink_physical");
}

#endif /* PWD_TOTO_HAS_NATIVE_WIN_PHYSICAL */
