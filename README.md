<p align="center">
  <img src="assets/ciphersms-logo.png" width="144" alt="CipherSMS logo" />
</p>
<h1 align="center">CipherSMS</h1>
<p align="center"><strong>Sega Master System emulation for Linux</strong><br />Independent C++17 core · SDL2 desktop frontend · Reproducible hardware testing</p>
<p align="center">
  <a href="https://github.com/HodgkinsStudios/CipherSMS/releases"><img alt="Source version v0.4.2 pre-release" src="https://img.shields.io/badge/version-v0.4.2%20pre--release-2563eb?style=flat-square" /></a>
  <img alt="Linux x86-64" src="https://img.shields.io/badge/platform-Linux%20x86--64-475569?style=flat-square" />
  <img alt="C++17" src="https://img.shields.io/badge/language-C%2B%2B17-00599C?style=flat-square" />
  <a href="docs/COMPATIBILITY.md"><img alt="Verified startup entries 262 of 262" src="https://img.shields.io/badge/startup-262%2F262-16803c?style=flat-square" /></a>
  <a href="docs/BUILD_AND_VALIDATION.md"><img alt="Regression suites 73 of 73" src="https://img.shields.io/badge/regressions-73%2F73-16803c?style=flat-square" /></a>
  <a href="LICENSE"><img alt="MIT license" src="https://img.shields.io/badge/license-MIT-64748b?style=flat-square" /></a>
</p>
<p align="center">
  <a href="https://github.com/HodgkinsStudios/CipherSMS/releases"><strong>Download</strong></a> ·
  <a href="docs/USER_GUIDE.md">User guide</a> ·
  <a href="docs/BUILD_AND_VALIDATION.md">Build from source</a> ·
  <a href="#documentation">Documentation</a> ·
  <a href="docs/PRERELEASE_042.md">Release notes</a> ·
  <a href="#compatibility">Compatibility</a>
</p>

## Overview

CipherSMS is an independent Sega Master System emulator for Linux, developed by HodgkinsStudios. It features a C++17 hardware core, a modern SDL2 desktop interface and a lightweight X11/headless frontend. It emphasizes reproducible hardware testing, accurate timing and compatibility across cartridge boards and regional hardware profiles.

The standalone shared core (`libCipherSMS.so`) also provides a C-compatible API for embedding and automated testing.

| Startup compatibility | Release regression suites | Independent VDP diagnostics |
| :---: | :---: | :---: |
| **100%** (262 / 262) | **73 / 73** | **54 / 55** per profile |

Startup results are from the v0.4.1 collection replay, regression results are from v0.4.2, and VDP results are inherited independent diagnostics. These metrics measure different aspects of emulation and do not constitute a universal hardware-accuracy percentage.

## What's new in 0.4.2

- Standardized generated application data under `~/.local/share/HodgkinsStudios/CipherSMS/` across the SDL2 desktop and portable frontends.
- Unified portable and desktop battery-backed SRAM storage, including legacy save lookup and support for stateless portable runs.
- Routed bare capture and save filenames into dedicated data directories while preserving explicit output paths, custom recording folders and absolute XDG data overrides.
- Retained the modern v0.4.1 CipherNES-style frontend, automatic rewind, existing save formats, hardware core and public ABI.
- Passed all 73 local Release regression suites and isolated-home desktop/portable storage tests. The 262/262 startup baseline is retained from v0.4.1.

[Release notes](docs/PRERELEASE_042.md) · [Frontend modernization](docs/PRERELEASE_041.md) · [Changelog](CHANGELOG.md)

## Desktop experience

Six compact menus (File, Emulation, View, Settings, Tools and Help), Light/Dark/System appearance, unified seven-category preferences, controller configuration, native file and folder selection, save states, rewind, screenshots, AVI capture and TAS recording.

The desktop supports drag-and-drop ROM loading, keyboard menu navigation, optional Cairo typography with a bitmap fallback, configurable audio channels and direct SMS peripheral selection. Menus and configuration panels suspend emulation without changing the user's pause setting.

[Desktop user guide](docs/USER_GUIDE.md) · [Frontend verification](docs/BUILD_AND_VALIDATION.md#v041-desktop-verification)

## Compatibility

| Status | Entries | Share |
|---|---:|---:|
| PASS | 262 | 100.00% |
| FAIL | 0 | 0.00% |
| Inconclusive / review | 0 | 0.00% |
| **Total** | **262** | **100.00%** |

The tested collection comprises 261 cartridge ROMs and one Hang-On built-in-game BIOS from Cylum's Sega Master System ROM Collection (02-16-2021). All 262 extracted ROM images have unique SHA-256 hashes. Two non-ROM text documents are excluded.

### Verified entry breakdown

| Entry milestone | Count |
|---|---:|
| Title screen | 187 |
| Main menu or selection | 44 |
| Gameplay scene | 30 |
| Hang-On firmware title screen | 1 |
| **Total** | **262** |

The December 12, 2026 v0.4.1 replay executed 225,000 frames, reproduced all 262 previously visually reviewed entry captures pixel-identically and reported zero CPU faults at entry. The replay used recorded hardware profiles and input scripts; no new manual visual classifications were made.

A PASS indicates a recognizable title screen, menu or gameplay entry, not complete gameplay or exhaustive worldwide ROM coverage. The v0.4.2 storage update retained the same core; the full collection was not freshly retested for that version.

[Complete compatibility register](docs/COMPATIBILITY.md#complete-rom-compatibility-table) · [ROM SHA-256 inventory and historical evidence (CSV)](docs/COMPATIBILITY.csv) · [v0.4.1 replay results (CSV)](docs/COMPATIBILITY_041_REPLAY.csv)

## Hardware accuracy

| Diagnostic collection | PASS | FAIL | Total |
|---|---:|---:|---:|
| Independent sampled Z80 instruction cases | 2,880 | 0 | 2,880 |
| SMS1 NTSC VDP diagnostics | 54 | 1 | 55 |
| SMS1 PAL VDP diagnostics | 54 | 1 | 55 |
| SMS2 NTSC VDP diagnostics | 54 | 1 | 55 |
| SMS2 PAL VDP diagnostics | 54 | 1 | 55 |
| Release regression suites (v0.4.2, X11 enabled) | 73 | 0 | 73 |

The Z80 cases are a sampled, model-generated SingleStepTests reference set, not exhaustive physical hardware traces. The independent VDP diagnostics reproduce 216 of 220 checks across four profiles; offscreen-Y sprite collision remains outstanding. CPU and VDP evidence is inherited from previous verification, not a fresh v0.4.2 external diagnostic run.

The core also has FM synthesis and state-replay reference coverage, a versioned C ABI with 62 exported functions and save-state format v15. The v0.4.2 storage verification passed, and the earlier desktop rewind migration verified backward progression and forward resumption.

[Accuracy, compatibility and validation](docs/COMPATIBILITY.md#regression-and-accuracy-baseline) · [Build and test reproduction](docs/BUILD_AND_VALIDATION.md)

### Performance

| Benchmark | Recorded result |
|---|---|
| Core throughput across nine titles | +8.1% geometric-mean improvement |
| Paced portable presentation | Approximately 74–75% less emulator-process CPU time in two paired tests |
| Sustained portable NTSC timing | 59.923 FPS |
| Sustained portable PAL timing | 49.701 FPS |

These inherited measurements were obtained on an AMD EPYC virtual host, including virtual-display and dummy-audio runs. They do not establish minimum system requirements or guarantee performance on physical low-powered PCs.

## Getting started

Download the Linux x86-64 pre-release archive and SHA-256 checksums from [Releases](https://github.com/HodgkinsStudios/CipherSMS/releases). Extract the archive, install the runtime dependencies and launch `./CipherSMS`. The package also includes `CipherSMS_Portable`.

```bash
sudo apt update
sudo apt install libsdl2-2.0-0 zlib1g libgtk-3-0 libcairo2
```

On newer Ubuntu distributions, the GTK3 runtime package may be named `libgtk-3-0t64`. Cairo is optional; the desktop uses its bitmap renderer if Cairo is unavailable.

For a source build on Ubuntu:

```bash
sudo apt install build-essential cmake zlib1g-dev
./build_emulator.sh
./build-emulator/CipherSMS
```

SDL2 and GTK3 are loaded at runtime; their development headers are not required for the desktop build. To build the lightweight X11 frontend, install `libx11-dev` and run:

```bash
./build_portable.sh x11
./build-portable-x11/CipherSMS_Portable --audio --ntsc /path/to/game.sms
```

Use `--pal` when PAL timing is required. For headless use, run `./build_portable.sh headless` and launch the resulting executable with `--headless`. Portable SDL2 audio is optional. Development builds and tests are available through `./build.sh`, with an optional `--sanitizers` Debug build.

[Build guide](docs/BUILD_AND_VALIDATION.md) includes dependency-light builds, Code::Blocks and validation instructions.

## Features

| Emulation | Desktop and peripherals |
|---|---|
| Z80 execution, interrupts, undocumented state and machine-cycle timing | Keyboard/gamepad input, remapping and device selection |
| SMS1/SMS2 VDP revisions, Mode 4 and legacy modes, PAL/NTSC timing | Windowed, aspect-preserving fullscreen and stretched fullscreen |
| Sega, Codemasters, Korean, MSX, Nemesis, FourPak, Janggun and linear mapper profiles | ROM drag-and-drop; raw ROM and single-ROM ZIP loading with CRC validation |
| Optional banked BIOS, cartridge SRAM, card and expansion ROM routing | Battery saves, five state slots, automatic rewind, TAS record/replay |
| SN76489 PSG and optional YM2413 FM; 44.1 kHz mono PCM | Audio channel controls, PNG screenshots, AVI recording and portable WAV capture |
| Export/Japan I/O profiles and selectable FM hardware | Joypads, Light Phaser, paddle, Sports Pad, SegaScope latch and Japanese rapid fire |
| Shared C++17 core; C ABI v1 with 62 functions | Game Genie and Pro Action Replay cheats, including Game Genie encoder/decoder |
| Lightweight X11/headless frontend and exact-average frame pacing | Light/Dark/System appearance, native GTK3 dialogs and unified preferences |

Supported cartridge extensions: `.sms`, `.bin`, `.rom` and compatible single-ROM `.zip` archives.

## Controls

| Action | Default |
| :--- | :--- |
| Port 1 D-pad / buttons 1 and 2 | Arrow keys / Z and X |
| SMS Pause (NMI) | P |
| Port 2 D-pad / buttons 1 and 2 | W S A D / G H |
| Open ROM | Ctrl+O |
| Keyboard menu navigation | Ctrl+F1 |
| Display mode cycle / fullscreen toggle | Esc / F11 |
| Save / load / next slot | F5 / F8 / F6 |
| Screenshot | F9 |
| Start / stop AVI | F10 / F12 |
| Rewind / fast-forward | Hold R / T |
| Configure keyboard or controller | Settings → Controller configuration |

Default generated runtime data is stored under `~/.local/share/HodgkinsStudios/CipherSMS/`, with separate `config/`, `BIOS/`, `Saves/`, `SaveState/`, `Screenshots/`, `Videos/`, `TAS/`, `Cheats/` and `Audio/` directories. Absolute XDG overrides and explicit recording/output paths remain supported.

Rewind is always enabled during supported desktop gameplay; it is unavailable during video recording or with analog/optical peripherals. See the [user guide](docs/USER_GUIDE.md) for controls, media, migration and capture details.

## Known limitations

- CipherSMS is not certified cycle-accurate. Z80 pin-level WAIT/refresh, exhaustive CPU conformance, VDP fetch slots, bus contention and offscreen-Y sprite collision remain incomplete. The experimental VDP bus model is optional.
- Rare cartridge boards, simultaneous media bus driving and some BIOS layouts lack comprehensive physical hardware verification. Certain mapper profiles require manual selection.
- PSG/FM analog mixing, filters and chip timing remain unverified; Mark III FM-unit support does not constitute a complete Mark III system profile.
- Analog/optical peripheral timing and physical SegaScope stereo presentation remain incomplete. California Games II NTSC behavior, DARC and Terminator 2 raster fidelity, and Super Space Invaders audio differences require further reference validation.
- Physical controllers, speakers, monitors and lower-powered systems still require testing. Desktop automation used a virtual X11 display with SDL dummy audio.
- Save-state format v15 is unchanged in v0.4.2; mounted media and hardware settings should match when restoring a state. Older data outside the standard directory is not automatically migrated.
- ZIP64, encrypted or split ZIPs and multi-ROM ZIP archives are not supported. Commercial compatibility is startup-based, not full-game playability. No commercial ROMs or BIOS files are bundled.

## Documentation

| Getting started | Technical reference |
|---|---|
| [User guide](docs/USER_GUIDE.md) | [Portable core API](docs/PORTABLE_CORE_API.md) |
| [Build and installation](docs/BUILD_AND_VALIDATION.md) | [Accuracy and diagnostics](docs/COMPATIBILITY.md#regression-and-accuracy-baseline) |
| [v0.4.2 release notes](docs/PRERELEASE_042.md) | [Complete compatibility register](docs/COMPATIBILITY.md) |
| [v0.4.1 frontend release notes](docs/PRERELEASE_041.md) | [ROM hash inventory (CSV)](docs/COMPATIBILITY.csv) |
| [Changelog](CHANGELOG.md) | [v0.4.1 verification results (CSV)](docs/COMPATIBILITY_041_REPLAY.csv) |
| [Contributing](CONTRIBUTING.md) | [Public ABI symbols](docs/ABI_SYMBOLS_v1.txt) |

## Reporting issues

Please include the CipherSMS version, Linux distribution, frontend, SMS1/SMS2 profile, PAL/NTSC timing, Export/Japan region, ROM SHA-256, expected and observed behavior, and steps to reproduce. Include mapper, BIOS and peripheral settings when relevant. Search [existing issues](https://github.com/HodgkinsStudios/CipherSMS/issues) first. Do not attach copyrighted ROMs or firmware.

## Acknowledgements

CipherSMS benefits from independent test suites, reference implementations and the Sega hardware documentation community.

| Project | Contribution |
| :--- | :--- |
| [SingleStepTests/z80](https://github.com/SingleStepTests/z80) — SingleStepTests | Independent model-generated Z80 instruction reference fixtures. |
| [emu2413](https://github.com/digital-sound-antiques/emu2413) — Mitsutaka Okazaki | MIT-licensed YM2413 synthesis implementation (vendored v1.6.4). |
| [SMS Power!](https://www.smspower.org/) — SMS Power! community | Technical documentation for Sega Master System Game Genie and Pro Action Replay encodings. |
| [CipherNES](https://github.com/HodgkinsStudios/CipherNES) — HodgkinsStudios | Shared desktop UI design and adapted rendering, input and capture helpers. |

Special thanks to independent SMS diagnostic authors and the Sega emulation and preservation community for sharing their research.

For attribution and third-party licensing, see [Notices](NOTICE.md).

## License

CipherSMS is distributed under the [MIT License](LICENSE). Copyright © 2026 HodgkinsStudios. Third-party components retain their respective licenses; see [Notices](NOTICE.md). No copyrighted commercial game ROMs or Sega BIOS files are included in the source distribution. Users must obtain their own media lawfully.

Sega and Sega Master System are trademarks of their respective owners. CipherSMS is an independent project and is not affiliated with or endorsed by Sega.
