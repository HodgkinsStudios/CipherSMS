# Building and validating CipherSMS

**v0.1 source-release candidate · Ubuntu Linux / Code::Blocks · reviewed 2026-11-15**

## Requirements

- C++17 compiler (tested with installed GCC toolchain), CMake ≥3.16, Make, `pkg-config`, zlib development headers.
- To compile or run the GUI: GTK3 and SDL2 development headers/libraries and an Ubuntu desktop session.
- Debian/Ubuntu packages:

```bash
sudo apt-get update
sudo apt-get install build-essential cmake make pkg-config zlib1g-dev libgtk-3-dev libsdl2-dev
# Optional IDE: sudo apt-get install codeblocks
```

No ROM or BIOS is included with the source.

## Two independent scripts

| Script | Shared core | GTK3/SDL2 application | Test executables | Diagnostic tools | Runs tests |
|---|---|---|---|---|---|
| `./build_emulator.sh` | Yes | **Required** | No | No | No |
| `./build.sh` | Yes | When dependencies available | Yes | Yes | Yes |
| `./build.sh --sanitizers` | Yes, instrumented | When dependencies available | Yes, instrumented | Yes | Yes |

`build_emulator.sh` configures `build-emulator/` with `CIPHERSMS_BUILD_TESTS=OFF`, `CIPHERSMS_BUILD_TOOLS=OFF`, and `CIPHERSMS_REQUIRE_FRONTEND=ON`. **If GTK3/SDL2 is absent, it fails before claiming a working emulator.** The outputs are `build-emulator/libCipherSMS.so` and `build-emulator/CipherSMS`. The GUI has `$ORIGIN` rpath for the adjacent core.

`build.sh` configures `build-full/` (or `build-sanitized/`) and runs CTest, retaining the optional diagnostic tool `ciphersms_compat_scan`. GUI absence does not prevent core regression testing; the script prints a warning. The sanitizer invocation defaults to `ASAN_OPTIONS=detect_leaks=0` and `UBSAN_OPTIONS=halt_on_error=1`; thus it does not claim leak-detector coverage.

Set `CIPHERSMS_BUILD_JOBS=4` and/or `CIPHERSMS_TEST_JOBS=4` to control parallelism. The separate directories prevent test binaries from mixing with production-only output.

## Direct CMake and Makefile workflows

```bash
# Portable library only, no test/tool/GUI targets
cmake -S . -B build-core -DCMAKE_BUILD_TYPE=Release \
  -DCIPHERSMS_BUILD_FRONTEND=OFF -DCIPHERSMS_BUILD_TESTS=OFF -DCIPHERSMS_BUILD_TOOLS=OFF
cmake --build build-core --target CipherSMS -j4

# Standalone full test setup
cmake -S . -B build-tests -DCMAKE_BUILD_TYPE=Release \
  -DCIPHERSMS_BUILD_FRONTEND=OFF -DCIPHERSMS_BUILD_TESTS=ON
cmake --build build-tests -j4
ctest --test-dir build-tests --output-on-failure -j4

# Existing Makefile remains supported
make -j4 core test
make -j4 frontend # GTK3/SDL2 required
```

Open `CipherSMS.workspace` in Code::Blocks. `CipherSMS_Core.cbp` and `CipherSMS_Frontend.cbp` retain their Makefile-based separate projects.

## Scope of test claims

- CTest suites focus on Z80, Mode 4/legacy video and sprite behavior, PSG, cartridge mapping, C ABI, save states, raster/IO timing and ZIP loading.
- Diagnostic smoke scripts in `scripts/` require separately obtained, legally possessed ROMs and an existing `build/libCipherSMS.so`, normally obtained with `make core`. They are **not** full game playthroughs or authoritative hardware-comparison certifications.
- The GTK3/SDL2 runtime, keyboard and controller hot-plug behavior, audio-device output and window/fullscreen handling require an interactive Ubuntu GUI session.
- `docs/VALIDATION_RESULTS.md` identifies exactly which tests were rerun during this cleanup and which ROM comparisons are inherited from CP16.

## GitHub Actions CI

The public repository includes `.github/workflows/ci.yml`. On pushes and pull requests the Ubuntu runner installs development packages, runs `./build.sh` (all registered CTest checks) and compiles the emulator-only targets with `./build_emulator.sh`. **Creating a workflow file is not evidence that it passed on GitHub:** confirm the actual run after repository publication. The hosted runner only compiles the GTK frontend; it does not perform an interactive desktop acceptance test.

## Archive hygiene

The clean source checkpoint must include CMake, Makefile, Code::Blocks project/workspace files, `include/`, `src/`, `tests/`, `tools/`, `scripts/`, `docs/` and the public README and logo assets. Do not include `build*/`, `release/`, binaries, generated objects, ROMs/BIOS or historical checkpoint ZIPs. `scripts/create_checkpoint.sh` packages locally and optionally splits above 50,000,000 bytes; it never uploads to Google Drive.
