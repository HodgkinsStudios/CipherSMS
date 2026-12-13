<div align="center">
  <img src="assets/ciphersms-logo.png" alt="CipherSMS — HodgkinsStudios Sega Master System emulator" width="490" />

  # CipherSMS
  **A C++17 Sega Master System emulator for Linux**

  *An accuracy-oriented project by HodgkinsStudios*

  **v0.4.2 pre-release · Ubuntu Linux · C++17 · 262/262 verified ROM entries · 73 regression suites**
</div>

---

CipherSMS is an independent Sega Master System emulator featuring a standalone shared emulation core (`libCipherSMS.so`), a modern CipherNES-style SDL2 desktop interface, a lightweight X11/headless frontend and a C-compatible API. Version 0.4.2 standardizes generated user files and folders in both frontends, building on the v0.4.1 UI modernization. All existing emulation and host functionality is retained, including automatic rewind during supported gameplay.

## What’s new in v0.4.2

- Generated application data defaults to `~/.local/share/HodgkinsStudios/CipherSMS/`, independent of the executable and launch directory.
- Desktop creates `config/`, `BIOS/`, `Saves/`, `SaveState/`, `Screenshots/`, `Videos/`, `TAS/`, `Cheats/` and `Audio/`. Portable ROM SRAM shares `Saves/` and the desktop ROM identity; bare output names route to the matching data folder.
- Absolute `XDG_DATA_HOME`, explicitly chosen recording folders and explicit CLI output paths remain supported. Relative or missing environment paths cannot redirect automatic files into the launch directory. `--no-sram` retains stateless portable runs.
- Existing save formats, core and public ABI are unchanged. All 73 local regression suites passed; the v0.4.1 ROM replay remains the compatibility baseline.

## v0.4.1 frontend highlights

- Unified File, Emulation, View, Settings, Tools and Help menus, with keyboard navigation (Ctrl+F1).
- System, Light and Dark appearance; modern optional Cairo typography with bitmap fallback, redesigned welcome screen, status bar, dialogs and controller/cheat tools.
- Seven-category preferences, direct SMS peripheral selection and confirmation before applying hardware changes to a loaded game.
- Existing saves, state slots, controller bindings, BIOS, TAS, screenshots, AVI, cheats and rewind continue to use the original formats and data directories.
- Byte-identical core library, all 73 regression suites passing and a fresh 262/262-entry RGB-hash replay.

## Compatibility

**Fresh v0.4.1 full-collection verification (2026-12-12 EST): 262/262 entries passed.** All 261 cartridge ROMs and the Hang-On built-in-game BIOS from the supplied Cylum Sega Master System collection reached their previously visually reviewed title screen, menu or gameplay entry. The new headless Release run executed 225,000 frames, reproduced all 262 reference entry captures pixel-identically and reported zero CPU faults at entry. No ROMs failed or remained inconclusive.

See the [complete per-ROM compatibility table](docs/COMPATIBILITY.md#complete-rom-compatibility-table) for exact filenames, regional profiles, verified entry points, frame numbers and individual statuses. The [historical machine-readable CSV](docs/COMPATIBILITY.csv) preserves ROM SHA-256 hashes and the original replay evidence. The [v0.4.1 replay CSV](docs/COMPATIBILITY_041_REPLAY.csv) records the fresh per-ROM results. These results establish entry compatibility for this collection, not flawless full playthroughs or exhaustive hardware accuracy.

## Features

| Area | Implementation |
| --- | --- |
| CPU | Z80 execution, interrupts, undocumented state and machine-cycle timing |
| Video | SMS1/SMS2 VDP revisions, Mode 4 and legacy modes, sprites, PAL/NTSC timing |
| Audio | SN76489 PSG and optional YM2413 FM; 44.1 kHz mono PCM |
| Media | Eight mapper profiles, SRAM, optional BIOS including banked layouts, card and expansion ROM support |
| ROM loading | `.sms`, `.bin`, `.rom` and single-ROM `.zip` files with CRC validation |
| Desktop | Modern themes, unified CipherNES-style menus, native file/folder chooser, SMS profiles, input remapping, fullscreen modes, five state slots, always-enabled rewind, TAS, cheats, PNG and AVI capture |
| Portable | X11/headless execution, optional SDL2 runtime audio, hardware/profile selection, exact-average frame pacing, WAV and screenshot capture |
| Integration | Shared core, C ABI v1 with 62 exported functions; save-state format v15 |
| Development | CMake, Makefile, Code::Blocks, 73 registered regression suites on an X11-enabled build |

Save states, hardware configuration, PSG/FM output controls and recording are accessible through dedicated desktop menus. Toggle and radio indicators are right-aligned. The seven-category Preferences screen is under Settings. Native file and folder dialogs run in a separate helper process that closes before emulation resumes. See the [user guide](docs/USER_GUIDE.md).

## Download

[GitHub Releases](https://github.com/HodgkinsStudios/CipherSMS/releases) — Linux x86-64 pre-release archives and SHA-256 checksums. The automated release build uses Ubuntu 22.04; see the [pre-release notes](docs/PRERELEASE_042.md) for scope and limitations.

## Build and run on Ubuntu

```bash
sudo apt update
sudo apt install build-essential cmake zlib1g-dev libsdl2-2.0-0 libgtk-3-0
./build_emulator.sh
./build-emulator/CipherSMS
```

The desktop loads SDL2 at runtime and GTK3 at runtime for native file/folder selection; GTK3 and SDL2 development headers are not required. Cairo (`libcairo2`) is optional and the original bitmap renderer is used if unavailable. On newer Ubuntu releases the GTK3 runtime package may be named `libgtk-3-0t64`. Alternatively, install `libx11-dev` and use the lightweight X11 frontend:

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
| Visual entry compatibility (fresh v0.4.1 sweep) | 262/262 entries; 225,000 frames; 262/262 pixel matches; zero CPU faults |
| Release regression suites (v0.4.2) | 73/73 with X11 enabled |
| Default storage paths (v0.4.2) | PASS — isolated-home desktop/portable tests, legacy SRAM and explicit overrides |
| Desktop rewind migration (v0.4.1) | PASS — legacy disabled preference ignored; rewind and forward resumption verified |
| Independent sampled Z80 cases | 2,880/2,880 |
| Independent VDP diagnostics | 54/55 per SMS1/SMS2 PAL/NTSC profile |
| Core optimization | +8.1% geometric-mean throughput across nine benchmark titles |
| Portable presentation | ~74–75% less emulator-process CPU time in two paired paced tests |
| Sustained portable timing | 59.923 FPS NTSC; 49.701 FPS PAL in 30-second virtual-display runs |

The ROM sweep is from v0.4.1; the 73-suite regression and storage tests are fresh v0.4.2 results. The independent diagnostics and benchmarks are inherited results. Benchmarks were performed on an AMD EPYC virtual host, not a minimum-spec PC. The redesigned desktop and repeated native dialog lifecycle have been exercised under Xvfb with SDL dummy audio; physical controller, monitor, audio and lower-powered-host verification remain outstanding. The project is not certified cycle-accurate; see [compatibility and validation](docs/COMPATIBILITY.md).

## Documentation

- [User guide](docs/USER_GUIDE.md) — controls, media and settings
- [Build and validation](docs/BUILD_AND_VALIDATION.md) — build options and regression tests
- [Compatibility and validation](docs/COMPATIBILITY.md) — complete tested collection, methodology, performance and limitations
- [Core API](docs/PORTABLE_CORE_API.md) — embedding and hardware configuration
- [Changelog](CHANGELOG.md) · [Contributing](CONTRIBUTING.md) · [Notices](NOTICE.md)

## Legal

CipherSMS is an independent, unofficial project and is not affiliated with or endorsed by Sega. Sega and Sega Master System are trademarks of their respective owners. No commercial ROMs or BIOS files are bundled. Obtain your own media lawfully.

Copyright © 2026 HodgkinsStudios. The original project software is licensed under the [MIT License](LICENSE); third-party components retain their respective licenses. See [notices](NOTICE.md).
