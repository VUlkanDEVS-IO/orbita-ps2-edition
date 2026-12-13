#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sifrpc.h>
#include <kernel.h>
#include <iopcontrol.h>
#include <iopheap.h>
#include <loadfile.h>
#include <sbv_patches.h>
#include <libpad.h>
#include <netman.h>
#include <ps2ip.h>
#include <netdb.h>
#include <gsKit.h>
#include <dmaKit.h>
#include <gsToolkit.h>
#include <ps2snd.h>
#include "xui_ps2.h"
#include "game_art.h"
#include "darkz_bridge.h"
#include "orbita_input.h"

extern unsigned char DEV9_irx[], NETMAN_irx[], SMAP_irx[];
extern unsigned int size_DEV9_irx, size_NETMAN_irx, size_SMAP_irx;
extern unsigned char LIBSD_irx[], PS2SND_irx[];
extern unsigned int size_LIBSD_irx, size_PS2SND_irx;
static int sound_ok=0;
static unsigned char pad_buffer[256] __attribute__((aligned(64)));
static struct padButtonStatus pad;
static orbita_input_state_t orbita_input;
static t_ip_info netinfo;
static GSGLOBAL *gs;
static GSFONTM *font;
static int net_ok, link_ok, dhcp_ok, dns_ok, net_error, pad_ok;
static char dns_ip[20];
static int page=0, selected=0, quick_selected=0, quick_return_page=0;
static int applied_volume=-1, last_setting_volume=-1, last_setting_brightness=-1;

#define COL(r,g,b) GS_SETREG_RGBAQ(r,g,b,0x80,0)
#define WHITE COL(245,248,255)
#define MUTED COL(130,150,180)
#define CYAN COL(0,205,255)
#define BLUE COL(25,70,135)
#define PANEL COL(13,25,47)
#define PANEL2 COL(20,40,70)
#define BLACK COL(4,9,20)
#define GREEN COL(70,220,150)
#define AMBER COL(255,185,65)
#define RED COL(245,90,100)

static void format_ipv4(char *out,const void *address);

static int start_network(void){
 struct ip4_addr ip,mask,gw; int r,i;
 sceSifInitRpc(0); while(!SifIopReset("",0)){} while(!SifIopSync()){}
 sceSifInitRpc(0); SifLoadFileInit(); SifInitIopHeap(); sbv_patch_enable_lmb();
 r=SifExecModuleBuffer(DEV9_irx,size_DEV9_irx,0,NULL,NULL); if(r<0)return -1;
 r=SifExecModuleBuffer(NETMAN_irx,size_NETMAN_irx,0,NULL,NULL); if(r<0)return -2;
 r=SifExecModuleBuffer(SMAP_irx,size_SMAP_irx,0,NULL,NULL); if(r<0)return -3;
 if(NetManInit()!=0)return -4;
 ip4_addr_set_zero(&ip); ip4_addr_set_zero(&mask); ip4_addr_set_zero(&gw);
 if(ps2ipInit(&ip,&mask,&gw)!=0)return -5;
 memset(&netinfo,0,sizeof(netinfo));
 if(!ps2ip_getconfig("sm0",&netinfo))return -6;
 netinfo.dhcp_enabled=1;
 if(!ps2ip_setconfig(&netinfo))return -7;
 net_ok=1;
 for(i=0;i<20;i++){
  link_ok=(NetManIoctl(NETMAN_NETIF_IOCTL_GET_LINK_STATUS,NULL,0,NULL,0)==NETMAN_NETIF_ETH_LINK_STATE_UP);
  if(ps2ip_getconfig("sm0",&netinfo))dhcp_ok=(netinfo.dhcp_enabled && netinfo.dhcp_status==DHCP_STATE_BOUND);
  if(link_ok && dhcp_ok)break;
  usleep(500000);
 }
 if(dhcp_ok){
  struct hostent *resolved=gethostbyname("login.live.com");
  if(resolved && resolved->h_addr_list && resolved->h_addr_list[0]){
   format_ipv4(dns_ip,resolved->h_addr_list[0]);
   dns_ok=1;
  }
 }
 return 0;
}
static void sound_init(void){
 int r;
 r=SifExecModuleBuffer(LIBSD_irx,size_LIBSD_irx,0,NULL,NULL);
 if(r<0)return;
 r=SifExecModuleBuffer(PS2SND_irx,size_PS2SND_irx,0,NULL,NULL);
 if(r<0)return;
 if(sceSdInit(0)>=0)sound_ok=1;
}
static void graphics_init(void){
 gs=gsKit_init_global(); font=gsKit_init_fontm();
 dmaKit_init(D_CTRL_RELE_OFF,D_CTRL_MFD_OFF,D_CTRL_STS_UNSPEC,D_CTRL_STD_OFF,D_CTRL_RCYC_8,1<<DMA_CHANNEL_GIF);
 dmaKit_chan_init(DMA_CHANNEL_GIF); gs->PrimAlphaEnable=GS_SETTING_ON;
 gsKit_init_screen(gs); gsKit_fontm_upload(gs,font); font->Spacing=0.92f;
 gsKit_mode_switch(gs,GS_ONESHOT);
 darkz_xui_init(gs);
}
static void box(float x,float y,float w,float h,u64 c){gsKit_prim_sprite(gs,x,y,x+w,y+h,1,c);}
static void label(float x,float y,float s,u64 c,const char *v){gsKit_fontm_print_scaled(gs,font,x,y,2,s,c,v);}
static void header(const char *v){
 box(0,0,640,58,BLACK); box(0,56,640,3,CYAN);
 label(22,14,.72f,WHITE,"DARKZ"); label(122,18,.42f,CYAN,"XBOX CLOUD CLIENT");
 label(490,18,.36f,MUTED,"DEV BUILD"); label(24,72,.48f,WHITE,v);
}
static void home(void){
 darkz_xui_home(gs,font,selected,darkz_bridge_connected());
}
static void format_ipv4(char *out,const void *address){
 const unsigned char *b=(const unsigned char*)address;
 sprintf(out,"%u.%u.%u.%u",b[0],b[1],b[2],b[3]);
}
static void network_page(void){
 char s[80]; header("DIAGNOSTICO ETHERNET"); box(24,112,592,294,PANEL);
 label(44,132,.52f,WHITE,"DEV9 / SMAP / TCP-IP");
label(44,166,.38f,MUTED,"Driver"); label(330,166,.38f,net_ok?GREEN:RED,net_ok?"INICIALIZADO":"FALHOU");
 label(44,202,.38f,MUTED,"Cabo / link"); label(330,202,.38f,link_ok?GREEN:AMBER,link_ok?"CONECTADO":"SEM LINK");
 label(44,238,.38f,MUTED,"DHCP"); label(330,238,.38f,dhcp_ok?GREEN:AMBER,dhcp_ok?"IP RECEBIDO":"AGUARDANDO");
 label(44,274,.38f,MUTED,"DNS login.live.com"); label(330,274,.38f,dns_ok?GREEN:AMBER,dns_ok?"RESOLVIDO":"SEM RESPOSTA");
 if(dhcp_ok){
  format_ipv4(s,&netinfo.ipaddr); label(44,316,.40f,WHITE,"IP:"); label(110,316,.40f,WHITE,s);
  format_ipv4(s,&netinfo.gw); label(44,350,.40f,WHITE,"GATEWAY:"); label(180,350,.40f,WHITE,s);
  if(dns_ok){label(44,384,.34f,MUTED,"IP DNS:");label(150,384,.34f,WHITE,dns_ip);}
 }else{sprintf(s,"CODIGO DE INICIALIZACAO: %d",net_error);label(44,316,.36f,MUTED,s);label(44,350,.34f,MUTED,"Use cabo LAN e DHCP ativo no roteador.");}
 label(44,396,.30f,darkz_bridge_connected()?GREEN:AMBER,darkz_bridge_status());
 label(44,414,.28f,CYAN,"DNS OK nao significa login Xbox ou TLS validado.");
 label(28,442,.38f,MUTED,"O: VOLTAR");
}
static void controls_page(void){
 char s[80]; header("CONTROLE DUALSHOCK 2"); box(24,112,592,294,PANEL);
 label(44,138,.52f,WHITE,pad_ok?"CONTROLE DETECTADO":"CONTROLE NAO DETECTADO");
 sprintf(s,"BOTOES: 0x%04X",pad.btns); label(44,210,.42f,WHITE,s);
 sprintf(s,"ANALOGICO ESQ: %u / %u",pad.ljoy_h,pad.ljoy_v); label(44,258,.42f,WHITE,s);
 sprintf(s,"ANALOGICO DIR: %u / %u",pad.rjoy_h,pad.rjoy_v); label(44,306,.42f,WHITE,s);
 label(44,370,.34f,MUTED,"D-PAD navega | X seleciona | O retorna"); label(28,442,.38f,MUTED,"O: VOLTAR");
}
static void quick_page(void){
 const char *items[4]={"XBOX CLOUD","REDE ETHERNET","CONTROLE","SOBRE DARKZ"};
 int i; header("MENU RAPIDO DARKZ");
 box(24,112,592,294,PANEL);
 label(44,138,.58f,WHITE,"DARKZ QUICK MENU");
 for(i=0;i<4;i++){
  if(i==quick_selected)box(38,180+i*48,552,40,BLUE);
  label(54,188+i*48,.40f,i==quick_selected?CYAN:WHITE,items[i]);
 }
 label(44,390,.32f,MUTED,"D-PAD: NAVEGAR   X: ABRIR   O: FECHAR");
 label(44,420,.30f,AMBER,"Atalho global: R3 + START");
}
static void about_page(void){
 header("SOBRE"); box(24,112,592,294,PANEL);
 label(44,138,.58f,WHITE,"DARKZ XBOX CLOUD CLIENT");
 label(44,194,.42f,CYAN,"DEV BUILD - INTERFACE GRAFICA");
 label(44,244,.38f,MUTED,"Port independente inspirado no Orbita Xbox 360.");
 label(44,286,.38f,WHITE,"Criador original: Sergio Lima / sergiolimasks");
 label(44,324,.36f,CYAN,"github.com/Ruanzinh/orbita");
 label(44,370,.34f,AMBER,"Streaming xCloud ainda nao implementado.");
 label(28,442,.38f,MUTED,"O: VOLTAR");
}
static void cloud_page(void){
 header("DETALHES DO JOGO");
 box(24,112,592,294,PANEL);
 label(44,138,.36f,CYAN,"JOGO SELECIONADO");
 label(44,174,.62f,WHITE,darkz_art_titles[selected]);
 label(44,232,.42f,AMBER,"XBOX CLOUD: SESSAO AINDA NAO IMPLEMENTADA");
 label(44,278,.36f,MUTED,"A arte exibida foi baixada da rede durante o build.");
 label(44,312,.36f,MUTED,"Login Microsoft, catalogo da conta e streaming real");
 label(44,340,.36f,MUTED,"ainda exigem implementacao e testes no console.");
 label(28,442,.38f,MUTED,"O: VOLTAR");
}
static void render(void){
 int volume=darkz_bridge_volume(),brightness=darkz_bridge_brightness();
 gsKit_clear(gs,BLACK);
 if(page==0)home(); else if(page==1)cloud_page(); else if(page==2)network_page(); else if(page==3)controls_page(); else if(page==5)quick_page(); else about_page();
 if(sound_ok && volume!=applied_volume){
  unsigned short level=(unsigned short)((volume*0x3fff)/100);
  sceSdSetParam(0|SD_PARAM_MVOLL,level); sceSdSetParam(0|SD_PARAM_MVOLR,level);
  sceSdSetParam(1|SD_PARAM_MVOLL,level); sceSdSetParam(1|SD_PARAM_MVOLR,level);
  applied_volume=volume;
 }
 if(brightness<100){
  unsigned char alpha=(unsigned char)(((100-brightness)*0x80)/100);
  gsKit_prim_sprite(gs,0,0,640,448,1,GS_SETREG_RGBAQ(0,0,0,alpha,0));
 }
 gsKit_queue_exec(gs); gsKit_sync_flip(gs); gsKit_TexManager_nextFrame(gs);
}
int main(int argc,char **argv){
 int previous=0,state,pressed,combo,combo_previous; (void)argc;(void)argv;
 net_error=start_network(); if(dhcp_ok)darkz_bridge_init(); graphics_init();
 sound_init();
 if(padInit(0)==1 && padPortOpen(0,0,pad_buffer)!=0)pad_ok=1;
 render();
 for(;;){
  if(pad_ok){
   state=padGetState(0,0);
   if(state==PAD_STATE_STABLE && padRead(0,0,&pad)){
    /* PS2SDK DualShock 2 sample -> Orbita's native xCloud GamepadFrame. */
    (void)orbita_input_update(&orbita_input,&pad,16.6666667);
    pressed=(unsigned short)(~pad.btns);
    combo=((pressed&PAD_R3)!=0)&&((pressed&PAD_START)!=0);
    combo_previous=((previous&PAD_R3)!=0)&&((previous&PAD_START)!=0);
    if(combo && !combo_previous){
     if(page==5)page=quick_return_page;
     else{quick_return_page=page;page=5;}
    }else if(page==5){
     if((pressed&PAD_UP)&&!(previous&PAD_UP))quick_selected=(quick_selected+3)%4;
     if((pressed&PAD_DOWN)&&!(previous&PAD_DOWN))quick_selected=(quick_selected+1)%4;
     if((pressed&PAD_CROSS)&&!(previous&PAD_CROSS))page=quick_selected+1;
     if((pressed&PAD_CIRCLE)&&!(previous&PAD_CIRCLE))page=quick_return_page;
    }else if(page==0){
     if((pressed&PAD_LEFT)&&!(previous&PAD_LEFT))selected=(selected+3)%4;
     if((pressed&PAD_RIGHT)&&!(previous&PAD_RIGHT))selected=(selected+1)%4;
     if((pressed&PAD_CROSS)&&!(previous&PAD_CROSS))page=1;
    }else if((pressed&PAD_CIRCLE)&&!(previous&PAD_CIRCLE))page=0;
    previous=pressed; render();
   }else if(state!=PAD_STATE_STABLE){pad_ok=0;render();}
  }
  darkz_bridge_poll();
  if(darkz_bridge_volume()!=last_setting_volume || darkz_bridge_brightness()!=last_setting_brightness){
   last_setting_volume=darkz_bridge_volume(); last_setting_brightness=darkz_bridge_brightness(); render();
  }
  usleep(16000);
 }
 return 0;
}
