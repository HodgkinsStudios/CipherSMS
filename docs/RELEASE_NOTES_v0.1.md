# CipherSMS v0.1 — Source release notes

**HodgkinsStudios · Sega Master System emulation · Linux / C++17**

This is the first **source-release candidate** for CipherSMS. It brings together the separated C++17 emulator core, GTK3/SDL2 desktop frontend, automated tests and consolidated documentation. The project remains experimental; some games and timing-sensitive diagnostics may not behave like original Master System hardware.

## Highlights

- Reusable `libCipherSMS.so` with a versioned C ABI.
- Raw ROM and strict single-ROM ZIP loading (`.sms`, `.bin`, `.rom`; stored or Deflate compression).
- Z80, VDP Mode 4, sprite and PSG implementations, several cartridge mapper paths, SRAM and core-level portable v1 save states.
- Keyboard and gamepad input controls, GUI file selection and nearest-neighbor display scaling in the Linux frontend source.
- Development builds through CMake/Makefile/Code::Blocks and an emulator-only build script that excludes test binaries.
- 39/39 CTest suites passed in both the recorded CP17 and fresh v0.1 Release/sanitizer validation; *this is not a whole-system accuracy rating*.

## How to build

```bash
sudo apt update
sudo apt install build-essential cmake pkg-config zlib1g-dev libgtk-3-dev libsdl2-dev
./build_emulator.sh
./build-emulator/CipherSMS
```

`./build.sh` builds development/test tools and runs regression tests. Both scripts are documented in [Build & validation](BUILD_AND_VALIDATION.md).

## Important limitations

GTK3/SDL2 GUI runtime and complete game compatibility are **not** certified in this release candidate. VDP dot timing, some CPU/bus edge behavior, analog PSG reproduction and exact mid-tile save-state restoration are outstanding. Commercial games/BIOS are not provided. No source license has yet been selected by the project owner.

See [full audit](SYSTEM_COMPLETENESS_ACCURACY_AUDIT.md), [validation results](VALIDATION_RESULTS.md) and [release readiness](RELEASE_READINESS.md).
