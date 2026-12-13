EE_BIN = DARKZ.ELF
EE_OBJS = main.o xui_ps2.o darkz_bridge.o game_art.o DEV9_irx.o NETMAN_irx.o SMAP_irx.o
EE_INCS += -I$(GSKIT)/include -I$(GSKIT)/ee/gs/include -I$(GSKIT)/ee/dma/include
EE_LDFLAGS += -L$(GSKIT)/lib
EE_LIBS = -lpad -lsd -lnetman -lps2ip -ldebug -lpatches -lgskit -ldmakit

all: $(EE_BIN)

clean:
	rm -f $(EE_BIN) $(EE_OBJS) DEV9_irx.c NETMAN_irx.c SMAP_irx.c

DEV9_irx.c: $(PS2SDK)/iop/irx/ps2dev9.irx
	bin2c $< DEV9_irx.c DEV9_irx

NETMAN_irx.c: $(PS2SDK)/iop/irx/netman.irx
	bin2c $< NETMAN_irx.c NETMAN_irx

SMAP_irx.c: $(PS2SDK)/iop/irx/smap.irx
	bin2c $< SMAP_irx.c SMAP_irx

include $(PS2SDK)/samples/Makefile.pref
include $(PS2SDK)/samples/Makefile.eeglobal
