# DARKZserver (Windows LAN Bridge)

DARKZserver is a separate Windows companion application for the native DARKZ PS2 ELF. It is a bridge only: it does not emulate the PS2, launch games, run Xbox games, or render the game stream as a PC game.

## First prototype

- One-click **Ligar servidor LAN** / **Parar servidor** controls.
- UDP discovery on port 37919: PS2 broadcasts `DARKZ_DISCOVER_V1`; server replies `DARKZ_SERVER_V1|<IPv4>|37920`.
- TCP control/data channel on port 37920 using UTF-8 JSON Lines (one bounded JSON object per line).
- Asynchronous socket handling; the UI thread is never used for network I/O.
- Bounded message size and explicit status/ping commands.
- No Xbox credentials or tokens are stored by this prototype.

## Current protocol messages

Client sends one JSON object per line:
- `{"type":"HELLO","protocol":1}`
- `{"type":"PING","nonce":123}`
- `{"type":"GET_STATUS"}`

Server replies with one JSON object per line. Unsupported operations return an explicit `NOT_IMPLEMENTED`; the server never fabricates login, catalog, entitlement, or streaming success.

## Planned bridge responsibilities

1. Microsoft device authorization and modern HTTPS/TLS on Windows.
2. Account/profile and eligible catalog retrieval, only through supported service interfaces.
3. Compact, paginated responses for the PS2; image resizing and bounded cache.
4. Later research: video conversion/transport compatible with the PS2 IPU.

The PS2 remains the game client. Video conversion is a future feature and must not be confused with executing the game on Windows.

## Build

Open `DARKZserver.sln` or `DARKZserver.csproj` with Visual Studio 2022 / .NET 8 SDK. GitHub Actions publishes a self-contained Windows x64 folder. The first prototype is a LAN server shell, not yet an Xbox-connected bridge.
