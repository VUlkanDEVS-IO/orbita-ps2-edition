# Build 001 — PS2 native bootstrap

## Scope

Build a native MIPS R5900 PlayStation 2 ELF with PS2SDK. This milestone verifies the compiler, linker, PS2 executable format, and a minimal on-screen diagnostic menu.

## Included

- PS2SDK EE application entry point.
- Screen initialization through PS2SDK debug library.
- Visible project/build identification.
- Explicit status labels for Ethernet and streaming (both not implemented).

## Not included

- Ethernet initialization or DHCP.
- HTTP, TLS, Microsoft authentication, or cloud catalog.
- WebRTC, H.264, Opus, or game streaming.
- DualShock 2 input mapping.
- OPL-specific configuration, ISO packaging, or USB installer.

## Build

GitHub Actions downloads the official prebuilt PS2DEV Ubuntu toolchain release:

```sh
export PS2DEV="$HOME/ps2dev"
export PS2SDK="$PS2DEV/ps2sdk"
export PATH="$PS2DEV/bin:$PS2DEV/ee/bin:$PS2DEV/iop/bin:$PS2DEV/dvp/bin:$PS2SDK/bin:$PATH"
cd src/ps2
make clean
make
```

The output is `ORBITA_PS2.ELF`.

## Hardware validation

After a successful CI build, test the ELF on real hardware through uLaunchELF first, then configure an OPL application entry. Record console model, network adapter model, video mode, launch method, and any screen/output errors.

A successful CI build does not prove OPL compatibility or real-console stability.

## CI result

- Workflow: https://github.com/VUlkanDEVS-IO/orbita-ps2-edition/actions/runs/49033260666
- Result: successful build and ELF verification.
- Artifact: `ORBITA-PS2-BUILD-001.zip` containing `ORBITA_PS2.ELF`.
- ELF size: 1,259,000 bytes.
- SHA-256: `5cf6dbcd24517f0027983f15a9ff2f6a50864a473796ccc9ad8864e92698d64e`.
- Host `file` identifies it as ELF 32-bit LSB MIPS, N32 MIPS-III, statically linked.
- Physical-console test: pending.
