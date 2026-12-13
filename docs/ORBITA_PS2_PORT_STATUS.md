# ORBITA PS2 Edition — port status

## Native PS2 implementation

| Component | Current state |
|---|---|
| PS2SDK / MIPS R5900 build | **Build #285 compiles and links successfully** |
| ELF verification | ELF32 little-endian, MIPS N32 / MIPS-III, R5900 flag verified |
| OPL packaging | **Verified ZIP with `BOOT.ELF`** |
| GSKit dashboard | Native PS2 renderer compiled and linked |
| Artwork | Embedded UI fixture; catalog JPEG decoder compiled |
| Ethernet | DEV9 + NETMAN + SMAP + PS2IP |
| DHCP / DNS | PS2IP sockets and resolver compiled |
| TLS | mbedTLS 3.4.0 static library built for EE |
| Microsoft OAuth | Orbita device-code login module wired to dashboard |
| Xbox auth | User auth, XSTS and GSSV offering login code linked |
| Catalog | Orbita product parser, display-catalog image parser, JPEG decode/cache |
| Input | libpad DualShock 2 converted using Orbita's original GamepadFrame serializer and forwarded to WebRTC input |
| GSSV session | `/play`, `/state`, passport, `/connect` and keepalive task linked |
| Session state machine | Original `xs_machine` module compiled and linked |
| SDP / ICE | PeerConnection offer, local candidates, remote answer and remote candidates are wired through the session state machine; physical-session validation pending |
| WebRTC transport | libpeer, ICE, DTLS-SRTP, usrsctp AF_CONN and libsrtp cross-compiled and linked for MIPS R5900 |
| Opus audio | Packets are received by callback, but no audio decoder/output yet |
| H.264 video | Encoded access units reach callback, but no validated PS2 decode/display pipeline |

## Login and catalog flow

The dashboard starts the imported Orbita login flow in an EE kernel thread. Its UI callbacks display Microsoft's device URL and one-time code. After approval, the original Xbox identity and GSSV offering flow runs through the PS2IP socket adapter and mbedTLS TLS 1.2 client. The refresh token and catalog cache are stored under `mass:/XC360`.

The catalog module is initialized before login and receives the original login hooks. Once authentication returns the title list, the PS2 app starts the background catalog worker, fetches account catalog rows and display-catalog image metadata, and uses the ported JPEG decoder with a deliberately small image cache for the PS2's 32 MB RAM budget.

## Session lifecycle and signaling

Selecting a title starts the GSSV session state machine. It refreshes Xbox credentials, calls `/v5/sessions/cloud/play`, polls session state, obtains the console-transfer passport, calls `/connect`, and maintains `/keepalive`.

The session task also creates a libpeer PeerConnection, generates the SDP offer, publishes local ICE candidates to the state machine, applies the remote answer and adds remote ICE candidates. The transport dependencies and PS2IP UDP adapter compile and link. Actual SDP/ICE/DTLS-SRTP negotiation against Microsoft's live service has not yet been validated on a physical console.

## Media transport work remaining

The PS2 port now builds libpeer, usrsctp (AF_CONN-only), libsrtp and DTLS-SRTP for MIPS R5900. SCTP packets use the AF_CONN callback path; PS2IP supplies the UDP sockets used by ICE/STUN. The PS2 build does not enable the upstream POSIX raw-IP or IPv6 socket backends.

The current video callback counts received H.264 access units but does not decode or display them. The audio callback counts received Opus packets but does not decode or play them. A PS2-native H.264 decoder/render path and Opus audio output remain required, followed by frame-rate, latency and memory tests on console.

## Security / hardware validation

The PS2 has no cryptographic RNG exposed by this port. The current mbedTLS entropy callback samples EE timing jitter as a bring-up source. It must be evaluated and strengthened before using a valuable Microsoft account. TLS certificate validation, real device-code login, catalog requests, GSSV session creation and live WebRTC negotiation still require testing on physical PS2 Ethernet hardware.

## Build verification

GitHub Actions run **#285** completed successfully:
- mbedTLS 3.4.0 cross-build: success
- libpeer / usrsctp / libsrtp / DTLS-SRTP cross-build: success
- GSKit build: success
- Artwork and preview generation: success
- Native PS2 ELF compile/link: success
- ELF32 / MIPS-III / R5900 flag verification: success
- OPL ZIP packaging with `BOOT.ELF`: success

Artifacts:
- [ORBITA-PS2-OPL.zip](https://github.com/VUlkanDEVS-IO/orbita-ps2-edition/actions/runs/49136088096/artifacts/16685039637)
- [ORBITA-PS2-PREVIEW.zip](https://github.com/VUlkanDEVS-IO/orbita-ps2-edition/actions/runs/49136088096/artifacts/16685043511)

A successful build verifies compilation and packaging only; it does not prove Microsoft sign-in, GSSV session success, WebRTC connectivity, audio playback or video playback on physical hardware.
