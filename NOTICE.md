# Notices and trademarks

CipherSMS is an independent, unofficial Sega Master System emulator project created under the HodgkinsStudios name. It is **not** produced, sponsored or endorsed by Sega.

Sega, Sega Master System and related product names, marks, trade dress and logos belong to their respective owners. Their appearance in the project artwork is for identification and commentary, not an assertion of affiliation.

The project source package does not include copyrighted commercial ROMs, Sega BIOS files or game media. Users must obtain and use their own media lawfully. Third-party libraries used by the build (such as GTK3, SDL2 and zlib) have their own licenses and redistribution conditions.

**Source license:** Original CipherSMS software and documentation are distributed under the [MIT License](LICENSE). Third-party components retain their respective licenses. This license grants no trademark rights.

## Bundled YM2413 implementation

`third_party/emu2413` contains emu2413 v1.6.4 by Mitsutaka Okazaki, distributed under its original MIT license (see `third_party/emu2413/LICENSE`). CipherSMS-specific native-rate adapter and serialization are in `src/core/FmNative.c` and `src/core/Fm.cpp`. The vendored implementation has a narrowly scoped signed-shift safety correction. The original upstream copyright and permission notice are retained separately.

## External Z80 reference fixtures
`tests/reference/singlestep_z80` contains a deterministic subset of SingleStepTests/z80 v1 (MIT, 2024 SingleStepTests); its LICENSE and provenance README accompany the fixtures. These are independent model-generated instruction cases, not physical hardware bus traces.
