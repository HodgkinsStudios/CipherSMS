# CipherSMS — Build and validation

[Documentation index](README.md) · [Project README](../README.md)

## Ubuntu dependencies

```bash
sudo apt update
sudo apt install build-essential cmake pkg-config zlib1g-dev
# Desktop frontend:
sudo apt install libsdl2-2.0-0 libgtk-3-0t64
# Portable X11 frontend, optional runtime audio:
sudo apt install libx11-dev libsdl2-2.0-0
```

The native chooser runs in a short-lived helper process and loads GTK3 dynamically (on older Ubuntu, use `libgtk-3-0` instead of `libgtk-3-0t64`). Command-line ROM loading remains available without GTK3. Optional Cairo (`libcairo2`) provides proportional typography; set `CIPHERSMS_BITMAP_FONT=1` to exercise the bitmap fallback. Optional GIO detects the system color scheme at startup. No new link-time GUI dependencies.

C++17, CMake 3.16 or newer and zlib are required. The source includes the emu2413 implementation; no ROMs or BIOS files are supplied.

| Command | Outputs |
| --- | --- |
| `./build_emulator.sh` | SDL2 desktop executable and shared library; runtime SDL2 is checked at launch |
| `./build_portable.sh x11` | Portable executable and shared library; X11 headers required for windowed mode |
| `./build_portable.sh headless` | Headless executable and shared library |
| `./build.sh` | Full available targets, diagnostic tools and CTest |
| `./build.sh --sanitizers` | Debug ASan/UBSan build and CTest; leak detection disabled by default |

Set `CIPHERSMS_BUILD_JOBS` and `CIPHERSMS_TEST_JOBS` to control parallelism. Outputs are placed in ignored build directories. Code::Blocks users can open `CipherSMS.workspace`; `make core` and `make frontend` retain the standalone Makefile workflow. The CMake/CTest build is the authoritative full regression suite (82 tests in v0.4.3 when X11 is enabled; 73 in original v0.4.2); the legacy Makefile test target covers an older subset.

## Out-of-tree CMake

```bash
cmake -S . -B build-tests -DCMAKE_BUILD_TYPE=Release \
  -DCIPHERSMS_BUILD_FRONTEND=OFF
cmake --build build-tests -j4
ctest --test-dir build-tests --output-on-failure -j4
```

Use `-DCIPHERSMS_BUILD_TESTS=OFF -DCIPHERSMS_BUILD_TOOLS=OFF` for a production build. Use `-DCIPHERSMS_PORTABLE_X11=OFF` for headless-only portable builds, and `-DCIPHERSMS_BUILD_PORTABLE=OFF` for a core-only build when the SDL desktop frontend is also disabled. `CIPHERSMS_REQUIRE_FRONTEND` is retained as a legacy no-op.

## Optional ROM-based verification

The built-in CTest suites require no commercial media. Optional diagnostic scripts in `scripts/` require Python 3 and, for image-based tools, NumPy and Pillow. Supply legally obtained external ROMs and a built shared library. For example:

```bash
python3 scripts/entry_sweep.py build-tests/libCipherSMS.so /path/to/roms docs/COMPATIBILITY.csv /tmp/sms-sweep
```

The sweep produces captures for human review, not automatic compatibility certification. For exact entry replay, `scripts/replay_entries.py` uses the historical selected-evidence archive (not bundled in the release); see `--help`. The independent CPU fixtures in `tests/reference/` are licensed model-generated cases and are retained. Reusable benchmark and VDP diagnostics remain under `scripts/` and `tools/`.

See [compatibility and validation](COMPATIBILITY.md) for results and remaining acceptance checks. The project is MIT-licensed. Physical audio, controllers and display behavior still require testing on the intended Ubuntu release. No remote GitHub workflow or release is created by these scripts.

For native-dialog lifecycle testing, run `DISPLAY=:99 python3 scripts/native_chooser_smoke.py /path/to/CipherSMS /tmp/sms-native-test` under an isolated Xvfb display (requires libX11, libXtst, xwininfo and ps). The test opens and cancels dialogs repeatedly, verifies the windows no longer exist, checks that no helper process remains and confirms UI responsiveness. Never run it on an active personal desktop.

## v0.4 rewind verification

The Release build with the SDL2 desktop and X11 portable frontend enabled passed all 73 registered CTest suites. A separate desktop integration test verifies that rewind works even with the old disabled preference, that releasing the key resumes forward emulation, that other settings survive the migration, and that the removed command-line option is rejected. Run it on a new isolated virtual display:

```bash
xvfb-run -a -s '-screen 0 1280x800x24' python3 scripts/rewind_smoke.py /path/to/CipherSMS /tmp/sms-rewind-test
```

Requires Xvfb, xwininfo, libX11 and libXtst; the shared core library must be beside the desktop executable. The test uses a generated 32 KiB loop ROM, dummy audio and actual X11 key events. It reads saved states through the public core API to verify the frame count decreases during rewind and increases after release. The output directory must not already exist. This test is separate from the 73 CTest suites.

## v0.4.1 desktop verification

The upgraded Release build passed all 73 existing suites. The original and upgraded `libCipherSMS.so` were byte-identical in the same build environment. Source-file checksums for the core, public headers and bundled FM implementation matched. The 62 exported C API symbols matched. A fresh collection replay used the archived v0.4 RGB hashes and no screenshots; all 262 entries passed across 225,000 frames, with zero CPU faults.

```bash
python3 scripts/replay_release_hashes.py build-tests/libCipherSMS.so /path/to/collection.zip /tmp/replay.csv --workers 4
xvfb-run -a -s '-screen 0 1280x900x24' python3 scripts/desktop_ui_smoke.py /path/to/CipherSMS /tmp/sms-desktop-test
xvfb-run -a -s '-screen 0 1280x900x24' python3 scripts/native_chooser_smoke.py /path/to/CipherSMS /tmp/sms-native-test
```

The isolated desktop tests use generated ROM data, dummy audio and real X11 events. Output folders must not exist. Native chooser test paths should use lowercase ASCII letters, digits and hyphens (not underscores). Full physical controller, Light Phaser/paddle/Sports Pad, monitor, audio and low-power PC validation remains manual.

## v0.4.2 user-data verification

The storage-only update keeps the original 73 CTest suites, extends `cp44_output_location` with home/XDG/default-directory/explicit-path checks, and uses these synthetic tests:

```bash
python3 scripts/portable_test.py build-tests/CipherSMS_Portable
python3 scripts/data_paths_smoke.py build-tests/CipherSMS
xvfb-run -a -s '-screen 0 1280x900x24' python3 scripts/desktop_ui_smoke.py build-tests/CipherSMS /tmp/sms-desktop-042
```

The first two scripts use temporary home/launch directories, no commercial media, and SDL dummy drivers for the desktop path test. They verify automatic SRAM, legacy save preservation, explicit overrides, relative XDG handling, default PNG/PPM/WAV output and config storage without writing to the launch directory. The desktop integration test exercises save states, capture, TAS and cheat storage in the default home data root. Use `--no-sram` for portable benchmarks that require stateless runs. See [user guide](USER_GUIDE.md) for the directory layout.

Local v0.4.2 Release: 73/73 CTest passed; shared core SHA-256 matched v0.4.1 exactly in the same environment. The 262-entry replay is inherited from v0.4.1, not repeated in v0.4.2.

## v0.4.3 hardware and release validation

See [v0.4.3 validation](VALIDATION_043.md) for the current evidence, including inherited CP009 results. New tests are part of the regular CTest suite. Synthetic scripts include `sports_absolute_smoke.py`, `nested_nmi_smoke.py`, `retn_irq_smoke.py`, `rgb_ui_smoke.py`, and `ac_audio_ui_smoke.py`. The last two require isolated Xvfb and dummy SDL audio. The broader desktop preferences-click smoke was not certified in CP004; physical gameplay and hardware fidelity remain outstanding.

To replay the external collection (not distributed), run:

```bash
python3 scripts/checkpoint_replay.py /path/to/baseline/libCipherSMS.so build-tests/libCipherSMS.so /path/to/collection.zip /tmp/replay.csv --check-rgb
```

The script compares startup hashes against the historical register and initial PCM against the baseline build. It is not a full-game test.

## Linux release packaging

```bash
cmake -S . -B build-release -DCMAKE_BUILD_TYPE=Release -DCIPHERSMS_BUILD_FRONTEND=ON -DCIPHERSMS_BUILD_TESTS=ON -DCIPHERSMS_BUILD_PORTABLE=ON -DCIPHERSMS_PORTABLE_X11=ON
cmake --build build-release --parallel 2
ctest --test-dir build-release --output-on-failure --parallel 2
bash scripts/package_linux_release.sh build-release release
(cd release && sha256sum -c SHA256SUMS.txt)
```

The local package contains the two executables, shared library, notices and user-facing documentation, without ROMs or BIOS files. The GitHub workflow builds on Ubuntu 22.04 and publishes v0.4.3 as a pre-release after validation when the release workflow file changes on main. Manual runs on main build artifacts only unless the publish input is selected. An existing release is never overwritten.
