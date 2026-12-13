# DARKZ standalone architecture — direct PS2 Ethernet

## Product requirement

The final product is a single native PS2 ELF launched by OPL. It connects to the internet through the PS2 Ethernet adapter and router. It must not require a Windows application, LAN bridge, PC proxy or PC-side login helper.

## Target topology

```
PlayStation 2 (DARKZ.ELF)
  ├─ DEV9 / SMAP / PS2IP
  ├─ DHCP + DNS
  ├─ Native HTTPS/TLS + certificate validation
  ├─ Microsoft device-code OAuth shown on TV
  ├─ Token/session storage on memory card or supported USB
  ├─ Account/profile/avatar
  ├─ Friends/presence/chat (only through supported service interfaces)
  ├─ Paginated catalogue/library + on-demand artwork
  └─ Native GSKit dashboard and DualShock 2 UI
           │
           └── Ethernet → router → internet/service endpoints
```

No Windows companion participates in the final runtime.

## Existing code versus target

### Already present in the repository
- `main.c` loads DEV9, NETMAN and SMAP, initializes PS2IP, requests DHCP and resolves `login.live.com`.
- GSKit dashboard, DualShock 2 input and basic local settings UI.
- A legacy `darkz_bridge.c` that discovers a Windows server over UDP and exchanges JSON lines over TCP.

### Not implemented yet
- A PS2SDK-compatible TLS implementation with certificate validation and working entropy source.
- HTTPS client (timeouts, bounded response sizes, form encoding, redirects policy).
- Microsoft OAuth device-code flow executed directly by the ELF.
- Safe token persistence and account switching on PS2.
- Xbox identity/XSTS and supported profile, avatar, friends, presence, chat and entitlement/catalogue integrations.
- Network-driven artwork download, image decoding, memory budgeting and cache eviction.
- Any working Xbox Cloud Gaming session or media decoder pipeline.

The current bridge is a temporary development dependency. Do not describe the product as standalone until all required requests run directly from the PS2 and the bridge is removed from the runtime/build.

## Implementation sequence

1. **Network foundation:** validate Ethernet, DHCP, DNS, reconnect and bounded nonblocking socket behavior on a physical PS2.
2. **TLS/HTTPS foundation:** integrate a PS2SDK-compatible TLS library; validate certificate chains, hostname, clock handling, entropy and memory use. Never disable certificate verification to make login appear to work.
3. **Native Microsoft device flow:** request a device code, display the user code and verification URL on the TV, poll token status, handle expiry/slow-down/denial and keep secrets out of logs.
4. **Account session:** persist refresh token with best-effort protection appropriate to PS2 storage; document that the console has no secure enclave. Add sign-out and account reset.
5. **Live account panel:** retrieve and render verified gamertag, avatar and profile fields. No fabricated identity or placeholder presented as live.
6. **Social:** add friends, presence, profile details and chat only after confirming supported, authorized service interfaces. Show clear offline/unavailable states.
7. **Online library:** paginate metadata, fetch artwork on demand, resize/cache within EE RAM and GS VRAM limits, and handle rate limits/offline cache.
8. **Remove bridge:** delete Windows discovery/client dependencies from the PS2 runtime and release package only after direct PS2 requests pass tests.
9. **Cloud play research:** separately validate service access, transport, codecs, DRM and input latency. Do not promise xCloud playback based on login/catalogue success.

## Engineering constraints and acceptance

- The PS2 has very limited RAM and texture memory; all network payloads, JSON, image dimensions, caches and queues must be bounded.
- Network work must not block the controller/render loop. Use explicit timeouts and incremental state machines.
- Never log access/refresh tokens or device credentials.
- CI compilation is not physical-console validation. Each network/authentication milestone requires a real PS2 + Ethernet test and sanitized diagnostics.
- Microsoft OAuth completion is not equivalent to Xbox Live/XSTS authentication, service entitlement or cloud-game session creation.
