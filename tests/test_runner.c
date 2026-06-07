/*
 * test_runner.c — invoke all pwd-toto unit test suites.
 *
 * Responsibility: run getcwd, logical, and physical suites in fixed order.
 * Syscalls: delegated to individual test modules.
 * Heap: none.
 * Standard: ISO C11.
 */

#include "test_cwd_getcwd.h"
#include "test_cwd_logical.h"
#include "test_cwd_physical.h"

int main(void)
{
    test_cwd_getcwd_run();
    test_cwd_logical_run();
    test_cwd_physical_run();
    return 0;
}
