/*
 * ORBITA GS-only video diagnostic.
 * No IOP, USB, storage, network, audio, or controller initialization.
 * All labels use the same readable font scale to avoid the tiny subtitle
 * from the previous diagnostic being mistaken for a failed video test.
 */
#include <unistd.h>
#include <gsKit.h>
#include <dmaKit.h>
#include <gsToolkit.h>

static GSGLOBAL *gs;
static GSFONTM *font;

#define BG    GS_SETREG_RGBAQ(4, 9, 20, 0x80, 0)
#define WHITE GS_SETREG_RGBAQ(245, 248, 255, 0x80, 0)
#define CYAN  GS_SETREG_RGBAQ(0, 205, 255, 0x80, 0)
#define PANEL GS_SETREG_RGBAQ(13, 25, 47, 0x80, 0)

static void text(float x, float y, const char *value, u64 color)
{
    gsKit_fontm_print_scaled(gs, font, x, y, 2, 0.82f, color, value);
}

int main(void)
{
    gs = gsKit_init_global();
    if (!gs) for (;;) usleep(100000);

    font = gsKit_init_fontm();
    if (!font) for (;;) usleep(100000);

    dmaKit_init(D_CTRL_RELE_OFF, D_CTRL_MFD_OFF, D_CTRL_STS_UNSPEC,
                D_CTRL_STD_OFF, D_CTRL_RCYC_8, 1 << DMA_CHANNEL_GIF);
    dmaKit_chan_init(DMA_CHANNEL_GIF);

    gs->PrimAlphaEnable = GS_SETTING_ON;
    gsKit_init_screen(gs);
    gsKit_fontm_upload(gs, font);
    font->Spacing = 1.0f;
    gsKit_mode_switch(gs, GS_ONESHOT);

    for (;;) {
        gsKit_clear(gs, BG);
        gsKit_prim_sprite(gs, 24.0f, 24.0f, 616.0f, 72.0f, 1, PANEL);
        gsKit_prim_sprite(gs, 24.0f, 82.0f, 616.0f, 87.0f, 1, CYAN);
        gsKit_prim_sprite(gs, 24.0f, 112.0f, 616.0f, 400.0f, 1, PANEL);

        text(218.0f, 34.0f, "ORBITA", WHITE);
        text(150.0f, 145.0f, "PS2 VIDEO TEST", CYAN);
        text(150.0f, 215.0f, "GRAPHICS: ACTIVE", WHITE);
        text(150.0f, 285.0f, "GS DISPLAY RUNNING", WHITE);
        text(150.0f, 355.0f, "BUILD 296 - VIDEO ONLY", CYAN);

        gsKit_queue_exec(gs);
        gsKit_sync_flip(gs);
        gsKit_TexManager_nextFrame(gs);
        usleep(16000);
    }
    return 0;
}
