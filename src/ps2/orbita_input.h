/*
 * Orbita input adapter for PlayStation 2 DualShock 2.
 * The 38-byte gamepad report follows Orbita's portable xCloud protocol
 * serializer (GPL-3.0); platform-specific pad polling is PS2SDK/libpad.
 * Original protocol: https://github.com/Ruanzinh/orbita
 * Original author: Sergio Lima / sergiolimasks.
 */
#ifndef ORBITA_PS2_INPUT_H
#define ORBITA_PS2_INPUT_H
#include <stddef.h>
#include <stdint.h>
#include <libpad.h>

#define ORBITA_GAMEPAD_PACKET_SIZE 38

typedef struct {
    uint32_t sequence;
    uint8_t last_packet[ORBITA_GAMEPAD_PACKET_SIZE];
} orbita_input_state_t;

/* Convert one stable PS2SDK pad sample into Orbita's little-endian
 * xCloud GamepadFrame. Returns packet length (38), or 0 for invalid input. */
size_t orbita_input_update(orbita_input_state_t *state,
                           const struct padButtonStatus *pad,
                           double elapsed_ms);
#endif
