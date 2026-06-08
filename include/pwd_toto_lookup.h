#ifndef PWD_TOTO_LOOKUP_H
#define PWD_TOTO_LOOKUP_H

#include "pwd_toto.h"

#if defined(PWD_TOTO_WIN32_LOOKUP) \
    || (defined(_WIN32) && !defined(__CYGWIN__) && !defined(__MSYS__))
#define PWD_TOTO_HAS_NATIVE_WIN_PHYSICAL 1
#endif

void pwd_toto_run(pwd_toto_mode_t mode);

#endif /* PWD_TOTO_LOOKUP_H */
