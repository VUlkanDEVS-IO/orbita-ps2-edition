# Build 54 — DARKZserver integration checkpoint

## Implemented in source

### PS2 ELF client
- Added `darkz_bridge.c/.h` and linked it into the PS2 ELF.
- Sends UDP discovery `DARKZ_DISCOVER_V1` to port 37919.
- Parses the bridge response and opens TCP port 37920.
- Performs protocol v1 `HELLO` handshake and sends periodic `PING` heartbeats.
- Heartbeat reads are non-blocking so the render/input loop is not held waiting for a reply.
- The PS2 network diagnostic page reports the bridge state.

### Windows DARKZserver
- One-click LAN service with UDP discovery and asynchronous TCP handling.
- Microsoft consumer Device Code flow using the Windows HTTPS stack (TLS policy/ciphers managed by Windows/.NET).
- Requires a real Microsoft Entra app registration Client ID configured as a public client and enabled for personal Microsoft accounts. No Client ID is fabricated or embedded.
- Access token remains in process memory. Refresh token, when issued, is protected with Windows DPAPI for the current Windows user. Tokens are never sent to the PS2.
- Protocol commands: `HELLO`, `PING`, `GET_STATUS`, `GET_PROFILE`, and paged `GET_CATALOG`.
- Catalog/cache layer bounds input cover size to 2 MB, resizes to 128 px width, JPEG quality 68, maximum 48 KB per cover and 24 MB total cache.
- Added a future MPEG-2 UDP packet envelope on port 37921 with sequence number and 90 kHz PTS.

## Explicitly not complete

- Microsoft OAuth success is not an Xbox gamertag/profile. Xbox Live user-token/XSTS exchange and profile APIs have not been integrated.
- There is no connected, supported Xbox Cloud Gaming catalog provider yet. `GET_CATALOG` currently returns an empty page and an explicit provider-not-connected state; the cache is ready for an authorized provider.
- Cover cache code is ready but no real Xbox catalog feed is connected, so no real game covers are being populated from the user's account.
- The MPEG-2 relay is only a packet transport foundation. It does not create an xCloud session, receive/decode WebRTC, transcode video, or produce playable video.
- The PS2 client currently proves discovery, TCP handshake and heartbeat only. It does not yet render profile/catalog data or receive cover/media payloads.
- Pairing/authentication between devices, full reconnect handling, packet-loss recovery and firewall UX still need hardening.

## Required setup and tests
1. Register a Microsoft public client application with personal Microsoft accounts enabled and configure the Client ID in DARKZserver.
2. Build Windows x64 and PS2 ELF with Actions.
3. Connect PC Wi-Fi and PS2 Ethernet to the same LAN; allow DARKZserver through Windows Firewall on Private networks.
4. Run DARKZserver, then launch DARKZ.ELF from OPL.
5. Verify bridge discovery and heartbeat on the DARKZ Ethernet diagnostic page.
6. Validate Microsoft Device Code flow with a real account. Do not infer Xbox profile/catalog access from OAuth alone.
7. Physical PS2 test is required; CI compile success is not hardware validation.
