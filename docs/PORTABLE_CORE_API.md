# CipherSMS core API — v0.2

The shared `libCipherSMS.so` exposes C ABI version **1**, with 59 exported functions. Include `ciphersms/ciphersms.h`; `Core.hpp` and `Fm.hpp` are internal C++ interfaces. [ABI_SYMBOLS_v1.txt](ABI_SYMBOLS_v1.txt) records the original 37-symbol baseline; all remain supported. Exported names alone do not certify cross-platform ABI compatibility.

## Lifecycle, media and controls

- `ciphersms_create` / `ciphersms_destroy` manage a machine. `ciphersms_load_rom` loads raw ROMs and supported single-ROM ZIP archives; `ciphersms_load_bios` loads optional BIOS files. `ciphersms_load_media` / `ciphersms_eject_media` manage card and expansion slots.
- `ciphersms_reset`, `ciphersms_set_paused`, `ciphersms_set_button`, `ciphersms_clear_inputs` control execution and virtual inputs. Application pause differs from the SMS pause-button NMI.
- `ciphersms_set_video_standard` selects NTSC/PAL; `ciphersms_set_vdp_model` selects SMS1/SMS2; `ciphersms_set_region` selects Export/Japan. These are independent options; changes reset the machine while retaining applicable loaded media.
- `ciphersms_set_mapper(-1)` restores automatic selection (Codemasters detection, Sega fallback); explicit choices are available in the public header. SRAM import/export is separate from save states.

## Video, audio and diagnostics

- `ciphersms_run_frame` advances a frame; `ciphersms_framebuffer` returns a library-owned ARGB buffer and dimensions. Copy it for immutable retention across frames.
- `ciphersms_audio_available` / `ciphersms_read_audio` expose 44,100 Hz signed 16-bit mono PCM. The host manages audio playback and pacing.
- `ciphersms_step_cpu`, memory and port access, IRQ/NMI requests and `ciphersms_get_cpu_state` support diagnostic tooling.
- `ciphersms_set_vdp_bus_mode` selects immediate (default) or experimental access slots. `ciphersms_get_vdp_bus_overruns` exposes the experimental overrun counter; the slot schedule is not hardware certified.

## FM and peripherals

- `ciphersms_set_fm_mode` selects off, Japanese SMS FM, or Mark III FM unit. Region and FM mode are independent; FM is off by default. FM is mixed into the same PCM stream.
- `ciphersms_set_controller_th`, `ciphersms_set_light_phaser`, `ciphersms_set_light_phaser_aim`, `ciphersms_get_segascope_eye`, analog-device selection, paddle position and Sports Pad movement expose specialty hardware. Port indices are 0 and 1.
- `ciphersms_set_rapid_fire` accepts the four-button bitmask (0–15); nonzero selection requires Japan. `ciphersms_get_rapid_fire_led` provides the indicator.

## Save states

`ciphersms_state_size`, `ciphersms_save_state`, `ciphersms_load_state` serialize version **15** and support reading versions 1–14. Media identity and checksum validation protect against incorrect ROM/BIOS restoration. Old binaries cannot read newer state formats. States include CPU hidden state, raster/timing state, audio/FM state, hardware configuration, banked BIOS mapping and pending IRQ/bus state. Back up saved data before changing emulator versions.

See the [public header](../include/ciphersms/ciphersms.h) for authoritative signatures, enum values and return contracts. See [compatibility](COMPATIBILITY.md) for verification limits.
