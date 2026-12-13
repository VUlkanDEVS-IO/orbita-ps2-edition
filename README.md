# ORBITA PS2 Edition

Native PlayStation 2 port of the Orbita Xbox Cloud Gaming client, built with PS2SDK for the Emotion Engine (MIPS R5900) and launched from OPL.

Upstream project: https://github.com/Ruanzinh/orbita  
Original author: Sergio Lima / sergiolimasks  
License: GPL-3.0. This repository is an independent port; it is not an Xbox 360 XEX converter.

## Build output

GitHub Actions builds a native MIPS ELF and packages it for OPL:

- ELF output: `src/ps2/ORBITA.ELF`
- OPL package: `ORBITA-PS2-OPL.zip`
- OPL entry: `ORBITA-PS2-OPL/BOOT.ELF`

Build without a local SDK, Docker or WSL:
[Build ORBITA PS2 with GitHub Actions](https://github.com/VUlkanDEVS-IO/orbita-ps2-edition/actions/workflows/build-ps2.yml)

## Porting strategy

The Xbox 360 executable is PowerPC/libxenon code and cannot be converted directly into a PS2 executable. The port reuses portable C protocol and application logic where possible, while replacing Xbox-specific graphics, controller, networking, storage and threading layers with PS2SDK implementations.

- Graphics: GSKit / PlayStation 2 Graphics Synthesizer.
- Input: PS2SDK `libpad`, mapped to Orbita's xCloud GamepadFrame wire format.
- Network foundation: DEV9, NETMAN, SMAP and PS2IP over the console's Ethernet adapter.
- Packaging: native ELF for OPL, with no Windows companion in the runtime.

## Current port status

Implemented in this build:
- Native PS2SDK application and GSKit dashboard.
- Embedded game cover/hero assets for the dashboard prototype.
- Ethernet driver loading, DHCP and DNS resolution from the PS2.
- DualShock 2 to Orbita gamepad report serializer (38-byte little-endian xCloud input frame).
- OPL package layout with `BOOT.ELF`.

Still being ported:
- Native TLS/HTTPS and certificate validation on PS2.
- Microsoft device-code login and Xbox/XSTS authentication.
- Live account catalog, artwork fetch/cache and game session signaling.
- WebRTC/DTLS-SRTP transport and audio.
- Video playback: the PS2 has no H.264 decoder comparable to the Xbox 360's software path. The codec and frame-rate strategy must be adapted to PS2 hardware; the Xbox 360 decoder binaries/libraries cannot be reused.

The dashboard's embedded artwork is a UI/build fixture, not a live Xbox account catalog. A successful GitHub Actions build proves that the MIPS ELF compiles and packages; it does not prove Xbox sign-in or cloud gameplay on physical hardware.

## Credits

- Orbita original client: Sergio Lima / sergiolimasks — https://github.com/Ruanzinh/orbita
- PS2SDK: PS2DEV community — https://github.com/ps2dev/ps2sdk
- GSKit: PS2DEV community — https://github.com/ps2dev/gsKit
