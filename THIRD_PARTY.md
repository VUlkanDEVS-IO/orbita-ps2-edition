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

The original author and upstream project are credited in the adapted source.\n\nThe following Orbita modules are imported/adapted under GPL-3.0: `login/xbox_auth.c`, `login/login_flow.c`, `login/https.c`, `login/http_parse.c`, `login/cjson/cJSON.c`, `catalog/xc_catalog.c`, `catalog/xcc_image.c`, and `catalog/stb_image.h`. PS2-specific replacements are in `login/xc_port_ps2.c`, `catalog/xcc_port_ps2.c`, and `orbita_login_task.c`. Preserve upstream copyright notices.\n\n## mbedTLS\n\n- Project: Mbed TLS — https://github.com/Mbed-TLS/mbedtls\n- Version used by CI: 3.4.0\n- License: Apache-2.0 (see upstream repository).\n- PS2 profile: `deps/mbedtls-ps2/orbita_ps2_mbedtls_config.h`; built from upstream sources in GitHub Actions.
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
