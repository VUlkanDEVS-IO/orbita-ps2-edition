#ifndef ORBITA_PS2_INPUT_H
#define ORBITA_PS2_INPUT_H
#include <stddef.h>
#include <stdint.h>
#include <libpad.h>
#include "orbita/webrtc/xc_proto.h"
typedef struct {
    xcp_input_ser_t serializer;
    uint8_t last_packet[XCP_GAMEPAD_PACKET_LEN];
} orbita_input_state_t;
size_t orbita_input_update(orbita_input_state_t *state,
                           const struct padButtonStatus *pad,
                           double elapsed_ms);
#endif
