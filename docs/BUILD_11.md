# ORBITA PS2 EDITION — Release 1.1

## What's included
- Native GSKit graphical interface with card-style visual panels.
- D-pad menu navigation, Cross to open, Circle to return.
- DualShock 2 status page.
- PS2 Slim rear-Ethernet initialization via DEV9, NETMAN, SMAP and ps2ip.
- DHCP/link/IP diagnostic page.
- Credits to Orbita's original creator, Sergio Lima / sergiolimasks.

## OPL installation
1. Copy `ORBITA_PS2.ELF` to a USB drive supported by your OPL setup.
2. Add/select the ELF under OPL's Applications menu (the exact menu differs by OPL version).
3. Connect the PS2 Slim rear Ethernet port to a router LAN port and enable DHCP.
4. Launch the ELF and open Rede Ethernet.

OPL seeing its Ethernet adapter does not prove that the application has initialized its own network stack.

## Limitations
Cloud login, WebRTC, video/audio decoding and playable xCloud streaming are not implemented. The Cloud Play screen is a status page. GitHub Actions confirms compilation only; physical console testing is still required.

## Credits
Orbita original — Sergio Lima / sergiolimasks: https://github.com/Ruanzinh/orbita
