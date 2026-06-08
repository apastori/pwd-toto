/*
 * main.c — entry point for pwd-toto.
 *
 * Responsibility: parse argv, dispatch help/version/errors, call pwd_toto_run.
 * Syscalls: none directly — delegated to cli and lookup modules.
 * Heap: none.
 * Standard: ISO C11.
 */

#include "pwd_toto.h"
#include "pwd_toto_cli.h"
#include "pwd_toto_emit.h"
#include "pwd_toto_lookup.h"

#include <stdlib.h>

int main(int argc, char *argv[])
{
    pwd_toto_mode_t mode;
    const char *bad_operand = NULL;
    pwd_toto_scan_result_t result;

    result = scan_args(argc, argv, &mode, &bad_operand);

    switch (result) {
        case PWD_TOTO_SCAN_HELP:
            print_help();
            return PWD_TOTO_EXIT_OK;
        case PWD_TOTO_SCAN_VERSION:
            print_version();
            return PWD_TOTO_EXIT_OK;
        case PWD_TOTO_SCAN_ERR:
            pwd_toto_emit_extra_operand(bad_operand);
            return PWD_TOTO_EXIT_ERR;
        case PWD_TOTO_SCAN_RUN:
            pwd_toto_run(mode);
            return PWD_TOTO_EXIT_OK;
    }

    return PWD_TOTO_EXIT_ERR;
}
