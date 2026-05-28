#ifndef WHOAMI_TOTO_EMIT_H
#define WHOAMI_TOTO_EMIT_H

#include <sys/types.h>

void whoami_toto_emit_error(const char *context);
void whoami_toto_emit_extra_operand(const char *operand);
void whoami_toto_emit_no_name(uid_t uid);

#endif /* WHOAMI_TOTO_EMIT_H */
