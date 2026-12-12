# Reverse-engineering notes

## Supplied artifact

The working PC folder reported by the project maintainer is:

`C:\Users\User\Downloads\orbita`

It contains:
- `default.xex` — Xbox 360 executable (6,733,824 bytes)
- `GC00000000.asset` — associated asset file
- `orbita-capa.png` — artwork

The XEX was fingerprinted without modifying it. SHA-256: `3dce7485db37d2e3f00e01c6b4092fedb8f3db1f19d19dd5471ffa133a5fcc50`. This matches an independently published analysis of Orbita 1.1.0 XEX. Executable metadata and disassembly are still pending. The originals must remain untouched; all analysis should use copies and record hashes.

## Important distinction

The public legacy source at `https://github.com/Ruanzinh/orbita` describes a **libxenon / Xbox 360 PowerPC** application. The supplied `default.xex` is a distinct XEX release. The supplied `default.xex` is also an Xbox 360 executable. Neither is a native PS2 program.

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
- The Windows environment inspection found Git and Python 3.12, but CMake, Ninja, 7-Zip, LLVM inspection tools, and XEX utilities were not on PATH. PS2SDK/toolchain availability has not yet been established. A direct `git clone` from the PC failed because the PC could not reach `github.com:443`; repository edits are being made through the connected GitHub integration.
- No disassembly, decompilation, or executable modification has been performed yet.

## Local read-only XEX header/string inspection

The PC-side Python inspection (no file modification) confirmed:

- Magic: `XEX2`.
- Module flags: `0x00000001`.
- PE image offset: `0x00004000`.
- Security-info offset: `0x00000078`.
- Optional-header count: `12`.
- Entry point optional header: key `0x00010100`, value `0x82290398`.
- Image base optional header: key `0x00010201`, value `0x82000000`.
- Import-library table optional header: key `0x000103FF`, value `0x3934`.
- Visible import-library names in the file: `XAPILIB`, `XBOXKRNL`, `XGRAPHC`, `XAUDIO2`, `XAPOBA`, `NUIAUD`, `XMCORE`, `LIBCPMT`; executable imports also name `xam.xex` and `xboxkrnl.exe`.

This confirms the executable is an Xbox 360 XEX with Xbox system/runtime dependencies. The inspection was limited to the XEX2 header, optional-header table, SHA-256, and printable strings. It is **not** a full disassembly or decompilation, and no code was patched or executed.
