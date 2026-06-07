/*
 * test_cwd_physical.c — verify getcwd path matches CWD inode via stat.
 *
 * Responsibility: confirm physical path resolves to the actual directory.
 * Syscalls: getcwd + stat x2 on POSIX builds.
 * Heap: none — stack buffers only.
 * Standard: ISO C11.
 */

#include "test_cwd_physical.h"

#include <stdio.h>

#ifndef PWD_TOTO_WIN32_LOOKUP

#include <assert.h>
#include <limits.h>
#include <sys/stat.h>
#include <unistd.h>

#ifndef PATH_MAX
#define PWD_TOTO_PATH_BUF 4096
#define PWD_TOTO_PATH_MAX PWD_TOTO_PATH_BUF
#else
#define PWD_TOTO_PATH_MAX PATH_MAX
#endif

void test_cwd_physical_run(void)
{
    char buf[PWD_TOTO_PATH_MAX + 1];
    struct stat st1;
    struct stat st2;

    assert(getcwd(buf, sizeof(buf)) != NULL);
    assert(stat(buf, &st1) == 0);
    assert(stat(".", &st2) == 0);
    assert(st1.st_dev == st2.st_dev);
    assert(st1.st_ino == st2.st_ino);

    puts("PASS: cwd_physical");
}

#else

void test_cwd_physical_run(void)
{
    puts("SKIP: cwd_physical");
}

#endif /* PWD_TOTO_WIN32_LOOKUP */
