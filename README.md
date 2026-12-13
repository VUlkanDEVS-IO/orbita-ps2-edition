# DARKZ — Xbox Cloud Client for PlayStation 2

DARKZ is an experimental native PlayStation 2 application targeting PS2 Slim and OPL. The PS2 ELF remains the console-side client and is responsible for the dashboard, controller input and display.

## Companion application: DARKZserver

DARKZserver is a separate Windows LAN bridge. Start it on a PC connected to the same router as the PS2, then launch the DARKZ ELF from OPL. The PS2 discovers the server over UDP and exchanges compact messages over TCP.

**DARKZserver is not an emulator or game launcher. It must never run Xbox/PS2 games on the PC.** It is a network bridge for identity, service requests, catalog metadata, cache delivery and (as a future research feature) media transport/conversion. Actual cloud game execution remains remote; the DARKZ interface and controls remain on the PS2.

## Product goals
- OPL-launchable native PS2 ELF with a controller-first Xbox Series-inspired dashboard.
- One-click Windows DARKZserver LAN bridge.
- Microsoft account authorization through a supported device-code flow handled by the Windows bridge.
- Profile and eligible cloud catalog discovery through supported service interfaces.
- Compact, paginated data and bounded cover-art cache for the PS2.
- Future streaming feasibility work with PS2 IPU-compatible media transport.

## Important limitations
This repository is experimental, not a working xCloud client yet. The current PS2 code is an early graphical/network shell. The first DARKZserver prototype provides LAN discovery and a bounded JSON-lines TCP control channel; Microsoft login, real account/catalog integration, and video transport are not implemented yet.

A purchase does not automatically make every Xbox title cloud-playable. Eligibility depends on region, subscription/ownership and Microsoft's cloud-play catalog. Only supported service interfaces may be used; no credential collection, cookie theft, private API bypass, or account-token extraction.

The PS2 has severe CPU, RAM, graphics and media-decoding constraints. The Windows bridge handles the heavy HTTPS/TLS and service-side work; it does not execute games. Streaming is not considered functional until end-to-end video and controller input are measured on real PS2 hardware.

## Build
- PS2 ELF and OPL package: GitHub Actions workflow `build-ps2.yml`.
- DARKZserver Windows x64 self-contained build: `build-darkzserver.yml`; output is uploaded as the `DARKZserver-Windows-x64` artifact.

A successful CI build proves compilation and packaging only, not real Xbox login or physical-console playback.

## Credits
DARKZ project: VUlkanDEVS-IO.
The earlier Orbita project is an inspiration/reference only; original creator credit remains with Sergio Lima / sergiolimasks: https://github.com/Ruanzinh/orbita.
