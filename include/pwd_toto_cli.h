#ifndef PWD_TOTO_CLI_H
#define PWD_TOTO_CLI_H

#include "pwd_toto.h"

#define PWD_TOTO_ARG_HELP           "--help"
#define PWD_TOTO_ARG_HELP_SHORT     "--h"
#define PWD_TOTO_ARG_VERSION        "--version"
#define PWD_TOTO_ARG_VERSION_SHORT  "--v"
#define PWD_TOTO_ARG_LOGICAL        "-L"
#define PWD_TOTO_ARG_PHYSICAL       "-P"

typedef enum {
    PWD_TOTO_SCAN_RUN,
    PWD_TOTO_SCAN_HELP,
    PWD_TOTO_SCAN_VERSION,
    PWD_TOTO_SCAN_ERR
} pwd_toto_scan_result_t;

pwd_toto_scan_result_t scan_args(int argc, char *argv[],
    pwd_toto_mode_t *mode, const char **bad_operand);

void print_help(void);
void print_version(void);

#endif /* PWD_TOTO_CLI_H */
