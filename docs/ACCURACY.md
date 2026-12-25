# CipherSMS — Hardware accuracy

[Documentation index](README.md) · [Project README](../README.md)

## Recorded results

| Verification | Pass | Total |
|---|---:|---:|
| Sampled SingleStepTests Z80 cases | 2,880 | 2,880 |
| SMS1 NTSC VDP | 54 | 55 |
| SMS1 PAL VDP | 54 | 55 |
| SMS2 NTSC VDP | 54 | 55 |
| SMS2 PAL VDP | 54 | 55 |
| Native Release CTest suites | 82 | 82 |
| ASan/UBSan suites (C++ vptr excluded) | 82 | 82 |

The independent VDP diagnostic results total 216/220 checks across four profiles. The same offscreen-Y sprite collision check remains unresolved in each profile. The CPU fixtures are model-generated samples across 45 opcode forms, not exhaustive physical hardware traces.

## Diagnostic sources and individual results

- [VDP diagnostic register (CSV)](validation/VDP_043.csv): individual checks, hardware profiles and baseline/candidate verdicts.
- [SingleStepTests Z80](https://github.com/SingleStepTests/z80): sampled CPU reference fixtures; retained fixtures are under `tests/reference/`.
- [Release validation](VALIDATION_043.md): native regressions, mathematical and reference-model checks, audio comparisons and hardware reference sources.
- [Historical accuracy baseline](COMPATIBILITY.md#regression-and-accuracy-baseline): earlier evidence and subsystem limitations.

The published records do not establish a complete hash-indexed external diagnostic ROM inventory. The VDP CSV counts individual checks rather than unique ROMs.

## Reproduction and limitations

See [build and validation](BUILD_AND_VALIDATION.md) for native CTest commands, optional external ROM-based verification and diagnostic tooling. The v0.4.3 packaging candidate retained the verified December 14, 2026 hardware baseline; external VDP and sanitizer tests were not freshly rerun during packaging.

Exact VDP fetch scheduling, bus contention, Z80 pin-level timing, physical PSG/FM response and peripheral timing remain outstanding. Native regressions, model-generated fixtures and external diagnostics measure different properties and cannot be combined into a universal hardware accuracy percentage.

Game startup results are documented separately in [compatibility](COMPATIBILITY.md).
