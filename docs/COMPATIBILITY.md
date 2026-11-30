# Compatibility, performance and accuracy — v0.4 (including inherited v0.3 validation)

The v0.4 change is desktop-only. The ROM compatibility, independent hardware diagnostics and performance figures below are inherited from earlier verified builds, not fresh v0.4 ROM sweeps.

## Complete tested-collection boot compatibility

All **261 game ROMs and one Hang-On built-in-game BIOS** in the supplied 262-entry collection successfully boot and run to a visually verified entry point. The result is **262/262 (100%)**, with zero known complete boot failures in this collection and zero CPU faults during the verification runs.

| Reviewed entry point | Count |
| --- | ---: |
| Title screen | 187 |
| Main menu or selection | 44 |
| Gameplay scene | 30 |
| Hang-On firmware title screen | 1 |
| Total | 262 |

[COMPATIBILITY.csv](COMPATIBILITY.csv) records each exact ROM SHA-256, media type, PAL/NTSC and region settings, input flag, reviewed frame, screenshot hash, and subsequent exact RGB replay result. `pal=1` selects PAL, `region=1` Japan, `input=1` the generic alternating-button sequence. The SMS2 profile and automatic cartridge mapper selection were used. Hang-On v3.4 was mounted as BIOS rather than a cartridge. The collection is a finite set of tested files, not an exhaustive catalogue of all worldwide ROM variants.

### Method and evidence

- Initial run: 1,200 frames per entry. Publisher logos or introductions alone did not count as a pass. Ambiguous cases received extended runs and finer capture intervals, or generic controller input.
- 329 execution trials, 555,000 frames; every entry individually reviewed. Examples: California Games II PAL title, Ninja Gaiden title at frame 7,680, Ecco: The Tides of Time title at frame 120, Land of Illusion at frame 5,760, Terminator 2 gameplay.
- Optimization replay reproduced all 262 selected screenshots exactly. 274 paired configurations (98,640 frames per build) also matched complete video and PCM streams and periodic serialized states. The presentation optimization retained the same core. During v0.2 source preparation, a fresh Release build passed 69/69 CTest suites and replayed all 262 selected entry screenshots pixel-identically with zero CPU faults. The historical evidence archives remain in the development checkpoints, not the public source package.
- Compatibility means the recorded game entry point runs successfully; it does not imply full playthrough validation, every controller action, audio fidelity, or all hardware configurations. No game-specific core hacks were used.

## Regression and accuracy baseline

| Validation | Result and scope |
| --- | --- |
| Release CTest | 72 suites on X11-enabled builds |
| Sanitizers | 67/67 full core optimization ASan/UBSan suites; 2 new presentation/pacing suites separately tested, leak detection disabled |
| Independent CPU | 2,880 sampled SingleStepTests model-generated cases across 45 opcode forms; not exhaustive hardware traces |
| Independent VDP | 54/55 for each SMS1/SMS2 NTSC/PAL profile (216/220), offscreen-Y sprite collision outstanding |
| C ABI | 62 functions, retaining the original 37 names; public ABI v1 |
| Save states | Format v15, reads v1–v14; actual older v14 snapshot restoration tested |
| FM | 50,000 matching native synthesis samples and 1,500 replay cases; 4 diagnostic configurations; 20 selected games with active FM |

## Performance

The core's nine-title single-core benchmark on a virtual AMD EPYC host improved from 743 to 803 unthrottled FPS (geometric mean, +8.1%). The portable X11 renderer's two paired paced tests reduced emulator-process CPU usage by approximately 74–75% (excludes X server CPU). On Xvfb with SDL dummy audio, 1,800 NTSC Sonic frames averaged 59.923 FPS; 1,500 PAL Terminator 2 frames averaged 49.701 FPS. No clock rebases, audio discards or CPU faults. Three NTSC late-work events recovered. WAV and final framebuffer matched headless execution exactly. No frame skipping was introduced. These are host-specific results; actual display, speakers, controller and slower hardware performance remain unverified.

## Hardware coverage and known limitations

- Z80 instruction and machine-cycle behavior, interrupt timing and undocumented state are implemented; pin-level WAIT/refresh and exhaustive external conformance remain incomplete.
- SMS1/SMS2 revisions, PAL/NTSC, Mode 4 and legacy modes are implemented. Exact fetch slots, offscreen-Y sprite collision and bus contention remain unresolved. The experimental VDP bus model is optional; immediate mode is the default.
- Sega, Codemasters, Korean, MSX, Nemesis, FourPak, Janggun and linear mapper profiles are implemented; some require manual selection. Rare boards and simultaneous media bus driving are not fully hardware verified.
- Optional banked BIOS, cartridge SRAM, card and expansion ROM routing are implemented. Only selected actual BIOS revisions were exercised; larger layouts also have synthetic tests.
- PSG and YM2413 FM synthesis are implemented; physical analog mixing, filters and chip timing remain unverified. Mark III FM-unit support is not a complete Mark III system profile.
- Joypads, Light Phaser, paddle, Sports Pad, SegaScope latch and Japanese rapid fire are represented; analog/optical timing and physical stereo presentation remain incomplete.
- California Games II boots in PAL; NTSC hardware behavior is still under review. DARC and Terminator 2 reach gameplay but VDP arbitration/raster fidelity remains under review. Super Space Invaders runs but revision-to-revision audio differences still need reference validation.
- The new SDL2 desktop was exercised on virtual X11 with dummy audio. Physical audio, controllers, display and full gameplay are not certified.

No single meaningful aggregate hardware-accuracy percentage can be derived from these tests.

## Desktop development verification (CP043)

The 262-entry pixel-exact replay passed after adding optional ROM patches and mixer controls, with zero CPU faults. All 71 Release suites passed, including host storage/cheat/rewind/TAS and optional core overlay checks. The CP044 frontend-only update passed all 72 Release suites and left the core binary byte-identical. CP045 passed all 73 Release suites with the native dialog lifecycle fix and retained the identical core binary. The inherited VDP and sanitizer results above are not fresh reruns of the external hardware diagnostics.

The CP042 comparison across 21 ROM/hardware configurations (7,560 frames per build) produced identical video and PCM hashes, serialized states, sample counts and fault flags with patches disabled and all channels enabled. Real X11 mouse/key automation verified two state slots, PNG capture, AVI (raw video and PCM at 44.1 kHz), keyboard remapping and persistence, hardware profile selection, TAS record/replay, display-mode switching and menu exit. A 900-frame NTSC run averaged 59.428 FPS and a 750-frame PAL run averaged 49.306 FPS with zero discarded audio bytes; each had one clock rebase. These results do not certify locked speed on physical hardware. Fullscreen presentation still requires verification on the target desktop environment. The two new regression suites are Release-tested; the complete new tree has not yet been sanitizer-tested.

## v0.4 release verification

The desktop-only rewind preference removal passed all 73 Release CTest suites. A separate Xvfb integration test with a synthetic loop ROM and legacy rewind-off configuration verified frame progression from 120 to 78 while holding rewind and to 114 after release, preserved the other checked settings, and confirmed the old disable flag is rejected. Core source, C ABI and serialized state format are unchanged. Commercial ROM sweeps, physical hardware tests and new sanitizer runs were not repeated for this frontend-only release.
