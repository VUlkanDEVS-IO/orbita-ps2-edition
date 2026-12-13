#include "darkz_bridge.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <errno.h>
#include <sys/socket.h>
#include <sys/select.h>
#include <sys/time.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <arpa/inet.h>

#define DARKZ_DISCOVERY_PORT 37919
#define DARKZ_TCP_PORT 37920
#define DARKZ_DISCOVERY_TEXT "DARKZ_DISCOVER_V1"
#define DARKZ_DISCOVERY_REPLY "DARKZ_SERVER_V1|"
#define DARKZ_POLL_MS 1000

static int tcp_fd=-1;
static int connected=0;
static unsigned long last_poll=0;
static unsigned long last_rx=0;
static char server_ip[24]="";
static char status_text[48]="PROCURANDO DARKZserver";
static int remote_volume=80, remote_brightness=100;

static unsigned long now_ms(void){
 struct timeval tv; gettimeofday(&tv,NULL);
 return (unsigned long)tv.tv_sec*1000UL+(unsigned long)tv.tv_usec/1000UL;
}
static void close_tcp(void){
 if(tcp_fd>=0)close(tcp_fd);
 tcp_fd=-1;connected=0;
}
static int send_line(const char *line){
 size_t n=strlen(line),off=0;int r;
 while(off<n){
  r=(int)send(tcp_fd,line+off,n-off,0);
  if(r<=0)return -1;off+=(size_t)r;
 }
 return (send(tcp_fd,"\n",1,0)==1)?0:-1;
}
static int receive_line(char *out,size_t cap,int timeout_ms){
 size_t n=0;fd_set rf;struct timeval tv;int r;char c;
 while(n+1<cap){
  FD_ZERO(&rf);FD_SET(tcp_fd,&rf);
  tv.tv_sec=timeout_ms/1000;tv.tv_usec=(timeout_ms%1000)*1000;
  r=select(tcp_fd+1,&rf,NULL,NULL,&tv);
  if(r<=0)return -1;
  r=(int)recv(tcp_fd,&c,1,0);if(r<=0)return -1;
  if(c=='\n')break;
  if(c!='\r')out[n++]=c;
 }
 out[n]=0;return (int)n;
}
static int discover_server(void){
 int fd;struct sockaddr_in to,from;socklen_t fl=sizeof(from);
 char buf[128];int yes=1;fd_set rf;struct timeval tv;int r;
 fd=socket(AF_INET,SOCK_DGRAM,0);if(fd<0)return -1;
 setsockopt(fd,SOL_SOCKET,SO_BROADCAST,&yes,sizeof(yes));
 memset(&to,0,sizeof(to));to.sin_family=AF_INET;to.sin_port=htons(DARKZ_DISCOVERY_PORT);to.sin_addr.s_addr=INADDR_BROADCAST;
 if(sendto(fd,DARKZ_DISCOVERY_TEXT,strlen(DARKZ_DISCOVERY_TEXT),0,(struct sockaddr*)&to,sizeof(to))<0){close(fd);return -2;}
 FD_ZERO(&rf);FD_SET(fd,&rf);tv.tv_sec=0;tv.tv_usec=350000;
 r=select(fd+1,&rf,NULL,NULL,&tv);
 if(r<=0){close(fd);return -3;}
 r=(int)recvfrom(fd,buf,sizeof(buf)-1,0,(struct sockaddr*)&from,&fl);close(fd);
 if(r<=0)return -4;buf[r]=0;
 if(strncmp(buf,DARKZ_DISCOVERY_REPLY,strlen(DARKZ_DISCOVERY_REPLY))!=0)return -5;
 {
  char *p=buf+strlen(DARKZ_DISCOVERY_REPLY),*sep=strchr(p,'|');
  if(!sep)return -6;*sep=0;
  if(strlen(p)>=sizeof(server_ip))return -7;
  strcpy(server_ip,p);
 }
 return 0;
}
static int connect_server(void){
 struct sockaddr_in addr;char reply[256];int flags;
 close_tcp();tcp_fd=socket(AF_INET,SOCK_STREAM,0);if(tcp_fd<0)return -1;
 memset(&addr,0,sizeof(addr));addr.sin_family=AF_INET;addr.sin_port=htons(DARKZ_TCP_PORT);
 if(inet_aton(server_ip,&addr.sin_addr)==0){close_tcp();return -2;}
 flags=fcntl(tcp_fd,F_GETFL,0);fcntl(tcp_fd,F_SETFL,flags|O_NONBLOCK);
 if(connect(tcp_fd,(struct sockaddr*)&addr,sizeof(addr))<0 && errno!=EINPROGRESS){close_tcp();return -3;}
 {
  fd_set wf;struct timeval tv;int so=0;socklen_t sl=sizeof(so);
  FD_ZERO(&wf);FD_SET(tcp_fd,&wf);tv.tv_sec=0;tv.tv_usec=450000;
  if(select(tcp_fd+1,NULL,&wf,NULL,&tv)<=0 || getsockopt(tcp_fd,SOL_SOCKET,SO_ERROR,&so,&sl)<0 || so){close_tcp();return -4;}
 }
 fcntl(tcp_fd,F_SETFL,flags&~O_NONBLOCK);
 {
  struct timeval tv;tv.tv_sec=0;tv.tv_usec=450000;
  setsockopt(tcp_fd,SOL_SOCKET,SO_RCVTIMEO,&tv,sizeof(tv));
  setsockopt(tcp_fd,SOL_SOCKET,SO_SNDTIMEO,&tv,sizeof(tv));
 }
 setsockopt(tcp_fd,IPPROTO_TCP,TCP_NODELAY,&(int){1},sizeof(int));
 if(send_line("{\"type\":\"HELLO\",\"protocol\":1}")<0 || receive_line(reply,sizeof(reply),450)<0 || strstr(reply,"\"HELLO_ACK\"")==NULL){close_tcp();return -5;}
 flags=fcntl(tcp_fd,F_GETFL,0);fcntl(tcp_fd,F_SETFL,flags|O_NONBLOCK);
 connected=1;last_rx=now_ms();strcpy(status_text,"DARKZserver CONECTADO");return 0;
}
int darkz_bridge_init(void){
 strcpy(status_text,"PROCURANDO DARKZserver");
 if(discover_server()<0){strcpy(status_text,"DARKZserver NAO ENCONTRADO");return -1;}
 if(connect_server()<0){strcpy(status_text,"FALHA AO CONECTAR AO BRIDGE");return -2;}
 return 0;
}
void darkz_bridge_poll(void){
 unsigned long t=now_ms();char reply[256];int n;fd_set rf;struct timeval tv;
 if(t-last_poll<DARKZ_POLL_MS)return;
 last_poll=t;
 if(!connected){
  if(discover_server()==0)connect_server();
  return;
 }
 /* Non-blocking heartbeat: never stall the PS2 render/input loop. */
 send_line("{\"type\":\"GET_SETTINGS\"}");
 FD_ZERO(&rf);FD_SET(tcp_fd,&rf);tv.tv_sec=0;tv.tv_usec=0;
 if(select(tcp_fd+1,&rf,NULL,NULL,&tv)>0){
  n=(int)recv(tcp_fd,reply,sizeof(reply)-1,0);
  if(n>0){char *v,*b;reply[n]=0;last_rx=t;v=strstr(reply,"\"volume\":");b=strstr(reply,"\"brightness\":");if(v)remote_volume=atoi(v+9);if(b)remote_brightness=atoi(b+13);if(remote_volume<0)remote_volume=0;if(remote_volume>100)remote_volume=100;if(remote_brightness<20)remote_brightness=20;if(remote_brightness>100)remote_brightness=100;}
  else if(n==0){close_tcp();strcpy(status_text,"BRIDGE DESCONECTADO");return;}
 }
 if(t-last_rx>5000){close_tcp();strcpy(status_text,"BRIDGE SEM RESPOSTA");}
 else strcpy(status_text,"DARKZserver CONECTADO");
}
int darkz_bridge_connected(void){return connected;}
const char *darkz_bridge_address(void){return server_ip;}
const char *darkz_bridge_status(void){return status_text;}

int darkz_bridge_volume(void){return remote_volume;}
int darkz_bridge_brightness(void){return remote_brightness;}
