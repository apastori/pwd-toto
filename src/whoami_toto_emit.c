/*
 * Responsibility: Format and emit all diagnostic messages to stderr.
 * Syscalls: none (stdio buffers write to stderr).
 * Heap usage: none.
 * C standard: C11; POSIX.1-2008 via _POSIX_C_SOURCE.
 */
#include <errno.h>
#include <stdio.h>
#include <string.h>

#include "whoami_toto_emit.h"

void whoami_toto_emit_error(const char *context)
{
    fprintf(stderr, "whoami-toto: %s: %s\n", context, strerror(errno));
}

void whoami_toto_emit_extra_operand(const char *operand)
{
    fprintf(stderr, "whoami-toto: extra operand '%s'\n", operand);
    fputs("Try 'whoami-toto --help' for more information.\n", stderr);
}

void whoami_toto_emit_no_name(uid_t uid)
{
    fprintf(stderr,
            "whoami-toto: cannot find name for user ID %u\n",
            (unsigned int)uid);
}
