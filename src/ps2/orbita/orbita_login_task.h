#ifndef ORBITA_PS2_LOGIN_TASK_H
#define ORBITA_PS2_LOGIN_TASK_H
#include "login/xbox_auth.h"
typedef struct {
    int running, done, result, game_count;
    char status[112], uri[112], code[32], error[160];
} orbita_login_status_t;
int orbita_login_start(void);
void orbita_login_cancel(void);
void orbita_login_snapshot(orbita_login_status_t *out);
const xa_title_t *orbita_login_games(int *count);
#endif
