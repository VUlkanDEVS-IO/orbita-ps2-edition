# DARKZ — Phase 01: Series Dashboard Visual

## Goal
Replace the older Orbita/Xbox 360-style home composition with a dashboard whose visual reference is the Xbox Series S home screen, adapted to the PlayStation 2 GSKit renderer and 640x448 output.

## Implemented in this pass
- Dark dashboard background and compact top navigation.
- HOME / GAME PASS / JOGOS / SOCIAL navigation labels.
- Profile tile and ENZOLAS140 gamertag placeholder.
- Large featured game panel using the selected game's embedded hero artwork.
- Primary and secondary action tiles.
- Pinned shortcut row: Game Pass, Biblioteca, Amigos and Configurações.
- Recent games row with green focus frame and selected tile enlargement.
- Social/network presence strip reserved for the later network phase.
- Build-time PNG preview generation for four focus positions.

## Screenshot workflow
GitHub Actions runs `tools/fetch_covers.py` to create the exact cover/hero artwork embedded in the PS2 ELF, then runs `tools/render_dashboard_screenshots.py` to export review PNGs to `preview/series-dashboard/`.

The preview renderer uses the same 640x448 geometry, labels, focus positions and artwork generated for the build. It is a host-side visual companion, not a literal framebuffer capture from a physical PS2. The actual console output remains the GSKit renderer in `src/ps2/xui_ps2.c`; physical-console verification is still required.

## Not implemented in this phase
Xbox account authentication, friends presence, chat, party voice, invitations and Cloud Gaming streaming remain later network/service work. The SOCIAL tile is currently a visual placeholder and must not be represented as functional.

## Credits
The Orbita XUI layout inspiration is credited to Sergio Lima / sergiolimasks. DARKZ's PS2 renderer is a separate GSKit implementation.
