# Changelog

## v0.2.0 — prepared source release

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
