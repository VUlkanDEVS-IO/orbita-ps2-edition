#ifndef ORBITA_PS2_SESSION_TASK_H
#define ORBITA_PS2_SESSION_TASK_H
#include <libpad.h>
typedef struct {
 int running,done,result;
 char game[64],state[40],message[144],error[160];
} orbita_session_status_t;
int orbita_session_start(const char *title_id,const char *name);
void orbita_session_cancel(void);
void orbita_session_snapshot(orbita_session_status_t *out);
void orbita_session_set_pad(const struct padButtonStatus *pad);
#endif
