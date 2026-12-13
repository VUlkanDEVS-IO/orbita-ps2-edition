# DARKZ — PS2 Standalone Dashboard

DARKZ is a native PlayStation 2 ELF launched from OPL. The target architecture is **standalone operation over the PS2 Ethernet port**: no Windows companion, no PC relay and no PC-side login process.

## Standalone target

The PS2 owns the complete experience:
- Ethernet initialization, DHCP, DNS and native HTTPS/TLS.
- Microsoft device-code sign-in displayed directly on the television.
- Account identity: gamertag, avatar and profile information.
- Friends, presence, profiles and chat where supported by accessible services.
- Online dashboard, library/catalogue metadata, artwork and notifications.
- Local settings for network, display, audio, controls, theme and account.

Account/profile/social/catalogue data and artwork should be fetched on demand from network services and cached within strict PS2 memory/storage limits. The UI must clearly distinguish live account data from local placeholders or cached artwork.

## Current implementation (honest status)

- Native PS2 ELF initializes DEV9/SMAP, requests DHCP and resolves `login.live.com`.
- The current `darkz_bridge.c` is still a Windows DARKZserver UDP/TCP client. **Standalone migration is not complete yet.**
- Native HTTPS/TLS, Microsoft OAuth device flow on the PS2, Xbox identity/XSTS, live profile/friends/chat/catalogue providers and secure token persistence are not implemented.
- The existing dashboard is a visual shell. Its profile/social shortcuts are not yet backed by live account data.
- Xbox Cloud Gaming streaming is not implemented. OAuth sign-in alone does not provide an xCloud session; media transport, decoding and service compatibility require separate validation on real hardware.

## Migration rule

Do not remove the Windows bridge from release/build dependencies until native PS2 HTTPS, authentication and all required data paths replace it. The end state remains bridge-free; keeping the old bridge temporarily is a development fallback, not the product architecture.

## Build and artifacts

- PS2 OPL ELF and ZIP: [Build DARKZ PS2](https://github.com/VUlkanDEVS-IO/orbita-ps2-edition/actions/workflows/build-ps2.yml)
- Legacy Windows bridge workflow (temporary development fallback): [Build DARKZserver](https://github.com/VUlkanDEVS-IO/orbita-ps2-edition/actions/workflows/build-darkzserver.yml)

A successful CI run proves compilation and packaging only. It does not prove Microsoft login, live social data, chat, cloud streaming or physical-console networking.

## Credits

DARKZ project: VUlkanDEVS-IO. The earlier Orbita project is an inspiration/reference only; original creator credit remains with Sergio Lima / sergiolimasks: https://github.com/Ruanzinh/orbita.
