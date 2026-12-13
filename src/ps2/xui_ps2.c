/*
 * Orbita PS2 dashboard renderer.
 * Visual direction: Orbita cloud dashboard layout, adapted to GSKit/PS2.
 * Orbita XUI hierarchy credited to Sergio Lima / sergiolimasks (GPL-3.0).
 */
#include "xui_ps2.h"
#include "game_art.h"
#include <string.h>
#include <stdlib.h>
#include <malloc.h>
#define RGB(r,g,b) GS_SETREG_RGBAQ((r),(g),(b),0x80,0)
#define BG RGB(15,18,24)
#define HEADER RGB(20,23,30)
#define TILE RGB(34,39,49)
#define TILE2 RGB(43,49,61)
#define WHITE RGB(248,249,252)
#define DIM RGB(174,181,194)
#define FAINT RGB(117,127,145)
#define GREEN RGB(16,124,16)
#define GREEN2 RGB(31,158,54)
#define LINE RGB(57,65,79)
static GSTEXTURE cover_tex[DARKZ_ART_COUNT], hero_tex[DARKZ_ART_COUNT];
static int textures_ready;
static void rect(GSGLOBAL *gs,float x,float y,float w,float h,u64 c){gsKit_prim_sprite(gs,x,y,x+w,y+h,1,c);}
static void text(GSGLOBAL *gs,GSFONTM *f,float x,float y,float s,u64 c,const char *v){gsKit_fontm_print_scaled(gs,f,x,y,2,s,c,v);}
/*
 * gsKit's texture path submits Texture->Mem as a DMA REF source. Keep the
 * embedded const arrays in ROM/read-only data, but stage each upload through
 * 128-byte-aligned EE RAM as done by gsKit's own loaders.
 */
static void upload(GSGLOBAL *gs,GSTEXTURE *t,const uint16_t *p,int w,int h){
 size_t bytes=gsKit_texture_size_ee(w,h,GS_PSM_CT16);
 uint16_t *aligned;

 memset(t,0,sizeof(*t));
 t->Width=w;t->Height=h;t->PSM=GS_PSM_CT16;
 t->Filter=GS_FILTER_LINEAR;
 t->Vram=gsKit_vram_alloc(gs,gsKit_texture_size(w,h,GS_PSM_CT16),GSKIT_ALLOC_USERBUFFER);
 if(t->Vram==GSKIT_ALLOC_ERROR){t->Mem=NULL;return;}

 aligned=(uint16_t*)memalign(128,bytes);
 if(!aligned){t->Vram=GSKIT_ALLOC_ERROR;t->Mem=NULL;return;}

 memcpy(aligned,p,bytes);
 t->Mem=aligned;
 gsKit_texture_upload(gs,t);
 /* gsKit_texture_send waits for GIF DMA to finish before returning. */
 dmaKit_wait_fast();
 free(aligned);
 t->Mem=NULL;
}
static void image(GSGLOBAL *gs,GSTEXTURE *t,float x,float y,float w,float h){
 if(t->Vram==GSKIT_ALLOC_ERROR||t->Vram==0)return;
 gsKit_prim_sprite_texture(gs,t,x,y,0,0,x+w,y+h,(float)t->Width,(float)t->Height,0,0x80808080);
}
void darkz_xui_init(GSGLOBAL *gs){
 int i;if(textures_ready)return;
 for(i=0;i<DARKZ_ART_COUNT;i++){upload(gs,&cover_tex[i],darkz_cover_pixels[i],DARKZ_COVER_W,DARKZ_COVER_H);upload(gs,&hero_tex[i],darkz_hero_pixels[i],DARKZ_HERO_W,DARKZ_HERO_H);}
 textures_ready=1;
}
/* 640x448 Orbita-inspired home: hero, pinned shortcuts, recent games, profile and social strip. */
void darkz_xui_home(GSGLOBAL *gs,GSFONTM *font,int selected,int network_ready){
 static const int tx[4]={24,174,324,474};int i,sel;
 if(selected<0)selected=0;if(selected>=DARKZ_ART_COUNT)selected=DARKZ_ART_COUNT-1;sel=selected;
 rect(gs,0,0,640,448,BG);
 /* Navigation and signed-in profile area. */
 rect(gs,0,0,640,48,HEADER);
 text(gs,font,22,11,.62f,GREEN2,"ORBITA");
 text(gs,font,112,15,.34f,WHITE,"HOME");text(gs,font,170,15,.34f,DIM,"CLOUD");
 text(gs,font,238,15,.34f,DIM,"JOGOS");text(gs,font,300,15,.34f,DIM,"SOCIAL");
 rect(gs,420,13,1,23,LINE);rect(gs,440,12,24,24,GREEN);
 text(gs,font,447,17,.27f,WHITE,"O");text(gs,font,472,17,.29f,WHITE,"ENZOLAS140");
 rect(gs,588,16,8,8,network_ready?GREEN2:RGB(220,160,50));
 /* Featured content: artwork is embedded in the actual PS2 ELF. */
 rect(gs,18,59,604,153,TILE);image(gs,&hero_tex[sel],326,61,294,149);
 rect(gs,18,59,310,153,TILE);rect(gs,18,59,4,153,GREEN2);
 text(gs,font,36,76,.27f,GREEN2,"DESTAQUE ORBITA");
 text(gs,font,36,105,.64f,WHITE,darkz_art_titles[sel]);
 text(gs,font,36,137,.31f,DIM,"Pronto para jogar");
 rect(gs,36,166,112,29,GREEN);text(gs,font,53,174,.31f,WHITE,"JOGAR");
 rect(gs,156,166,120,29,TILE2);text(gs,font,170,174,.29f,WHITE,"MAIS INFO");
 /* Pinned Series-style shortcuts. */
 text(gs,font,22,225,.34f,WHITE,"ACESSO RAPIDO");
 rect(gs,22,242,140,42,GREEN);text(gs,font,36,256,.32f,WHITE,"CLOUD PLAY");
 rect(gs,170,242,140,42,TILE2);text(gs,font,184,256,.32f,WHITE,"BIBLIOTECA");
 rect(gs,318,242,140,42,TILE2);text(gs,font,332,256,.32f,WHITE,"AMIGOS");
 rect(gs,466,242,152,42,TILE2);text(gs,font,480,256,.32f,WHITE,"CONFIGURACOES");
 /* Recent game tiles, enlarged green focus frame. */
 text(gs,font,22,302,.34f,WHITE,"RECENTES");
 for(i=0;i<DARKZ_ART_COUNT;i++){
  float x=(float)tx[i],y=(i==sel)?320.0f:326.0f;
  float w=(i==sel)?140.0f:132.0f,h=(i==sel)?91.0f:82.0f;
  rect(gs,x-2,y-2,w+4,h+4,(i==sel)?GREEN2:LINE);rect(gs,x,y,w,h,TILE);
  image(gs,&cover_tex[i],x+2,y+2,w-4,h-4);
 }
 /* Social status is visual only in this phase; chat/invites come in network phase. */
 rect(gs,18,421,604,1,LINE);rect(gs,22,429,7,7,network_ready?GREEN2:FAINT);
 text(gs,font,36,426,.25f,DIM,network_ready?"ORBITA  |  ETHERNET CONECTADA":"ORBITA  |  CONECTE A REDE");
 text(gs,font,270,426,.24f,FAINT,"A: ABRIR   B: VOLTAR   GUIA: MENU");
}
