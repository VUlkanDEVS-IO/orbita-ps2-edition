# Reverse-engineering notes

## Supplied artifact

The working PC folder reported by the project maintainer is:

`C:\Users\User\Downloads\orbita`

It contains:
- `default.xex` — Xbox 360 executable (6,733,824 bytes)
- `GC00000000.asset` — associated asset file
- `orbita-capa.png` — artwork

The files have been inspected by directory listing only at this stage. A SHA-256 fingerprint and executable metadata are pending. The originals must remain untouched; all analysis should use copies and record hashes.

## Important distinction

The upstream public legacy ELF source is a **libxenon / Xbox 360 PowerPC** application. The supplied `default.xex` is also an Xbox 360 executable. Neither is a native PS2 program.

The PS2 target is MIPS R5900 and requires PS2SDK-compatible code and a PS2 ELF. XEX-to-ELF renaming or generic format conversion does not translate CPU instructions, system calls, graphics, audio, networking, or controller APIs.

## Analysis plan

1. Record SHA-256, file size, and provenance for each supplied artifact.
2. Identify XEX container metadata, imports/exports, sections, and entry point using lawful analysis tools.
3. Separate protocol concepts and portable algorithms from Xbox-specific platform code.
4. Review upstream source and its GPL-3.0 license; retain notices for any reused code.
5. Implement equivalent PS2-native modules rather than copying incompatible Xbox binaries.
6. Keep proprietary credentials, account tokens, and personal data out of source control and logs.

## Current findings

- The supplied directory contains a `default.xex`, not the upstream source tree.
- The Windows environment inspection found Git, but CMake was not on PATH. PS2SDK/toolchain availability has not yet been established.
- No disassembly, decompilation, or executable modification has been performed yet.
