# ORBITA PS2 Edition

Native PlayStation 2 port of the Orbita Xbox Cloud Gaming client, built with PS2SDK for the Emotion Engine (MIPS R5900) and launched from OPL.

Upstream project: https://github.com/Ruanzinh/orbita  
Original author: Sergio Lima / sergiolimasks  
License: GPL-3.0. This is an independent PS2 port, not an Xbox 360 XEX converter.

## Build output

GitHub Actions builds a native MIPS ELF and packages it for OPL:

- ELF output: `src/ps2/ORBITA.ELF`
- OPL package: `ORBITA-PS2-OPL.zip`
- OPL entry: `ORBITA-PS2-OPL/BOOT.ELF`

[Build ORBITA PS2 with GitHub Actions](https://github.com/VUlkanDEVS-IO/orbita-ps2-edition/actions/workflows/build-ps2.yml)

## PS2 port architecture

- Graphics: GSKit / PlayStation 2 Graphics Synthesizer.
- Input: PS2SDK `libpad`, mapped to Orbita's 38-byte xCloud GamepadFrame protocol.
- Network: DEV9, NETMAN, SMAP and PS2IP EE-side lwIP sockets.
- TLS: mbedTLS 3.4.0 TLS 1.2 client profile, compiled for the Emotion Engine.
- Microsoft/Xbox login: imported Orbita device-code OAuth, refresh-token rotation, Xbox user authentication, XSTS and GSSV offering login.
- Catalog: imported Orbita title parser, account catalog, recent/popular/new rows, display-catalog image metadata, JPEG decode and USB cache.
- Storage: Microsoft refresh token and catalog cache under `mass:/XC360`.
- OPL: native ELF packaged as `BOOT.ELF`.

## Current implementation status

The login, catalog and session-signaling modules are now compiled into the PS2 executable and connected to the dashboard flow. The PS2 app has a Microsoft device-code login screen, a live catalog view, and a selected-game action that runs the original GSSV session lifecycle: refresh Xbox credentials, POST /v5/sessions/cloud/play, poll /state, obtain the passport, POST /connect and keep the session alive. The transport uses PS2IP sockets; catalog and session work run in EE kernel threads. The gamepad report now calls Orbita's original xcp_gamepad_packet serializer, rather than a locally guessed packet layout.

The following still require successful CI compilation and real-console verification:
- mbedTLS build and TLS certificate/entropy validation on the Emotion Engine.
- Live Microsoft device-code sign-in and Xbox/XSTS/GSSV responses over the PS2 Ethernet adapter.
- Catalog pagination, image cache behavior and memory use on a 32 MB console.
- Cloud session signaling (/play, queue, passport, SDP and ICE).
- WebRTC/DTLS-SRTP, Opus audio and video playback.

The PS2 has no exposed cryptographic RNG in this port. The current mbedTLS entropy hook is a timing-jitter bring-up source and must be evaluated on physical hardware before account use is considered production-safe. Do not store a valuable Microsoft account on an unvalidated test build.

The Xbox 360 H.264 decoder and PowerPC/Xenon GPU paths cannot be reused in a MIPS R5900 ELF. The video pipeline still needs a PS2-specific strategy; GSKit draws decoded pixels but does not decode H.264.

A successful GitHub Actions build proves compilation and packaging only. It does not prove real login or cloud gameplay on physical hardware.

## Credits

- Orbita original client: Sergio Lima / sergiolimasks — https://github.com/Ruanzinh/orbita
- PS2SDK: PS2DEV community — https://github.com/ps2dev/ps2sdk
- GSKit: PS2DEV community — https://github.com/ps2dev/gsKit
- mbedTLS: Mbed TLS project — https://github.com/Mbed-TLS/mbedtls


PS2 cross-build: the libsrtp PS2 ABI compatibility patch keeps `srtp.c`, `srtp.h`, and `srtp_priv.h` declarations aligned for the EE toolchain.
