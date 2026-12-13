# Build 004 — DNS connectivity diagnostic

## Goal

Extend the wired-network qualification screen beyond driver/link/DHCP state by testing DNS resolution from the PS2 EE-side ps2ip stack.

## Included

- Resolve `login.live.com` through the DNS configuration supplied by DHCP.
- Display DNS success/failure independently from DEV9/SMAP, link, and DHCP.
- Display the resolved IPv4 address when available.
- Keep the status wording explicit: DNS resolution is not Microsoft authentication, TLS validation, catalog access, or cloud streaming.

## Architecture

This uses the PS2SDK EE-side TCP/IP architecture: DEV9 + NETMAN + SMAP IOP modules, with ps2ip/lwIP running on the Emotion Engine. DNS and socket APIs belong on the EE side in this architecture. The IOP-resident HTTP filesystem architecture is not mixed into this application.

## Validation

GitHub Actions must compile the ELF and package the OPL development ZIP. A successful CI run proves only that the source compiles and the artifact is packaged.

On a real PS2 Slim:
1. Connect the rear Ethernet port to a router with DHCP and DNS enabled.
2. Launch DARKZ from uLaunchELF or OPL.
3. Open Rede Ethernet.
4. Record driver, physical link, DHCP, DNS, assigned IP, and gateway.
5. Repeat with DNS unavailable to confirm DNS failure is shown separately.

## Not included

- TCP reachability or TLS handshake.
- Microsoft device-code sign-in.
- Xbox catalog/entitlement retrieval.
- WebRTC, video/audio decoding, or playable cloud sessions.

## References

- PS2SDK networking architecture: https://ps2build.dev/pt-br/guide/architecture/networking
- PS2SDK TCP/IP and DNS overview: https://ps2dev.github.io/ps2sdk/

## Credits

DARKZ is an independent PS2 port. Orbita upstream credit: Sergio Lima / sergiolimasks — https://github.com/Ruanzinh/orbita
