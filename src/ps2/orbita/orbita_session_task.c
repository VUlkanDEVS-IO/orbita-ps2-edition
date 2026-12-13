#include "orbita_session_task.h"
#include "session/xc_session.h"
#include "../login/xc_port.h"
#include <kernel.h>
#include <stdio.h>
#include <string.h>
extern void orbita_ps2_cancel(int value);
static int g_intr_state;\nstatic volatile int g_running,g_cancel;
static unsigned char g_stack[128*1024] __attribute__((aligned(16)));
static int g_tid=-1;
static char g_title_id[48],g_title_name[64];
static orbita_session_status_t g_status;
static void lock_state(void){CpuSuspendIntr(&g_intr_state);}
static void unlock_state(void){CpuResumeIntr(g_intr_state);}
static void set_status(const char *state,const char *msg){
 lock_state();snprintf(g_status.state,sizeof(g_status.state),"%s",state?state:"");
 snprintf(g_status.message,sizeof(g_status.message),"%s",msg?msg:"");unlock_state();
}
static void session_thread(void *arg){
 xs_creds_t creds;xs_session_t session;xs_status_t st;xc_err_t e;int rc,connected=0;
 (void)arg;memset(&e,0,sizeof(e));memset(&st,0,sizeof(st));
 xs_creds_init(&creds,"xgpuweb");
 set_status("AUTH","Renovando credenciais Xbox Live...");
 rc=xs_creds_load(&creds,&e);
 if(rc==XS_OK)rc=xs_creds_login(&creds,&e);
 if(rc!=XS_OK)goto fail;
 xs_init(&session,&creds);
 set_status("PLAY","Solicitando sessao de jogo ao xCloud...");
 rc=xs_start(&session,g_title_id,&e);
 if(rc!=XS_OK)goto fail;
 while(!g_cancel){
  rc=xs_get_state(&session,&st,&e);
  if(rc!=XS_OK)goto fail_session;
  set_status(st.raw,st.raw[0]?st.raw:"Consultando estado da sessao...");
  if(st.st==XS_SS_FAILED){snprintf(e.msg,sizeof(e.msg),"%s: %s",st.err_code,st.err_msg);rc=XS_EFAILED;goto fail_session;}
  if(st.st==XS_SS_READY||st.st==XS_SS_PROVISIONED){
   set_status("CONNECT","Obtendo passport e conectando ao servidor...");
   rc=xs_connect(&session,&e);
   if(rc!=XS_OK)goto fail_session;
   connected=1;break;
  }
  xcn_sleep_ms(1000);
 }
 if(g_cancel)goto stopped;
 if(connected){
  set_status("WEBRTC","Sessao xCloud provisionada. Aguardando integracao WebRTC/DTLS e video.");
  while(!g_cancel){
   xcn_sleep_ms(5000);
   if(g_cancel)break;
   rc=xs_keepalive(&session,&e);
   if(rc!=XS_OK)goto fail_session;
  }
 }
stopped:
 set_status("STOPPING","Encerrando sessao xCloud...");
 orbita_ps2_cancel(0);
 xs_stop(&session);
 xs_creds_free(&creds);
 lock_state();g_status.result=0;g_status.done=1;g_status.running=0;snprintf(g_status.state,sizeof(g_status.state),"IDLE");unlock_state();
 g_running=0;ExitDeleteThread();return;
fail_session:
 xs_stop(&session);
fail:
 xs_creds_free(&creds);
 lock_state();g_status.result=rc;g_status.done=1;g_status.running=0;
 snprintf(g_status.error,sizeof(g_status.error),"%s",e.msg[0]?e.msg:"Falha ao criar sessao xCloud");
 unlock_state();g_running=0;ExitDeleteThread();
}
int orbita_session_start(const char *id,const char *name){
 ee_thread_t t;if(!id||!id[0]||g_running)return -1;
 snprintf(g_title_id,sizeof(g_title_id),"%s",id);
 snprintf(g_title_name,sizeof(g_title_name),"%s",name?name:id);
 lock_state();memset(&g_status,0,sizeof(g_status));g_status.running=1;
 snprintf(g_status.game,sizeof(g_status.game),"%s",g_title_name);
 snprintf(g_status.state,sizeof(g_status.state),"STARTING");unlock_state();
 g_cancel=0;orbita_ps2_cancel(0);g_running=1;memset(&t,0,sizeof(t));
 t.func=session_thread;t.stack=g_stack;t.stack_size=sizeof(g_stack);t.gp_reg=_gp;t.initial_priority=38;
 g_tid=CreateThread(&t);
 if(g_tid<0){g_running=0;return -1;}
 if(StartThread(g_tid,0)<0){DeleteThread(g_tid);g_running=0;return -1;}
 return 0;
}
void orbita_session_cancel(void){g_cancel=1;orbita_ps2_cancel(1);}
void orbita_session_snapshot(orbita_session_status_t *out){if(!out)return;lock_state();*out=g_status;unlock_state();}
