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

The login, catalog, session signaling and WebRTC transport modules now compile and link into the PS2 executable. The session task creates the PeerConnection, generates the SDP offer, forwards local ICE candidates, and exchanges remote SDP/ICE through the session state machine. The DualShock 2 adapter now feeds the original GamepadFrame serializer and the WebRTC gamepad input path.

**Build success does not mean cloud gameplay is complete.** The current media callbacks receive encoded H.264 access units and Opus packets but only count/report them; they do not decode or play them. A PS2-native H.264 decoder/render path and Opus audio output still need to be implemented and measured on real hardware.

Remaining validation/work:
- Test Ethernet, device-code login, token refresh, catalog and GSSV responses on a physical PS2.
- Validate SDP/ICE/DTLS-SRTP negotiation against a real xCloud session.
- Implement and benchmark H.264 decode/display and Opus audio playback within the PS2's memory and CPU limits.
- Replace the current timing-jitter mbedTLS entropy bring-up source with a properly evaluated entropy strategy before using a valuable Microsoft account.

The Xbox 360 H.264 decoder and PowerPC/Xenon GPU paths cannot be reused in a MIPS R5900 ELF. GSKit draws decoded pixels but does not decode H.264.

A successful GitHub Actions build proves compilation and packaging only. It does not prove real sign-in or cloud gameplay on physical hardware.

## Credits

- Orbita original client: Sergio Lima / sergiolimasks — https://github.com/Ruanzinh/orbita
- PS2SDK: PS2DEV community — https://github.com/ps2dev/ps2sdk
- GSKit: PS2DEV community — https://github.com/ps2dev/gsKit
- mbedTLS: Mbed TLS project — https://github.com/Mbed-TLS/mbedtls
