#ifndef WHOAMI_TOTO_CLI_H
#define WHOAMI_TOTO_CLI_H

#define WHOAMI_TOTO_ARG_HELP          "--help"
#define WHOAMI_TOTO_ARG_HELP_SHORT    "--h"
#define WHOAMI_TOTO_ARG_VERSION       "--version"
#define WHOAMI_TOTO_ARG_VERSION_SHORT "--v"

typedef enum {
    WHOAMI_TOTO_CLI_NONE = 0,
    WHOAMI_TOTO_CLI_HELP,
    WHOAMI_TOTO_CLI_VERSION
} whoami_toto_cli_action;

whoami_toto_cli_action scan_meta_flags(int argc, char *argv[]);
void print_help(void);
void print_version(void);

#endif /* WHOAMI_TOTO_CLI_H */
