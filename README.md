# DARKZ — Xbox Cloud Client for PlayStation 2

DARKZ is an experimental native PlayStation 2 application targeting the PS2 Slim and OPL. The long-term goal is to provide an Xbox-account-aware cloud gaming interface over the console's rear Ethernet port.

## Product goals
- OPL-launchable PS2 ELF with a controller-first Orbita XUI adaptation (hero banner, real game cover row and enlarged focus).
- Microsoft account sign-in using an official supported device-code flow, with QR display only when the identity provider supports it.
- Cloud catalog and entitlement discovery through supported service interfaces.
- Favorites and a locally cached game library.
- Refresh catalog metadata so newly eligible games can appear after a purchase or entitlement change.
- Wired Ethernet diagnostics, streaming transport experiments, video/audio feasibility tests, and DualShock 2 mapping.

## Important limitations
This repository is an experimental port, not a working xCloud client yet. The current PS2 code is an early graphical/network shell with a GSKit XUI adaptation and artwork fetched at build time. It does not authenticate to Xbox, retrieve a real catalog, start cloud sessions, decode a cloud video stream, or play games.

A game purchase does not automatically make every Xbox title cloud-playable. The catalog must reflect the user's region, subscription/ownership entitlements, and Microsoft's cloud-play eligibility. Only supported official interfaces may be used; no credential collection, cookie theft, private API bypass, or account-token extraction.

The PS2 has severe CPU, RAM, graphics, TLS, and media-decoding constraints. A PC/phone gateway is not part of the intended final design because the target is a PS2 connected directly to the router. Feasibility must be measured on real hardware before claiming playable streaming.

## Build
GitHub Actions builds the native PS2 ELF with PS2DEV/PS2SDK and packages the output for OPL when compilation and ELF validation pass. A successful CI build is not proof of operation on a physical PS2.

## Controls (planned)
- D-pad: navigate
- Cross: select
- Circle: back
- R3 + Start: open the DARKZ quick menu (planned; hardware mapping to be validated)

## Credits
DARKZ project: VUlkanDEVS-IO.
The earlier Orbita project is an inspiration/reference only; original creator credit remains with Sergio Lima / sergiolimasks: https://github.com/Ruanzinh/orbita.
