<div align="center">
  <img src="assets/ciphersms-logo.png" alt="CipherSMS — HodgkinsStudios Sega Master System emulator" width="490" />

  # CipherSMS
  **A C++17 Sega Master System emulator for Linux**  
  *An accuracy-oriented project by HodgkinsStudios*

  **v0.2 · Ubuntu Linux · C++17 · 262/262 tested entries boot · 69 regression suites**
</div>

---

CipherSMS is an independent Sega Master System emulator featuring a standalone shared emulation core (`libCipherSMS.so`), the original GTK3/SDL2 desktop interface, a lightweight X11/headless frontend and a C-compatible API. Version 0.2 focuses on hardware coverage, verified game boot compatibility, and efficient real-time emulation.

## Compatibility

**Complete boot compatibility across the tested collection: 261/261 game ROMs and 1/1 built-in-game BIOS.** Every entry boots and runs through a visually verified title screen, menu or gameplay scene using the selected regional configuration. All 262 entry-point screenshots were reproduced pixel-identically after core optimization and again in the clean v0.2 source build, with zero CPU execution faults. This is a 100% result for the supplied collection and the tested execution interval, not a claim that every published dump, revision, or complete playthrough is flawless.

See [compatibility and validation](docs/COMPATIBILITY.md) for the full scope, [individual ROM results](docs/COMPATIBILITY.csv), and remaining hardware accuracy limitations.

## Features

| Area | Implementation |
| --- | --- |
| CPU | Z80 execution, interrupts, undocumented state and machine-cycle timing |
| Video | SMS1/SMS2 VDP revisions, Mode 4 and legacy modes, sprites, PAL/NTSC timing |
| Audio | SN76489 PSG and optional YM2413 FM; 44.1 kHz mono PCM |
| Media | Eight mapper profiles, SRAM, optional BIOS including banked layouts, card and expansion ROM support |
| ROM loading | `.sms`, `.bin`, `.rom` and single-ROM `.zip` files with CRC validation |
| Desktop | Existing GTK3/SDL2 menus, ROM/BIOS loading, keyboard/gamepad bindings, FM selection, resizable window |
| Portable | X11/headless execution, optional SDL2 runtime audio, hardware/profile selection, exact-average frame pacing, WAV and screenshot capture |
| Integration | Shared core, C ABI v1 with 59 exported functions; save-state format v15 |
| Development | CMake, Makefile, Code::Blocks, 69 registered regression suites on an X11-enabled build |

Save states and advanced hardware configuration are available through the core API; not every core feature is exposed in the desktop menus. See the [user guide](docs/USER_GUIDE.md).

## Build and run on Ubuntu

```bash
sudo apt update
sudo apt install build-essential cmake pkg-config zlib1g-dev libgtk-3-dev libsdl2-dev libx11-dev
./build_emulator.sh
./build-emulator/CipherSMS
```

The existing GTK3/SDL2 frontend requires its development packages. Alternatively, use the lightweight X11 frontend:

```bash
./build_portable.sh x11
./build-portable-x11/CipherSMS_Portable --audio --ntsc /path/to/game.sms
```

For European games that require PAL timing, use `--pal`. For headless operation, run `./build_portable.sh headless` and launch the resulting executable with `--headless`. SDL2 runtime audio is optional for X11 (`libsdl2-2.0-0` on Ubuntu).

To build development targets and run tests:

```bash
./build.sh
# Optional instrumented Debug build:
./build.sh --sanitizers
```

See [build and validation](docs/BUILD_AND_VALIDATION.md) for dependency-light builds and Code::Blocks usage.

## Performance and validation

| Validation | Result |
| --- | --- |
| Visual entry compatibility | 262/262 entries (including firmware) |
| Release regression suites | 69/69 with X11 enabled |
| Independent sampled Z80 cases | 2,880/2,880 |
| Independent VDP diagnostics | 54/55 per SMS1/SMS2 PAL/NTSC profile |
| Core optimization | +8.1% geometric-mean throughput across nine benchmark titles |
| Portable presentation | ~74–75% less emulator-process CPU time in two paired paced tests |
| Sustained portable timing | 59.923 FPS NTSC; 49.701 FPS PAL in 30-second virtual-display runs |

Benchmarks were performed on an AMD EPYC virtual host, not a minimum-spec PC. The original GTK3/SDL2 frontend still requires interactive acceptance testing. The project is not certified cycle-accurate; see [compatibility and validation](docs/COMPATIBILITY.md).

## Documentation

- [User guide](docs/USER_GUIDE.md) — controls, media and settings
- [Build and validation](docs/BUILD_AND_VALIDATION.md) — build options and regression tests
- [Compatibility and validation](docs/COMPATIBILITY.md) — complete tested collection, methodology, performance and limitations
- [Core API](docs/PORTABLE_CORE_API.md) — embedding and hardware configuration
- [Changelog](CHANGELOG.md) · [Contributing](CONTRIBUTING.md) · [Notices](NOTICE.md)

## Legal

CipherSMS is an independent, unofficial project and is not affiliated with or endorsed by Sega. Sega and Sega Master System are trademarks of their respective owners. No commercial ROMs or BIOS files are bundled. Obtain your own media lawfully.

Copyright © 2026 HodgkinsStudios. The original project software is released under the [MIT License](LICENSE); third-party components retain their respective licenses. See [notices](NOTICE.md).
