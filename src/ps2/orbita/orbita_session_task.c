/*
 * PS2 xCloud session + WebRTC orchestration.
 * GSSV/session signaling runs in one EE thread; libpeer/ICE/DTLS/SCTP runs
 * in a second EE thread and communicates only through xs_machine's mailbox.
 */
#include "orbita_session_task.h"
#include "session/xs_machine.h"
#include "webrtc/xc_webrtc.h"
#include "../orbita_input.h"
#include "../login/xc_port.h"
#include <kernel.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

static xsm_t g_machine;
static xcw_t *g_pc;
static volatile int g_active,g_cancel,g_session_done,g_webrtc_done;
static int g_intr_state;
static int g_session_tid=-1,g_webrtc_tid=-1;
static unsigned char g_session_stack[128*1024] __attribute__((aligned(16)));
static unsigned char g_webrtc_stack[192*1024] __attribute__((aligned(16)));
static unsigned g_pc_gen;
static int g_ice_reported,g_media_reported,g_video_reported;
static volatile unsigned g_video_frames,g_audio_packets;
static char g_title[64];

static void state_lock(void){g_intr_state=DIntr();}
static void state_unlock(void){if(g_intr_state)EIntr();}
static void status_log(void *user,const char *line){(void)user;if(line)xc_log("[ORBITA] %s",line);}
static void on_video(void *user,const uint8_t *au,size_t n,const xcw_au_info_t *info){
 (void)user;(void)au;(void)n;(void)info;
 g_video_frames++;
 if(!g_video_reported){g_video_reported=1;xsm_rtc_report(&g_machine,g_pc_gen,XSM_RTC_VIDEO);}
}
static void on_audio(void *user,uint16_t seq,uint32_t ts,const uint8_t *opus,size_t n){
 (void)user;(void)seq;(void)ts;(void)opus;(void)n;g_audio_packets++;
}
static void on_state(void *user,xcw_state_t st){
 (void)user;
 if(st==XCW_ICE_CONNECTED && !g_ice_reported){g_ice_reported=1;xsm_rtc_report(&g_machine,g_pc_gen,XSM_RTC_ICE_UP);}
 if((st==XCW_DTLS_CONNECTED||st==XCW_CHANNELS_OPEN||st==XCW_STREAMING)&&!g_media_reported){
  g_media_reported=1;xsm_rtc_report(&g_machine,g_pc_gen,XSM_RTC_MEDIA_UP);
 }
 if(st==XCW_FAILED||st==XCW_CLOSED){
  xsm_rtc_report(&g_machine,g_pc_gen,g_video_reported?XSM_RTC_DROPPED:XSM_RTC_DEAD);
 }
}
static void new_peer(unsigned gen){
 xcw_cfg_t cfg;const char *offer;int i,n;xcw_t *old,*created;
 state_lock();old=g_pc;g_pc=NULL;state_unlock();
 if(old)xcw_destroy(old);
 g_pc_gen=gen;g_ice_reported=g_media_reported=g_video_reported=0;
 xcw_default_cfg(&cfg);
 cfg.video_kbps=700;cfg.video_w=640;cfg.video_h=360;cfg.video_fps=20;
 cfg.resolution_alias="360";cfg.stun_url="stun:stun.l.google.com:19302";
 cfg.dead_media_ms=12000;cfg.drop_nonref=1;cfg.max_drain=24;cfg.consent_interval_ms=5000;
 cfg.on_video_au=on_video;cfg.on_audio=on_audio;cfg.on_state=on_state;cfg.on_log=status_log;
 created=xcw_create(&cfg);
 if(!created){xsm_rtc_report(&g_machine,gen,XSM_RTC_DEAD);return;}
 state_lock();g_pc=created;state_unlock();
 offer=xcw_create_offer(created);
 if(!offer){
  state_lock();if(g_pc==created)g_pc=NULL;state_unlock();
  xcw_destroy(created);
  xsm_rtc_report(&g_machine,gen,XSM_RTC_DEAD);return;
 }
 n=xcw_local_candidate_count(created);
 for(i=0;i<n;i++){const char *cand=xcw_local_candidate(created,i);if(cand)xsm_rtc_add_local(&g_machine,gen,cand);}
 xsm_rtc_set_offer(&g_machine,gen,offer);
}
static void webrtc_thread(void *arg){
 unsigned want_gen=0;int initialized=0;unsigned last_gen=0;
 (void)arg;
 if(xcw_global_init()!=0){xsm_rtc_report(&g_machine,xsm_rtc_gen(&g_machine),XSM_RTC_DEAD);goto done;}
 initialized=1;
 while(!g_cancel){
  unsigned gen=xsm_rtc_gen(&g_machine);
  if(gen!=last_gen){last_gen=gen;new_peer(gen);}
  if(xsm_rtc_want_offer(&g_machine,&want_gen)){
   if(!g_pc || want_gen!=g_pc_gen)new_peer(want_gen);
  }
  if(g_pc){
   char *answer=xsm_rtc_take_answer(&g_machine,g_pc_gen);
   xs_cands_t rem;int n,i;
   memset(&rem,0,sizeof(rem));
   n=xsm_rtc_take_remote(&g_machine,g_pc_gen,rem.c,XSM_MAX_REMOTE);
   for(i=0;i<n;i++)(void)xcw_add_remote_candidate(g_pc,rem.c[i]);
   if(answer){
    /* Remote ICE candidates are installed before SRD, as required by the
       upstream Orbita receiver; any later candidates are added in the loop. */
    (void)xcw_set_answer(g_pc,answer);
    free(answer);
   }
   xcw_poll(g_pc);
  }
  if(g_session_done)break;
  xcn_sleep_ms(1);
 }
done:
 if(g_pc){xcw_t *old=g_pc;state_lock();g_pc=NULL;state_unlock();xcw_destroy(old);}
 if(initialized)xcw_global_deinit();
 g_webrtc_done=1;
 ExitDeleteThread();
}
static void session_thread(void *arg){
 int rc;(void)arg;
 rc=xsm_thread_run(&g_machine);
 g_session_done=1;
 state_lock();
 if(rc<0 || xsm_phase(&g_machine)==XSM_P_ERROR)xc_log("[ORBITA] session task ended with an error");
 state_unlock();
 g_active=0;
 ExitDeleteThread();
}
int orbita_session_start(const char *id,const char *name){
 xsm_cfg_t cfg;ee_thread_t t;
 if(!id||!id[0]||g_active)return -1;
 xsm_cfg_defaults(&cfg,id,name?name:id);
 cfg.net_live=0;
 xs_set_play_locale("pt-BR");
 xsm_init(&g_machine,&cfg,NULL);
 snprintf(g_title,sizeof(g_title),"%s",name?name:id);
 g_active=1;g_cancel=g_session_done=g_webrtc_done=0;g_video_frames=g_audio_packets=0;
 g_pc=NULL;g_pc_gen=0;g_ice_reported=g_media_reported=g_video_reported=0;
 memset(&t,0,sizeof(t));t.func=webrtc_thread;t.stack=g_webrtc_stack;t.stack_size=sizeof(g_webrtc_stack);t.gp_reg=_gp;t.initial_priority=39;
 g_webrtc_tid=CreateThread(&t);if(g_webrtc_tid<0){g_active=0;return -1;}
 if(StartThread(g_webrtc_tid,0)<0){DeleteThread(g_webrtc_tid);g_active=0;return -1;}
 memset(&t,0,sizeof(t));t.func=session_thread;t.stack=g_session_stack;t.stack_size=sizeof(g_session_stack);t.gp_reg=_gp;t.initial_priority=38;
 g_session_tid=CreateThread(&t);if(g_session_tid<0){g_cancel=1;g_active=0;return -1;}
 if(StartThread(g_session_tid,0)<0){DeleteThread(g_session_tid);g_session_tid=-1;g_cancel=1;g_active=0;return -1;}
 return 0;
}
void orbita_session_cancel(void){g_cancel=1;xsm_request_stop(&g_machine);}
void orbita_session_snapshot(orbita_session_status_t *out){
 char code[40],msg[160];if(!out)return;
 memset(out,0,sizeof(*out));
 snprintf(out->game,sizeof(out->game),"%s",g_title);
 if(!g_active && !g_session_done){out->done=1;return;}
 xsm_snapshot(&g_machine,code,sizeof(code),msg,sizeof(msg));
 snprintf(out->state,sizeof(out->state),"%s",code);
 snprintf(out->message,sizeof(out->message),"%s",msg);
 out->running=g_active;out->done=g_session_done;
 out->result=(xsm_phase(&g_machine)==XSM_P_ERROR)?-1:0;
 if(out->result<0)snprintf(out->error,sizeof(out->error),"%s",msg);
}
void orbita_session_set_pad(const struct padButtonStatus *pad){
 xcp_gamepad_t frame;xcw_t *pc;
 if(!pad)return;
 if(orbita_input_make_frame(pad,&frame)!=0)return;
 state_lock();pc=g_pc;if(pc)xcw_set_gamepad(pc,&frame);state_unlock();
}
