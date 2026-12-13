EE_BIN = ORBITA.ELF
EE_OBJS = main.o xui_ps2.o orbita_input.o game_art.o orbita/orbita_login_task.o orbita/orbita_session_task.o \
          orbita/login/xbox_auth.o orbita/login/login_flow.o orbita/login/https.o \
          orbita/login/http_parse.o orbita/login/ca_roots.o orbita/login/cjson/cJSON.o \
          orbita/login/xc_port_ps2.o orbita/catalog/xc_catalog.o \
          orbita/catalog/xcc_port_ps2.o orbita/catalog/xcc_image.o orbita/catalog/xcc_parse.o \
          orbita/session/xc_session.o orbita/session/xs_machine.o orbita/session/xs_port_ps2.o \
          orbita/webrtc/xc_proto.o orbita/webrtc/xc_webrtc.o orbita/webrtc/xc_jitter.o orbita/webrtc/xcw_port_ps2.o \
          DEV9_irx.o NETMAN_irx.o SMAP_irx.o LIBSD_irx.o PS2SND_irx.o
EE_INCS += -I$(GSKIT)/include -I$(GSKIT)/ee/gs/include -I$(GSKIT)/ee/dma/include
EE_INCS += -I$(PS2SDK)/ee/libcglue/include
EE_INCS += -Iorbita -Iorbita/login -Iorbita/catalog -I$(PS2DEV)/webrtc-ps2/include -I$(PS2DEV)/webrtc-ps2/include/srtp2
EE_CFLAGS += -DMBEDTLS_CONFIG_FILE=\"xc360_mbedtls_webrtc_config.h\"
EE_LDFLAGS += -L$(GSKIT)/lib -L$(PS2DEV)/webrtc-ps2/lib
EE_LIBS = -lpad -lps2snd -lnetman -lps2ip -ldebug -lpatches -lgskit -ldmakit -lpeer-xc -lusrsctp-xc -lsrtp2-xc -lmbedtls-xcwebrtc -lpthreadglue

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
