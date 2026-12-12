# Third-party notices

This file tracks upstream and third-party components used by ORBITA PS2 EDITION.

## Orbita (Xbox 360 cloud-gaming client and XUI)

- Author / upstream maintainer: **Sergio Lima / sergiolimasks**
- Source: https://github.com/Ruanzinh/orbita
- License: GPL-3.0 (see upstream LICENSE)
- Use in this repository: the home-screen hierarchy (hero, horizontal cover rows,
  focused/enlarged selection and status header) is adapted for the PS2.
- PS2 renderer: `src/ps2/xui_ps2.c` is a GSKit-native implementation. It does
  not include the Xbox 360/Xenos framebuffer code.
- Adaptation notes: `docs/ORBITA_XUI_PORT.md`.

The original author and upstream project are credited in the adapted source.
The repository remains GPL-3.0. Preserve these notices and provide the
corresponding source when distributing binaries, as required by GPL-3.0.

## Artwork

`tools/fetch_covers.py` fetches public game artwork during CI and embeds reduced
textures in the PS2 ELF. Artwork remains the property of each game's respective
publisher/platform; it is not relicensed by this project.

## PlayStation 2 SDK and libraries

No PS2SDK source or binary has been vendored in this initial scaffold. Record exact versions, source URLs, and licenses here before bundling any dependency.

## Microsoft / Sony trademarks and services

This is an independent community project. It is not affiliated with, endorsed by, or sponsored by Microsoft or Sony. Use of any cloud service requires the user's own eligible account and compliance with that service's terms.
