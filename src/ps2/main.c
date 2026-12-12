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
#include <gsKit.h>
#include <dmaKit.h>
#include <gsToolkit.h>

extern unsigned char DEV9_irx[], NETMAN_irx[], SMAP_irx[];
extern unsigned int size_DEV9_irx, size_NETMAN_irx, size_SMAP_irx;
static unsigned char pad_buffer[256] __attribute__((aligned(64)));
static struct padButtonStatus pad;
static t_ip_info netinfo;
static GSGLOBAL *gs;
static GSFONTM *font;
static int net_ok, link_ok, dhcp_ok, net_error, pad_ok;
static int page=0, selected=0, quick_selected=0, quick_return_page=0;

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
 return 0;
}
static void graphics_init(void){
 gs=gsKit_init_global(); font=gsKit_init_fontm();
 dmaKit_init(D_CTRL_RELE_OFF,D_CTRL_MFD_OFF,D_CTRL_STS_UNSPEC,D_CTRL_STD_OFF,D_CTRL_RCYC_8,1<<DMA_CHANNEL_GIF);
 dmaKit_chan_init(DMA_CHANNEL_GIF); gs->PrimAlphaEnable=GS_SETTING_ON;
 gsKit_init_screen(gs); gsKit_fontm_upload(gs,font); font->Spacing=0.92f;
 gsKit_mode_switch(gs,GS_ONESHOT);
}
static void box(float x,float y,float w,float h,u64 c){gsKit_prim_sprite(gs,x,y,x+w,y+h,1,c);}
static void label(float x,float y,float s,u64 c,const char *v){gsKit_fontm_print_scaled(gs,font,x,y,2,s,c,v);}
static void header(const char *v){
 box(0,0,640,58,BLACK); box(0,56,640,3,CYAN);
 label(22,14,.72f,WHITE,"DARKZ"); label(122,18,.42f,CYAN,"XBOX CLOUD CLIENT");
 label(490,18,.36f,MUTED,"DEV BUILD"); label(24,72,.48f,WHITE,v);
}
static void cover(float x,float y,const char *a,const char *b,u64 accent){
 box(x,y,178,190,PANEL2); box(x,y,178,5,accent); box(x+12,y+14,154,98,BLACK);
 box(x+20,y+22,138,82,BLUE); box(x+20,y+22,138,4,accent);
 box(x+32,y+39,9,47,accent); box(x+48,y+50,9,36,CYAN);
 box(x+64,y+42,9,44,WHITE); box(x+80,y+32,9,54,accent);
 box(x+96,y+48,9,38,CYAN); box(x+112,y+39,9,47,WHITE);
 label(x+13,y+126,.46f,WHITE,a); label(x+13,y+151,.32f,MUTED,b);
}
static void game_card(float x,const char *name,const char *sub,u64 accent){
 box(x,270,140,116,PANEL2); box(x,270,140,4,accent);
 box(x+7,278,126,72,BLACK); box(x+14,286,112,56,BLUE);
 box(x+14,286,112,4,accent);
 box(x+26,300,12,30,accent); box(x+46,294,12,36,CYAN);
 box(x+66,306,12,24,WHITE); box(x+86,296,12,34,accent);
 label(x+8,356,.34f,WHITE,name); label(x+8,374,.25f,MUTED,sub);
}
static void home(void){
 box(0,0,640,58,BLACK); box(0,56,640,3,CYAN);
 label(22,14,.72f,WHITE,"DARKZ"); label(122,18,.42f,CYAN,"PS2 CLOUD HUB");
 label(450,18,.30f,MUTED,"BIBLIOTECA   ☆   AJUDA");
 /* Hero inspirado no layout web do Orbita, adaptado para a tela do PS2. */
 box(18,78,604,158,PANEL); box(18,78,604,4,CYAN);
 box(360,82,258,150,BLUE); box(390,92,210,130,PANEL2);
 box(420,104,178,112,BLACK); box(448,112,150,100,BLUE);
 box(474,120,12,82,CYAN); box(496,132,12,70,WHITE);
 box(518,114,12,88,AMBER); box(540,142,12,60,CYAN);
 box(562,126,12,76,WHITE);
 label(34,94,.30f,CYAN,"DARKZ  |  PS2 EDITION");
 label(34,120,.78f,WHITE,"JOGOS DA NUVEM");
 label(34,157,.38f,WHITE,"Sua biblioteca, direto no PlayStation 2");
 label(34,180,.30f,MUTED,"DEV BUILD - STREAMING EM DESENVOLVIMENTO");
 box(34,198,166,27,CYAN); label(45,204,.32f,BLACK,"ABRIR BIBLIOTECA");
 label(18,250,.46f,WHITE,"MAIS JOGADOS NO ORBITA");
 label(475,254,.25f,MUTED,"CAPAS DEMO");
 game_card(18,"FORTNITE","DEMO VISUAL",CYAN);
 game_card(174,"STUMBLE GUYS","DEMO VISUAL",AMBER);
 game_card(330,"FORZA","DEMO VISUAL",GREEN);
 game_card(486,"BIBLIOTECA","EM BREVE",CYAN);
 box(18,400,604,34,PANEL);
 label(28,410,.28f,MUTED,"D-PAD: NAVEGAR   X: ABRIR   O: VOLTAR");
 label(414,410,.26f,CYAN,"R3 + START: MENU");
}
static void format_ipv4(char *out,const void *address){
 const unsigned char *b=(const unsigned char*)address;
 sprintf(out,"%u.%u.%u.%u",b[0],b[1],b[2],b[3]);
}
static void network_page(void){
 char s[80]; header("DIAGNOSTICO ETHERNET"); box(24,112,592,294,PANEL);
 label(44,132,.52f,WHITE,"DEV9 / SMAP / TCP-IP");
 label(44,178,.40f,MUTED,"Driver"); label(330,178,.40f,net_ok?GREEN:RED,net_ok?"INICIALIZADO":"FALHOU");
 label(44,216,.40f,MUTED,"Cabo / link"); label(330,216,.40f,link_ok?GREEN:AMBER,link_ok?"CONECTADO":"SEM LINK");
 label(44,254,.40f,MUTED,"DHCP"); label(330,254,.40f,dhcp_ok?GREEN:AMBER,dhcp_ok?"IP RECEBIDO":"AGUARDANDO");
 if(dhcp_ok){
  format_ipv4(s,&netinfo.ipaddr); label(44,302,.42f,WHITE,"IP:"); label(110,302,.42f,WHITE,s);
  format_ipv4(s,&netinfo.gw); label(44,340,.42f,WHITE,"GATEWAY:"); label(180,340,.42f,WHITE,s);
 }else{sprintf(s,"CODIGO DE INICIALIZACAO: %d",net_error);label(44,302,.38f,MUTED,s);label(44,340,.34f,MUTED,"Use cabo LAN e DHCP ativo no roteador.");}
 label(44,380,.32f,CYAN,"OPL e a rede do aplicativo sao camadas separadas.");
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
 header("XBOX CLOUD"); box(24,112,592,294,PANEL);
 label(44,142,.58f,WHITE,"XBOX CLOUD");
 label(44,202,.42f,AMBER,"STREAMING: PROVA DE CONCEITO PENDENTE");
 label(44,252,.38f,MUTED,"Esta build entrega somente a base nativa do PS2.");
 label(44,286,.38f,MUTED,"Login Xbox, catalogo e streaming ainda nao estao implementados.");
 label(44,344,.38f,WHITE,"Etapas: identidade oficial, catalogo e viabilidade de video.");
 label(28,442,.38f,MUTED,"O: VOLTAR");
}
static void render(void){
 gsKit_clear(gs,BLACK);
 if(page==0)home(); else if(page==1)cloud_page(); else if(page==2)network_page(); else if(page==3)controls_page(); else if(page==5)quick_page(); else about_page();
 gsKit_queue_exec(gs); gsKit_sync_flip(gs); gsKit_TexManager_nextFrame(gs);
}
int main(int argc,char **argv){
 int previous=0,state,pressed,combo,combo_previous; (void)argc;(void)argv;
 net_error=start_network(); graphics_init();
 if(padInit(0)==1 && padPortOpen(0,0,pad_buffer)!=0)pad_ok=1;
 render();
 for(;;){
  if(pad_ok){
   state=padGetState(0,0);
   if(state==PAD_STATE_STABLE && padRead(0,0,&pad)){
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
     if((pressed&PAD_UP)&&!(previous&PAD_UP))selected=(selected+3)%4;
     if((pressed&PAD_DOWN)&&!(previous&PAD_DOWN))selected=(selected+1)%4;
     if((pressed&PAD_CROSS)&&!(previous&PAD_CROSS))page=selected+1;
    }else if((pressed&PAD_CIRCLE)&&!(previous&PAD_CIRCLE))page=0;
    previous=pressed; render();
   }else if(state!=PAD_STATE_STABLE){pad_ok=0;render();}
  }
  usleep(16000);
 }
 return 0;
}
