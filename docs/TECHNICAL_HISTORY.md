# Development history — consolidated technical record

**Historical summary sourced from the CP16/CP17 record, not a fresh rerun of old checkpoints.**

Earlier detailed checkpoint reports and archived verification artifacts are retained separately by the project owner, while this public repository presents a consolidated summary. They were consolidated out of the v0.1 preparation tree to prevent obsolete 'latest checkpoint' statements and duplicated evidence.

| Development range | Significant progress |
|---|---|
| CP01–CP03 | Baseline Sega Master System Z80/VDP/PSG core, GTK3/SDL2 frontend, then shared `libCipherSMS.so` and portable C ABI boundary |
| CP04–CP06 | Mapper, I/O, VDP completeness, legacy modes, extended height, CPU edge cases and early ROM diagnostic pipelines |
| CP07–CP08 | Portable save-state v1, checksum/ROM identity validation, NTSC/PAL selection and expanded hardware tests |
| CP09–CP10 | Z80 undocumented flags and block-I/O sequencing, PSG noise refinement, full-frame scan diagnostics, early SMSmemtest pass evidence |
| CP11–CP12 | VDP frame IRQ timing, long prefix chains, independent Z80 flag and ALU reference oracles, PSG comparisons and I/O bus phase modeling |
| CP13–CP14 | Incremental Mode 4 raster behavior, sprite/collision gating, block I/O order, sprite previous-line Y selection and bus traces |
| CP15 | Mode 4 tile/name fetch latching, sprite row predecode, masked left-edge collision, scroll-lock fine alignment; 38 regression suites recorded passing |
| CP16 | Strict, in-memory, single-ROM ZIP support (stored/Deflate/CRC checks), GUI chooser filter and ZIP tests; 39 regression suites recorded passing |
| CP17 v0.1 preparation | Remove old local checkpoint reports/artifacts, consolidate docs, add separate full vs emulator-only build recipes, preserve all hardware sources, verify existing tests and exported ABI |
| v0.1 GitHub preparation | Add approved logo, public README, user guide, changelog, GitHub CI and release checklist; remove an outdated CP05 frontend title string |

**Historical limitation that persists:** CP15/CP16's transient mid-tile background/sprite fetch caches are not exactly reconstructed by the portable save-state v1 representation for every possible midline VRAM mutation. Exact latched-pixel restoration may require an additive, explicitly versioned state extension; do not silently break v1 compatibility.

### Provenance

- **CP16 authoritative input:** `CipherSMS_CP16_2026-11-14_0814_EST_FULL_SOURCE.zip`.
- **Verified CP16 SHA-256:** `23777604f1de5b274a7fa3c474b6bd8a9942a7b1855de94906cdbbbe9374c261`.
- **Provenance:** historical checkpoint archive held by the project owner; direct private recovery links are intentionally excluded from the public repository.
- The v0.1 preparation does not incorporate source from CP15 or earlier checkpoints. No user ROMs/BIOS or generated executables are distributed in the source archive.
