/*
 * Orbita PS2 platform layer.
 * Replaces upstream libxenon networking/storage/time primitives with PS2SDK
 * EE-side PS2IP sockets and mass: storage.
 *
 * The transport is intentionally blocking: login/catalog run outside the
 * frame loop. WebRTC's nonblocking xcn_* functions are not implemented here.
 */
#include "xc_port.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <errno.h>
#include <time.h>
#include <unistd.h>
#include <sys/time.h>
#include <sys/stat.h>
#include <lwip/sockets.h>
#include <lwip/netdb.h>
#include <lwip/inet.h>
#include <ps2ip.h>

#define ORBITA_STORE_DIR "mass:/XC360"
#define ORBITA_STORE_PATH_MAX 256
static volatile int g_cancelled;\nstatic int (*g_cancel_hook)(void);
static long long g_time_offset;
static long long g_time_floor = 1792800000LL;
static FILE *g_netlog;

static void store_path(char *out,size_t cap,const char *name) {
    snprintf(out,cap,ORBITA_STORE_DIR "/%s",name);
}
static void ensure_store(void) {
    mkdir("mass:/XC360",0777);
    mkdir("mass:/XC360/COVERS",0777);
    mkdir("mass:/XC360/HERO",0777);
}
uint64_t xcn_now_ms(void) {
    struct timeval tv; gettimeofday(&tv,NULL);
    return (uint64_t)tv.tv_sec*1000u+(uint64_t)tv.tv_usec/1000u;
}
uint64_t xcn_now_us(void) {
    struct timeval tv; gettimeofday(&tv,NULL);
    return (uint64_t)tv.tv_sec*1000000u+(uint64_t)tv.tv_usec;
}
void xcn_sleep_ms(int ms) { if(ms>0) usleep((useconds_t)ms*1000u); }
int xcn_cancelled(void) { return g_cancelled || (g_cancel_hook && g_cancel_hook()); }
void orbita_ps2_cancel(int value) { g_cancelled=value?1:0; }

int xcn_resolve(const char *host,uint32_t *ip,int timeout_ms) {
    struct hostent *he; (void)timeout_ms;
    if(!host||!ip)return XCN_EDNS;
    he=gethostbyname(host);
    if(!he||!he->h_addr_list||!he->h_addr_list[0])return XCN_EDNS;
    *ip=ntohl(*(uint32_t*)he->h_addr_list[0]);
    return 0;
}
int xcn_connect(uint32_t ip,int port,int timeout_ms,int *h) {
    int s,ms=timeout_ms; struct sockaddr_in a; struct timeval tv;
    if(!h)return XCN_ECONN;
    s=lwip_socket(AF_INET,SOCK_STREAM,IPPROTO_TCP);
    if(s<0)return XCN_ECONN;
    memset(&a,0,sizeof(a)); a.sin_family=AF_INET;
    a.sin_port=htons((uint16_t)port); a.sin_addr.s_addr=htonl(ip);
    tv.tv_sec=ms/1000; tv.tv_usec=(ms%1000)*1000;
    lwip_setsockopt(s,SOL_SOCKET,SO_SNDTIMEO,&tv,sizeof(tv));
    lwip_setsockopt(s,SOL_SOCKET,SO_RCVTIMEO,&tv,sizeof(tv));
    if(lwip_connect(s,(struct sockaddr*)&a,sizeof(a))<0){lwip_close(s);return XCN_ECONN;}
    *h=s; return 0;
}
int xcn_send(int h,const uint8_t *b,size_t n,int timeout_ms) {
    size_t off=0; struct timeval tv;
    tv.tv_sec=timeout_ms/1000;tv.tv_usec=(timeout_ms%1000)*1000;
    lwip_setsockopt(h,SOL_SOCKET,SO_SNDTIMEO,&tv,sizeof(tv));
    while(off<n){int r=lwip_send(h,b+off,n-off,0);if(r<=0)return XCN_EIO;off+=(size_t)r;}
    return (int)off;
}
int xcn_recv(int h,uint8_t *b,size_t n,int timeout_ms) {
    struct timeval tv; int r;
    tv.tv_sec=timeout_ms/1000;tv.tv_usec=(timeout_ms%1000)*1000;
    lwip_setsockopt(h,SOL_SOCKET,SO_RCVTIMEO,&tv,sizeof(tv));
    r=lwip_recv(h,b,n,0);
    if(r<0){if(errno==EWOULDBLOCK||errno==EAGAIN||errno==ETIMEDOUT)return XCN_ETIMEOUT;return XCN_EIO;}
    return r;
}
void xcn_close(int h){if(h>=0)lwip_close(h);}

/* The current PS2 edition has no nonblocking WebRTC transport. */
int xcn_connect_start(uint32_t ip,int port,int *h){(void)ip;(void)port;(void)h;return XCN_EIO;}
int xcn_connect_poll(int h){(void)h;return XCN_EIO;}
int xcn_try_send(int h,const uint8_t*b,size_t n){(void)h;(void)b;(void)n;return XCN_EIO;}
int xcn_try_recv(int h,uint8_t*b,size_t n){(void)h;(void)b;(void)n;return XCN_EIO;}
void xcn_close_nb(int h){xcn_close(h);}
void xcn_set_cancel_hook(int (*fn)(void)){g_cancel_hook=fn;}

void xc_log(const char *fmt,...) {
    va_list ap; va_start(ap,fmt); vprintf(fmt,ap); va_end(ap); printf("\n");
}
int xc_store_load(const char *name,void *buf,size_t cap) {
    char p[ORBITA_STORE_PATH_MAX]; FILE*f;size_t n;
    ensure_store();store_path(p,sizeof(p),name);f=fopen(p,"rb");if(!f)return -1;
    n=fread(buf,1,cap,f);fclose(f);return (int)n;
}
int xc_store_save(const char *name,const void *buf,size_t n) {
    char p[ORBITA_STORE_PATH_MAX];FILE*f;ensure_store();store_path(p,sizeof(p),name);
    f=fopen(p,"wb");if(!f)return -1;
    if(fwrite(buf,1,n,f)!=n){fclose(f);return -1;}return fclose(f)==0?0:-1;
}
int xc_store_remove(const char *name) {
    char p[ORBITA_STORE_PATH_MAX];store_path(p,sizeof(p),name);return remove(p);
}
int xc_store_append(const char *name,const char *old_name,const void *buf,size_t n,size_t cap) {
    char p[ORBITA_STORE_PATH_MAX];FILE*f;long sz;
    (void)old_name;ensure_store();store_path(p,sizeof(p),name);
    f=fopen(p,"ab+");if(!f)return -1;fseek(f,0,SEEK_END);sz=ftell(f);
    if(sz<0||(size_t)sz+n>cap){fclose(f);return -1;}
    if(fwrite(buf,1,n,f)!=n){fclose(f);return -1;}return fclose(f)==0?0:-1;
}
int xc_store_writable(void){ensure_store();return 1;}
int xc_netlog_prepare(const char *version){(void)version;ensure_store();g_netlog=fopen("mass:/XC360/NETLOG.TXT","ab");return g_netlog?0:-1;}
int xc_netlog_ready(void){return g_netlog!=NULL;}
int xc_netlog_write(const char *s,size_t n){if(!g_netlog)return -1;return fwrite(s,1,n,g_netlog)==n?0:-1;}
void xc_netlog_stats(unsigned*w,unsigned*f,unsigned*u){if(w)*w=0;if(f)*f=0;if(u)*u=0;}
void xc_log_uart_drain(void){}
int xc_hang_prepare(const char*v){(void)v;return 0;}
int xc_hang_write(const char*l){(void)l;return 0;}
int xc_hang_busy(void){return 0;}
long long xc_time_now(void){return (long long)time(NULL)+g_time_offset;}
void xc_time_set(long long t,const char *source){(void)source;g_time_offset=t-(long long)time(NULL);}
long long xc_time_floor(void){return g_time_floor;}
size_t xc_seed_material(uint8_t*out,size_t cap){
    struct timeval tv;size_t n=0;unsigned i;volatile unsigned spin=0;
    gettimeofday(&tv,NULL);
    if(cap>=sizeof(tv)){memcpy(out,&tv,sizeof(tv));n=sizeof(tv);}
    for(i=0;n<cap;i++){spin^=(unsigned)xcn_now_us()+(spin<<5)+(spin>>2);out[n++]=(uint8_t)(spin^(unsigned)(uintptr_t)&spin);}
    return n;
}

/*
 * mbedTLS hardware entropy callback.
 * The PS2 has no exposed cryptographic RNG. This samples EE timing jitter and
 * memory-access variation, then lets mbedTLS's entropy accumulator condition
 * the samples. This is a bring-up source only; entropy must be measured on
 * physical PS2 revisions before treating account storage as production-safe.
 */
int mbedtls_hardware_poll(void *data,unsigned char *output,size_t len,size_t *olen) {
    static volatile unsigned char noise[4096];
    size_t i; unsigned j; (void)data;
    if(!output||!olen)return -1;
    for(i=0;i<len;i++){
        uint32_t v=(uint32_t)xcn_now_us()^(uint32_t)(uintptr_t)output^(uint32_t)i;
        for(j=0;j<96;j++){
            unsigned idx=(v+(j*73u)+(unsigned)xcn_now_ms())&4095u;
            noise[idx]=(unsigned char)(noise[idx]+(unsigned char)(v>>((j&3u)*8u))+j);
            v=(v<<5)^(v>>7)^(uint32_t)noise[(idx+37u)&4095u]^(uint32_t)xcn_now_us();
        }
        output[i]=(unsigned char)(v^(v>>8)^(v>>16)^(v>>24));
    }
    *olen=len;
    return 0;
}
