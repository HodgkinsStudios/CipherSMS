# CipherSMS — System Completeness & Accuracy Audit

<sub>**HodgkinsStudios | v0.1 source-release audit | reviewed 15 November 2026 | C++17 / Ubuntu / Code::Blocks**</sub>

**Document scope:** Evidence-based source-and-test audit of the existing Sega Master System emulator recovered from SHA-256-verified CP16. The CP17 baseline preserved all hardware, frontend and public-header source bytes. The later v0.1 publishing pass changes documentation, packaging and one frontend window-title string; **no CPU, VDP, PSG, cartridge, C ABI or state-format logic is changed**. This is a scoped evidence report, not a certificate of full hardware accuracy.

## Executive assessment

CipherSMS has a functioning split `libCipherSMS.so` core, GTK3/SDL2 frontend source, public C ABI v1, ROM/BIOS handling, memory/mappers, partial Z80/VDP/PSG emulation and portable save states. Internal regression coverage is substantial but scoped. The project is organized for a GitHub **source release candidate**, not certified as a fully accurate or generally compatible Master System emulator. A GUI binary release should await an actual GTK3/SDL2 compile and interactive playability check.

| Readiness dimension | Finding |
|---|---|
| Architecture preservation | **CP17 baseline verified** — 11 original source/header files byte-identical to CP16; v0.1 preparation only updates a frontend title string |
| C API surface | **Verified at symbol-name level** — 37 exported `ciphersms_` names unchanged |
| Release tests | **Verified 39/39 pass** after cleanup, independent rebuild |
| ASan/UBSan tests | **Verified 39/39 pass** after cleanup; leak detection disabled |
| Source ZIP housekeeping | Historical reports and duplicate images removed; public GitHub docs/CI added in v0.1 pass; no compiled artifacts or ROMs bundled |
| Standalone GUI | **Not built or run** here because GTK3/SDL2 development packages unavailable |
| Game compatibility and hardware accuracy | **Not certified**; synthetic tests and limited recorded smoke runs cannot support a global percentage |

### Interpretation standard

**Implemented** means source code exists for the feature. **Regression-tested** means the included local suite exercises selected behavior. **Externally validated** means compared against known trustworthy hardware/reference data. **Incomplete / unverified** is used where such evidence is missing. These categories are not interchangeable; no fabricated hardware-completeness percentages are given.

## Subsystem assessment

| Subsystem | Present functionality | Accuracy/completeness gaps | Evidence rating / priority |
|---|---|---|---|
| **Z80 CPU** | Main opcode execution, indexed CB/prefix paths, register/flag/bus operations, interrupts and I/O side effects; large independent arithmetic/flag oracles were added in prior passes | M-cycle-by-M-cycle memory traces, obscure interrupt edge timing, WZ/MEMPTR and undocumented behavior remain insufficiently validated | **Broad, regression-tested; timing incomplete** — High |
| **VDP Mode 4** | Incremental raster rendering; tile/name-table row latches, palette priority, CRAM output, midline register writes and scroll interactions | Real fetch-slot phases/FIFO, VRAM contention, exact H/V counter discontinuities, horizontal/vertical transition precision, sprite fetch dot timing | **Functional but not dot accurate** — **Highest** |
| **Sprites / status** | Per-line selection, 8-sprite limit, collision/overflow flags, zoom/size modes, previous-line Y cache, edge masking and sprite-priority regression tests | SMS revision-specific behavior, fetch-order and collision/overflow latch timing, SAT update edge behavior | **Partially validated** — High |
| **Legacy VDP modes** | Initial TMS9918-style mode paths, basic palette and mode selection | Full TMS9918 specification coverage, dynamic mixed-mode behavior, hardware timing, additional modes/quirks | **Limited external verification** — Medium–High |
| **Video timing** | NTSC/PAL selection, modelled 192/224/240-line outputs, IRQ and video counters | Exact scanline/dot timing, V-counter jumps and H-counter discontinuities in every mode, bus contention and display border behavior | **Regression-tested at selected boundaries** — High |
| **PSG** | Tone and noise registers, LFSR, digital sample mixing and 44.1 kHz mono 16-bit PCM delivery | Analog high/low-pass characteristics, output levels, noise/tone wave shape and device-capture matching | **Digital baseline; analog fidelity incomplete** — Medium–High |
| **Cartridge bus** | Sega, Codemasters, Korean, MSX and Nemesis mapper paths; ROM/header/BIOS, RAM mirroring and SRAM state | Rare mapper boards, actual electrical/open-bus behavior, special chips and broad per-game verification | **Selected mappings regression-tested** — Medium |
| **ROM and ZIP I/O** | Direct raw ROM loading; ZIP stored/Deflate with CRC and size validation, in-memory decode and multi-ROM rejection | ZIP64/encrypted/split archives intentionally unsupported; broader archive-security/input fuzzing not complete | **Feature-specific tests passed** — Low–Medium |
| **Save-state v1** | Portable serialization and reload, checksum/ROM identity guards, cross-version compatibility reported in previous passes | Transient fetched tile/sprite pipeline state after midline VRAM changes is not fully serialized; full backward compatibility across all future states not guaranteed | **Core roundtrip tested; exact midtile recovery limited** — High |
| **Core C ABI** | 37 exported symbol names; independent C API tests, controller/frame/audio/state interfaces | 32-bit and other-platform ABI layout / dynamic-loader integration not independently validated | **Linux symbol/test checked** — Medium |
| **GTK3/SDL2 frontend** | Separate GUI implementation with file chooser, inputs, audio and video host integration | GUI dependencies absent locally; no interactive build/runtime, joystick hot-plug, fullscreen/audio or native picker validation this pass | **Source present; runtime unverified** — Release blocker |
| **Compatibility** | Previous recorded ROM smoke/diagnostic execution, CP16 raw-vs-ZIP equivalence | Representative game matrix, longer gameplay progression, hardware side-by-side and regression snapshots across revisions | **Insufficient to score compatibility** — High |

## Important accuracy caveats

**VDP fetch scheduling:** CP15's per-tile latch is captured at the first visible source-tile pixel. It is a useful functional approximation rather than a reconstructed physical fetch slot. Real hardware prefetch, pattern-shifter and CPU/VDP arbitration may differ, especially with raster effects and midline VRAM writes.

**State portability versus cycle exactness:** The portable v1 format has passed internal roundtrip tests and earlier cross-version exercises, but latches representing a tile already fetched into the pipeline are transient. Restoring during a write-sensitive midtile interval can produce different subsequent pixels. A non-breaking, versioned optional extension is preferable to silently changing the existing v1 format.

**PSG analogue output:** Digital noise/tone and sampling tests validate logic against synthetic expectations. They do not represent analogue capture comparison, filtering, amplifier response or high-fidelity audio modelling.

**Testing bias:** CPU algebraic oracles, unit tests and 120-frame ROM runs cover important deterministic cases; they do not assess all hardware errata, timings or gameplay events. Test fixtures drawn from the emulator's own assumptions are not wholly independent hardware references.

## Executed evidence (15 November 2026)

| Check | Newly measured result | Boundary |
|---|---|---|
| Source ZIP SHA-256 | **MATCH**: `23777604f1de5b274a7fa3c474b6bd8a9942a7b1855de94906cdbbbe9374c261` | Exact recovered CP16 bytes |
| Unmodified CP16 Release CTest | **39/39 PASS** | Baseline rebuilt before edits |
| Cleaned CP17 Release CTest | **39/39 PASS** | `./build.sh` |
| Cleaned CP17 Debug ASan/UBSan | **39/39 PASS** | `./build.sh --sanitizers`; leak detection disabled |
| Public C ABI exported symbol list | **37/37 match** | Names only, not ABI layout proof |
| Cleaned CP17 Makefile core/tests | **PASS** | No GUI build |
| `SMSTestSuite.sms` and `SMSmemtest_v0.40.zip` | **120/120 frames each** | Headless smoke runs; not hardware-equivalent or full diagnostics |
| All CP16 `.cpp/.hpp/.h` source and headers | **11/11 byte-for-byte match (CP17 measurement; later v0.1 title-only frontend edit)** | No emulation hardware or frontend changes |
| Emulator-only GUI build | **BLOCKED** by missing GTK3/SDL2 packages | Script correctly fails instead of producing core-only 'success' |

Previous CP16 evidence (not newly replicated here): ZIP/ROM equivalence for SMSmemtest, Alex Kidd and Sonic at 120 frames; Makefile tests; 39/39 sanitizer; unaltered save-state format. Previous CP15 evidence (not newly replicated here): 16,000-frame SMSmemtest captures. See `VALIDATION_RESULTS.md` for labeling and provenance.

## GitHub source-preparation verification (15 November 2026)

The v0.1 publishing pass added project artwork, public-facing Markdown docs, GitHub Actions CI configuration and a one-line GTK window-title branding update. **No core hardware implementation, public C ABI declaration or save-state code was changed.** Fresh verification against the prepared tree: **39/39 Release CTest**, **39/39 ASan+UBSan CTest** (`detect_leaks=0`), **Makefile core/tests PASS**, **37/37 exported C symbol names identical** and **10/10 core and public header source files byte-identical to CP17**. The GitHub workflow file has been inspected but has **not run on GitHub**. GTK3/SDL2 GUI compilation remains blocked by unavailable local development dependencies and interactive UI behavior remains unverified. See [validation ledger](VALIDATION_RESULTS.md) for provenance.

## v0.1 readiness and recommended next work

1. **GUI build and acceptance:** Validate `./build_emulator.sh` on actual Ubuntu with GTK3/SDL2 headers; exercise controller, audio, display scaling, pause/reset and load operations end-to-end.
2. **VDP first accuracy pass:** Build independent VDP dot-phase tests and expand precise Mode 4 background and sprite fetch scheduling, CPU/VRAM port arbitration and IRQ/counter edge handling. Preserve all existing tests and v1 states.
3. **CPU, PSG and legacy VDP follow-through:** Cross-check M-cycle and interrupt corner cases, analog PSG behavior, TMS modes and counter quirks against hardware-quality data.
4. **Media-based compatibility:** Use legally obtained representative BIOS/ROMs and diagnostic cartridges; document actual pass/fail or *inconclusive*, long-session behavior, screenshots and hashes. Do not infer compatibility from a game's ability to boot.
5. **Publication review:** The GitHub-facing README, icon, CI configuration, release notes and documentation now exist. Before publication, the project owner still needs to choose a license, verify GitHub CI, and complete a GUI build/runtime acceptance check.

## Cleanup scope and preservation policy

Removed **64** old files: superseded CP01–CP16 status/CSV/validation fragments, duplicate historical screenshots, one legacy implementation-history text and the pre-release `.github` workflow. Retained current API symbol list, CP16 ZIP test CSV, representative diagnostic screenshots, all hardware/frontend source, all **39 suites' underlying test sources**, CMake/Makefile/Code::Blocks project files, optional diagnostic scripts and standalone core/GUI structure. Reorganized documentation into this audit, the technical history, build/validation guide, live results ledger, API guide and two updated handoff documents. All earlier full checkpoints are available in the permanent Google Drive root, and no historical Drive contents were deleted.

**Release conclusion:** The v0.1 GitHub source package is organized, but system completeness is **partial**, hardware accuracy is **not certified**, and a packaged runnable GUI release is **not yet validated on this runner**. The project remains experimental until the specified checks are completed.
