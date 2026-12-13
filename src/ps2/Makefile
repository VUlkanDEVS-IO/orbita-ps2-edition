EE_BIN = ORBITA.ELF
# Keep this diagnostic genuinely standalone: only main.o is linked.
EE_OBJS = main.o
EE_INCS += -I$(GSKIT)/include -I$(GSKIT)/ee/gs/include -I$(GSKIT)/ee/dma/include
EE_CFLAGS += -O2
EE_LDFLAGS += -L$(GSKIT)/lib
EE_LIBS = -lgskit -ldmakit

all: $(EE_BIN)

clean:
	rm -f $(EE_BIN) $(EE_OBJS)

include $(PS2SDK)/samples/Makefile.pref
include $(PS2SDK)/samples/Makefile.eeglobal
