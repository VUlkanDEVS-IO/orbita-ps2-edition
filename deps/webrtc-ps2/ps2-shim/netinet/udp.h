#ifndef ORBITA_PS2_NETINET_UDP_H
#define ORBITA_PS2_NETINET_UDP_H

#include <stdint.h>

/* Minimal BSD-compatible UDP header layout used by usrsctp for
 * UDP-encapsulation MTU accounting. The PS2 build uses AF_CONN and
 * does not implement kernel UDP encapsulation. Keep the wire size at 8. */
struct udphdr {
    uint16_t uh_sport;
    uint16_t uh_dport;
    uint16_t uh_ulen;
    uint16_t uh_sum;
};

#endif
