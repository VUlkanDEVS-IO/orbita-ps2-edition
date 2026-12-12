#include <sifrpc.h>
#include <debug.h>
#include <libpad.h>
#include <kernel.h>
#include <iopcontrol.h>
#include <iopheap.h>
#include <loadfile.h>
#include <sbv_patches.h>
#include <netman.h>
#include <ps2ip.h>
#include <lwip/ip_addr.h>
#include <unistd.h>
#include <string.h>

extern unsigned char DEV9_irx[];
extern unsigned int size_DEV9_irx;
extern unsigned char NETMAN_irx[];
extern unsigned int size_NETMAN_irx;
extern unsigned char SMAP_irx[];
extern unsigned int size_SMAP_irx;

static unsigned char pad_buffer[256] __attribute__((aligned(64)));
static struct padButtonStatus pad;
static t_ip_info network_info;
static int network_initialized = 0;
static int network_link_up = 0;
static int network_dhcp_bound = 0;
static int network_error = 0;

static const char *items[] = {
    "Iniciar sessao na nuvem",
    "Diagnostico de controle",
    "Rede Ethernet",
    "Sobre o projeto"
};

static int network_start(void)
{
    struct ip4_addr ip, mask, gateway;
    int i;
    int result;

    sceSifInitRpc(0);
    while (!SifIopReset("", 0)) {}
    while (!SifIopSync()) {}

    sceSifInitRpc(0);
    SifLoadFileInit();
    SifInitIopHeap();
    sbv_patch_enable_lmb();

    result = SifExecModuleBuffer(DEV9_irx, size_DEV9_irx, 0, NULL, NULL);
    if (result < 0) return -1;

    result = SifExecModuleBuffer(NETMAN_irx, size_NETMAN_irx, 0, NULL, NULL);
    if (result < 0) return -2;

    result = SifExecModuleBuffer(SMAP_irx, size_SMAP_irx, 0, NULL, NULL);
    if (result < 0) return -3;

    if (NetManInit() != 0) return -4;

    ip4_addr_set_zero(&ip);
    ip4_addr_set_zero(&mask);
    ip4_addr_set_zero(&gateway);

    if (ps2ipInit(&ip, &mask, &gateway) != 0) return -5;

    memset(&network_info, 0, sizeof(network_info));
    if (ps2ip_getconfig("sm0", &network_info) < 0) return -6;

    network_info.dhcp_enabled = 1;
    if (ps2ip_setconfig(&network_info) != 0) return -7;

    network_initialized = 1;

    for (i = 0; i < 20; ++i) {
        network_link_up =
            (NetManIoctl(NETMAN_NETIF_IOCTL_GET_LINK_STATUS, NULL, 0, NULL, 0)
             == NETMAN_NETIF_ETH_LINK_STATE_UP);

        if (ps2ip_getconfig("sm0", &network_info) >= 0) {
            network_dhcp_bound =
                network_info.dhcp_enabled &&
                (network_info.dhcp_status == DHCP_STATE_BOUND);
        }

        if (network_link_up && network_dhcp_bound) break;
        usleep(500000);
    }

    return 0;
}

static void draw_network_status(void)
{
    int link_state = -1;

    scr_clear();
    scr_printf("\n  REDE ETHERNET - BUILD 003\n");
    scr_printf("  =========================\n\n");

    if (!network_initialized) {
        scr_printf("  Inicializacao: FALHOU (%d)\n", network_error);
        scr_printf("  Verifique o modelo e o adaptador Ethernet.\n");
        return;
    }

    link_state = NetManIoctl(NETMAN_NETIF_IOCTL_GET_LINK_STATUS, NULL, 0, NULL, 0);
    network_link_up = (link_state == NETMAN_NETIF_ETH_LINK_STATE_UP);

    if (ps2ip_getconfig("sm0", &network_info) >= 0) {
        network_dhcp_bound =
            network_info.dhcp_enabled &&
            (network_info.dhcp_status == DHCP_STATE_BOUND);
    }

    scr_printf("  Driver DEV9/SMAP: INICIALIZADO\n");
    scr_printf("  Pilha TCP/IP: INICIALIZADA\n");
    scr_printf("  Cabo/link: %s\n", network_link_up ? "CONECTADO" : "SEM LINK");
    scr_printf("  DHCP: %s\n", network_dhcp_bound ? "IP OBTIDO" : "AGUARDANDO / FALHOU");

    if (network_dhcp_bound) {
        scr_printf("\n  IP: %u.%u.%u.%u\n",
            ip4_addr1((struct ip4_addr *)&network_info.ipaddr),
            ip4_addr2((struct ip4_addr *)&network_info.ipaddr),
            ip4_addr3((struct ip4_addr *)&network_info.ipaddr),
            ip4_addr4((struct ip4_addr *)&network_info.ipaddr));
        scr_printf("  Mascara: %u.%u.%u.%u\n",
            ip4_addr1((struct ip4_addr *)&network_info.netmask),
            ip4_addr2((struct ip4_addr *)&network_info.netmask),
            ip4_addr3((struct ip4_addr *)&network_info.netmask),
            ip4_addr4((struct ip4_addr *)&network_info.netmask));
        scr_printf("  Gateway: %u.%u.%u.%u\n",
            ip4_addr1((struct ip4_addr *)&network_info.gw),
            ip4_addr2((struct ip4_addr *)&network_info.gw),
            ip4_addr3((struct ip4_addr *)&network_info.gw),
            ip4_addr4((struct ip4_addr *)&network_info.gw));
    } else {
        scr_printf("\n  Nenhum endereco DHCP confirmado.\n");
        scr_printf("  Confira cabo, roteador e DHCP.\n");
    }
}

static void draw_menu(int selected, int pad_ready)
{
    int i;

    scr_clear();
    scr_printf("\n");
    scr_printf("  ORBITA PS2 EDITION  |  BUILD 003\n");
    scr_printf("  =================================\n\n");
    scr_printf("  PORT NATIVO PARA PLAYSTATION 2\n\n");

    for (i = 0; i < 4; ++i) {
        scr_printf("  %s %s\n", i == selected ? ">" : " ", items[i]);
    }

    scr_printf("\n  CONTROLE: %s\n", pad_ready ? "CONECTADO" : "NAO DETECTADO");
    scr_printf("  ETHERNET: %s\n", network_initialized ?
        (network_link_up ? "LINK ATIVO" : "DRIVER PRONTO / SEM LINK") : "NAO INICIALIZADA");
    scr_printf("  DHCP: %s\n", network_dhcp_bound ? "IP OBTIDO" : "PENDENTE");
    scr_printf("\n  X: selecionar    O: voltar\n");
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

    init_scr();
    scr_clear();
    scr_printf("\n  ORBITA PS2 EDITION - BUILD 003\n");
    scr_printf("  Inicializando Ethernet DEV9/SMAP...\n");

    network_error = network_start();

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
                    if (selected == 2) {
                        draw_network_status();
                    } else {
                        scr_clear();
                        if (selected == 0) {
                            scr_printf("\n  SESSAO NA NUVEM\n\n");
                            scr_printf("  Ainda indisponivel nesta build.\n");
                            scr_printf("  A rede local e o DHCP estao em teste.\n");
                        } else if (selected == 1) {
                            scr_printf("\n  DIAGNOSTICO DO CONTROLE\n\n");
                            scr_printf("  Estado libpad: %d\n", state);
                            scr_printf("  Botoes: 0x%04X\n", pad.btns);
                            scr_printf("  Analogo esquerdo: %u / %u\n", pad.ljoy_h, pad.ljoy_v);
                            scr_printf("  Analogo direito: %u / %u\n", pad.rjoy_h, pad.rjoy_v);
                        } else {
                            scr_printf("\n  ORBITA PS2 EDITION\n\n");
                            scr_printf("  Build 003 - rede DEV9/SMAP e DHCP\n");
                            scr_printf("  Projeto independente de portabilidade.\n");
                            scr_printf("  Orbita original: Sergio Lima\n");
                            scr_printf("  https://github.com/Ruanzinh/orbita\n");
                        }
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
