# DARKZserver Windows companion — Build 55

## Windows companion updates
- Xbox-inspired branding and a visible Xbox mark.
- Microsoft Device Code login remains available; the app requires a Client ID registered by the operator.
- A button opens the official Xbox Cloud Gaming catalog in the browser.
- A public-source shortcut opens this repository.
- Volume and DARKZ interface-brightness sliders are exposed to the PS2 ELF through the LAN bridge.

## Remote settings protocol
The PS2 client requests `GET_SETTINGS` over the existing TCP JSON-lines connection. The server responds with `SETTINGS`, containing integer `volume` and `brightness` values from 0 to 100 and 20 to 100 respectively.

- Volume maps to the PS2 SPU2 master volume on both cores through PS2SDK libsd.
- Brightness is a black overlay over the DARKZ dashboard render. It does not change the television's physical backlight and does not alter games launched outside DARKZ.
- The PS2 client clamps values before applying them. Settings polling is non-blocking once connected.

## Honest integration status
- Microsoft Device Code OAuth is implemented, but Xbox profile/XSTS authentication is not confirmed by OAuth alone.
- The catalog button opens Xbox Cloud Gaming in a browser. A live Xbox catalog feed is not integrated into the native PS2 catalog; the existing catalog endpoint remains explicitly disconnected.
- No games are emulated or executed on the Windows PC.
- Remote settings require the PS2 ELF and Windows server to be on the same LAN and the DARKZ ELF to have discovered the server.
- Hardware validation on a physical PS2 is still required, especially to confirm the global SPU2 master-volume behavior with other sound services.
