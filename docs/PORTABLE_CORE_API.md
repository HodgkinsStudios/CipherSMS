# CipherSMS portable core interface

**Public C ABI v1 · 37 exported symbol names · Linux library `libCipherSMS.so`**

The frontend links to `include/ciphersms/ciphersms.h` and the shared library. The C++ internal `include/ciphersms/Core.hpp` is an implementation detail. Public C ABI version remains **1**. A matching symbol-name list is stored in `docs/ABI_SYMBOLS_v1.txt`; symbol equality alone does **not** prove binary ABI compatibility across architectures and toolchains.

## Lifecycle and inputs

- `ciphersms_create` / `ciphersms_destroy` allocate and release a core instance.
- `ciphersms_load_rom` accepts ordinary `.sms`, `.bin`, `.rom` files and a `.zip` containing exactly one matching ROM entry. ZIP decoding is in memory with CRC checks and stored/Deflate support; other archive arrangements may be rejected. `ciphersms_load_bios` accepts a BIOS file path.
- `ciphersms_reset`, `ciphersms_set_paused`, `ciphersms_set_button`, `ciphersms_clear_inputs` manage emulation and virtual controls. Pause-button edge behavior is hardware NMI, not the host's application pause setting.
- `ciphersms_set_video_standard` / `ciphersms_get_video_standard` expose NTSC/PAL controls; switching standards resets the active machine while preserving loaded media and SRAM.

## Video/audio and stepping

- `ciphersms_run_frame` advances one modeled frame; `ciphersms_framebuffer` returns a library-owned 32-bit ARGB pixel buffer and reports dimensions. Copy pixels before the next frame if an immutable snapshot is needed.
- `ciphersms_audio_available` / `ciphersms_read_audio` return queued signed 16-bit mono PCM output at 44,100 Hz. The frontend owns the host audio device.
- `ciphersms_step_cpu`, memory/port read/write, IRQ/NMI requests and `ciphersms_get_cpu_state` support diagnostics.

## Cartridge, SRAM and state compatibility

- `ciphersms_get_mapper` / `ciphersms_set_mapper`, SRAM import/export helpers and ROM/BIOS-presence checks remain available.
- `ciphersms_state_size`, `ciphersms_save_state` and `ciphersms_load_state` retain the portable v1 state format, checksum/identity validation and historical compatibility expectations.
- A precise restore from an in-progress fetched tile may differ after a mid-tile write; this is explicitly documented as a known v1 limitation, not a validated exact restore.

**Target platforms:** Ubuntu/Linux is the intended build environment for v0.1. Windows and macOS compiled artifacts and runtime ABI compatibility have not been verified in this checkpoint. Never infer those platforms are supported from CMake target naming alone.
