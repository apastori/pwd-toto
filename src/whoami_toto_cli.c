/*
 * Responsibility: Scan argv for --help/--h and --version/--v; print
 *     usage and version text to stdout.
 * Syscalls: none (stdio buffers write to stdout).
 * Heap usage: none.
 * C standard: C11; POSIX.1-2008 via _POSIX_C_SOURCE.
 */
#include <stdio.h>
#include <string.h>

#include "whoami_toto.h"
#include "whoami_toto_cli.h"

static int argv_has_exact(int argc, char **argv, const char *needle)
{
    int i;

    for (i = 1; i < argc; i++) {
        if (strcmp(argv[i], needle) == 0) {
            return 1;
        }
    }

    return 0;
}

whoami_toto_cli_action scan_meta_flags(int argc, char *argv[])
{
    if (argv_has_exact(argc, argv, WHOAMI_TOTO_ARG_HELP) ||
        argv_has_exact(argc, argv, WHOAMI_TOTO_ARG_HELP_SHORT)) {
        return WHOAMI_TOTO_CLI_HELP;
    }
    if (argv_has_exact(argc, argv, WHOAMI_TOTO_ARG_VERSION) ||
        argv_has_exact(argc, argv, WHOAMI_TOTO_ARG_VERSION_SHORT)) {
        return WHOAMI_TOTO_CLI_VERSION;
    }

    return WHOAMI_TOTO_CLI_NONE;
}

void print_help(void)
{
    fputs("Usage: whoami-toto [OPTION]\n", stdout);
    fputs("Print the user name associated with the current effective"
          " user ID.\n"
          "\n"
          "  --help     display this help and exit\n"
          "  --version  output version information and exit\n"
          "\n"
          "GNU coreutils whoami compatible.\n",
          stdout);
}

void print_version(void)
{
    printf("whoami-toto %s\n", WHOAMI_TOTO_VERSION_STRING);
}
