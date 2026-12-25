# CipherSMS — v0.4.3 release validation

[Documentation index](README.md) · [Project README](../README.md)

The v0.4.3 candidate is a packaging and version update to the CP009 hardware implementation, not a new hardware accuracy pass. CP009 was verified December 14, 2026. Historical v0.4.1/v0.4.2 evidence is retained separately in the compatibility register and historical release notes.

See [hardware accuracy](ACCURACY.md) for the diagnostic summary and individual VDP results.

## Hardware baseline (CP009, inherited)

| Check | Result |
|---|---|
| Release CTest | 82/82 |
| ASan/UBSan | 82/82 (C++ vptr excluded) |
| Sampled external model Z80 tests | 2,880/2,880 (45 opcode forms) |
| Reviewed startup RGB | 262/262, 225,000 frames, zero CPU faults |
| Initial PCM / measured RGB | 262/262 each |
| Independent VDP checks | 216/220, 54/55 on each of SMS1/SMS2 PAL/NTSC |
| Raw diagnostic audio WAV comparisons | 5/5 |
| Desktop AC-coupled option | Focused toggle and persistence pass |

- [Per-ROM replay with ROM SHA-256](COMPATIBILITY_043_REPLAY.csv), [VDP results](validation/VDP_043.csv), [AC-coupling measurements](validation/AC_AUDIO_043.csv). The ROM collection is 261 cartridges and one Hang-On BIOS entry; only hashes and results are distributed. The replay used reviewed entry hashes, not new manual full-game classifications.
- Additional local model/math cases: Graphics II masking 43,008; raw PSG DAC 1,114,112; ALU 2,097,152; nested NMI 96; RETN/RETI 192; sprite Y 868,352 Mode 4 and 4,608 legacy; legacy sprite status 1,792. These are not independent physical hardware tests.
- Optional AC-coupling reduces the noise capture's steady-state mean from -1301.58 to +8.26 PCM units (after excluding the first 100 ms), with no clipped samples. This is a nominal software filter, not a measured console transfer function.
- Reference sources: [Sega VDP implementation in MAME](https://sources.debian.org/src/mame/0.289%2Bdfsg1-1/src/devices/video/315_5124.cpp), [SMS Power PSG documentation](https://www.smspower.org/Development/SN76489), [SingleStepTests Z80](https://github.com/SingleStepTests/z80). See the test sources for expected values.

Remaining limitations: offscreen-Y collision on all four VDP profiles, stale SAT and exact fetch slots, bus arbitration, physical PSG/FM calibration and peripheral timing. Transparent legacy sprite collision remains unchanged because references disagree. Broad desktop preferences-click smoke was not certified in CP004; physical listening, controllers and full gameplay remain outstanding. See [compatibility](COMPATIBILITY.md).

## Fresh v0.4.3 candidate checks (CP010)

- Verified CP009 source archive SHA-256 against its saved checksum and Drive metadata. Byte-for-byte comparison confirmed all core sources, public headers, bundled dependencies, assets and test fixtures are unchanged; the only emulator code change is the desktop About version label.
- Clean GNU C/C++ Release build with both frontends and X11 enabled: 82/82 CTest passed (7.74 s on the verification host). All 64 C API exports enumerated; all 37 original baseline names present. See [full export list](ABI_SYMBOLS_043.txt).
- Fresh portable synthetic ROM/storage test, desktop isolated-home storage smoke, measured RGB desktop toggle/screenshot/persistence and AC-coupled desktop toggle/persistence passed. Desktop UI tests used Xvfb and SDL dummy audio, not physical listening or gameplay.
- No fresh full commercial replay, independent VDP ROM run or sanitizer run in this packaging-only pass; the CP009 results above apply to the unchanged core and tests. Historical performance is not newly benchmarked.
- Local build environment Debian 13 x86-64; binaries require glibc symbols up to 2.38. The official Ubuntu 22.04 pre-release workflow builds and validates on the release workflow file change on main, then publishes only after a successful build. Manual runs build artifacts by default. The local results in this document do not certify the remote Actions run.
- Local binary archive passed ZIP integrity and SHA-256 checks. Both packaged executables passed the portable and desktop storage tests again from a fresh extraction.
