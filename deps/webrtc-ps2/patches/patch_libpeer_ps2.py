#!/usr/bin/env python3
"""PS2-specific API hooks added after the pinned GR33N libpeer patch."""
import os,sys
root=sys.argv[1]
def edit(path,old,new):
 p=os.path.join(root,path);s=open(p,encoding="utf-8").read();n=s.count(old)
 if n!=1: raise SystemExit(f"PS2 libpeer patch: {path}: anchor count {n}, expected 1: {old[:160]!r}")
 open(p,"w",encoding="utf-8").write(s.replace(old,new))
edit("peer_connection.c",
"""  uint32_t remote_assrc;
  uint32_t remote_vssrc;

  // Last received Sender Report, for RTCP RR LSR/DLSR (receiver liveness).
  uint32_t rtcp_last_sr_lsr;
  uint32_t rtcp_last_sr_time;
};""",
"""  uint32_t remote_assrc;
  uint32_t remote_vssrc;

  // Last received Sender Report, for RTCP RR LSR/DLSR (receiver liveness).
  uint32_t rtcp_last_sr_lsr;
  uint32_t rtcp_last_sr_time;
  uint32_t srtp_errors; /* PS2/Orbita diagnostics */
};

uint32_t peer_connection_get_srtp_errors(PeerConnection* pc) {
  return pc ? pc->srtp_errors : 0;
}""")
edit("peer_connection.h",
"""PeerConnectionState peer_connection_get_state(PeerConnection* pc);""",
"""PeerConnectionState peer_connection_get_state(PeerConnection* pc);
uint32_t peer_connection_get_srtp_errors(PeerConnection* pc);
void sctp_usrsctp_handle_timers(uint32_t elapsed_ms);""")
edit("sctp.c",
"""  usrsctp_init(0, sctp_outgoing_data_cb, NULL);""",
"""  usrsctp_init_nothreads(0, sctp_outgoing_data_cb, NULL);""")
with open(os.path.join(root,"sctp.c"),"a",encoding="utf-8") as f:
 f.write("""
/* PS2SDK: called by Orbita's WebRTC poll loop (no usrsctp timer thread). */
void sctp_usrsctp_handle_timers(uint32_t elapsed_ms) {
  usrsctp_handle_timers(elapsed_ms);
}
""")
edit("ports.h",
"""void ports_sleep_ms(int ms);""",
"""void ports_sleep_ms(int ms);
void ports_random_bytes(void* buf, size_t n);""")
edit("utils.c",
"""  srand(time(NULL));

  for (i = 0; i < len; ++i) {
    s[i] = alphanum[rand() % (sizeof(alphanum) - 1)];
  }""",
"""  unsigned char rnd[256];
  int offset = 0;
  while (offset < len) {
    int n = len - offset;
    if (n > (int)sizeof(rnd)) n = (int)sizeof(rnd);
    ports_random_bytes(rnd, (size_t)n);
    for (i = 0; i < n; ++i) {
      s[offset + i] = alphanum[rnd[i] % (sizeof(alphanum) - 1)];
    }
    offset += n;
  }""")

# PS2SDK's lwIP is IPv4-only; libpeer's default Address embeds an IPv6
# sockaddr and uses inet_pton/inet_ntop, which PS2SDK does not provide.

edit("rtcp.h",
"""#ifdef __BYTE_ORDER
#define __BIG_ENDIAN 4321
#define __LITTLE_ENDIAN 1234
#elif __APPLE__
#include <machine/endian.h>
#else
#include <endian.h>
#endif""",
"""#if defined(__PS2__)
#ifndef __BIG_ENDIAN
#define __BIG_ENDIAN 4321
#endif
#ifndef __LITTLE_ENDIAN
#define __LITTLE_ENDIAN 1234
#endif
#ifndef __BYTE_ORDER
#if __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__
#define __BYTE_ORDER __BIG_ENDIAN
#else
#define __BYTE_ORDER __LITTLE_ENDIAN
#endif
#endif
#elif defined(__BYTE_ORDER)
#define __BIG_ENDIAN 4321
#define __LITTLE_ENDIAN 1234
#elif __APPLE__
#include <machine/endian.h>
#else
#include <endian.h>
#endif""")
edit("rtp.h",
"""#ifdef __BYTE_ORDER
#define __BIG_ENDIAN 4321
#define __LITTLE_ENDIAN 1234
#elif __APPLE__
#include <machine/endian.h>
#else
#include <endian.h>
#endif""",
"""#if defined(__PS2__)
#ifndef __BIG_ENDIAN
#define __BIG_ENDIAN 4321
#endif
#ifndef __LITTLE_ENDIAN
#define __LITTLE_ENDIAN 1234
#endif
#ifndef __BYTE_ORDER
#if __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__
#define __BYTE_ORDER __BIG_ENDIAN
#else
#define __BYTE_ORDER __LITTLE_ENDIAN
#endif
#endif
#elif defined(__BYTE_ORDER)
#define __BIG_ENDIAN 4321
#define __LITTLE_ENDIAN 1234
#elif __APPLE__
#include <machine/endian.h>
#else
#include <endian.h>
#endif""")
edit("address.c",
'''#include "utils.h"''',
'''#include "utils.h"
#if defined(__PS2__)
#include <tcpip.h>
extern int libcglue_inet_aton(const char *cp, ip4_addr_t *addr);
extern char *libcglue_inet_ntoa(const ip4_addr_t *addr);
#endif''')
edit("address.h",
"""#define ADDRSTRLEN INET6_ADDRSTRLEN""",
"""#if defined(__PS2__)
#define ADDRSTRLEN 16
#else
#define ADDRSTRLEN INET6_ADDRSTRLEN
#endif""")
edit("address.h",
"""  struct sockaddr_in sin;
  struct sockaddr_in6 sin6;
  uint16_t port;""",
"""  struct sockaddr_in sin;
#if !defined(__PS2__)
  struct sockaddr_in6 sin6;
#endif
  uint16_t port;""")
edit("address.c",
"""void addr_set_family(Address* addr, int family) {
  switch (family) {
    case AF_INET6:
      addr->family = AF_INET6;
      break;
    case AF_INET:
    default:
      addr->family = AF_INET;
      break;
  }
}""",
"""void addr_set_family(Address* addr, int family) {
#if defined(__PS2__)
  (void)family;
  addr->family = AF_INET;
#else
  switch (family) {
    case AF_INET6:
      addr->family = AF_INET6;
      break;
    case AF_INET:
    default:
      addr->family = AF_INET;
      break;
  }
#endif
}""")
edit("address.c",
"""void addr_set_port(Address* addr, uint16_t port) {
  addr->port = port;
  switch (addr->family) {
    case AF_INET6:
      addr->sin6.sin6_port = htons(port);
      break;
    case AF_INET:
    default:
      addr->sin.sin_port = htons(port);
      break;
  }
}""",
"""void addr_set_port(Address* addr, uint16_t port) {
  addr->port = port;
#if defined(__PS2__)
  addr->sin.sin_port = htons(port);
#else
  switch (addr->family) {
    case AF_INET6:
      addr->sin6.sin6_port = htons(port);
      break;
    case AF_INET:
    default:
      addr->sin.sin_port = htons(port);
      break;
  }
#endif
}""")
edit("address.c",
"""int addr_from_string(const char* buf, Address* addr) {
  if (inet_pton(AF_INET, buf, &(addr->sin.sin_addr)) == 1) {
    addr_set_family(addr, AF_INET);
    return 1;
  } else if (inet_pton(AF_INET6, buf, &(addr->sin6.sin6_addr)) == 1) {
    addr_set_family(addr, AF_INET6);
    return 1;
  }
  return 0;
}""",
"""int addr_from_string(const char* buf, Address* addr) {
#if defined(__PS2__)
  if (libcglue_inet_aton(buf, (ip4_addr_t *)&addr->sin.sin_addr) == 1) {
    addr_set_family(addr, AF_INET);
    return 1;
  }
  return 0;
#else
  if (inet_pton(AF_INET, buf, &(addr->sin.sin_addr)) == 1) {
    addr_set_family(addr, AF_INET);
    return 1;
  } else if (inet_pton(AF_INET6, buf, &(addr->sin6.sin6_addr)) == 1) {
    addr_set_family(addr, AF_INET6);
    return 1;
  }
  return 0;
#endif
}""")
edit("address.c",
"""int addr_to_string(const Address* addr, char* buf, size_t len) {
  memset(buf, 0, sizeof(len));
  switch (addr->family) {
    case AF_INET6:
      return inet_ntop(AF_INET6, &addr->sin6.sin6_addr, buf, len) != NULL;
    case AF_INET:
    default:
      return inet_ntop(AF_INET, &addr->sin.sin_addr, buf, len) != NULL;
  }
  return 0;
}""",
"""int addr_to_string(const Address* addr, char* buf, size_t len) {
#if defined(__PS2__)
  const char* ipv4;
  if (!buf || len == 0 || addr->family != AF_INET) return 0;
  memset(buf, 0, len);
  ipv4 = libcglue_inet_ntoa((const ip4_addr_t *)&addr->sin.sin_addr);
  if (!ipv4) return 0;
  snprintf(buf, len, "%s", ipv4);
  return 1;
#else
  memset(buf, 0, len);
  switch (addr->family) {
    case AF_INET6:
      return inet_ntop(AF_INET6, &addr->sin6.sin6_addr, buf, len) != NULL;
    case AF_INET:
    default:
      return inet_ntop(AF_INET, &addr->sin.sin_addr, buf, len) != NULL;
  }
  return 0;
#endif
}""")


edit("address.c",
"""int addr_equal(const Address* a, const Address* b) {
  // TODO
  return 1;
}""",
"""int addr_equal(const Address* a, const Address* b) {
  if (!a || !b || a->family != b->family || a->port != b->port) return 0;
#if defined(__PS2__)
  return a->sin.sin_addr.s_addr == b->sin.sin_addr.s_addr;
#else
  if (a->family == AF_INET6) {
    return memcmp(&a->sin6.sin6_addr, &b->sin6.sin6_addr,
                  sizeof(a->sin6.sin6_addr)) == 0;
  }
  return a->sin.sin_addr.s_addr == b->sin.sin_addr.s_addr;
#endif
}""")


# STUN address attributes must also be IPv4-only; the upstream implementation
# otherwise dereferences Address.sin6 even when the transport is IPv4-only.
edit("stun.c",
"""  uint32_t* addr32 = (uint32_t*)(&addr->sin.sin_addr);
  uint16_t* addr16 = (uint16_t*)(&addr->sin6.sin6_addr);""",
"""  uint32_t* addr32 = (uint32_t*)(&addr->sin.sin_addr);
#if !defined(__PS2__)
  uint16_t* addr16 = (uint16_t*)(&addr->sin6.sin6_addr);
#endif""")
edit("stun.c",
"""    case AF_INET6:
      *family = STUN_FAMILY_IPV6;
      for (i = 0; i < 8; i++) {
        val16[i] = addr16[i] ^ *(uint16_t*)(mask + 2 * i);
      }
      ret = 20;
      break;""",
"""#if !defined(__PS2__)
    case AF_INET6:
      *family = STUN_FAMILY_IPV6;
      for (i = 0; i < 8; i++) {
        val16[i] = addr16[i] ^ *(uint16_t*)(mask + 2 * i);
      }
      ret = 20;
      break;
#endif""")
edit("stun.c",
"""  uint32_t* addr32 = (uint32_t*)&addr->sin.sin_addr;
  uint16_t* addr16 = (uint16_t*)&addr->sin6.sin6_addr;
  uint8_t family = value[1];""",
"""  uint32_t* addr32 = (uint32_t*)&addr->sin.sin_addr;
#if !defined(__PS2__)
  uint16_t* addr16 = (uint16_t*)&addr->sin6.sin6_addr;
#endif
  uint8_t family = value[1];
#if defined(__PS2__)
  if (family == STUN_FAMILY_IPV6) return;
#endif""")
edit("stun.c",
"""    case STUN_FAMILY_IPV6:
      addr_set_family(addr, AF_INET6);
      for (i = 0; i < 8; i++) {
        addr16[i] = (*(uint16_t*)(value + 4 + 2 * i) ^ *(uint16_t*)(mask + 2 * i));
      }
      break;""",
"""#if !defined(__PS2__)
    case STUN_FAMILY_IPV6:
      addr_set_family(addr, AF_INET6);
      for (i = 0; i < 8; i++) {
        addr16[i] = (*(uint16_t*)(value + 4 + 2 * i) ^ *(uint16_t*)(mask + 2 * i));
      }
      break;
#endif""")


edit("ports.h",
'''void ports_sleep_ms(int ms);''',
'''void ports_sleep_ms(int ms);
void ports_random_bytes(void *buf, size_t n);''')
edit("utils.c",
'''#include "utils.h"''',
'''#include "utils.h"
#include "ports.h"''')

print("PS2 libpeer integration hooks applied")
