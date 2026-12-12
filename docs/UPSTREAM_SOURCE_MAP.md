# Upstream source map

The public Orbita source reviewed for this port is https://github.com/Ruanzinh/orbita (GPL-3.0). The upstream toolchain decision record identifies Sergio Lima as the ADR owner and documents the Xbox 360 Xenon platform.

## Relevant upstream areas

| Upstream path | Responsibility | PS2 port treatment |
|---|---|---|
| `app/h264play/source/login/` | Microsoft sign-in and token handling | Review protocol flow; replace platform storage, TLS, HTTP, and secret handling |
| `app/h264play/source/session/` | Cloud session signaling/state machine | Candidate for carefully isolated portable logic; replace HTTP/socket/runtime dependencies |
| `app/h264play/source/webrtc/` | SDP, ICE, DTLS-SRTP, RTP/RTCP, input data channels | Major feasibility study; PS2 memory/CPU and network stack may be limiting |
| `app/h264play/source/video/` and decoder docs | H.264 decode path | Xenon-specific optimizations cannot be reused; test PS2 decode feasibility independently |
| `app/h264play/source/audio/` | Opus and audio output | Replace Xbox audio output and buffer scheduling |
| `app/h264play/source/input/` | Xbox controller input | Reimplement for DualShock 2 and multitap |
| `app/h264play/source/gpu_present.c` | Xenos GPU presentation | Not portable; write a GS/gsKit renderer |
| `app/h264play/source/tcp_stream.c` | Xbox network/runtime stream integration | Replace with PS2SDK ps2ip and PS2 Ethernet adapter integration |
| `deps/webrtc-xenon/` | Xenon-specific dependency ports and shims | Do not reuse Xenon shims; evaluate each dependency for MIPS/PS2 independently |

## Analysis boundaries

- The source repository is used as a technical reference under GPL-3.0.
- No upstream C source file has been copied into this repository's Build 001.
- The supplied `default.xex` remains a separate Xbox 360 binary; the legacy source tree does not reconstruct that XEX by itself.
- Any future code derived from upstream must retain notices, be marked as modified, and comply with GPL-3.0.
- Never commit Microsoft refresh tokens, beta keys, device secrets, or user account data.

## Primary references

- Upstream source: https://github.com/Ruanzinh/orbita
- Upstream toolchain ADR: https://github.com/Ruanzinh/orbita/blob/main/docs/adr/ADR-001-toolchain.md
- Upstream WebRTC stage notes: https://github.com/Ruanzinh/orbita/blob/main/app/h264play/WEBRTC-STAGE4.md
- PS2SDK: https://github.com/ps2dev/ps2sdk
- PS2DEV toolchain/container: https://github.com/ps2dev/ps2dev
