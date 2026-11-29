# Build and validation — v0.2

## Ubuntu dependencies

```bash
sudo apt update
sudo apt install build-essential cmake pkg-config zlib1g-dev
# Desktop frontend:
sudo apt install libgtk-3-dev libsdl2-dev
# Portable X11 frontend, optional runtime audio:
sudo apt install libx11-dev libsdl2-2.0-0
```

C++17, CMake 3.16 or newer and zlib are required. The source includes the emu2413 implementation; no ROMs or BIOS files are supplied.

| Command | Outputs |
| --- | --- |
| `./build_emulator.sh` | GTK3/SDL2 executable and shared library; missing GUI dependencies cause failure |
| `./build_portable.sh x11` | Portable executable and shared library; X11 headers required for windowed mode |
| `./build_portable.sh headless` | Headless executable and shared library |
| `./build.sh` | Full available targets, diagnostic tools and CTest |
| `./build.sh --sanitizers` | Debug ASan/UBSan build and CTest; leak detection disabled by default |

Set `CIPHERSMS_BUILD_JOBS` and `CIPHERSMS_TEST_JOBS` to control parallelism. Outputs are placed in ignored build directories. Code::Blocks users can open `CipherSMS.workspace`; `make core` and `make frontend` retain the standalone Makefile workflow. The CMake/CTest build is the authoritative full regression suite (69 tests when X11 is enabled); the legacy Makefile test target covers an older subset.

## Out-of-tree CMake

```bash
cmake -S . -B build-tests -DCMAKE_BUILD_TYPE=Release \
  -DCIPHERSMS_BUILD_FRONTEND=OFF
cmake --build build-tests -j4
ctest --test-dir build-tests --output-on-failure -j4
```

Use `-DCIPHERSMS_BUILD_TESTS=OFF -DCIPHERSMS_BUILD_TOOLS=OFF` for a production build. Use `-DCIPHERSMS_PORTABLE_X11=OFF` for headless-only portable builds, and `-DCIPHERSMS_BUILD_PORTABLE=OFF` for a core-only build when the GTK frontend is also disabled. `CIPHERSMS_REQUIRE_FRONTEND=ON` requires the GTK dependencies.

## Optional ROM-based verification

The built-in CTest suites require no commercial media. Optional diagnostic scripts in `scripts/` require Python 3 and, for image-based tools, NumPy and Pillow. Supply legally obtained external ROMs and a built shared library. For example:

```bash
python3 scripts/entry_sweep.py build-tests/libCipherSMS.so /path/to/roms docs/COMPATIBILITY.csv /tmp/sms-sweep
```

The sweep produces captures for human review, not automatic compatibility certification. For exact entry replay, `scripts/replay_entries.py` uses the historical selected-evidence archive (not bundled in the release); see `--help`. The independent CPU fixtures in `tests/reference/` are licensed model-generated cases and are retained. Reusable benchmark and VDP diagnostics remain under `scripts/` and `tools/`.

See [compatibility and validation](COMPATIBILITY.md) for results and remaining acceptance checks. Before publishing, select the project license, verify desktop interaction and build artifacts on the intended Ubuntu release. No remote GitHub workflow or release is created by these scripts.
