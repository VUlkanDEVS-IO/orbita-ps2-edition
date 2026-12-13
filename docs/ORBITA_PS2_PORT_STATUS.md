# ORBITA PS2 Edition — port status

**Last verified build:** GitHub Actions #285  
**Date:** 2026-12-13  
**Commit:** `45882b2e9458484d018a471ec0751ec81a95f1b5`  
**Result:** all CI steps passed, including native ELF build, ELF-header verification and OPL ZIP packaging.

## Build and packaging

| Component | Status |
|---|---|
| Official PS2DEV toolchain | CI installation passed |
| GSKit | Built and installed in CI |
| Native application | Compiled and linked for the Emotion Engine |
| ELF | ELF32, little-endian, MIPS executable; R5900 flag (5900) present |
| OPL package | `ORBITA-PS2-OPL/BOOT.ELF` created and ZIP packaged |
| Physical-console launch | Not yet tested |

## Implemented and compiled

| Subsystem | Verified scope |
|---|---|
| Dashboard | GSKit UI renderer and embedded cover artwork compile |
| Controller | PS2SDK libpad mapping uses Orbita's original GamepadFrame serializer |
| Network platform | DEV9 / NETMAN / SMAP / PS2IP adapters and IPv4 helpers compile |
| TLS / crypto | mbedTLS 3.4.0 TLS 1.2 and DTLS-SRTP profiles compile and link |
| Xbox identity | Device-code OAuth, Xbox user auth, XSTS and GSSV modules compile and are connected to the UI flow |
| Catalog | Title parsing, image metadata, JPEG decode/cache and USB storage code compile |
| Session | GSSV session state machine, SDP offer/answer requests, ICE polling and candidate mailbox are included |
| WebRTC transport | PS2IP UDP port plus libpeer, usrsctp, libsrtp and DTLS-SRTP dependencies compile and link |
| Peer lifecycle | Offer creation, remote answer/candidate handoff, gamepad update and peer teardown code compile |

## Not yet validated or complete

- Real Microsoft device-code sign-in and Xbox/XSTS/GSSV responses on the PS2 Ethernet adapter.
- Successful end-to-end xCloud session negotiation and ICE/DTLS/SRTP connectivity on physical hardware.
- H.264 decode and screen presentation. The current video callback counts received access units but discards the encoded data; there is no PS2 H.264 decoder/render path yet.
- Opus decode and sound output. The current audio callback counts received packets but does not decode or play them.
- Actual DualShock 2 input behavior, network throughput, memory use, performance and long-duration stability on hardware.
- Cryptographic entropy quality. `mbedtls_hardware_poll()` currently samples EE timing and memory-access variation as a bring-up source. This is not a validated hardware RNG and must not be treated as production-safe account protection.

## Next engineering milestones

1. Replace or independently validate the entropy source before using a valuable Microsoft account.
2. Run the dashboard, controller, Ethernet, OAuth and catalog flows on a physical PS2.
3. Validate GSSV SDP/ICE and DTLS-SRTP negotiation over PS2IP.
4. Implement an H.264 decoding/presentation path suitable for the Emotion Engine and GSKit.
5. Implement Opus decoding and PS2 audio output.
6. Measure memory, frame rate, latency and stability on real hardware.

## Verification boundary

Build #285 proves that CI can compile and link the native MIPS R5900-targeted application, pass the ELF checks and generate the OPL ZIP. It does **not** prove real login, cloud session success, video, audio or playable streaming on a physical console.
