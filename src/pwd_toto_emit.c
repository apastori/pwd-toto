/*
 * pwd_toto_emit.c — stderr diagnostics for pwd-toto.
 *
 * Responsibility: format and write error messages to stderr only.
 * Syscalls: write via fprintf (stdio); not on the hot path.
 * Heap: none.
 * Standard: ISO C11.
 */

#include "pwd_toto_emit.h"

#include <errno.h>
#include <stdio.h>
#include <string.h>

void pwd_toto_emit_error(const char *context)
{
    fprintf(stderr, "pwd-toto: %s: %s\n", context, strerror(errno));
}

void pwd_toto_emit_extra_operand(const char *operand)
{
    fprintf(stderr, "pwd-toto: extra operand '%s'\n", operand);
    fputs("Try 'pwd-toto --help' for more information.\n", stderr);
}
