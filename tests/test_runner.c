/*
 * Responsibility: Invoke all lookup test suites in fixed order.
 * Syscalls: none.
 * Heap usage: none.
 * C standard: C11; POSIX.1-2008 via _POSIX_C_SOURCE.
 */
#include <stdio.h>

#include "test_lookup_invalid_uid.h"
#include "test_lookup_nobody.h"
#include "test_lookup_root.h"

int main(void)
{
    test_lookup_nobody_run();
    test_lookup_root_run();
    test_lookup_invalid_uid_run();
    return 0;
}
