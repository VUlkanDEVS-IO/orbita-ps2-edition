# DARKZ Build 56 — Unified Dashboard Specification

This document defines the next product milestone for the Windows companion and native PS2 dashboard. It is an implementation contract, not a claim that every integration is already available.

## Product direction

DARKZ is one experience with two clients:
- Windows: full companion app, account authorization, LAN server, library management, chat/friends UI, media management and service integrations.
- PlayStation 2: native OPL ELF dashboard and in-game companion UI, connected to DARKZserver over Ethernet/Wi-Fi bridge where available.

Both clients share one visual language: Xbox-inspired dark graphite surfaces, restrained green accent, clear typography, large game artwork, consistent focus states, controller-first navigation on PS2, and no debug-looking control grids.

## Windows app information architecture

1. **Home** — profile, recently used games, pinned actions, server/PS2 connection status.
2. **Games** — library, favorites, search, filters and catalog source labels.
3. **Cloud** — official Xbox Cloud Gaming entry point and eligible-title status only when verified by an authorized source. Opening xbox.com/play is a fallback, not a native catalog integration.
4. **Social** — friends, presence, conversations and invitations. Online presence/chat require a real service endpoint; local LAN chat can be implemented independently.
5. **Media** — local MP3 library, queue, playback controls, album art, and separate music/game volume controls where the audio path supports them.
6. **Rewards** — account-linked points only through a supported/authorized data source. Never synthesize balances or automate reward farming.
7. **Settings** — server, network, display, audio, controller, cache and diagnostics.

## PS2 dashboard and in-game companion

- Keep the dashboard native and lightweight for 32 MB EE RAM and 4 MB GS VRAM.
- Home, Games, Social, Media and Settings use the same navigation model as Windows, simplified for 640x448.
- Use cached, downscaled artwork; never load full desktop-sized media into PS2 memory.
- A compact top/side companion panel is a separate loader/resident milestone. A normal OPL ELF dashboard cannot remain on top of an arbitrary game after launching it.
- Overlay visibility shortcut must be configurable and tested against the chosen loader/game combination.
- Music playback must be implemented in a resident audio component before claiming it works while games run. Mixing, ducking, and independent game/music volume are separate engineering tasks; changing dashboard master volume alone is not a per-source mixer.

## Microsoft account flow

- Windows app initiates Microsoft Device Code authorization and opens the verification page in the user's browser.
- The user enters the displayed code on their phone or PC and approves the sign-in.
- Tokens stay on Windows and refresh tokens remain protected with DPAPI. Tokens are never sent to the PS2.
- The PS2 receives only the minimum session/profile presentation data needed by the dashboard.
- Microsoft OAuth success is not proof of Xbox Live/XSTS authentication. Xbox profile, owned entitlements, friends, cloud eligibility and catalog access each require their own supported service calls and validation.

## Shared LAN protocol — planned additions

Keep the existing bounded JSON-lines transport and version it before adding operations. Proposed operations:
- `GET_STATUS`, `GET_PROFILE`, `GET_SETTINGS`
- `GET_LIBRARY`, `GET_CATALOG`, `GET_GAME_DETAILS`
- `GET_FRIENDS`, `GET_MESSAGES`, `SEND_MESSAGE`
- `GET_MEDIA_LIBRARY`, `MEDIA_PLAY`, `MEDIA_PAUSE`, `MEDIA_NEXT`, `MEDIA_SET_LEVELS`
- `GET_REWARDS`

Every response must include a truthful source/state field such as `connected`, `cached`, `not_configured`, `unsupported` or `error`. Never return demo entries as real account data. Bound message sizes, list lengths, artwork sizes and request rates. Add authentication/pairing for LAN control before exposing personal messages or account data.

## Delivery order

### 56A — Visual foundation and account
- Replace the current fixed-position Windows utility layout with a polished navigable shell.
- Implement browser-based Microsoft Device Code sign-in presentation, cancellation, expiry, retry and secure token persistence.
- Add consistent profile state and truthful Xbox connection status.
- Keep the PS2 home screen visually aligned and add controller focus/navigation states.

### 56B — Library and artwork
- Add local game library import and metadata.
- Add artwork transfer/cache protocol with strict PS2 size limits.
- Add catalog providers only where a stable, authorized source exists; preserve official Xbox Cloud Gaming browser fallback.

### 56C — Social
- Implement local LAN chat and friends/pairing first.
- Add internet social features only with a real backend and account/privacy model.
- Add message pagination and safe text bounds for PS2.

### 56D — Music and overlay research
- Implement MP3 indexing/playback in the Windows companion.
- Prototype PS2 MP3 decode and SPU2 output as a separate testable module.
- Design resident/loader integration for the in-game mini-player; validate per game and loader.
- Do not advertise separate game/music volume until independent audio sources can actually be mixed.

### 56E — Rewards and Xbox integrations
- Integrate account points only if a legitimate supported data path exists.
- Validate Xbox Live identity and entitlement/cloud eligibility independently from Microsoft OAuth.
- Keep unsupported data visibly unavailable rather than fabricating it.

## Acceptance criteria

- Windows and PS2 builds compile in CI; no feature is labelled working based only on compilation.
- Screens have coherent spacing, typography, focus, empty/loading/error states and no placeholder-looking debug panels.
- Login is completed in the browser using a user code; secrets remain on Windows.
- LAN pairing is required before personal data is exposed.
- PS2 memory/VRAM budgets are measured.
- Chat, music, cloud catalog, Rewards and in-game overlay each have a separate end-to-end test and explicit support status.
- Release notes distinguish implemented, tested, experimental and unavailable features.
