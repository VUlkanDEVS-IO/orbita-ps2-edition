EE_BIN = DARKZ.ELF
EE_OBJS = main.o xui_ps2.o darkz_bridge.o orbita_input.o game_art.o DEV9_irx.o NETMAN_irx.o SMAP_irx.o LIBSD_irx.o PS2SND_irx.o
EE_INCS += -I$(GSKIT)/include -I$(GSKIT)/ee/gs/include -I$(GSKIT)/ee/dma/include
EE_LDFLAGS += -L$(GSKIT)/lib
EE_LIBS = -lpad -lps2snd -lnetman -lps2ip -ldebug -lpatches -lgskit -ldmakit

all: $(EE_BIN)

clean:
	rm -f $(EE_BIN) $(EE_OBJS) DEV9_irx.c NETMAN_irx.c SMAP_irx.c LIBSD_irx.c PS2SND_irx.c

DEV9_irx.c: $(PS2SDK)/iop/irx/ps2dev9.irx
	bin2c $< DEV9_irx.c DEV9_irx

NETMAN_irx.c: $(PS2SDK)/iop/irx/netman.irx
	bin2c $< NETMAN_irx.c NETMAN_irx

SMAP_irx.c: $(PS2SDK)/iop/irx/smap.irx
	bin2c $< SMAP_irx.c SMAP_irx

include $(PS2SDK)/samples/Makefile.pref
include $(PS2SDK)/samples/Makefile.eeglobal

LIBSD_irx.c: $(PS2SDK)/iop/irx/libsd.irx
	bin2c $< LIBSD_irx.c LIBSD_irx

PS2SND_irx.c: $(PS2SDK)/iop/irx/ps2snd.irx
	bin2c $< PS2SND_irx.c PS2SND_irx
