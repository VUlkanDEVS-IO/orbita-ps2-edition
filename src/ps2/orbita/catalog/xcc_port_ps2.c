/*
 * Orbita catalog worker platform adapter for PS2SDK.
 * Uses an EE kernel thread and the PS2IP-backed HTTPS transport.
 */
#include "xcc_port.h"
#include "../login/xc_port.h"
#include "../login/https.h"
#include <kernel.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

static volatile int g_lock;
static volatile int g_worker_active;
static int g_worker_tid=-1;
static void (*g_worker_fn)(void);
static unsigned char g_worker_stack[96*1024] __attribute__((aligned(16)));
extern char _gp[];

void xccp_lock(void){while(__sync_lock_test_and_set(&g_lock,1)){}}
void xccp_unlock(void){__sync_lock_release(&g_lock);}
void xccp_sync(void){__sync_synchronize();}
int xccp_slot_busy(void){return g_worker_active;}

static void worker_entry(void *arg){
    (void)arg;
    if(g_worker_fn)g_worker_fn();
    __sync_synchronize();
    g_worker_active=0;
    ExitDeleteThread();
}
int xccp_spawn(void (*fn)(void)){
    ee_thread_t t;
    if(!fn||g_worker_active)return -1;
    memset(&t,0,sizeof(t));
    g_worker_fn=fn;
    g_worker_active=1;
    t.func=worker_entry;
    t.stack=g_worker_stack;
    t.stack_size=sizeof(g_worker_stack);
    t.gp_reg=_gp;
    t.initial_priority=40;
    g_worker_tid=CreateThread(&t);
    if(g_worker_tid<0){g_worker_active=0;return -1;}
    if(StartThread(g_worker_tid,0)<0){g_worker_active=0;DeleteThread(g_worker_tid);g_worker_tid=-1;return -1;}
    return 0;
}
int xcc_net_fetch(const char *host,const char *path,size_t max_body,
                  int *status,char **body,size_t *len){
    https_resp_t r;xc_err_t e;int rc;
    if(!host||!path||!status||!body||!len)return -1;
    *body=NULL;*len=0;*status=0;memset(&r,0,sizeof(r));memset(&e,0,sizeof(e));
    rc=https_request("catalog","GET",host,path,
       "Accept: application/json\r\n",NULL,0,max_body,&r,&e);
    if(rc!=0){xc_log("[orbita-ps2] catalog HTTPS: %s",e.msg);https_free(&r);return -1;}
    *status=r.status;*body=r.body;*len=r.len;r.body=NULL;r.len=0;
    https_free(&r);
    return 0;
}
void xcc_net_close_all(void){/* https_request uses one-shot TLS sockets on PS2 */}
