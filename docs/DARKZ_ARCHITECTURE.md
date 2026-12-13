# DARKZ architecture — PS2 client + Windows LAN bridge

## Topology
- **PS2:** native DARKZ ELF launched by OPL. It owns the dashboard, navigation, game selection, controller input and display.
- **Windows PC:** separate DARKZserver application, connected to the same home router. It performs network bridging and future service/media work.
- **Internet/Xbox services:** remote identity, catalog and (only if supported/eligible) cloud game execution.

DARKZserver is not an emulator, game launcher or local game host. It must not execute Xbox or PS2 games on the PC. It only brokers requests and data between the console and remote services.

## LAN protocol prototype
- UDP discovery port **37919**. PS2 sends `DARKZ_DISCOVER_V1`; bridge responds `DARKZ_SERVER_V1|<IPv4>|37920`.
- TCP port **37920**, `NoDelay`, asynchronous handling, UTF-8 JSON Lines with an 8 KiB message bound.
- Initial commands: `HELLO`, `PING`, `GET_STATUS`.
- Unknown commands return `NOT_IMPLEMENTED`; no fake authentication/catalog success.
- This protocol is a prototype contract and must be versioned before adding catalog, profile, cache or media messages.

## Responsibilities
### Windows DARKZserver
1. Modern HTTPS/TLS and Microsoft device authorization.
2. Account/profile and eligible catalog retrieval through supported interfaces.
3. Compact/paginated responses, bounded cover cache and image resizing.
4. Later research: low-latency media transport/conversion compatible with the PS2 IPU.
5. No game execution, emulation, credential logging or token exposure to the UI.

### PS2 DARKZ ELF
1. Discover and pair with the bridge on the local network.
2. Render login state, profile and paginated library data.
3. Request only visible cover art; maintain a strict RAM/VRAM budget.
4. Send controller input and receive compact bridge/media data in future milestones.

## Latency and reliability
- Keep LAN sockets asynchronous and avoid blocking the WinForms UI.
- Use TCP_NODELAY for small control messages; reserve UDP for discovery and later real-time traffic where loss/reordering can be handled.
- Bound packet/message sizes, queue depths, image dimensions and cache memory.
- Prefer incremental catalog pages and on-demand artwork over large JSON/image batches.
- Measure round-trip latency and end-to-end input-to-display latency on actual hardware; do not claim a target FPS/latency before measurement.

## Milestones
- **DARKZ-001:** PS2 dashboard and reproducible OPL build.
- **DARKZ-002:** Windows DARKZserver one-click LAN shell and protocol discovery.
- **DARKZ-003:** PS2-to-bridge discovery, pairing and health checks.
- **DARKZ-004:** Microsoft device authorization, profile and supported catalog/entitlement integration.
- **DARKZ-005:** bounded cover cache and library UI.
- **DARKZ-006:** IPU/media proof-of-concept and measured latency.
- **DARKZ-007:** end-to-end cloud session only after service, media and real-console validation.

## Release policy
CI success means compilation and packaging succeeded. It does not mean Xbox login, catalog sync, cloud sessions, video decode or game playback work. Physical PS2 testing is mandatory for each hardware-dependent milestone.
