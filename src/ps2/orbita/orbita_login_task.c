#include "orbita_login_task.h"
#include "login/login_flow.h"
#include "login/xc_port.h"
extern void orbita_ps2_cancel(int value);
#include <kernel.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
extern char _gp[];
static volatile int g_lock;
static volatile int g_cancel;
static volatile int g_running;
static int g_tid=-1;
static unsigned char g_stack[128*1024] __attribute__((aligned(16)));
static orbita_login_status_t g_status;
static xa_title_t *g_games;
static int g_ngames;
static void lock_state(void){while(__sync_lock_test_and_set(&g_lock,1)){}}
static void unlock_state(void){__sync_lock_release(&g_lock);}
static void status_cb(const char *s){lock_state();snprintf(g_status.status,sizeof(g_status.status),"%s",s?s:"");unlock_state();}
static void code_cb(const char *uri,const char *code){
 lock_state();
 if(uri){snprintf(g_status.uri,sizeof(g_status.uri),"%s",uri);snprintf(g_status.code,sizeof(g_status.code),"%s",code?code:"");}
 else{g_status.uri[0]=0;g_status.code[0]=0;}
 unlock_state();
}
static void login_thread(void *arg){
 lf_ui_t ui={status_cb,code_cb}; xa_title_t *games=NULL; int n=0; xc_err_t e;
 (void)arg; memset(&e,0,sizeof(e));
 int r=lf_run(&ui,&games,&n,&e);
 lock_state();
 g_games=games;g_ngames=n;g_status.game_count=n;g_status.result=r;
 g_status.done=1;g_status.running=0;g_status.uri[0]=g_status.code[0]=0;
 if(r==0)snprintf(g_status.status,sizeof(g_status.status),"Catalogo Xbox carregado: %d jogos",n);
 else snprintf(g_status.error,sizeof(g_status.error),"%s",e.msg[0]?e.msg:"Falha no login");
 unlock_state();
 g_running=0;
 ExitDeleteThread();
}
int orbita_login_start(void){
 ee_thread_t t;
 if(g_running)return 0;
 lock_state();memset(&g_status,0,sizeof(g_status));g_status.running=1;
 snprintf(g_status.status,sizeof(g_status.status),"Preparando login Microsoft...");unlock_state();
 g_cancel=0;orbita_ps2_cancel(0);g_running=1;memset(&t,0,sizeof(t));
 t.func=login_thread;t.stack=g_stack;t.stack_size=sizeof(g_stack);t.gp_reg=_gp;t.initial_priority=38;
 g_tid=CreateThread(&t);
 if(g_tid<0){g_running=0;lock_state();g_status.running=0;g_status.done=1;snprintf(g_status.error,sizeof(g_status.error),"CreateThread falhou");unlock_state();return -1;}
 if(StartThread(g_tid,0)<0){DeleteThread(g_tid);g_tid=-1;g_running=0;lock_state();g_status.running=0;g_status.done=1;snprintf(g_status.error,sizeof(g_status.error),"StartThread falhou");unlock_state();return -1;}
 return 0;
}
void orbita_login_cancel(void){g_cancel=1;orbita_ps2_cancel(1);}
void orbita_login_snapshot(orbita_login_status_t *out){if(!out)return;lock_state();*out=g_status;unlock_state();}
const xa_title_t *orbita_login_games(int *count){if(count)*count=g_ngames;return g_games;}
