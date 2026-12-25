# CipherSMS — Core API

[Documentation index](README.md) · [Project README](../README.md)

The shared `libCipherSMS.so` exposes C ABI version **1**, with 64 exported functions. Include `ciphersms/ciphersms.h`; `Core.hpp` and `Fm.hpp` are internal C++ interfaces. [ABI_SYMBOLS_v1.txt](ABI_SYMBOLS_v1.txt) records the original 37-symbol baseline; all remain supported. [ABI_SYMBOLS_043.txt](ABI_SYMBOLS_043.txt) lists all 64 exports in this release candidate. Exported names alone do not certify cross-platform ABI compatibility.

## Lifecycle, media and controls

- `ciphersms_create` / `ciphersms_destroy` manage a machine. `ciphersms_load_rom` loads raw ROMs and supported single-ROM ZIP archives; `ciphersms_load_bios` loads optional BIOS files. `ciphersms_load_media` / `ciphersms_eject_media` manage card and expansion slots.
- `ciphersms_reset`, `ciphersms_set_paused`, `ciphersms_set_button`, `ciphersms_clear_inputs` control execution and virtual inputs. Application pause differs from the SMS pause-button NMI.
- `ciphersms_set_video_standard` selects NTSC/PAL; `ciphersms_set_vdp_model` selects SMS1/SMS2; `ciphersms_set_region` selects Export/Japan. These are independent options; changes reset the machine while retaining applicable loaded media.
- `ciphersms_set_mapper(-1)` restores automatic selection (Codemasters detection, Sega fallback); explicit choices are available in the public header. SRAM import/export is separate from save states.

## Video, audio and diagnostics

- `ciphersms_run_frame` advances a frame; `ciphersms_framebuffer` returns a library-owned ARGB buffer and dimensions. Copy it for immutable retention across frames.
- `ciphersms_set_rgb_output` / `ciphersms_get_rgb_output` select linear RGB222 (default, unchanged raw digital output) or measured VDP RGB output. The latter approximates 315-5124 and 315-5246 voltage levels, including nonlinear blue on SMS1. Presentation-only, no reset or save-state change, no effect on Light Phaser. Screenshots and captures reflect the selected presentation.
- `ciphersms_audio_available` / `ciphersms_read_audio` expose 44,100 Hz signed 16-bit mono PCM. The host manages audio playback and pacing. The experimental AC-coupled filter is desktop-only and does not affect this raw PCM API.
- `ciphersms_step_cpu`, memory and port access, IRQ/NMI requests and `ciphersms_get_cpu_state` support diagnostic tooling.
- `ciphersms_set_vdp_bus_mode` selects immediate (default) or experimental access slots. `ciphersms_get_vdp_bus_overruns` exposes the experimental overrun counter; the slot schedule is not hardware certified.

## FM and peripherals

- `ciphersms_set_fm_mode` selects off, Japanese SMS FM, or Mark III FM unit. Region and FM mode are independent; FM is off by default. FM is mixed into the same PCM stream.
- `ciphersms_set_controller_th`, `ciphersms_set_light_phaser`, `ciphersms_set_light_phaser_aim`, `ciphersms_get_segascope_eye`, analog-device selection, paddle position and Sports Pad movement expose specialty hardware. Port indices are 0 and 1.
- `ciphersms_set_rapid_fire` accepts the four-button bitmask (0–15); nonzero selection requires Japan. `ciphersms_get_rapid_fire_led` provides the indicator.

## Save states

`ciphersms_state_size`, `ciphersms_save_state`, `ciphersms_load_state` serialize version **15** and support reading versions 1–14. Media identity and checksum validation protect against incorrect ROM/BIOS restoration. Old binaries cannot read newer state formats. States include CPU hidden state, raster/timing state, audio/FM state, hardware configuration, banked BIOS mapping and pending IRQ/bus state. Back up saved data before changing emulator versions.

See the [public header](../include/ciphersms/ciphersms.h) for authoritative signatures, enum values and return contracts. See [compatibility](COMPATIBILITY.md) for verification limits.

## Optional frontend controls

- `ciphersms_set_rom_patches` atomically replaces up to 256 optional ROM-read patches. Each contains a CPU address below C000, replacement byte and optional original-byte comparison (-1 for unconditional). Patches affect cartridge ROM reads only, never BIOS, RAM or unmounted media. The list is host-owned, not serialized, cleared on ROM replacement; pass count zero to disable.
- `ciphersms_set_audio_mask` and `ciphersms_get_audio_mask` expose the optional mixer selection (bits 0–2 PSG tones, bit 3 noise, bit 4 FM). Default 31 preserves the original PCM path. Muted channels continue clocking. The mask is host-owned and not part of state format v15.
- The desktop implements RAM freezes through ordinary CPU memory writes, rewind, TAS, captures, storage and speed controls outside the core.

Sports Pad absolute mode uses nominal 50/38/50/38/50 microsecond symbol durations, with coherent coordinate snapshots. Timing is an approximation of measured Japanese hardware, not a validated model of every export controller. Relative mode and paddle timing are unchanged.
