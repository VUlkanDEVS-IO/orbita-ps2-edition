# ORBITA PS2 EDITION

An open-source PlayStation 2 homebrew research project inspired by the Orbita Xbox 360 cloud-gaming client.

**Status: Build 003 adds PS2SDK DEV9/SMAP Ethernet driver loading, the ps2ip TCP/IP stack, DHCP startup, and real link/IP diagnostics. CI validation is pending; physical-console testing and cloud streaming are not complete.**

## Goal

Build a PlayStation 2 application that can be launched from Open PS2 Loader (OPL) or homebrew launchers, uses the PS2 Ethernet network adapter, reads configuration/assets from USB, and explores a cloud-streaming client architecture.

The current target is a reliable PS2 ELF with a native menu, DualShock 2 input, and wired Ethernet initialization through DEV9/SMAP. DHCP and link state are reported separately. Physical-console validation is still required. Streaming, authentication, codecs, and cloud-service integration are later research milestones and are not claimed to work.

## Platform constraints

- PlayStation 2 Emotion Engine (MIPS R5900) and 32 MB main RAM.
- PS2SDK / ps2ip networking stack; Ethernet adapter compatibility must be tested on real hardware.
- USB mass storage is primarily for application data/configuration; it is not the preferred high-bandwidth video transport.
- A native Xbox 360 XEX is not a PS2 executable. It cannot be made compatible by renaming or changing its extension.
- Xbox 360 and PS2 use different CPU architectures, graphics/audio APIs, operating environments, and executable formats. This project is a port/reimplementation, not a binary conversion.

## Upstream inspiration and attribution

This project is inspired by **Orbita**, the independent Xbox 360 cloud-gaming client created by **sergiolimasks**. The public upstream legacy ELF source used for technical study is available at:
- https://github.com/Ruanzinh/orbita

Orbita is an independent, unofficial project and is not affiliated with Microsoft or Sony. Xbox, Xbox 360, Xbox Cloud Gaming, PlayStation and PlayStation 2 are trademarks of their respective owners.

We will preserve upstream copyright notices and comply with the upstream GPL-3.0 license for any code copied or adapted from that repository. Third-party components retain their own licenses. This repository's original code is licensed under GPL-3.0; see LICENSE and THIRD_PARTY.md.

## Repository layout

- `src/ps2/` — PS2-native application
- `gateway/` — optional PC-side research gateway/prototype
- `docs/` — architecture, reverse-engineering notes, test plans
- `assets/` — original project artwork and UI assets

## Build status

Build 001 established the MIPS ELF toolchain. Build 002 added the menu and DualShock 2 input. Build 003 adds embedded DEV9, NETMAN, and SMAP IRX modules plus ps2ip DHCP startup and link/IP diagnostics. CI only verifies compilation; test on a physical PS2 before treating Ethernet as working. Do not treat the Xbox `default.xex` as a PS2 build input.

## First milestones

1. Document and fingerprint the supplied Xbox 360 XEX without modifying it.
2. Set up PS2SDK and build a minimal MIPS ELF.
3. Test OPL/uLaunchELF launch on a real PS2.
4. Validate the Build 002 menu and DualShock 2 input on real hardware.
5. Implement and validate Ethernet initialization, DHCP, and connectivity diagnostics.\n6. Evaluate feasible video/audio transport and decoding options.
7. Only then investigate a cloud-service client or a PC gateway.

## Credits

- **Orbita project / upstream:** sergiolimasks and the public source repository maintained at Ruanzinh/orbita
- **ORBITA PS2 EDITION:** VUlkanDEVS-IO contributors
- **Project coordination / adaptation:** ENZOLAS140

Contributions, technical measurements, and reproducible real-hardware tests are welcome.
