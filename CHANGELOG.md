# Changelog

## v0.4.3

- Correct SMS1 legacy Graphics II pattern and colour table masking, sprite vertical wrap ordering and legacy sprite overflow evaluation during display blanking.
- Add optional measured VDP RGB presentation for SMS1/SMS2, retaining linear RGB by default.
- Correct PSG reset latch; add raw single-ended DAC groundwork, reject invalid audio states and validate FM register addresses.
- Add optional experimental desktop AC-coupled playback; raw PCM, recordings and save states remain unchanged.
- Correct nested NMI IFF2 preservation and RETN/RETI interrupt-boundary acceptance.
- Refine absolute Sports Pad timing and coordinate sampling.
- Expand regression coverage to 82 suites; preserve all 262 reviewed startup entries and initial PCM comparisons in the CP009 hardware baseline.
- Retain public C ABI v1, save-state v15 and the v0.4.2 user-data layout. See [validation](docs/VALIDATION_043.md) for test scope and outstanding limitations.

## v0.4.2

- Centralized both frontends’ generated data paths under `~/.local/share/HodgkinsStudios/CipherSMS/` by default; retained absolute XDG and explicit output overrides.
- Create all desktop data directories at startup; never fall back to the working directory when HOME/XDG are missing or relative. Reset invalid relative persisted AVI paths to the default.
- Portable ROM SRAM shares desktop save identity and legacy read fallback; add `--no-sram` for stateless runs. Bare screenshot, WAV and SRAM filenames use the corresponding app folders.
- Extended storage regression and synthetic desktop/portable integration tests; 73/73 local regression suites passed. Core, public ABI, save formats and historical compatibility evidence unchanged.

## v0.4.1

- Modernized the SDL2 frontend using CipherNES v1.3 style primitives: optional Cairo typography, system/light/dark palettes, welcome screen, status bar and panels.
- Reorganized commands into six menus and added keyboard menu navigation and shortcut reference.
- Added seven-category preferences with direct port/peripheral selection and hardware reset confirmation.
- Restyled controller remapping, cheat code tools, Game Genie encoder/decoder and About. Preserved existing data paths, configuration records and host backends.
- Preserved the byte-identical Release core and all 62 C ABI exports, state v15, and the separate portable frontend.
- Fresh Release regression: 73/73 suites; 262/262 ROM entries matched historical RGB hashes over 225,000 frames, zero CPU faults.

## v0.4.0

- Removed the desktop Configure → Enable Rewind option; rewind history is collected automatically during supported gameplay. Hold the existing Rewind binding (R by default) to use it.
- Removed the desktop `--no-rewind` flag and ignored legacy disabled-rewind preferences while preserving the existing configuration layout and other settings.
- Retained the existing rewind memory limit, video-recording and specialty-controller restrictions, core API and save-state format.
- Updated the About screen, CMake project version, README and release documentation.
- Passed all 73 Release regression suites and a dedicated virtual-X11 rewind/configuration migration smoke test.

## v0.3.0

- Replaced the original GTK desktop with a CipherNES-style SDL2 interface, adapted to SMS media, region, controller and sound hardware.
- Added desktop save-state slots, PNG screenshots, AVI recording with configurable output folder, speed controls, rewind, TAS, Game Genie and Pro Action Replay tools.
- Organized display options under Configure, capture options under Record and audio controls under Audio. Right-aligned toggle indicators show active selections, including the default recording folder.
- Native Linux file/folder chooser uses a short-lived helper process; emulation resumes after the dialog exits. Fixed intermittent unresponsive chooser windows after loading ROMs.
- Added optional ROM-read patches and mixer selection to the existing C ABI; the default core behavior and save-state format are retained.
- Retained the established 262-entry boot compatibility baseline; 73 Release regression suites pass with X11 enabled.
- Updated release documentation and removed superseded development-only files.

## v0.2.0

- Verified boot and recognizable title/menu/gameplay entry for all 261 games and one separately tested Hang-On firmware entry; exact visual replay retained after optimization.
- Expanded Z80 instruction/bus timing, undocumented state, interrupt behavior and independent conformance coverage.
- Added SMS1/SMS2 VDP profiles, improved counter/interrupt/sprite timing and optional experimental VRAM/CRAM arbitration; 54/55 independent diagnostics per regional/profile combination.
- Added optional YM2413 FM, integrated PSG sampling, regional I/O and specialty controller support.
- Expanded cartridge mapper, card/expansion media, BIOS banking and SRAM coverage. Save-state format v15, backward reader, public C ABI v1 (59 functions).
- Added dependency-light X11/headless frontend, optional SDL runtime audio, faster graphics and presentation, rational PAL/NTSC pacing and performance diagnostics.
- Expanded Release regression coverage from 39 to 69 suites; consolidated documentation and removed historical development outputs from release source.
- Original GTK3/SDL2 interface retained. Remaining accuracy and verification limits are listed in [compatibility and validation](docs/COMPATIBILITY.md).

## v0.1.0

- Initial standalone C++17 SMS core, C API and GTK3/SDL2 frontend.
- Z80, VDP Mode 4, PSG, cartridge mappers, SRAM, BIOS, single-ROM ZIP loading and core save states.
- CMake, Makefile, Code::Blocks and 39 regression suites.
