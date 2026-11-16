# Validation ledger — CipherSMS v0.1 source release

**Date:** 2026-11-15 (America/Toronto)  
**Evidence provenance:** CP17 tests and checks below were actually executed on 2026-11-15. The public v0.1 documentation pass introduces a frontend window-title-only change; the new test results below are independently recorded in their own section. Historical evidence remains labelled accordingly.

## CP17 — executed results (2026-11-15)

| Verification | Outcome | Notes |
|---|---|---|
| Original CP16 ZIP integrity | **PASS** | SHA-256 exactly matches specified authoritative value |
| Unmodified CP16 Release CMake/CTest | **39/39 PASS** | Fresh independent rebuild before cleanup |
| Cleaned CP17 Release `./build.sh` | **39/39 PASS** | Fresh rebuild after cleanup, no failures |
| Cleaned CP17 ASan+UBSan `./build.sh --sanitizers` | **39/39 PASS** | Debug; `ASAN_OPTIONS=detect_leaks=0` (no leak claim) |
| Exported C symbol names | **37/37 exact match** | `nm -D --defined-only`, compared to CP16 symbol list; name-only equivalence |
| Core/frontend source + public header byte equality | **PASS** | All 11 source/header files SHA-256 equal to CP16 |
| Cleaned CP17 Makefile `make -j6 core test` | **PASS** | All Makefile test commands completed successfully |
| `SMSTestSuite.sms` frame smoke | **120/120 frames** | 89 nonuniform frames, 88,313 queued/output PCM samples; no gameplay accuracy claim |
| `SMSmemtest_v0.40.zip` frame smoke | **120/120 frames** | 96 nonuniform frames, 88,313 samples; diagnostic not followed to final result |
| Full CMake diagnostic target | **BUILT** | `ciphersms_compat_scan` compiled, no separate compatibility certification |
| Emulator-only script | **DEPS CHECK PASS / GUI BUILD BLOCKED** | Correctly rejects missing `gtk+-3.0` and `sdl2` development packages |
| GTK3/SDL2 frontend interactive run | **NOT TESTED** | No desktop GUI build possible in this environment |
| Real Master System hardware side-by-side | **NOT TESTED** | No physical timing, voltage or analog audio measurements |

## v0.1 GitHub preparation — freshly run (2026-11-15)

| Verification | Result | Scope |
| --- | --- | --- |
| Current Release `./build.sh` | **39/39 PASS** | Fresh build and CTest run against the GitHub-prepared source |
| Current Debug `./build.sh --sanitizers` | **39/39 PASS** | ASan+UBSan; `ASAN_OPTIONS=detect_leaks=0` (no leak-detection claim) |
| Current Makefile `make -j6 core test` | **PASS** | Existing make targets rebuilt and tests completed |
| Public exported C ABI names | **37/37 match** | `nm -D` against saved v1 symbol-name list; not a cross-platform ABI-layout audit |
| Core and public header source | **10/10 byte-identical to CP17** | All core `.cpp/.hpp/.h` and public headers unchanged |
| GTK3 frontend source | **One branding-string change** | Previous `CP05 experimental` window title updated to `CipherSMS v0.1`; no functional GUI code change |
| Relative documentation links | **PASS** | All public Markdown and inline relative image references resolve locally |
| CI and issue-form YAML | **Parsed** | Syntax parsed locally; **GitHub Actions execution not yet tested** |
| Emulator-only GUI compilation | **BLOCKED** | Missing `libgtk-3-dev` and `libsdl2-dev` on this runner; script failed with explicit error as intended |
| Live GUI / real-hardware comparison | **NOT TESTED** | Cannot claim runtime or hardware accuracy validation |

These are new checks for this release-preparation step. The hardware implementation and save-state format are unmodified.

## Recorded CP16 results, not rerun as part of this pass

- CP16 verified **39/39 Release, 39/39 ASan+UBSan**, Makefile tests passing and a stable 37-symbol export list.
- CP16 loaded single-ROM stored/Deflate ZIPs and tested malformed/ambiguous/CRC-invalid input rejection.
- CP16 reported 120-frame raw-ROM vs ZIP v1 save-state equality for SMSmemtest, Alex Kidd and Sonic. This proves deterministic decode equivalence in those scenarios, **not** game compatibility or broader hardware accuracy.
- CP15 reported a 16,000-frame SMSmemtest diagnostic showing RAM/VRAM/SRAM success indications. Its surviving screenshot is labeled as **historical CP15 evidence**.

## Interpretation

A 39/39 regression pass is 100% **of the current automated test cases**, not a percentage of implemented Master System hardware. No independent test corpus has demonstrated 100% CPU conformance, dot-accurate VDP rendering, analog PSG equivalence or comprehensive game compatibility.

## Follow-up validation before publishing v0.1

1. On Ubuntu with GTK3/SDL2 headers, run `./build_emulator.sh`, launch the GUI, verify native ZIP/raw ROM picker, reset, inputs and hot-plug, audio output, window resizing and fullscreen modes.
2. Re-run ROM/BIOS-dependent smoke and long-session diagnostics on user-owned test media; capture and compare representative real-hardware behavior where reliable sources exist.
3. Confirm target packaging, license/attribution, installation dependencies and GitHub-facing release materials only when the user authorizes the publication phase.
