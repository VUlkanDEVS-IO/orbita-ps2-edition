/*
 * DARKZ PS2 presentation backend.
 * Layout model adapted from Orbita XUI (GPL-3.0); GSKit renderer written for PS2.
 * Upstream credit: Sergio Lima / sergiolimasks — https://github.com/Ruanzinh/orbita
 */
#include "xui_ps2.h"
#include "game_art.h"

#include <string.h>

#define RGB(r,g,b) GS_SETREG_RGBAQ((r),(g),(b),0x80,0)
#define BG       RGB(27,28,30)
#define HEADER   RGB(20,22,25)
#define PANEL    RGB(45,48,53)
#define PANEL2   RGB(37,40,45)
#define WHITE    RGB(255,255,255)
#define DIM      RGB(182,185,191)
#define FAINT    RGB(120,124,132)
#define BLUE     RGB(56,182,255)
#define ORANGE   RGB(255,107,61)
#define GREEN    RGB(72,190,120)
#define SELECT   RGB(56,182,255)

static GSTEXTURE cover_tex[DARKZ_ART_COUNT];
static GSTEXTURE hero_tex[DARKZ_ART_COUNT];
static int textures_ready;

static void rect(GSGLOBAL *gs, float x, float y, float w, float h, u64 color) {
    gsKit_prim_sprite(gs, x, y, x+w, y+h, 1, color);
}

static void text(GSGLOBAL *gs, GSFONTM *font, float x, float y,
                 float scale, u64 color, const char *value) {
    gsKit_fontm_print_scaled(gs, font, x, y, 2, scale, color, value);
}

static void upload_texture(GSGLOBAL *gs, GSTEXTURE *tex, const uint16_t *pixels,
                           int width, int height) {
    memset(tex, 0, sizeof(*tex));
    tex->Width = width;
    tex->Height = height;
    tex->PSM = GS_PSM_CT16;
    tex->Mem = (void *)pixels;
    tex->Vram = gsKit_vram_alloc(gs,
        gsKit_texture_size(width, height, GS_PSM_CT16), GSKIT_ALLOC_USERBUFFER);
    tex->Filter = GS_FILTER_LINEAR;
    if (tex->Vram != GSKIT_ALLOC_ERROR)
        gsKit_texture_upload(gs, tex);
}

static void draw_texture(GSGLOBAL *gs, GSTEXTURE *tex, float x, float y,
                         float w, float h) {
    if (tex->Vram == GSKIT_ALLOC_ERROR || tex->Vram == 0) return;
    gsKit_prim_sprite_texture(gs, tex,
        x, y, 0, 0,
        x+w, y+h, (float)tex->Width, (float)tex->Height,
        0, 0x80808080);
}

void darkz_xui_init(GSGLOBAL *gs) {
    int i;
    if (textures_ready) return;
    for (i=0; i<DARKZ_ART_COUNT; ++i) {
        upload_texture(gs, &cover_tex[i], darkz_cover_pixels[i],
                       DARKZ_COVER_W, DARKZ_COVER_H);
        upload_texture(gs, &hero_tex[i], darkz_hero_pixels[i],
                       DARKZ_HERO_W, DARKZ_HERO_H);
    }
    textures_ready = 1;
}

void darkz_xui_home(GSGLOBAL *gs, GSFONTM *font, int selected, int network_ready) {
    static const int card_x[DARKZ_ART_COUNT] = { 24, 176, 328, 480 };
    int i, sel;
    char status[40];

    if (selected < 0) selected = 0;
    if (selected >= DARKZ_ART_COUNT) selected = DARKZ_ART_COUNT-1;
    sel = selected;

    rect(gs, 0, 0, 640, 448, BG);

    /* Orbita-style navigation header and account/network state. */
    rect(gs, 0, 0, 640, 56, HEADER);
    rect(gs, 0, 54, 640, 2, BLUE);
    text(gs,font,22,11,.78f,WHITE,"orbita");
    text(gs,font,116,18,.34f,BLUE,"DARKZ  /  PLAYSTATION 2");
    text(gs,font,474,19,.30f,network_ready?GREEN:ORANGE,
         network_ready?"REDE CONECTADA":"SEM REDE");

    /* Hero: real game artwork, darkened by a native GSKit overlay. */
    rect(gs, 18, 70, 604, 145, PANEL);
    draw_texture(gs, &hero_tex[sel], 304, 72, 316, 141);
    rect(gs, 18, 70, 302, 145, PANEL2);
    rect(gs, 18, 70, 604, 2, BLUE);
    text(gs,font,34,85,.30f,BLUE,"DESTAQUE  /  BIBLIOTECA");
    text(gs,font,34,112,.68f,WHITE,darkz_art_titles[sel]);
    text(gs,font,34,145,.34f,DIM,"Jogue por streaming quando a sessao estiver disponivel.");
    text(gs,font,34,169,.29f,FAINT,"DARKZ PS2 EDITION  -  UI ADAPTADA DO ORBITA XUI");

    text(gs,font,22,231,.42f,WHITE,"CONTINUE JOGANDO");
    text(gs,font,430,235,.27f,FAINT,"BIBLIOTECA  /  4 TITULOS");

    /* Horizontal cover row with enlarged active focus, mirroring XUI rows. */
    for (i=0; i<DARKZ_ART_COUNT; ++i) {
        float x = (float)card_x[i];
        float y = (i==sel) ? 258.0f : 270.0f;
        float w = (i==sel) ? 112.0f : 88.0f;
        float h = (i==sel) ? 150.0f : 118.0f;
        if (i==sel) {
            rect(gs,x-4,y-4,w+8,h+8,SELECT);
            rect(gs,x-2,y-2,w+4,h+4,HEADER);
        } else {
            rect(gs,x-2,y-2,w+4,h+4,PANEL);
        }
        draw_texture(gs,&cover_tex[i],x,y,w,h);
        text(gs,font,x, (i==sel)?414.0f:397.0f, .31f,
             (i==sel)?WHITE:DIM,darkz_art_titles[i]);
    }

    rect(gs,18,432,604,1,PANEL);
    text(gs,font,22,436,.24f,FAINT,"D-PAD: NAVEGAR    X: ABRIR    O: VOLTAR");
    text(gs,font,468,436,.24f,BLUE,"R3 + START: MENU");
    (void)status;
}
