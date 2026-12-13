/*
 * ORBITA minimal GS video test.
 * No IOP reset, no USB access, no networking, no storage, no controller.
 * Draws a single ORBITA label and keeps the frame displayed.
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
        gsKit_prim_sprite(gs, 0.0f, 0.0f, 640.0f, 8.0f, 1, CYAN);
        gsKit_fontm_print_scaled(gs, font, 220.0f, 205.0f, 2, 1.25f, WHITE, "ORBITA");
        gsKit_fontm_print_scaled(gs, font, 205.0f, 245.0f, 2, 0.38f, CYAN, "PS2 VIDEO TEST");
        gsKit_queue_exec(gs);
        gsKit_sync_flip(gs);
        gsKit_TexManager_nextFrame(gs);
        usleep(16000);
    }
    return 0;
}
