# Porting matrix — Xbox 360 Orbita to PlayStation 2

This is a clean native port/reimplementation plan. The Xbox 360 binary is not a PS2 executable.

## Platform differences

| Area | Orbita Xbox 360 | PlayStation 2 target | Decision |
|---|---|---|---|
| CPU | Xenon PowerPC 64-bit big-endian, VMX128 | Emotion Engine MIPS R5900, little-endian | Recompile/rewrite; no binary reuse |
| Executable | Xbox XEX / legacy Xenon ELF | PS2 ELF | Build with PS2SDK |
| Runtime | libxenon / Xbox kernel interfaces | PS2SDK EE/IOP libraries | Replace platform layer |
| Graphics | Xenos GPU, Xbox-specific presentation | Graphics Synthesizer / gsKit | New renderer and texture path |
| Network | Xbox network stack and Xenon-specific socket port | PS2SDK ps2ip / Ethernet adapter | Reimplement and test DHCP/TCP/DNS |
| Video | FFmpeg H.264 path tuned for Xenon/VMX128 | No matching VMX128; strict RAM/CPU budget | Treat decode as a major feasibility gate |
| Audio | Opus path and Xbox audio output | PS2 sound/IOP path | Rework audio output and buffering |
| Input | Xbox controller/GIP | DualShock 2 / multitap | New mapping and polling |
| Session protocol | xCloud HTTP signaling + WebRTC | Potentially portable protocol layer over PS2 networking | Isolate and port only after network tests |

## Reusable concepts (not binaries)

- Game catalog data model and navigation concepts.
- Session state-machine concepts and retry/error handling.
- Protocol message formats, where documented and permitted by the upstream license.
- Portable parsers and algorithms after removing Xbox-specific dependencies.

## Must be replaced

- Xenon/PowerPC assembly, VMX128 optimizations, and Xbox kernel imports.
- Xenos GPU code and shader microcode.
- Xbox controller/GIP handling.
- Xbox-specific thread, lock, timer, storage, and socket shims.
- H.264 decoder optimizations that depend on Xenon/VMX128.

## Network and streaming strategy

1. Start with PS2SDK wired Ethernet initialization and a small TCP/DNS diagnostic.
2. Measure throughput, packet loss, memory use, and CPU time on the actual PS2.
3. Add a small HTTP client and TLS only after the basic stack is stable.
4. Evaluate whether the PS2 can sustain any useful video decode profile.
5. Keep a PC gateway as an optional experiment, not a requirement or an assumed solution.
6. Do not claim xCloud login/session compatibility until a supported, working end-to-end path has been validated.

PS2SDK documents a TCP/IP stack and DNS support compatible with the PS2 Ethernet Adapter. This does not itself guarantee the performance or compatibility required by WebRTC/cloud gaming.

## Feasibility gate

The first deliverable is not cloud streaming. It is a PS2 ELF that boots, renders a menu, reads DualShock 2 input, initializes wired Ethernet, obtains network configuration, and reports measured network statistics. Cloud protocol and media work proceeds only after those tests pass.
