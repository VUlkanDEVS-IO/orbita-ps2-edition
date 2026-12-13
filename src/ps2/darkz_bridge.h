#ifndef DARKZ_BRIDGE_H
#define DARKZ_BRIDGE_H

/* Small LAN bridge client. Discovery is UDP; control/data is TCP JSON-lines. */
int darkz_bridge_init(void);
void darkz_bridge_poll(void);
int darkz_bridge_connected(void);
const char *darkz_bridge_address(void);
const char *darkz_bridge_status(void);
int darkz_bridge_volume(void);
int darkz_bridge_brightness(void);

#endif
