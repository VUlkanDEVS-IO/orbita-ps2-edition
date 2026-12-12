#include <sifrpc.h>
#include <debug.h>
#include <unistd.h>

int main(int argc, char *argv[])
{
    (void)argc;
    (void)argv;

    sceSifInitRpc(0);
    init_scr();
    scr_clear();

    scr_printf("\n");
    scr_printf("  ORBITA PS2 EDITION\n");
    scr_printf("  ------------------\n");
    scr_printf("\n");
    scr_printf("  Native PS2 bootstrap - Build 001\n");
    scr_printf("\n");
    scr_printf("  Platform: PlayStation 2 / MIPS R5900\n");
    scr_printf("  Launcher: OPL / uLaunchELF compatible ELF\n");
    scr_printf("\n");
    scr_printf("  Ethernet: NOT INITIALIZED\n");
    scr_printf("  Streaming: NOT IMPLEMENTED\n");
    scr_printf("\n");
    scr_printf("  This is an early development build.\n");
    scr_printf("  No cloud session can be started yet.\n");
    scr_printf("\n");
    scr_printf("  Press reset on the console to exit.\n");

    for (;;) {
        sleep(1);
    }

    return 0;
}
