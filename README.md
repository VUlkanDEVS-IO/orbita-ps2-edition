# ORBITA PS2 Edition

Native PlayStation 2 port of the Orbita Xbox Cloud Gaming client, built with PS2SDK for the Emotion Engine (MIPS R5900) and packaged for OPL.

Upstream project: https://github.com/Ruanzinh/orbita  
Original author: Sergio Lima / sergiolimasks  
License: GPL-3.0. This is an independent PS2 port, not an Xbox 360 XEX converter.

## Latest verified build

GitHub Actions build **#285** completed successfully. It compiled and linked the native ELF, verified the MIPS R5900 ABI flags, and packaged the OPL ZIP.

- [Build #285 and artifacts](https://github.com/VUlkanDEVS-IO/orbita-ps2-edition/actions/runs/49136088096)
- [Download ORBITA-PS2-OPL.zip](https://github.com/VUlkanDEVS-IO/orbita-ps2-edition/actions/runs/49136088096/artifacts/16685039637)
- [Download preview images](https://github.com/VUlkanDEVS-IO/orbita-ps2-edition/actions/runs/49136088096/artifacts/16685043511)
- OPL entry inside the ZIP: `ORBITA-PS2-OPL/BOOT.ELF`
- ELF: `ELF32, little-endian, MIPS N32 / MIPS-III, R5900 flag`

The OPL artifact SHA-256 is `07a3a2bac1bbafd30f4ae685bb8d47ae47d1969804f780ca750550406885b73a`.

## PS2 port architecture

- Graphics: GSKit / PlayStation 2 Graphics Synthesizer.
- Input: PS2SDK `libpad`, mapped to Orbita's xCloud GamepadFrame serializer.
- Network: DEV9, NETMAN, SMAP and PS2IP EE-side lwIP sockets.
- TLS: mbedTLS 3.4.0 TLS 1.2 client profile, compiled for the Emotion Engine.
- Microsoft/Xbox login: imported Orbita device-code OAuth, refresh-token rotation, Xbox user authentication, XSTS and GSSV offering login.
- Catalog: imported Orbita title parser, account catalog, recent/popular/new rows, display-catalog image metadata, JPEG decode and USB cache.
- Session: original `xc_session.c` and `xs_machine.c` flow, including play/state, passport, connect, SDP and ICE state transitions.
- WebRTC transport: libpeer, usrsctp (AF_CONN), libsrtp and DTLS-SRTP cross-compiled for MIPS R5900; PS2IP UDP adapter implemented.
- Storage: Microsoft refresh token and catalog cache under `mass:/XC360`.
- OPL: native ELF packaged as `BOOT.ELF`.

## Current implementation status

The GitHub Actions build **#285** completed successfully on 2026-12-13. It compiled the native PS2 application, verified the MIPS R5900 ELF header, and packaged the OPL ZIP. This is a build result, not proof of working cloud gameplay on a physical console.

Implemented and compiled:
- GSKit dashboard and embedded cover artwork.
- DualShock 2 input mapping through Orbita's original 38-byte GamepadFrame serializer.
- DEV9 / NETMAN / SMAP / PS2IP socket adapters and DNS helpers.
- mbedTLS 3.4.0 TLS 1.2 and DTLS-SRTP profiles.
- Microsoft device-code OAuth, Xbox user authentication, XSTS and GSSV session modules.
- Catalog parsing, cover metadata, JPEG decode/cache and USB storage path.
- GSSV session state machine, SDP offer/answer flow, ICE candidate exchange and WebRTC peer lifecycle.
- PS2-targeted builds of libpeer, usrsctp, libsrtp and DTLS-SRTP.

Not yet validated or complete:
- Real Microsoft sign-in, catalog access, GSSV session creation and ICE/DTLS connection on a physical PS2 Ethernet adapter.
- H.264 decoding and presentation. The current video callback counts incoming access units but does not decode or display them.
- Opus decoding and audio output. The current audio callback counts received packets but does not play them.
- DualShock 2 behavior, memory pressure, performance and long-session stability on real hardware.
- Cryptographic entropy quality on the PS2. The current mbedTLS hardware-entropy hook samples timing and memory-access variation as a bring-up source. It is not a validated hardware RNG; do not use a valuable Microsoft account until this is replaced or independently validated.

The Xbox 360 H.264 decoder and PowerPC/Xenon GPU paths cannot be reused in a MIPS R5900 ELF. GSKit can draw decoded pixels, but it does not decode H.264.

A successful GitHub Actions build proves compilation, ELF-header checks and packaging only. It does not prove Microsoft login, WebRTC connectivity, sound or playable cloud streaming on physical hardware.

## Credits

- Orbita original client: Sergio Lima / sergiolimasks — https://github.com/Ruanzinh/orbita
- PS2SDK: PS2DEV community — https://github.com/ps2dev/ps2sdk
- GSKit: PS2DEV community — https://github.com/ps2dev/gsKit
- mbedTLS: Mbed TLS project — https://github.com/Mbed-TLS/mbedtls
