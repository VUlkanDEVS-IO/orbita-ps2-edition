#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sifrpc.h>
#include <kernel.h>
#include <iopcontrol.h>
#include <loadfile.h>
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
#include "orbita_input.h"
#include "orbita/orbita_login_task.h"
#include "orbita/catalog/xc_catalog.h"
#include "orbita/orbita_session_task.h"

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
static int iop_ready=0, network_attempted=0;
static char dns_ip[20];
static int page=0, selected=0, quick_selected=0, quick_return_page=0;
static int catalog_initialized=0, catalog_worker_started=0, cloud_selected=0;
static orbita_login_status_t login_status;
static orbita_session_status_t session_status;
static xcc_rows_t cloud_rows;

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

static int prepare_iop(void){
 /*
  * OPL launched this ELF from mass: USB storage. Preserve its resident IOP
  * and USB mass-storage modules exactly as OPL left them.
  *
  * This diagnostic build does not load IRX modules or use persistent storage,
  * so do not initialize the IOP heap, loadfile service, or LMB patches here.
  * Those operations are unnecessary for the graphics/controller test and
  * could disturb OPL's resident environment on some console/OPL combinations.
  */
 sceSifInitRpc(0);
 iop_ready=1;
 return 0;
}
static int start_network(void){
 struct ip4_addr ip,mask,gw; int r,i;
 if(!iop_ready)return -8;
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
static int ensure_network(void){
 if(!network_attempted){network_attempted=1;net_error=start_network();}
 return net_error;
}
static void sound_init(void){
 int r;
 r=SifExecModuleBuffer(LIBSD_irx,size_LIBSD_irx,0,NULL,NULL);
 if(r<0)return;
 r=SifExecModuleBuffer(PS2SND_irx,size_PS2SND_irx,0,NULL,NULL);
 if(r<0)return;
 if(sceSdInit(0)>=0)sound_ok=1;
}
/*
 * A 2D dashboard does not need a Z buffer. Use the same compact CT16
 * framebuffer profile used by the TempGBA-PS2 port, leaving more GS VRAM
 * available for embedded artwork and avoiding an unused depth allocation.
 */
static void graphics_clear_both_buffers(void){
 int i;
 for(i=0;i<2;i++){
  gsKit_clear(gs,BLACK);
  gsKit_queue_exec(gs);
  gsKit_sync_flip(gs);
 }
}

/* Initialize a clean, deterministic GS state after being launched by OPL. */
static void graphics_init(void){
 gs=gsKit_init_global(); font=gsKit_init_fontm();
 if(!gs || !font) for(;;) usleep(100000);
 dmaKit_init(D_CTRL_RELE_OFF,D_CTRL_MFD_OFF,D_CTRL_STS_UNSPEC,D_CTRL_STD_OFF,D_CTRL_RCYC_8,1<<DMA_CHANNEL_GIF);
 dmaKit_chan_init(DMA_CHANNEL_GIF);

 /* Orbita is a 2D UI: no depth buffer is needed. */
 gs->PSM=GS_PSM_CT16;
 gs->PSMZ=GS_PSMZ_16;
 gs->DoubleBuffering=GS_SETTING_ON;
 gs->ZBuffering=GS_SETTING_OFF;
 gs->PrimAlphaEnable=GS_SETTING_ON;

 gsKit_init_screen(gs);
 gsKit_mode_switch(gs,GS_ONESHOT);
 gsKit_fontm_upload(gs,font);
 font->Spacing=0.92f;
 darkz_xui_init(gs);

 /* OPL may leave old contents in the inactive GS framebuffer.
  * Match TempGBA-PS2's startup procedure: clear, flip, then clear again. */
 graphics_clear_both_buffers();
}
static void box(float x,float y,float w,float h,u64 c){gsKit_prim_sprite(gs,x,y,x+w,y+h,1,c);}
static void label(float x,float y,float s,u64 c,const char *v){gsKit_fontm_print_scaled(gs,font,x,y,2,s,c,v);}
static void header(const char *v){
 box(0,0,640,58,BLACK); box(0,56,640,3,CYAN);
 label(22,14,.72f,WHITE,"ORBITA"); label(122,18,.42f,CYAN,"PS2 CLOUD CLIENT");
 label(490,18,.36f,MUTED,"PS2 EDITION"); label(24,72,.48f,WHITE,v);
}
static void home(void){
 darkz_xui_home(gs,font,selected,dns_ok);
}
static void format_ipv4(char *out,const void *address){
 const unsigned char *b=(const unsigned char*)address;
 sprintf(out,"%u.%u.%u.%u",b[0],b[1],b[2],b[3]);
}
static void network_page(void){
 char s[80]; (void)ensure_network(); header("DIAGNOSTICO ETHERNET"); box(24,112,592,294,PANEL);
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
 label(44,396,.30f,dns_ok?GREEN:AMBER,dns_ok?"INTERNET: DNS OK":"INTERNET: SEM DNS");
 label(44,414,.28f,CYAN,"PS2 conectado diretamente ao roteador por Ethernet.");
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
 const char *items[4]={"LOGIN / CATALOGO XBOX","REDE ETHERNET","CONTROLE","SOBRE ORBITA"};
 int i; header("MENU RAPIDO ORBITA");
 box(24,112,592,294,PANEL);
 label(44,138,.58f,WHITE,"ORBITA QUICK MENU");
 for(i=0;i<4;i++){
  if(i==quick_selected)box(38,180+i*48,552,40,BLUE);
  label(54,188+i*48,.40f,i==quick_selected?CYAN:WHITE,items[i]);
 }
 label(44,390,.32f,MUTED,"D-PAD: NAVEGAR   X: ABRIR   O: FECHAR");
 label(44,420,.30f,AMBER,"Atalho global: R3 + START");
}
static void about_page(void){
 header("SOBRE"); box(24,112,592,294,PANEL);
 label(44,138,.58f,WHITE,"ORBITA PS2 EDITION");
 label(44,194,.42f,CYAN,"NATIVE PLAYSTATION 2 PORT");
 label(44,244,.38f,MUTED,"Port nativo PS2SDK do cliente Orbita Xbox Cloud.");
 label(44,286,.38f,WHITE,"Orbita original: Sergio Lima / sergiolimasks");
 label(44,324,.36f,CYAN,"github.com/VUlkanDEVS-IO/orbita-ps2-edition");
 label(44,370,.34f,AMBER,"Login, catalogo e streaming estao em porte.");
 label(28,442,.38f,MUTED,"O: VOLTAR");
}
static void cloud_page(void){
 header("DETALHES DO JOGO");
 box(24,112,592,294,PANEL);
 label(44,138,.36f,CYAN,"JOGO SELECIONADO");
 label(44,174,.62f,WHITE,darkz_art_titles[selected]);
 label(44,232,.42f,AMBER,"ORBITA STREAM: MODULO EM PORTE");
 label(44,278,.36f,MUTED,"Arte incorporada no ELF para teste da interface PS2.");
 label(44,312,.36f,MUTED,"Login Microsoft, catalogo real e transporte de video");
 label(44,340,.36f,MUTED,"estao sendo adaptados para PS2SDK/MIPS.");
 label(28,442,.38f,MUTED,"O: VOLTAR");
}

static void login_page(void){
 int i,n=0; const xcc_item_t *items=NULL;
 orbita_login_snapshot(&login_status);
 header("CONTA MICROSOFT / CATALOGO");
 box(24,108,592,300,PANEL);
 label(42,126,.40f,CYAN,"LOGIN OFICIAL MICROSOFT - DEVICE CODE");
 label(42,158,.36f,WHITE,login_status.status[0]?login_status.status:"Aguardando inicio do login.");
 if(login_status.uri[0]){
  label(42,202,.42f,AMBER,login_status.uri);
  label(42,244,.34f,MUTED,"DIGITE ESTE CODIGO NO CELULAR:");
  label(42,270,.72f,WHITE,login_status.code);
 }
 if(login_status.error[0])label(42,310,.32f,RED,login_status.error);
 if(login_status.done && login_status.result==0){
  label(42,310,.38f,GREEN,"CATALOGO REAL DA CONTA");
  if(xcc_rows_copy(&cloud_rows) || cloud_rows.seq){n=cloud_rows.row[XCC_ROW_ALL].n;items=cloud_rows.row[XCC_ROW_ALL].items;}
  if(n>0 && items){
   for(i=0;i<5 && i<n;i++){int idx=(cloud_selected+i)%n;if(i==0)box(38,340,560,25,BLUE);label(48,344+i*20,.28f,i==0?CYAN:WHITE,items[idx].name[0]?items[idx].name:items[idx].id);}
   label(42,424,.26f,MUTED,"CATALOGO CARREGADO | SESSAO DE JOGO: PROXIMA ETAPA");
  }else label(42,352,.32f,MUTED,"Catalogo autenticado; carregando fileiras e capas...");
 }else if(login_status.running){label(42,352,.30f,MUTED,"Aguarde. O login esta sendo executado no proprio PS2.");}
 else if(!login_status.done){label(42,352,.30f,MUTED,"Pressione X para iniciar o login.");}
 else{label(42,352,.30f,MUTED,"Pressione X para tentar novamente.");}
 label(28,442,.34f,MUTED,"O: VOLTAR");
}


static void session_page(void){
 orbita_session_snapshot(&session_status);
 header("SESSAO XBOX CLOUD");
 box(24,108,592,300,PANEL);
 label(42,132,.44f,CYAN,"JOGO SELECIONADO");
 label(42,170,.56f,WHITE,session_status.game[0]?session_status.game:"xCloud");
 label(42,220,.40f,AMBER,session_status.state);
 label(42,258,.32f,MUTED,session_status.message);
 if(session_status.error[0])label(42,310,.30f,RED,session_status.error);
 if(session_status.done && session_status.result==0)
  label(42,360,.30f,GREEN,"SESSAO ENCERRADA");
 else if(!strcmp(session_status.state,"WEBRTC"))
  label(42,360,.30f,AMBER,"SINALIZACAO PRONTA; VIDEO/WEBRTC AINDA EM PORTE");
 label(28,442,.34f,MUTED,"O: CANCELAR / VOLTAR");
}

static void render(void){
 gsKit_clear(gs,BLACK);
 if(page==0)home(); else if(page==1)cloud_page(); else if(page==2)network_page(); else if(page==3)controls_page(); else if(page==4)login_page(); else if(page==5)quick_page(); else if(page==7)session_page(); else about_page();
 gsKit_queue_exec(gs); gsKit_sync_flip(gs); gsKit_TexManager_nextFrame(gs);
}
int main(int argc,char **argv){
 int previous=0,state,pressed,combo; static int combo_previous=0; (void)argc;(void)argv;
 net_error=-8; (void)prepare_iop(); graphics_init();
 /* Build #291: dashboard + DualShock 2; network remains lazy and OPL USB state is preserved. */
 if(padInit(0)==1 && padPortOpen(0,0,pad_buffer)!=0)pad_ok=1;
 render();
 for(;;){
  if(pad_ok){
   state=padGetState(0,0);
   if(state==PAD_STATE_STABLE && padRead(0,0,&pad)){
    /* PS2SDK DualShock 2 sample -> Orbita's native xCloud GamepadFrame. */
    (void)orbita_input_update(&orbita_input,&pad,16.6666667);
    orbita_session_set_pad(&pad);
    pressed=(unsigned short)(~pad.btns);
    combo=((pressed&PAD_R3)!=0 && (pressed&PAD_START)!=0);
    if(combo && !combo_previous){
     if(page==5)page=quick_return_page;
     else{quick_return_page=page;page=5;}
    }else if(page==5){
     if((pressed&PAD_UP)&&!(previous&PAD_UP))quick_selected=(quick_selected+3)%4;
     if((pressed&PAD_DOWN)&&!(previous&PAD_DOWN))quick_selected=(quick_selected+1)%4;
     if((pressed&PAD_CROSS)&&!(previous&PAD_CROSS)){
       if(quick_selected==0){orbita_login_snapshot(&login_status);if(!login_status.done){(void)ensure_network();orbita_login_start();}page=4;}
       else if(quick_selected==1)page=2;else if(quick_selected==2)page=3;else page=6;
      }
     if((pressed&PAD_CIRCLE)&&!(previous&PAD_CIRCLE))page=quick_return_page;
    }else if(page==0){
     if((pressed&PAD_LEFT)&&!(previous&PAD_LEFT))selected=(selected+3)%4;
     if((pressed&PAD_RIGHT)&&!(previous&PAD_RIGHT))selected=(selected+1)%4;
     if((pressed&PAD_CROSS)&&!(previous&PAD_CROSS)){page=3;}
    }else if(page==4 && login_status.done && login_status.result==0){
      int n=cloud_rows.row[XCC_ROW_ALL].n;
      if((pressed&PAD_UP)&&!(previous&PAD_UP)&&n>0)cloud_selected=(cloud_selected+n-1)%n;
      if((pressed&PAD_DOWN)&&!(previous&PAD_DOWN)&&n>0)cloud_selected=(cloud_selected+1)%n;
      if((pressed&PAD_CROSS)&&!(previous&PAD_CROSS)){
       int ng=0;const xa_title_t *games=orbita_login_games(&ng);
       if(games && cloud_selected<ng && orbita_session_start(games[cloud_selected].id,games[cloud_selected].name)==0)page=7;
      }
     }else if(page==4){
     if((pressed&PAD_CROSS)&&!(previous&PAD_CROSS)&&!login_status.running){(void)ensure_network();orbita_login_start();}
     if((pressed&PAD_CIRCLE)&&!(previous&PAD_CIRCLE))page=0;
    }else if(page==7){
     if((pressed&PAD_CIRCLE)&&!(previous&PAD_CIRCLE)){orbita_session_cancel();page=4;}
    }else if((pressed&PAD_CIRCLE)&&!(previous&PAD_CIRCLE))page=0;
    previous=pressed; render();
   }else if(state!=PAD_STATE_STABLE){pad_ok=0;render();}
  }
  usleep(16000);
 }
 return 0;
}
