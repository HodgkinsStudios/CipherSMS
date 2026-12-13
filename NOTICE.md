# Notices and trademarks

CipherSMS is an independent, unofficial Sega Master System emulator project created under the HodgkinsStudios name. It is **not** produced, sponsored or endorsed by Sega.

Sega, Sega Master System and related product names, marks, trade dress and logos belong to their respective owners. Their appearance in the project artwork is for identification and commentary, not an assertion of affiliation.

The project source package does not include copyrighted commercial ROMs, Sega BIOS files or game media. Users must obtain and use their own media lawfully. Third-party libraries used by the build (such as SDL2 and zlib) have their own licenses and redistribution conditions.

**Source license:** Original CipherSMS software and documentation are distributed under the [MIT License](LICENSE). Third-party components retain their respective licenses. This license grants no trademark rights.

## Bundled YM2413 implementation

`third_party/emu2413` contains emu2413 v1.6.4 by Mitsutaka Okazaki, distributed under its original MIT license (see `third_party/emu2413/LICENSE`). CipherSMS-specific native-rate adapter and serialization are in `src/core/FmNative.c` and `src/core/Fm.cpp`. The vendored implementation has a narrowly scoped signed-shift safety correction. The original upstream copyright and permission notice are retained separately.

## External Z80 reference fixtures
`tests/reference/singlestep_z80` contains a deterministic subset of SingleStepTests/z80 v1 (MIT, 2024 SingleStepTests); its LICENSE and provenance README accompany the fixtures. These are independent model-generated instruction cases, not physical hardware bus traces.

## Desktop UI provenance

The custom SDL2 desktop drawing, font, controller and capture helpers and minimal SDL declarations are adapted from the supplied CipherNES Ubuntu source (Copyright 2026 Jacob Hodgkins, MIT). The upstream notice is retained in `third_party/ciphernes_ui/LICENSE`. SMS-specific UI and host features are integrated in CipherSMS. SMS Game Genie and Pro Action Replay encodings follow the technical descriptions at [SMS Power! Game Genie](https://www.smspower.org/Development/GameGenie) and [Pro Action Replay](https://www.smspower.org/Development/ProActionReplay).

The v0.4.1 desktop theme and optional Cairo cache were adapted from the supplied CipherNES v1.3 `CipherNES_Ubuntu/ui/DesktopStyle.h`; the same MIT notice applies. Cairo and GIO are optionally loaded from the system, not bundled.
