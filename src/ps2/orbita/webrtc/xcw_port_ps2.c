/*
 * PS2SDK implementation of Orbita's xcw_port.h contract.
 * Uses PS2IP BSD UDP sockets in non-blocking mode and the EE clock.
 */
#include "xcw_port.h"
#include "../login/xc_port.h"
#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/time.h>
#include <ps2ip.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <netdb.h>
#include <arpa/inet.h>
#include <netman.h>
#include <mbedtls/entropy.h>
#include <mbedtls/ctr_drbg.h>

static mbedtls_entropy_context g_entropy;
static mbedtls_ctr_drbg_context g_drbg;
static int g_rng_ready;
static void rng_init(void){
 static const unsigned char pers[]="ORBITA-PS2-WEBRTC";
 if(g_rng_ready)return;
 mbedtls_entropy_init(&g_entropy);
 mbedtls_ctr_drbg_init(&g_drbg);
 if(mbedtls_ctr_drbg_seed(&g_drbg,mbedtls_entropy_func,&g_entropy,pers,sizeof(pers)-1)==0)
  g_rng_ready=1;
}
int xcw_udp_open(uint16_t port,uint16_t *bound_port){
 int s,flags;struct sockaddr_in a;s=socket(AF_INET,SOCK_DGRAM,IPPROTO_UDP);
 if(s<0)return -1;
 memset(&a,0,sizeof(a));a.sin_family=AF_INET;a.sin_addr.s_addr=htonl(INADDR_ANY);a.sin_port=htons(port);
 if(bind(s,(struct sockaddr*)&a,sizeof(a))<0){lwip_close(s);return -1;}
 flags=fcntl(s,F_GETFL,0);if(flags<0||fcntl(s,F_SETFL,flags|O_NONBLOCK)<0){lwip_close(s);return -1;}
 if(bound_port){socklen_t n=sizeof(a);if(getsockname(s,(struct sockaddr*)&a,&n)<0){lwip_close(s);return -1;}*bound_port=ntohs(a.sin_port);}
 return s;
}
void xcw_udp_close(int h){if(h>=0)lwip_close(h);}
int xcw_udp_send(int h,uint32_t ip,uint16_t port,const void *buf,int len){
 struct sockaddr_in a;int r;if(h<0||!buf||len<=0)return -1;
 memset(&a,0,sizeof(a));a.sin_family=AF_INET;a.sin_addr.s_addr=htonl(ip);a.sin_port=htons(port);
 r=(int)sendto(h,buf,(size_t)len,0,(struct sockaddr*)&a,sizeof(a));
 if(r<0&&(errno==EWOULDBLOCK||errno==EAGAIN))return -1;
 return r;
}
int xcw_udp_recv(int h,uint32_t *ip,uint16_t *port,void *buf,int cap){
 struct sockaddr_in a;socklen_t n=sizeof(a);int r;
 if(h<0||!buf||cap<=0)return -1;
 r=(int)recvfrom(h,buf,(size_t)cap,0,(struct sockaddr*)&a,&n);
 if(r<0&&(errno==EWOULDBLOCK||errno==EAGAIN))return 0;
 if(r<0)return -1;
 if(ip)*ip=ntohl(a.sin_addr.s_addr);if(port)*port=ntohs(a.sin_port);
 return r;
}
int xcw_local_ipv4(uint32_t *ip){
 t_ip_info info;if(!ip)return -1;memset(&info,0,sizeof(info));
 if(!ps2ip_getconfig("sm0",&info))return -1;
 *ip=ntohl(info.ipaddr.s_addr);return *ip?0:-1;
}
int xcw_resolve(const char *host,uint32_t *ip){
 struct hostent *he;struct in_addr a;
 if(!host||!ip)return -1;
 if(inet_aton(host,&a)){*ip=ntohl(a.s_addr);return 0;}
 he=gethostbyname(host);if(!he||!he->h_addr_list||!he->h_addr_list[0])return -1;
 *ip=ntohl(*(uint32_t*)he->h_addr_list[0]);return 0;
}
uint64_t xcw_now_ms(void){struct timeval tv;gettimeofday(&tv,NULL);return (uint64_t)tv.tv_sec*1000u+(uint64_t)tv.tv_usec/1000u;}
uint64_t xcw_now_us(void){struct timeval tv;gettimeofday(&tv,NULL);return (uint64_t)tv.tv_sec*1000000u+(uint64_t)tv.tv_usec;}
void xcw_idle(int ms){if(ms>0)usleep((useconds_t)ms*1000u);}
void xcw_random(void *buf,size_t n){rng_init();if(g_rng_ready)mbedtls_ctr_drbg_random(&g_drbg,(unsigned char*)buf,n);else memset(buf,0,n);}
void xcw_log(const char *line){xc_log("[orbita-webrtc] %s",line?line:"");}
