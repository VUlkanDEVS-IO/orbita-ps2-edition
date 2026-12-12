# ORBITA PS2 EDITION

Native PlayStation 2 homebrew inspired by the Orbita Xbox 360 cloud-gaming client.

**Release 1.1:** graphical GSKit interface, visual cover panels, DualShock 2 navigation, and PS2 Slim rear-Ethernet diagnostics (DEV9/NETMAN/SMAP + ps2ip DHCP).

## OPL
Copy `ORBITA_PS2.ELF` to a USB drive supported by OPL and add it in OPL's Applications menu. Connect the PS2 Slim's rear Ethernet port to a router LAN port with DHCP enabled. Open **Rede Ethernet** to inspect driver, link and DHCP state. OPL network recognition and the application's own TCP/IP stack are separate layers.

## Controls
D-pad: navigate. Cross (X): open. Circle (O): return.

## Scope
This release contains the graphical shell, menu, controller diagnostics, and Ethernet/DHCP diagnostics. **Cloud streaming is not implemented**: no xCloud login, WebRTC, H.264/Opus decoder, or playable cloud session. CI compilation is not a physical-console test.

## Credits
Orbita original: Sergio Lima / sergiolimasks — https://github.com/Ruanzinh/orbita
ORBITA PS2 EDITION: VUlkanDEVS-IO / ENZOLAS140. GPL-3.0; see LICENSE and THIRD_PARTY.md.
