/*
 * Responsibility: Program entry point; validate argv and dispatch to
 *     help, version, or whoami_toto_run().
 * Syscalls: none directly (exit via libc).
 * Heap usage: none.
 * C standard: C11; POSIX.1-2008 via _POSIX_C_SOURCE.
 */
#include <stdlib.h>

#include "whoami_toto.h"
#include "whoami_toto_cli.h"
#include "whoami_toto_emit.h"

int main(int argc, char *argv[])
{
    whoami_toto_cli_action action = scan_meta_flags(argc, argv);

    if (action == WHOAMI_TOTO_CLI_HELP) {
        print_help();
        return WHOAMI_TOTO_EXIT_OK;
    }
    if (action == WHOAMI_TOTO_CLI_VERSION) {
        print_version();
        return WHOAMI_TOTO_EXIT_OK;
    }
    if (argc > 1) {
        whoami_toto_emit_extra_operand(argv[1]);
        return WHOAMI_TOTO_EXIT_ERR;
    }

    whoami_toto_run();
    return WHOAMI_TOTO_EXIT_OK;
}
