#!/usr/bin/env python3
"""XCloud360 stage 4 — patch a COPY of usrsctp/usrsctplib for bare-metal Xenon.

usage: patch_usrsctp.py <copied usrsctplib dir>

Only needed for TARGET=xenon (XCW_BAREMETAL is force-defined by
deps/webrtc-xenon/shim/include/xcw_shim.h); host/ppc builds take the stock
Linux paths and the patched branches are dead code there.

  user_environment.c  read_random() from the port layer (xcw_random): newlib
                      has no getrandom()/arc4random on Xenon.
  sctp_constants.h    SCTP_GETTIME_TIMEVAL from xcw_now_us() (mftb): libxenon's
                      gettimeofday() asks the SMC for the RTC on every call.
"""
import sys, os

src = sys.argv[1]

# PS2SDK has no POSIX interface-enumeration header; the PS2 port supplies
# its network interface through the socket adapter, not getifaddrs().


def edit(fname, old, new):
    p = os.path.join(src, fname)
    with open(p, encoding='utf-8') as f:
        s = f.read()
    c = s.count(old)
    if c != 1:
        sys.exit('patch_usrsctp: %s: anchor found %d times:\n%s' % (fname, c, old[:200]))
    with open(p, 'w', encoding='utf-8') as f:
        f.write(s.replace(old, new))


edit('netinet/sctp_os_userspace.h', '''#if !defined(_WIN32) && !defined(__native_client__)
#include <net/if.h>
#include <netinet/in.h>
#include <netinet/in_systm.h>
#include <netinet/ip.h>
#endif''', '''#if !defined(_WIN32) && !defined(__native_client__)
#if !defined(__PS2__)
#include <net/if.h>
#endif
#include <netinet/in.h>
#if !defined(__PS2__)
#include <netinet/in_systm.h>
#include <netinet/ip.h>
#endif
#endif''')

edit('netinet/sctp_os_userspace.h', '''#include <netinet/in.h>
#if !defined(__PS2__)
#include <netinet/in_systm.h>
#include <netinet/ip.h>
#endif''', '''#include <netinet/in.h>
#if defined(__PS2__)
/* PS2SDK tcpip.h provides lwIP socket ABI, not BSD compatibility names. */
#include <stdint.h>
#include <stddef.h>
/* PS2SDK's TCP/IP header is IPv4-only; provide BSD names used by usrsctp. */
struct sockaddr_in6;
#ifndef IPVERSION
#define IPVERSION 4
#endif
#ifndef IP_DF
#define IP_DF 0x4000
#endif
#ifndef SOCK_SEQPACKET
#define SOCK_SEQPACKET 5
#endif
#ifndef MSG_EOR
#define MSG_EOR 0x0008
#endif
#ifndef UIO_MAXIOV
#define UIO_MAXIOV 16
#endif
#ifndef ERESTART
#define ERESTART 85
#endif
#ifndef ORBITA_PS2_STRUCT_LINGER
#define ORBITA_PS2_STRUCT_LINGER
struct linger {
    int l_onoff;
    int l_linger;
};
#endif
#ifndef IPPORT_RESERVED
#define IPPORT_RESERVED 1024
#endif
/* PS2SDK's lwIP socket headers omit POSIX ancillary-data declarations. */
#ifndef ORBITA_PS2_CMSG_COMPAT
#define ORBITA_PS2_CMSG_COMPAT
struct cmsghdr {
	size_t cmsg_len;
	int cmsg_level;
	int cmsg_type;
};
#ifndef CMSG_ALIGN
#define CMSG_ALIGN(len) (((len) + sizeof(size_t) - 1) & ~(sizeof(size_t) - 1))
#endif
#ifndef CMSG_SPACE
#define CMSG_SPACE(len) (CMSG_ALIGN(sizeof(struct cmsghdr)) + CMSG_ALIGN(len))
#endif
#ifndef CMSG_LEN
#define CMSG_LEN(len) (CMSG_ALIGN(sizeof(struct cmsghdr)) + (len))
#endif
#ifndef CMSG_DATA
#define CMSG_DATA(cmsg) ((unsigned char *)(cmsg) + CMSG_ALIGN(sizeof(struct cmsghdr)))
#endif
#endif
#ifndef IN_MULTICAST
#define IN_MULTICAST(addr) ((((uint32_t)(addr)) & 0xf0000000u) == 0xe0000000u)
#endif
#ifndef IFNAMSIZ
#define IFNAMSIZ 16
#endif
#ifndef ORBITA_PS2_BSD_IP_HEADER
#define ORBITA_PS2_BSD_IP_HEADER
struct ip {
	uint8_t ip_hl:4, ip_v:4;
	uint8_t ip_tos;
	uint16_t ip_len;
	uint16_t ip_id;
	uint16_t ip_off;
	uint8_t ip_ttl;
	uint8_t ip_p;
	uint16_t ip_sum;
	struct in_addr ip_src, ip_dst;
};
#endif
#endif
#if !defined(__PS2__)
#include <netinet/in_systm.h>
#include <netinet/ip.h>
#endif''')

edit('user_atomic.h', '''#if defined(__APPLE__) || defined(_WIN32)''', '''#if defined(__PS2__)
#include <kernel.h>
#include <stdint.h>
/* The EE toolchain has no libatomic helpers for __sync_* on R5900.
 * usrsctp is driven by one WebRTC thread; mask EE interrupts for the
 * short counter/refcount operations so other EE threads cannot preempt. */
static inline void orbita_ps2_atomic_add_int(volatile uint32_t *p, uint32_t v) {
\tint state = DIntr();
\t*p += v;
\tif (state) EIntr();
}
static inline void orbita_ps2_atomic_subtract_int(volatile uint32_t *p, uint32_t v) {
\tint state = DIntr();
\t*p -= v;
\tif (state) EIntr();
}
static inline uint32_t orbita_ps2_atomic_fetchadd_int(volatile uint32_t *p, uint32_t v) {
\tint state = DIntr();
\tuint32_t old = *p;
\t*p += v;
\tif (state) EIntr();
\treturn old;
}
static inline int orbita_ps2_atomic_cmpset_int(volatile uint32_t *p, uint32_t exp, uint32_t src) {
\tint state = DIntr();
\tint ok = (*p == exp);
\tif (ok) *p = src;
\tif (state) EIntr();
\treturn ok;
}
#define atomic_add_int(p, v) orbita_ps2_atomic_add_int((volatile uint32_t *)(p), (uint32_t)(v))
#define atomic_subtract_int(p, v) orbita_ps2_atomic_subtract_int((volatile uint32_t *)(p), (uint32_t)(v))
#define atomic_fetchadd_int(p, v) ((int32_t)orbita_ps2_atomic_fetchadd_int((volatile uint32_t *)(p), (uint32_t)(v)))
#define atomic_cmpset_int(p, e, s) orbita_ps2_atomic_cmpset_int((volatile uint32_t *)(p), (uint32_t)(e), (uint32_t)(s))
#define SCTP_DECREMENT_AND_CHECK_REFCOUNT(addr) (atomic_fetchadd_int((addr), -1) == 1)
#if defined(INVARIANTS)
#define SCTP_SAVE_ATOMIC_DECREMENT(addr, val) do { \\
\tint32_t oldval = atomic_fetchadd_int((addr), -(val)); \\
\tif (oldval < (val)) panic("Counter goes negative"); \\
} while (0)
#else
#define SCTP_SAVE_ATOMIC_DECREMENT(addr, val) do { \\
\tint32_t oldval = atomic_fetchadd_int((addr), -(val)); \\
\tif (oldval < (val)) *(addr) = 0; \\
} while (0)
#endif
static inline void atomic_init(void) {}
#elif defined(__APPLE__) || defined(_WIN32)''')

edit('usrsctp.h', '''#include <sys/socket.h>
#include <netinet/in.h>
#endif

#ifndef MSG_NOTIFICATION''', '''#include <sys/socket.h>
#include <netinet/in.h>
#endif

#if defined(__PS2__) && !defined(ORBITA_PS2_STRUCT_LINGER)
#define ORBITA_PS2_STRUCT_LINGER
struct linger {
\tint l_onoff;
\tint l_linger;
};
#endif

#ifndef MSG_NOTIFICATION''')

edit('usrsctp.h', '''\tstruct sockaddr_in sin;
\tstruct sockaddr_in6 sin6;
\tstruct sockaddr_conn sconn;''', '''\tstruct sockaddr_in sin;
#if !defined(__PS2__)
\tstruct sockaddr_in6 sin6;
#endif
\tstruct sockaddr_conn sconn;''')

edit('netinet/sctp_os_userspace.h', '''#include <pthread.h>

typedef pthread_mutex_t userland_mutex_t;''', '''#include <pthread.h>
#if defined(__PS2__)
/* PS2 pthread glue has mutexes but no POSIX rwlock implementation.
 * SCTP's read/write locks are safely serialized through the same mutex. */
#define pthread_rwlock_t pthread_mutex_t
#define pthread_rwlockattr_t pthread_mutexattr_t
#define pthread_rwlockattr_init pthread_mutexattr_init
#define pthread_rwlockattr_destroy pthread_mutexattr_destroy
#define pthread_rwlock_init pthread_mutex_init
#define pthread_rwlock_destroy pthread_mutex_destroy
#define pthread_rwlock_rdlock pthread_mutex_lock
#define pthread_rwlock_wrlock pthread_mutex_lock
#define pthread_rwlock_unlock pthread_mutex_unlock
#define pthread_rwlock_tryrdlock pthread_mutex_trylock
#endif

typedef pthread_mutex_t userland_mutex_t;''')

edit('netinet/sctp_os_userspace.h', '''#if defined(INET) || defined(INET6)
#include <ifaddrs.h>
#endif''', '''#if (defined(INET) || defined(INET6)) && !defined(__PS2__)
#include <ifaddrs.h>
#endif''')

edit('netinet/sctp_userspace.c', '''#if !defined(_WIN32) && !defined(__native_client__)
int
sctp_userspace_get_mtu_from_ifn(uint32_t if_index)
{
#if defined(INET) || defined(INET6)''', '''#if !defined(_WIN32) && !defined(__native_client__)
int
sctp_userspace_get_mtu_from_ifn(uint32_t if_index)
{
#if defined(__PS2__)
\t/* AF_CONN uses the PS2 Ethernet adapter; no POSIX ifreq/ioctl API. */
\t(void)if_index;
\treturn 1500;
#else
#if defined(INET) || defined(INET6)''')

edit('netinet/sctp_userspace.c', '''\treturn (mtu);
}
#endif

#if defined(__native_client__)''', '''\treturn (mtu);
#endif /* !__PS2__ */
}
#endif

#if defined(__native_client__)''')

edit('netinet/sctp_bsd_addr.c', '''#elif defined(__Userspace__)
static void
sctp_init_ifns_for_vrf(int vrfid)''', '''#elif defined(__Userspace__) && !defined(__PS2__)
static void
sctp_init_ifns_for_vrf(int vrfid)''')

edit('netinet/sctp_bsd_addr.c', '''\tfreeifaddrs(ifas);
#endif
}
#endif
#if defined(__APPLE__) && !defined(__Userspace__)''', '''\tfreeifaddrs(ifas);
#endif
}
#elif defined(__PS2__)
/* PS2 has no POSIX getifaddrs(). Interfaces are configured by the PS2
 * network adapter; SCTP addresses are supplied by the AF_CONN transport. */
static void
sctp_init_ifns_for_vrf(int vrfid)
{
\t(void)vrfid;
}
#endif
#if defined(__APPLE__) && !defined(__Userspace__)''')

edit('netinet/sctp_uio.h', '''union sctp_sockstore {
	struct sockaddr_in sin;
	struct sockaddr_in6 sin6;
#if defined(__Userspace__)
	struct sockaddr_conn sconn;
#endif
	struct sockaddr sa;
};''', '''union sctp_sockstore {
	struct sockaddr_in sin;
#if !defined(__PS2__)
	struct sockaddr_in6 sin6;
#endif
#if defined(__Userspace__)
	struct sockaddr_conn sconn;
#endif
	struct sockaddr sa;
};''')

edit('user_environment.c', '#elif defined(__linux__)\n', '''#elif defined(XCW_BAREMETAL)
/* [XC360] bare-metal Xenon: CSPRNG from the WebRTC port layer (xcw_port.h). */
void xcw_random(void *buf, size_t n);

void
init_random(void)
{
	return;
}

void
read_random(void *buf, size_t size)
{
	xcw_random(buf, size);
}

void
finish_random(void)
{
	return;
}
#elif defined(__linux__)
''')
edit('netinet/sctp_constants.h', '''#else
#define SCTP_GETTIME_TIMEVAL(x)	gettimeofday(x, NULL)
#define SCTP_GETPTIME_TIMEVAL(x) gettimeofday(x, NULL)
#endif''', '''#elif defined(XCW_BAREMETAL)
/* [XC360] libxenon's gettimeofday() is an SMC round trip (ms resolution,
 * shared with every other SMC user); usrsctp calls this on per-packet paths
 * (RTT, timers). Use the port's monotonic mftb clock instead (xcw_port.h). */
#include <sys/time.h>
#include <stdint.h>
uint64_t xcw_now_us(void);
static inline void xcw_sctp_timeval(struct timeval *tv) {
	uint64_t u = xcw_now_us();
	tv->tv_sec = (time_t)(u / 1000000u);
	tv->tv_usec = (suseconds_t)(u % 1000000u);
}
#define SCTP_GETTIME_TIMEVAL(x)	xcw_sctp_timeval(x)
#define SCTP_GETPTIME_TIMEVAL(x) xcw_sctp_timeval(x)
#else
#define SCTP_GETTIME_TIMEVAL(x)	gettimeofday(x, NULL)
#define SCTP_GETPTIME_TIMEVAL(x) gettimeofday(x, NULL)
#endif''')
print('patch_usrsctp: ok')
