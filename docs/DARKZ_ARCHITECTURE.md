# DARKZ architecture and staged implementation

## Target
Native PS2 application launched as an ELF from OPL on a PS2 Slim. The console connects directly to a router using its rear Ethernet jack. No companion PC or phone is assumed in the final topology.

## System layers
1. **PS2 shell** — GSKit UI, DualShock 2 navigation, settings, local persistence and OPL packaging.
2. **Network** — DEV9/SMAP + NETMAN + ps2ip; validate DHCP, DNS, TCP, TLS, MTU, throughput and long-running stability on hardware.
3. **Identity** — use only an officially supported Microsoft device authorization flow. A QR code is a presentation of the official verification URI and user code, not a custom login form. Never ask the user to type an Xbox password into DARKZ.
4. **Catalog** — retrieve only catalog and entitlement data exposed through supported interfaces. Cache metadata and favorites locally. Refresh after account changes; newly purchased titles appear only if eligible for cloud play.
5. **Session control** — cloud-session negotiation only after an officially supported and documented client path is established. Do not assume private browser APIs are available to a homebrew client.
6. **Media** — evaluate video codec, resolution, frame rate, audio codec, buffering, input latency and memory/CPU budget on the real PS2. No stream is considered working until end-to-end playback and controller input are measured on hardware.

## Feasibility constraints
- The PS2 Emotion Engine is a MIPS R5900 platform with tight memory and compute budgets; Xbox 360 binaries and modern browser runtimes cannot be reused.
- Current PS2 homebrew does not provide a modern browser stack or a drop-in Xbox Cloud Gaming decoder.
- A PC/phone gateway would violate the intended standalone topology and is therefore only a separate research fallback, not the product architecture.
- Xbox Cloud Gaming availability is controlled by Microsoft, region, subscription, account entitlement and per-title cloud eligibility. Purchased games are not universally streamable.

## Milestones
- **DARKZ-001: clean identity and build** — project branding, reproducible PS2 ELF build, OPL ZIP, CI artifact.
- **DARKZ-002: stable console shell** — verified boot, menu, R3+Start quick menu, controller mapping, settings and local storage.
- **DARKZ-003: network qualification** — real-console Ethernet, DHCP, DNS, TCP/TLS, throughput and latency tests.
- **DARKZ-004: account/catalog feasibility** — prove official device authorization and supported catalog/entitlement access without exposing secrets.
- **DARKZ-005: media feasibility** — decoder and audio proof-of-concept with measured resource usage.
- **DARKZ-006: end-to-end cloud session** — only after the identity, service protocol and media gates pass.

## Release policy
CI success means compilation and packaging succeeded. It does not mean Xbox login, catalog sync, cloud sessions, video decode or game playback work. Physical PS2 testing is mandatory for each hardware-dependent milestone.
