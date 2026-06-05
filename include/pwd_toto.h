#ifndef PWD_TOTO_H
#define PWD_TOTO_H

#define PWD_TOTO_VERSION_STRING "1.0.0"

typedef enum {
    PWD_TOTO_EXIT_OK  = 0,
    PWD_TOTO_EXIT_ERR = 1
} pwd_toto_exit_t;

typedef enum {
    PWD_TOTO_MODE_LOGICAL  = 0,
    PWD_TOTO_MODE_PHYSICAL = 1
} pwd_toto_mode_t;

void pwd_toto_run(pwd_toto_mode_t mode);

#endif /* PWD_TOTO_H */
