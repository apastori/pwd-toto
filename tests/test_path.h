#ifndef TEST_PATH_H
#define TEST_PATH_H

#include <stddef.h>

/*
 * test_path_is_absolute — true when path is absolute on Unix or native Windows.
 *
 * Accepts /unix-style paths and native C:\ or C:/ drive-letter paths.
 * Test-only helper; not used by production lookup code.
 */
static int test_path_is_absolute(const char *path)
{
    if (path == NULL || path[0] == '\0') {
        return 0;
    }
    if (path[0] == '/') {
        return 1;
    }
#ifdef _WIN32
    if (((path[0] >= 'A' && path[0] <= 'Z')
            || (path[0] >= 'a' && path[0] <= 'z'))
        && path[1] == ':'
        && (path[2] == '\\' || path[2] == '/')) {
        return 1;
    }
#endif
    return 0;
}

#endif /* TEST_PATH_H */
