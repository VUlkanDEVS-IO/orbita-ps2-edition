# DARKZserver — Windows LAN Bridge

DARKZserver is the Windows companion for the native DARKZ PS2 ELF. It is a bridge only: it does not emulate the PS2, launch games, run Xbox games, or render a game locally.

## Start
1. Build/download the self-contained Windows x64 artifact from GitHub Actions.
2. Run `DARKZserver.exe`.
3. Click **LIGAR SERVIDOR LAN**.
4. Keep the PC and PS2 connected to the same router. Allow the app on Windows Private-network firewall when prompted.
5. Launch DARKZ.ELF from OPL. The ELF broadcasts UDP discovery and connects to the bridge.

## LAN protocol v1
- UDP discovery: port 37919, request `DARKZ_DISCOVER_V1`, reply `DARKZ_SERVER_V1|<IPv4>|37920`.
- TCP control: port 37920, UTF-8 JSON Lines, max 8 KiB per message, asynchronous sockets and TCP_NODELAY.
- Commands: `HELLO`, `PING`, `GET_STATUS`, `GET_PROFILE`, `GET_CATALOG`.
- Unknown or unavailable operations return explicit `NOT_IMPLEMENTED` states; no fake Xbox profile/catalog success.

## Microsoft login
The app uses the Microsoft consumer Device Code flow over the Windows HTTPS/TLS stack. Before login, configure a Client ID from an Entra app registration:
- Supported account type must include personal Microsoft accounts.
- Enable public-client/device-code authentication for the app.
- The app must be authorized for the requested `XboxLive.signin` and `offline_access` scopes.
- Enter the Client ID in the app and click **ENTRAR COM MICROSOFT**.
- Approve the displayed code in the browser.

The access token stays in process memory. A refresh token, if Microsoft returns one, is protected with Windows DPAPI for the current Windows user. No token is sent to the PS2. OAuth authorization alone does not establish an Xbox gamertag, XSTS session, profile or cloud entitlement.

## Catalog and artwork
The catalog page protocol and bounded cache layer are present, but no supported Xbox Cloud Gaming catalog provider is connected yet. The server reports this explicitly. When a provider is validated, the cache accepts HTTPS artwork only, bounds source downloads to 2 MB, resizes to 128 px wide JPEG, limits each cover to 48 KB and total cache to 24 MB.

## Future media transport
A small UDP MPEG-2 packet envelope is reserved on port 37921 (sequence number + 90 kHz PTS). It is only a transport foundation: no WebRTC session, xCloud capture, decoder, transcoder or playable video path is implemented.

## Build
Open `DARKZserver.sln` or `DARKZserver.csproj` with Visual Studio 2022 / .NET 8 SDK. GitHub Actions publishes a self-contained Windows x64 artifact.
