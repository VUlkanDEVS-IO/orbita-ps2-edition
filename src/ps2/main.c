#include <sifrpc.h>
#include <debug.h>
#include <libpad.h>
#include <unistd.h>
#include <string.h>

static unsigned char pad_buffer[256] __attribute__((aligned(64)));
static struct padButtonStatus pad;

static const char *items[] = {
    "Iniciar sessao na nuvem",
    "Diagnostico de controle",
    "Rede Ethernet",
    "Sobre o projeto"
};

static void draw_menu(int selected, int pad_ready)
{
    int i;

    scr_clear();
    scr_printf("\n");
    scr_printf("  ORBITA PS2 EDITION  |  BUILD 002\n");
    scr_printf("  ================================\n\n");
    scr_printf("  PORT NATIVO PARA PLAYSTATION 2\n\n");

    for (i = 0; i < 4; ++i) {
        scr_printf("  %s %s\n", i == selected ? ">" : " ", items[i]);
    }

    scr_printf("\n  CONTROLE: %s\n", pad_ready ? "CONECTADO" : "NAO DETECTADO");
    scr_printf("  X: selecionar    O: voltar\n");
    scr_printf("  Ethernet: ainda nao inicializada\n");
    scr_printf("  Streaming: ainda nao implementado\n");
    scr_printf("\n  Creditos Orbita original: Sergio Lima\n");
}

int main(int argc, char *argv[])
{
    int selected = 0;
    int pad_ready = 0;
    int previous = 0;
    int state;

    (void)argc;
    (void)argv;

    sceSifInitRpc(0);
    init_scr();

    if (padInit(0) == 1) {
        if (padPortOpen(0, 0, pad_buffer) != 0) {
            pad_ready = 1;
        }
    }

    draw_menu(selected, pad_ready);

    for (;;) {
        if (pad_ready) {
            state = padGetState(0, 0);
            if (state == PAD_STATE_STABLE && padRead(0, 0, &pad)) {
                int pressed = (unsigned short)(~pad.btns);

                if ((pressed & PAD_UP) && !(previous & PAD_UP)) {
                    selected = (selected + 3) % 4;
                    draw_menu(selected, pad_ready);
                }
                if ((pressed & PAD_DOWN) && !(previous & PAD_DOWN)) {
                    selected = (selected + 1) % 4;
                    draw_menu(selected, pad_ready);
                }
                if ((pressed & PAD_CROSS) && !(previous & PAD_CROSS)) {
                    scr_clear();
                    if (selected == 0) {
                        scr_printf("\n  SESSAO NA NUVEM\n\n");
                        scr_printf("  Ainda indisponivel nesta build.\n");
                        scr_printf("  O cliente de streaming ainda precisa\n");
                        scr_printf("  de gateway, rede e decodificacao.\n");
                    } else if (selected == 1) {
                        scr_printf("\n  DIAGNOSTICO DO CONTROLE\n\n");
                        scr_printf("  Estado libpad: %d\n", state);
                        scr_printf("  Botoes: 0x%04X\n", pad.btns);
                        scr_printf("  Analogo esquerdo: %u / %u\n", pad.ljoy_h, pad.ljoy_v);
                        scr_printf("  Analogo direito: %u / %u\n", pad.rjoy_h, pad.rjoy_v);
                    } else if (selected == 2) {
                        scr_printf("\n  REDE ETHERNET\n\n");
                        scr_printf("  Adaptador: nao inicializado\n");
                        scr_printf("  DHCP: pendente\n");
                        scr_printf("  Gateway: pendente\n");
                        scr_printf("\n  Esta tela nao afirma conectividade.\n");
                    } else {
                        scr_printf("\n  ORBITA PS2 EDITION\n\n");
                        scr_printf("  Build 002 - interface e controle\n");
                        scr_printf("  Projeto independente de portabilidade.\n");
                        scr_printf("  Orbita original: Sergio Lima\n");
                        scr_printf("  https://github.com/Ruanzinh/orbita\n");
                    }
                    scr_printf("\n  Pressione CIRCULO para voltar.\n");
                    for (;;) {
                        if (padGetState(0, 0) == PAD_STATE_STABLE &&
                            padRead(0, 0, &pad)) {
                            int now = (unsigned short)(~pad.btns);
                            if ((now & PAD_CIRCLE) && !(previous & PAD_CIRCLE)) {
                                previous = now;
                                break;
                            }
                            previous = now;
                        }
                        usleep(16000);
                    }
                    draw_menu(selected, pad_ready);
                }
                previous = pressed;
            } else if (state != PAD_STATE_STABLE) {
                pad_ready = 0;
                draw_menu(selected, pad_ready);
            }
        }
        usleep(16000);
    }

    return 0;
}
