# Changelog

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
