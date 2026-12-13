# ORBITA PS2 Edition — port status

## Native PS2 implementation

| Component | Current state |
|---|---|
| PS2SDK / MIPS R5900 build | Compiles and links in GitHub Actions |
| OPL packaging | Verified ZIP with `BOOT.ELF` |
| GSKit dashboard | Native PS2 renderer |
| Artwork | Embedded UI fixture; catalog JPEG decoder also built |
| Ethernet | DEV9 + NETMAN + SMAP + PS2IP |
| DHCP / DNS | PS2IP sockets and resolver |
| TLS | mbedTLS 3.4.0 static library built for EE |
| Microsoft OAuth | Orbita device-code login module wired to dashboard |
| Xbox auth | User auth, XSTS and GSSV offering login code linked |
| Catalog | Orbita product parser, display-catalog image parser, JPEG decode/cache |
| Input | libpad DualShock 2 converted using Orbita's original GamepadFrame serializer |
| GSSV session | /play, /state, passport, /connect and keepalive task linked and called from game selection |
| Session state machine | Original xs_machine module compiled and linked |
| SDP / ICE negotiation | Not yet wired into the live session task |
| WebRTC | libpeer / ICE / DTLS-SRTP / usrsctp / libsrtp not yet ported to PS2 |
| Opus audio | Not yet ported |
| H.264 video | Not yet ported; no validated PS2 decode pipeline |

## Login and catalog flow

The dashboard starts the imported Orbita `lf_run` flow in an EE kernel thread. Its UI callbacks display Microsoft's device URL and one-time code. After approval, the original Xbox identity and GSSV offering flow runs through the PS2IP socket adapter and mbedTLS TLS 1.2 client. The refresh token and catalog cache are stored under `mass:/XC360`.

The catalog module is initialized before login and receives the original login hooks. Once authentication returns the title list, the PS2 app starts the background catalog worker, fetches account catalog rows and display-catalog image metadata, and uses the ported JPEG decoder with a deliberately small image cache (four covers and one 640x360 hero) for the PS2's 32 MB RAM budget.

## Session lifecycle

Selecting a title starts a second EE kernel thread. It loads the refresh token, refreshes Xbox credentials, calls the original Orbita GSSV session functions, requests `/v5/sessions/cloud/play`, polls the session state, obtains the console-transfer passport, calls `/connect`, and maintains `/keepalive`. The user can cancel and delete the session.

The original `xc_session.c`, `xs_machine.c`, and `xc_proto.c` are compiled into the ELF. The current session task stops after the GSSV connection is established; it does not yet send an SDP offer or negotiate ICE candidates.

## Media transport work remaining

The upstream Xbox client uses libpeer for ICE, DTLS-SRTP, RTP/RTCP and SCTP data channels, with usrsctp and libsrtp. Its Xenon UDP port uses Xbox-specific raw lwIP APIs and a dedicated network thread. Those APIs cannot be reused on PS2. The next port must implement the `xcw_port.h` contract over PS2IP UDP sockets, build libpeer/usrsctp/libsrtp for MIPS R5900, connect the session SDP/ICE state machine, and then validate the xCloud data channels and RTP receiver.

The imported `xc_proto.c` serializes the exact Orbita xCloud GamepadFrame packet. The PS2 `libpad` adapter maps Cross/Circle/Square/Triangle, D-pad, shoulders, triggers and both analog sticks into that serializer.

## Video constraint

The Xbox 360 H.264 decoder and PowerPC/Xenon GPU paths cannot be reused in a MIPS R5900 ELF. GSKit draws decoded pixels but does not decode H.264. A PS2-native decoder or server-side transcoding strategy is still required, with actual frame-rate and memory tests on console.

## Security / hardware validation

The PS2 has no cryptographic RNG exposed by this port. The current mbedTLS entropy callback samples EE timing jitter as a bring-up source. It must be evaluated and strengthened before using a valuable Microsoft account. TLS certificate validation, real device-code login, catalog requests and GSSV session creation still require testing on physical PS2 Ethernet hardware.

## Build verification

GitHub Actions run 195 completed successfully:
- mbedTLS 3.4.0 cross-build: success
- GSKit build: success
- PS2SDK MIPS ELF compile/link: success
- ELF header verification: success
- OPL ZIP packaging: success

A successful build verifies compilation and packaging only; it does not prove Microsoft sign-in, GSSV session success, WebRTC streaming or video playback on physical hardware.
