# DARKZ — Xbox Cloud Client for PlayStation 2

DARKZ is an experimental native PlayStation 2 application launched from OPL. The PS2 ELF owns the dashboard, controls and display. A separate Windows companion, **DARKZserver**, provides the LAN bridge.

## Architecture
- **PS2:** DARKZ.ELF, GSKit dashboard, DualShock 2 controls and Ethernet client.
- **Windows:** DARKZserver, one-click LAN service, Microsoft Device Code login, catalog/cache layer and future media relay.
- **Remote services:** identity/catalog/cloud session services remain remote; the Windows PC does not execute games.

DARKZserver is not an emulator, local game host or game launcher. It must never run Xbox/PS2 games on the PC.

## Current integration status
- PS2 ELF discovers DARKZserver by UDP and connects over TCP with protocol v1 HELLO/PING.
- Windows app builds as self-contained x64 and offers one-click LAN server startup.
- Microsoft consumer Device Code flow is implemented, requiring a configured public-client Entra Client ID. OAuth success does not yet prove Xbox profile/XSTS access.
- A bounded catalog/cover cache layer exists, but no supported Xbox Cloud Gaming catalog provider is connected. The PS2 does not yet render live account catalog data.
- MPEG-2 UDP packet framing is a future transport foundation only. No xCloud WebRTC session, video transcoding or playable stream is implemented.

## Build and artifacts
- PS2 OPL ZIP and ELF: [Build DARKZ PS2](https://github.com/VUlkanDEVS-IO/orbita-ps2-edition/actions/workflows/build-ps2.yml)
- Windows x64 app: [Build DARKZserver](https://github.com/VUlkanDEVS-IO/orbita-ps2-edition/actions/workflows/build-darkzserver.yml)

A successful CI run proves compilation and packaging only. Physical PS2 testing and real Microsoft account/service validation are still required.

## Credits
DARKZ project: VUlkanDEVS-IO.
The earlier Orbita project is an inspiration/reference only; original creator credit remains with Sergio Lima / sergiolimasks: https://github.com/Ruanzinh/orbita.
