#ifndef WHOAMI_TOTO_H
#define WHOAMI_TOTO_H

#define WHOAMI_TOTO_VERSION_STRING "1.0.0"

typedef enum {
    WHOAMI_TOTO_EXIT_OK = 0,
    WHOAMI_TOTO_EXIT_ERR = 1
} whoami_toto_exit_code;

void whoami_toto_run(void);

#endif /* WHOAMI_TOTO_H */
