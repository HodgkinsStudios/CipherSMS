<div align="center">
  <img src="assets/ciphersms-logo.png" alt="CipherSMS — HodgkinsStudios Sega Master System emulator" width="490" />

  # CipherSMS
  **A C++17 Sega Master System emulator for Linux**  
  *An experimental, accuracy-oriented project by HodgkinsStudios*

  **v0.1 · Ubuntu Linux · C++17 · GTK3 + SDL2 · 39/39 regression tests passed**
</div>

---

CipherSMS is an experimental **Sega Master System emulator** with a standalone shared core (`libCipherSMS.so`), an independent GTK3/SDL2 desktop frontend, and a C-compatible API. The project focuses on preserving clear hardware boundaries and improving emulation accuracy through targeted regression tests and diagnostic ROMs.

> **Release status:** This is a **v0.1 source release candidate**, not a guarantee of full hardware accuracy or broad game compatibility. Core tests pass; interactive GUI operation and full game compatibility have **not** been independently certified. See the [accuracy audit](docs/SYSTEM_COMPLETENESS_ACCURACY_AUDIT.md) and [release-readiness checklist](docs/RELEASE_READINESS.md).

## Features

| Area | Current implementation |
| --- | --- |
| **CPU** | Z80 emulation, interrupts and I/O paths with targeted conformance tests |
| **Video** | Sega Master System VDP Mode 4 background/sprite rendering, incremental raster processing, NTSC/PAL modeling and selected legacy VDP behavior |
| **Audio** | Programmable sound generator (tone/noise) and 44.1 kHz, mono 16-bit PCM output |
| **Cartridges** | Sega and several additional mapper paths, cartridge RAM, SRAM, optional SMS BIOS |
| **ROM loading** | `.sms`, `.bin`, `.rom`, or a `.zip` containing exactly one of those ROMs (stored/Deflate with CRC checking) |
| **Frontend** | GTK3 menus and native file picker, SDL2 audio, keyboard/gamepad bindings, automatic controller detection, windowed nearest-neighbor scaling |
| **Core integration** | Shared `libCipherSMS.so` and versioned C ABI, v1 save-state functions in the core API |
| **Development** | CMake, Makefile and Code::Blocks; **39 registered regression tests** |

**Important distinction:** save-state functions are available in the **core API**; a GUI save-state menu is **not implemented** in v0.1. SRAM for supported games is saved separately by the frontend.

## Build and run on Ubuntu

Install the required development libraries:

```bash
sudo apt update
sudo apt install build-essential cmake pkg-config zlib1g-dev libgtk-3-dev libsdl2-dev
```

From a local checkout of the repository, run the **emulator-only** script:

```bash
./build_emulator.sh
./build-emulator/CipherSMS
```

The script builds **only** the executable and `libCipherSMS.so`; it fails clearly if GUI dependencies are missing. No commercial ROM or BIOS is included. The source may be opened with `CipherSMS.workspace` in Code::Blocks.

To build **all available development targets** and run the regression suite:

```bash
./build.sh
# Optional instrumented Debug tests:
./build.sh --sanitizers
```

The full build includes test executables and the optional compatibility scanner; it can run headless core tests without GTK3/SDL2 headers. See [building and testing](docs/BUILD_AND_VALIDATION.md) for CMake/Makefile alternatives and precise test scope.

## Using the emulator

Use **File → Load Sega Master System ROM** for a raw ROM or a *single-game* ZIP file. Use **File → Load SMS BIOS** if you possess a compatible BIOS; BIOS files are optional for applicable ROMs. **File → Reset** restarts emulation; **Config → Input** opens keyboard/gamepad remapping. The frontend runs in a resizable window.

Default keyboard bindings:

| SMS input | Keyboard |
| --- | --- |
| D-pad | Arrow keys |
| Button 1 / Button 2 | `Z` / `X` |
| Pause / Start | `P` |

When a compatible SDL2 controller is attached, the frontend selects controller input over keyboard input. Bindings can be customized; choose **Save** in the input dialog to persist them. See the [user guide](docs/USER_GUIDE.md) for paths, controls, ZIP restrictions and caveats.

## Diagnostic captures

These are **historical emulator output captures**, not photographs of original hardware or proof of complete game compatibility.

<div align="center">
  <img src="docs/evidence/SMSTestSuite_MainMenu.png" alt="Emulated SMS Test Suite main menu, historical diagnostic capture" width="380" />
  <img src="docs/evidence/SMSTestSuite_PLUGE.png" alt="Emulated SMS Test Suite PLUGE screen, historical diagnostic capture" width="380" />
</div>

## Accuracy and test status

| Validation area | Evidence |
| --- | --- |
| Release CTest regression suite | **39/39 passed** in CP17 and in the fresh v0.1 source-preparation build; see the [validation ledger](docs/VALIDATION_RESULTS.md) |
| AddressSanitizer + UndefinedBehaviorSanitizer | **39/39 passed** in CP17 and in the fresh v0.1 sanitizer build (`detect_leaks=0`) |
| Public C ABI | 37 exported symbol names preserved and rechecked for v0.1 |
| Real ROM/diagnostic smoke runs | Limited recorded smoke evidence; **not** a general compatibility score |
| GTK3/SDL2 GUI | Source available; interactive execution **not verified** in this environment |
| Hardware-level accuracy | **Incomplete / unverified** in timing-sensitive areas, especially VDP fetch phases |

The suite passing does **not** mean CipherSMS is “100% accurate.” Known areas for improvement include per-dot VDP tile/sprite fetching, CPU bus/interrupt edge timing, analog PSG output, legacy VDP modes, some mapper hardware and exact mid-tile save-state restoration. Details and evidence labels are in the [system completeness and accuracy audit](docs/SYSTEM_COMPLETENESS_ACCURACY_AUDIT.md).

## Documentation

- [User guide](docs/USER_GUIDE.md) — loading games, controls, settings and saved data
- [Build & validation](docs/BUILD_AND_VALIDATION.md) — prerequisites, scripts, testing and CI
- [Hardware completeness & accuracy audit](docs/SYSTEM_COMPLETENESS_ACCURACY_AUDIT.md) — implemented functionality, gaps and priorities
- [Validation results](docs/VALIDATION_RESULTS.md) — measured results versus inherited evidence
- [Core API](docs/PORTABLE_CORE_API.md) — `libCipherSMS.so` and the public C interface
- [Release readiness](docs/RELEASE_READINESS.md) — remaining publication and GUI acceptance checks
- [Development history](docs/TECHNICAL_HISTORY.md) — condensed subsystem milestones
- [Contributing](CONTRIBUTING.md) · [Changelog](CHANGELOG.md) · [Release notes](docs/RELEASE_NOTES_v0.1.md)

## Legal and project status

CipherSMS is an **independent, unofficial** fan/development project. **Sega** and **Sega Master System** are trademarks of their respective owners; the project is not affiliated with or endorsed by Sega. Obtain ROMs/BIOS files legally; none are bundled.

**Copyright © 2026 HodgkinsStudios.** No software license has been chosen yet. Before a public release, the project owner should add the intended `LICENSE` file and review third-party/trademark attribution. See [release readiness](docs/RELEASE_READINESS.md). Mere public availability does not automatically grant reuse rights.
