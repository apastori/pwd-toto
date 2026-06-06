/*
 * pwd_toto_cli.c — argument parsing and meta output for pwd-toto.
 *
 * Responsibility: scan argv for help/version/mode flags; print usage text.
 * Syscalls: none on the parse path; printf/fputs for help/version only.
 * Heap: none.
 * Standard: ISO C11.
 */

#include "pwd_toto_cli.h"

#include <stdio.h>
#include <string.h>

static int argv_has_exact(int argc, char *argv[], const char *flag)
{
    int i;

    for (i = 1; i < argc; i++) {
        if (strcmp(argv[i], flag) == 0) {
            return 1;
        }
    }
    
    return 0;
}

pwd_toto_scan_result_t scan_args(int argc, char *argv[],
    pwd_toto_mode_t *mode, const char **bad_operand)
{
    int i;

    if (argv_has_exact(argc, argv, PWD_TOTO_ARG_HELP)
        || argv_has_exact(argc, argv, PWD_TOTO_ARG_HELP_SHORT)) {
        return PWD_TOTO_SCAN_HELP;
    }

    if (argv_has_exact(argc, argv, PWD_TOTO_ARG_VERSION)
        || argv_has_exact(argc, argv, PWD_TOTO_ARG_VERSION_SHORT)) {
        return PWD_TOTO_SCAN_VERSION;
    }

    *mode = PWD_TOTO_MODE_LOGICAL;

    for (i = 1; i < argc; i++) {
        if (strcmp(argv[i], PWD_TOTO_ARG_LOGICAL) == 0) {
            *mode = PWD_TOTO_MODE_LOGICAL;
        } else if (strcmp(argv[i], PWD_TOTO_ARG_PHYSICAL) == 0) {
            *mode = PWD_TOTO_MODE_PHYSICAL;
        } else {
            *bad_operand = argv[i];
            return PWD_TOTO_SCAN_ERR;
        }
    }

    return PWD_TOTO_SCAN_RUN;
}

void print_help(void)
{
    fputs("Usage: pwd-toto [OPTION]...\n"
          "Print the name of the current working directory.\n"
          "\n"
          "  -L, --logical   use $PWD if it names the current directory\n"
          "  -P, --physical  avoid all symlinks\n"
          "      --help      display this help and exit\n"
          "      --version   output version information and exit\n"
          "\n"
          "GNU coreutils compatible pwd implementation.\n",
          stdout);
}

void print_version(void)
{
    printf("pwd-toto %s\n", PWD_TOTO_VERSION_STRING);
}
