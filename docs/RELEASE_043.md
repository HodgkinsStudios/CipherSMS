# CipherSMS — v0.4.3 release notes

[Documentation index](README.md) · [Project README](../README.md)

This pre-release improves the existing Master System core without changing its public C ABI (v1) or save-state format (v15).

- Graphics: SMS1 Graphics II masking; Mode 4 and legacy sprite Y wrapping; legacy sprite search during display blanking. Optional revision-specific measured RGB presentation is off by default.
- Sound: corrected PSG reset register selection, stronger PSG/FM state validation and raw DAC groundwork. Optional desktop AC-coupled playback (nominal 20 Hz) reduces sustained DC bias; raw PCM and recordings remain unchanged. Off by default.
- CPU: nested NMI IFF2 preservation and RETN/RETI interrupt acceptance timing corrections.
- Peripherals: nominal measured Sports Pad absolute packet timing and coherent coordinate snapshots.
- Retains the v0.4.2 storage layout, rewind, captures, mapper support and desktop/portable frontends.

## Validation

82 regression suites, 262/262 reviewed startup entry hashes, 262/262 initial PCM comparisons and 216/220 independent VDP checks in the CP009 hardware baseline. See [release validation](VALIDATION_043.md) for the precise test scope and fresh candidate results. These are not full-game or physical hardware certifications.

Four VDP checks (the same offscreen-Y sprite collision test in four profiles) remain unresolved. Exact memory-fetch scheduling, pin-level bus contention, physical PSG/FM filtering and mixing, and physical peripherals still need work. The measured RGB and AC-coupling options are approximations rather than calibrated console output.

Linux x86-64: extract the binary archive and run `./CipherSMS` or `./CipherSMS_Portable --help`. See the [build guide](BUILD_AND_VALIDATION.md) for dependencies and the [user guide](USER_GUIDE.md) for storage and controls. No ROMs or BIOS files are included. Back up user data before upgrading.
