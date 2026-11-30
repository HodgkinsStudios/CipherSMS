# Compatibility, performance and accuracy — v0.4

**Latest full ROM verification: 2026-11-30.** Source revision tested: [658e1a6](https://github.com/HodgkinsStudios/CipherSMS/commit/658e1a6f0990d1d97b732a32485e101838577ea7). The fresh headless Release-core sweep covers every ROM image in the supplied *Cylum's Sega Master System ROM Collection (02-16-2021)*. The independent hardware diagnostics and performance measurements elsewhere on this page are inherited, not new measurements.

## v0.4 full-collection results

| Result | Count |
| --- | ---: |
| Cartridge ROMs passed | 261/261 |
| Built-in-game BIOS passed | 1/1 |
| Total visual-entry passes | **262/262 (100%)** |
| Failures | 0 |
| Inconclusive | 0 |
| Pixel-identical entry captures | 262/262 |
| CPU faults at entry | 0 |
| Total emulated frames | 225,000 |

| Verified entry type | Count |
| --- | ---: |
| Title screen | 187 |
| Main menu or selection | 44 |
| Gameplay scene | 30 |
| Hang-On firmware title screen | 1 |
| Total | 262 |

[Complete per-ROM compatibility table](#complete-rom-compatibility-table) · [Machine-readable results and SHA-256 evidence (CSV)](COMPATIBILITY.csv)

### Scope and methodology

- Recursively inspected the supplied collection's nested ZIP files and extracted all 262 .sms images; each had a unique SHA-256 and matched the exact historical visually reviewed inventory. No cartridge or built-in-game BIOS from that archive was excluded. The two text documents are not ROMs.
- Collection SHA-256: `1471e63de6a8be08ec9921bc88594c89b1e4012171e394274670551913e68f33`.
- Built the shared C++17 core in Release mode, with the desktop, portable frontend, regression targets and optional diagnostic executables disabled for this headless sweep. Used the public C ABI; the core and game data were not modified.
- Replayed each entry independently with its recorded SMS2, PAL/NTSC, Japan/Export and automatic mapper configuration. The Hang-On v3.4 image was mounted as BIOS rather than as a cartridge. 203 entries used no input; 59 used the generic alternating-button sequence (buttons 1 and 2, six-frame pulses at offsets 180 and 360, repeating every 360 frames).
- Executed from reset to each recorded reviewed entry frame, drained audio each frame, captured the full framebuffer, and calculated SHA-256 over row-major RGB bytes. Every fresh hash exactly matched its previously visually reviewed reference, and every execution reached the selected frame without a reported CPU fault. A sample of new title, menu and gameplay captures was also visually spot-checked; this was an exact replay, not a new manual classification of all screenshots.
- **PASS** means the exact previously reviewed visual entry was reproduced without a reported CPU fault. **FAIL** would indicate an execution failure or CPU fault; **REVIEW** would indicate a mismatching entry capture requiring further inspection. No nonblank-screen-only checks are counted as passes.
- The CSV preserves previous evidence and appends the fresh v0.4 date, executed frames, RGB hash, pixel-match flag, CPU-fault flag and entry status. The `rom_filename` column records the exact inner ZIP member filename.
- This verifies entry compatibility for the supplied set, not exhaustive worldwide dumps, complete gameplay, every controller, audio fidelity, timing accuracy or physical hardware behavior. No ROM-specific core fixes were introduced. ROMs, BIOS files and screenshots are not distributed in this repository.

### Historical entry validation

The earlier visual classification used 329 execution trials (555,000 frames), extended captures and generic controller input as necessary; publisher logos and introductions alone did not qualify. Subsequent optimization and release replays preserved the exact reviewed entry pixels. The current sweep uses those recorded reference hashes to verify the same entry points on v0.4. Historical independent validation and hardware limitations follow below.

## Regression and accuracy baseline

| Validation | Result and scope |
| --- | --- |
| Release CTest | 73/73 suites on X11-enabled v0.4 builds (previous release verification) |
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

The desktop-only rewind preference removal passed all 73 Release CTest suites. A separate Xvfb integration test with a synthetic loop ROM and legacy rewind-off configuration verified frame progression from 120 to 78 while holding rewind and to 114 after release, preserved the other checked settings, and confirmed the old disable flag is rejected. Core source, C ABI and serialized state format are unchanged. The fresh 2026-11-30 headless ROM sweep is documented above. Physical hardware tests and new sanitizer runs were not repeated.

## Complete ROM compatibility table

Every row is an exact ROM filename from the supplied archive, ordered by the stable compatibility inventory ID. Entry frame counts are emulated frames since reset. **Export** identifies the non-Japanese region profile, not the ROM's marketing region. All rows use SMS2 and automatic mapper selection. **Alternating** indicates the generic input sequence described above.

| # | Exact ROM filename | Verified entry | Video | Region | Entry frame | Input | Status |
| ---: | --- | --- | --- | --- | ---: | --- | --- |
| 1 | Action Fighter (USA) (Rev-A).sms | Title screen | NTSC | Export | 480 | None | **PASS** |
| 2 | Addams Family, The (Europe).sms | Title screen | PAL | Export | 720 | None | **PASS** |
| 3 | Aerial Assault (USA).sms | Title screen | NTSC | Export | 480 | None | **PASS** |
| 4 | After Burner (USA).sms | Title screen | NTSC | Export | 240 | None | **PASS** |
| 5 | Air Rescue (Europe).sms | Gameplay | PAL | Export | 1920 | Alternating | **PASS** |
| 6 | Alex Kidd - High-Tech World (USA).sms | Title screen | NTSC | Export | 480 | None | **PASS** |
| 7 | Alex Kidd - The Lost Stars (USA).sms | Title screen | NTSC | Export | 480 | None | **PASS** |
| 8 | Alex Kidd in Miracle World (USA) (Rev-A).sms | Title screen | NTSC | Export | 480 | None | **PASS** |
| 9 | Alex Kidd in Miracle World 2 (Alex Kidd in Miracle World modification) (2.0).sms | Title screen | NTSC | Export | 480 | None | **PASS** |
| 10 | Alex Kidd in Shinobi World (USA).sms | Gameplay | NTSC | Export | 1200 | Alternating | **PASS** |
| 11 | Alien 3 (Europe).sms | Title screen | PAL | Export | 1200 | None | **PASS** |
| 12 | Alien Storm (Europe).sms | Title screen | PAL | Export | 480 | None | **PASS** |
| 13 | Alien Syndrome (USA).sms | Title screen | NTSC | Export | 240 | None | **PASS** |
| 14 | Altered Beast (USA).sms | Title screen | NTSC | Export | 240 | None | **PASS** |
| 15 | Arcade Smash Hits (Europe).sms | Menu / selection | PAL | Export | 480 | None | **PASS** |
| 16 | Argos no Juujiken (Japan) (En) (1.0).sms | Title screen | NTSC | Japan | 1200 | None | **PASS** |
| 17 | Assault City (USA).sms | Title screen | NTSC | Export | 480 | Alternating | **PASS** |
| 18 | Asterix (Europe) (Rev-A).sms | Gameplay | PAL | Export | 1920 | Alternating | **PASS** |
| 19 | Asterix and the Great Rescue (Europe).sms | Menu / selection | PAL | Export | 1440 | Alternating | **PASS** |
| 20 | Asterix and the Secret Mission (Europe).sms | Title screen | PAL | Export | 960 | None | **PASS** |
| 21 | Astro Warrior (USA).sms | Title screen | NTSC | Export | 240 | None | **PASS** |
| 22 | Ayrton Senna's Super Monaco GP II (Europe).sms | Title screen | PAL | Export | 480 | None | **PASS** |
| 23 | Aztec Adventure (USA).sms | Title screen | NTSC | Export | 960 | None | **PASS** |
| 24 | Baku Baku Animal (Brazil).sms | Title screen | NTSC | Export | 1200 | None | **PASS** |
| 25 | Bank Panic (Europe).sms | Title screen | PAL | Export | 240 | None | **PASS** |
| 26 | Batman Returns (Europe).sms | Title screen | PAL | Export | 960 | None | **PASS** |
| 27 | Battle OutRun (Europe).sms | Title screen | PAL | Export | 480 | None | **PASS** |
| 28 | Battletoads in Battlemaniacs (Brazil).sms | Menu / selection | NTSC | Export | 1920 | Alternating | **PASS** |
| 29 | Black Belt (USA).sms | Title screen | NTSC | Export | 480 | None | **PASS** |
| 30 | Blade Eagle 3-D (USA).sms | Title screen | NTSC | Export | 480 | None | **PASS** |
| 31 | Bomber Raid (USA).sms | Title screen | NTSC | Export | 480 | None | **PASS** |
| 32 | Bonanza Bros. (Europe).sms | Title screen | PAL | Export | 480 | Alternating | **PASS** |
| 33 | Bruce Lee (USA) (Unl).sms | Title screen | NTSC | Export | 480 | None | **PASS** |
| 34 | Bubble Bobble (Europe).sms | Title screen | PAL | Export | 480 | None | **PASS** |
| 35 | Buggy Run (Europe).sms | Title screen | PAL | Export | 480 | None | **PASS** |
| 36 | California Games (USA).sms | Title screen | NTSC | Export | 480 | None | **PASS** |
| 37 | California Games II (Europe).sms | Title screen | PAL | Export | 1200 | None | **PASS** |
| 38 | Captain Silver (USA).sms | Title screen | NTSC | Export | 480 | None | **PASS** |
| 39 | Castle of Illusion Starring Mickey Mouse (USA) (Rev-A).sms | Gameplay | NTSC | Export | 1920 | Alternating | **PASS** |
| 40 | Chase H.Q. (Europe).sms | Title screen | PAL | Export | 480 | None | **PASS** |
| 41 | Cheese Cat-Astrophe Starring Speedy Gonzales (Europe).sms | Title screen | PAL | Export | 1440 | Alternating | **PASS** |
| 42 | Choplifter (USA).sms | Title screen | NTSC | Export | 240 | None | **PASS** |
| 43 | Chuck Rock (Europe).sms | Title screen | PAL | Export | 720 | None | **PASS** |
| 44 | Chuck Rock II - Son of Chuck (Europe).sms | Title screen | PAL | Export | 960 | None | **PASS** |
| 45 | Cloud Master (USA).sms | Title screen | NTSC | Export | 480 | None | **PASS** |
| 46 | Columns (USA).sms | Title screen | NTSC | Export | 480 | None | **PASS** |
| 47 | Cool Spot (Europe).sms | Gameplay | PAL | Export | 2640 | Alternating | **PASS** |
| 48 | Cosmic Spacehead (Europe).sms | Title screen | PAL | Export | 720 | None | **PASS** |
| 49 | Cyber Shinobi, The (Europe).sms | Gameplay | PAL | Export | 1200 | Alternating | **PASS** |
| 50 | Cyborg Hunter (USA).sms | Title screen | NTSC | Export | 1200 | None | **PASS** |
| 51 | DARC (USA) (Unl).sms | Menu / selection | NTSC | Export | 720 | None | **PASS** |
| 52 | Daffy Duck in Hollywood (Europe).sms | Gameplay | PAL | Export | 1920 | Alternating | **PASS** |
| 53 | Danan - The Jungle Fighter (Europe).sms | Gameplay | PAL | Export | 1200 | Alternating | **PASS** |
| 54 | Deep Duck Trouble Starring Donald Duck (Europe).sms | Gameplay | PAL | Export | 1920 | Alternating | **PASS** |
| 55 | Desert Speedtrap Starring Road Runner and Wile E. Coyote (Europe).sms | Menu / selection | PAL | Export | 960 | Alternating | **PASS** |
| 56 | Desert Strike - Return to the Gulf (Europe).sms | Title screen | PAL | Export | 480 | None | **PASS** |
| 57 | Disney's Aladdin (Europe).sms | Menu / selection | PAL | Export | 480 | Alternating | **PASS** |
| 58 | Disney's Ariel the Little Mermaid (Brazil).sms | Title screen | NTSC | Export | 480 | None | **PASS** |
| 59 | Disney's Bonkers Wax Up! (Brazil).sms | Title screen | NTSC | Export | 720 | None | **PASS** |
| 60 | Disney's The Jungle Book (Europe).sms | Menu / selection | PAL | Export | 1200 | None | **PASS** |
| 61 | Double Dragon (USA).sms | Title screen | NTSC | Export | 480 | None | **PASS** |
| 62 | Double Hawk (Europe).sms | Menu / selection | PAL | Export | 1200 | Alternating | **PASS** |
| 63 | Dr. Robotnik's Mean Bean Machine (Europe).sms | Menu / selection | PAL | Export | 480 | Alternating | **PASS** |
| 64 | Dragon Crystal (Europe).sms | Title screen | PAL | Export | 960 | None | **PASS** |
| 65 | Dynamite Duke (Europe).sms | Title screen | PAL | Export | 240 | None | **PASS** |
| 66 | Dynamite Dux (Europe).sms | Title screen | PAL | Export | 480 | None | **PASS** |
| 67 | Dynamite Headdy (Brazil).sms | Title screen | NTSC | Export | 480 | None | **PASS** |
| 68 | ESWAT (USA) (Rev-A).sms | Title screen | NTSC | Export | 480 | None | **PASS** |
| 69 | Earthworm Jim (Brazil).sms | Title screen | NTSC | Export | 1200 | None | **PASS** |
| 70 | Ecco - The Tides of Time (Brazil).sms | Title screen | NTSC | Export | 120 | None | **PASS** |
| 71 | Ecco the Dolphin (Europe).sms | Title screen | PAL | Export | 480 | None | **PASS** |
| 72 | Enduro Racer (USA).sms | Title screen | NTSC | Export | 480 | None | **PASS** |
| 73 | Excellent Dizzy Collection, The (Europe) (Beta).sms | Menu / selection | PAL | Export | 480 | None | **PASS** |
| 74 | F1 (Europe).sms | Title screen | PAL | Export | 480 | None | **PASS** |
| 75 | Fantastic Dizzy (Europe).sms | Gameplay | PAL | Export | 1920 | Alternating | **PASS** |
| 76 | Fantasy Zone (USA) (Rev-A).sms | Title screen | NTSC | Export | 480 | None | **PASS** |
| 77 | Fantasy Zone - The Maze (USA).sms | Title screen | NTSC | Export | 480 | None | **PASS** |
| 78 | Fantasy Zone II - The Tears of Opa-Opa (USA).sms | Title screen | NTSC | Export | 480 | None | **PASS** |
| 79 | Final Bubble Bobble (Japan) (En) (1.0).sms | Title screen | NTSC | Japan | 480 | None | **PASS** |
| 80 | Fire & Forget II (Europe).sms | Title screen | PAL | Export | 480 | None | **PASS** |
| 81 | Flash, The (Europe).sms | Gameplay | PAL | Export | 1920 | Alternating | **PASS** |
| 82 | Flight of Pigarus (USA) (Unl) (1.11).sms | Menu / selection | NTSC | Export | 480 | None | **PASS** |
| 83 | Forgotten Worlds (Europe).sms | Title screen | PAL | Export | 480 | None | **PASS** |
| 84 | G-LOC - Air Battle (Europe).sms | Title screen | PAL | Export | 480 | None | **PASS** |
| 85 | GP Rider (Europe).sms | Title screen | PAL | Export | 480 | None | **PASS** |
| 86 | Gain Ground (Europe).sms | Title screen | PAL | Export | 480 | None | **PASS** |
| 87 | Galactic Protector (Japan).sms | Title screen | NTSC | Japan | 480 | None | **PASS** |
| 88 | Galactic Revenge (USA) (Unl) (3.0).sms | Menu / selection | NTSC | Export | 1200 | Alternating | **PASS** |
| 89 | Galaxy Force (USA).sms | Title screen | NTSC | Export | 480 | None | **PASS** |
| 90 | Gangster Town (USA).sms | Title screen | NTSC | Export | 240 | None | **PASS** |
| 91 | Gauntlet (Europe).sms | Menu / selection | PAL | Export | 1200 | None | **PASS** |
| 92 | Ghost House (USA).sms | Title screen | NTSC | Export | 480 | None | **PASS** |
| 93 | Ghostbusters (USA).sms | Title screen | NTSC | Export | 480 | None | **PASS** |
| 94 | Ghouls 'n Ghosts (USA).sms | Title screen | NTSC | Export | 240 | None | **PASS** |
| 95 | Global Defense (USA).sms | Title screen | NTSC | Export | 960 | None | **PASS** |
| 96 | Golden Axe (USA).sms | Title screen | NTSC | Export | 960 | None | **PASS** |
| 97 | Golden Axe Warrior (USA).sms | Menu / selection | NTSC | Export | 1200 | Alternating | **PASS** |
| 98 | Golfamania (Europe).sms | Title screen | PAL | Export | 1200 | None | **PASS** |
| 99 | Golvellius - Valley of Doom (USA).sms | Title screen | NTSC | Export | 480 | None | **PASS** |
| 100 | Great Baseball (USA).sms | Title screen | NTSC | Export | 240 | None | **PASS** |
| 101 | Great Soccer (USA).sms | Title screen | NTSC | Export | 480 | None | **PASS** |
| 102 | Hang-On (USA) (BIOS 3.4).sms | BIOS title screen | NTSC | Export | 480 | None | **PASS** |
| 103 | Hokuto no Ken (Japan) (En) (1.0).sms | Title screen | NTSC | Japan | 480 | None | **PASS** |
| 104 | Hook (Europe) (Beta).sms | Gameplay | PAL | Export | 2640 | Alternating | **PASS** |
| 105 | Hoshi wo Sagashite... (Japan) (En) (1.0).sms | Menu / selection | NTSC | Japan | 480 | None | **PASS** |
| 106 | Incredible Hulk, The (Europe).sms | Gameplay | PAL | Export | 1920 | Alternating | **PASS** |
| 107 | Indiana Jones and the Last Crusade - The Action Game (Europe).sms | Title screen | PAL | Export | 1200 | None | **PASS** |
| 108 | James ''Buster'' Douglas Knockout Boxing (USA).sms | Title screen | NTSC | Export | 480 | None | **PASS** |
| 109 | James Bond 007 - The Duel (Europe).sms | Title screen | PAL | Export | 960 | None | **PASS** |
| 110 | James Pond II - Codename RoboCod (Europe).sms | Title screen | PAL | Export | 720 | None | **PASS** |
| 111 | Joe Montana Football (USA).sms | Title screen | NTSC | Export | 480 | None | **PASS** |
| 112 | Jurassic Park (Europe).sms | Title screen | PAL | Export | 480 | None | **PASS** |
| 113 | Kenseiden (USA).sms | Title screen | NTSC | Export | 480 | None | **PASS** |
| 114 | King's Quest - Quest for the Crown (USA).sms | Menu / selection | NTSC | Export | 480 | None | **PASS** |
| 115 | Klax (Europe).sms | Menu / selection | PAL | Export | 480 | Alternating | **PASS** |
| 116 | Kung Fu Kid (USA).sms | Title screen | NTSC | Export | 720 | None | **PASS** |
| 117 | Land of Illusion Starring Mickey Mouse (Europe).sms | Title screen | PAL | Export | 5760 | None | **PASS** |
| 118 | Legend of Illusion Starring Mickey Mouse (Brazil).sms | Title screen | NTSC | Export | 1200 | Alternating | **PASS** |
| 119 | Lemmings (Europe).sms | Menu / selection | PAL | Export | 1200 | None | **PASS** |
| 120 | Lemmings 2 - The Tribes (Europe) (Beta).sms | Menu / selection | PAL | Export | 1200 | Alternating | **PASS** |
| 121 | Line of Fire (Europe).sms | Gameplay | PAL | Export | 1200 | Alternating | **PASS** |
| 122 | Lion King, The (Europe).sms | Menu / selection | PAL | Export | 1200 | None | **PASS** |
| 123 | Lord of the Sword (USA).sms | Title screen | NTSC | Export | 480 | None | **PASS** |
| 124 | Lucky Dime Caper Starring Donald Duck, The (Europe).sms | Gameplay | PAL | Export | 1200 | Alternating | **PASS** |
| 125 | Marble Madness (Europe).sms | Title screen | PAL | Export | 480 | None | **PASS** |
| 126 | Master of Darkness (Europe).sms | Title screen | PAL | Export | 1200 | None | **PASS** |
| 127 | Masters of Combat (Europe).sms | Title screen | PAL | Export | 720 | None | **PASS** |
| 128 | Maze Hunter 3-D (USA).sms | Title screen | NTSC | Export | 480 | None | **PASS** |
| 129 | Megumi Rescue (Japan).sms | Title screen | NTSC | Japan | 480 | None | **PASS** |
| 130 | Mercs (Europe).sms | Title screen | PAL | Export | 240 | None | **PASS** |
| 131 | Michael Jackson's Moonwalker (USA).sms | Title screen | NTSC | Export | 720 | None | **PASS** |
| 132 | Mickey's Ultimate Challenge (Brazil).sms | Menu / selection | NTSC | Export | 1200 | Alternating | **PASS** |
| 133 | Micro Machines (Europe).sms | Title screen | PAL | Export | 480 | None | **PASS** |
| 134 | Miracle Warriors - Seal of the Dark Lord (USA).sms | Menu / selection | NTSC | Export | 480 | None | **PASS** |
| 135 | Missile Defense 3-D (USA).sms | Title screen | NTSC | Export | 240 | None | **PASS** |
| 136 | Monopoly (USA).sms | Title screen | NTSC | Export | 480 | None | **PASS** |
| 137 | Montezuma's Revenge Featuring Panama Joe (USA).sms | Title screen | NTSC | Export | 480 | None | **PASS** |
| 138 | Mortal Kombat (Europe).sms | Title screen | PAL | Export | 960 | None | **PASS** |
| 139 | Mortal Kombat 3 (Brazil).sms | Title screen | NTSC | Export | 1200 | Alternating | **PASS** |
| 140 | Mortal Kombat II (Europe).sms | Title screen | PAL | Export | 1200 | None | **PASS** |
| 141 | Ms. Pac-Man (Europe).sms | Title screen | PAL | Export | 480 | None | **PASS** |
| 142 | My Hero (USA).sms | Title screen | NTSC | Export | 480 | None | **PASS** |
| 143 | NBA Jam (Europe) (Beta).sms | Menu / selection | PAL | Export | 2640 | Alternating | **PASS** |
| 144 | New Zealand Story, The (Europe).sms | Title screen | PAL | Export | 480 | None | **PASS** |
| 145 | Ninja Gaiden (Europe).sms | Title screen | PAL | Export | 7680 | None | **PASS** |
| 146 | Ninja, The (USA).sms | Gameplay | NTSC | Export | 1200 | Alternating | **PASS** |
| 147 | Olympic Gold - Barcelona '92 (Europe).sms | Menu / selection | PAL | Export | 960 | Alternating | **PASS** |
| 148 | Operation Wolf (Europe).sms | Title screen | PAL | Export | 480 | None | **PASS** |
| 149 | OutRun (USA).sms | Gameplay | NTSC | Export | 480 | Alternating | **PASS** |
| 150 | OutRun 3-D (Europe).sms | Gameplay | PAL | Export | 960 | Alternating | **PASS** |
| 151 | OutRun Europa (Europe).sms | Title screen | PAL | Export | 480 | None | **PASS** |
| 152 | Pac-Mania (Europe).sms | Title screen | PAL | Export | 720 | None | **PASS** |
| 153 | Paperboy (USA).sms | Title screen | NTSC | Export | 240 | None | **PASS** |
| 154 | Penguin Land (USA).sms | Menu / selection | NTSC | Export | 480 | None | **PASS** |
| 155 | Phantasy Star (USA) (Rev-A).sms | Menu / selection | NTSC | Export | 480 | None | **PASS** |
| 156 | Phantasy Star - Retranslation (Phantasy Star modification) (1.02).sms | Menu / selection | NTSC | Export | 480 | None | **PASS** |
| 157 | Pit Pot (Japan).sms | Menu / selection | NTSC | Japan | 480 | None | **PASS** |
| 158 | Platform Explorer (USA) (Unl) (3.0).sms | Title screen | NTSC | Export | 480 | None | **PASS** |
| 159 | Populous (Europe).sms | Title screen | PAL | Export | 480 | None | **PASS** |
| 160 | Poseidon Wars 3-D (USA).sms | Title screen | NTSC | Export | 480 | None | **PASS** |
| 161 | Positorb (USA) (Unl).sms | Title screen | NTSC | Export | 480 | None | **PASS** |
| 162 | Power Strike (USA).sms | Title screen | NTSC | Export | 480 | None | **PASS** |
| 163 | Power Strike II (Europe).sms | Menu / selection | PAL | Export | 480 | Alternating | **PASS** |
| 164 | Predator 2 (Europe).sms | Title screen | PAL | Export | 960 | None | **PASS** |
| 165 | Prince of Persia (Europe).sms | Title screen | PAL | Export | 480 | None | **PASS** |
| 166 | Prisonnier II (USA) (Unl).sms | Title screen | NTSC | Export | 480 | None | **PASS** |
| 167 | Pro Wrestling (USA).sms | Title screen | NTSC | Export | 480 | None | **PASS** |
| 168 | Psychic World (Europe).sms | Gameplay | PAL | Export | 1200 | Alternating | **PASS** |
| 169 | Psycho Fox (USA).sms | Title screen | NTSC | Export | 480 | None | **PASS** |
| 170 | Putt & Putter (Europe).sms | Title screen | PAL | Export | 480 | None | **PASS** |
| 171 | Quartet (USA).sms | Title screen | NTSC | Export | 480 | None | **PASS** |
| 172 | Quest for the Shaven Yak Starring Ren & Stimpy (Brazil).sms | Title screen | NTSC | Export | 480 | None | **PASS** |
| 173 | R-Type (USA).sms | Title screen | NTSC | Export | 480 | None | **PASS** |
| 174 | R.C. Grand Prix (USA).sms | Title screen | NTSC | Export | 480 | None | **PASS** |
| 175 | Rainbow Islands (Europe).sms | Title screen | PAL | Export | 480 | None | **PASS** |
| 176 | Rambo - First Blood Part II (USA).sms | Title screen | NTSC | Export | 480 | None | **PASS** |
| 177 | Rambo III (USA).sms | Title screen | NTSC | Export | 720 | None | **PASS** |
| 178 | Rampage (USA).sms | Title screen | NTSC | Export | 480 | None | **PASS** |
| 179 | Rampart (Europe).sms | Menu / selection | PAL | Export | 480 | None | **PASS** |
| 180 | Rastan (USA).sms | Title screen | NTSC | Export | 960 | None | **PASS** |
| 181 | Renegade (Europe).sms | Title screen | PAL | Export | 1200 | None | **PASS** |
| 182 | Rescue Mission (USA).sms | Title screen | NTSC | Export | 240 | None | **PASS** |
| 183 | Road Rash (Europe).sms | Gameplay | PAL | Export | 2640 | Alternating | **PASS** |
| 184 | RoboCop versus The Terminator (Europe).sms | Gameplay | PAL | Export | 2640 | Alternating | **PASS** |
| 185 | Sagaia (Europe).sms | Title screen | PAL | Export | 240 | None | **PASS** |
| 186 | Satellite 7 (Japan).sms | Title screen | NTSC | Japan | 480 | None | **PASS** |
| 187 | Scramble Spirits (Europe).sms | Title screen | PAL | Export | 480 | None | **PASS** |
| 188 | Sega Chess (Europe).sms | Gameplay | PAL | Export | 3600 | Alternating | **PASS** |
| 189 | Sensible Soccer - European Champions (Europe).sms | Menu / selection | PAL | Export | 3600 | Alternating | **PASS** |
| 190 | Shadow Dancer - The Secret of Shinobi (Europe).sms | Title screen | PAL | Export | 480 | None | **PASS** |
| 191 | Shadow of the Beast (Europe).sms | Menu / selection | PAL | Export | 1920 | Alternating | **PASS** |
| 192 | Shanghai (USA).sms | Title screen | NTSC | Export | 480 | None | **PASS** |
| 193 | Shinobi (USA) (Rev-A).sms | Title screen | NTSC | Export | 480 | None | **PASS** |
| 194 | Shooting Gallery (USA).sms | Title screen | NTSC | Export | 480 | None | **PASS** |
| 195 | Silver Valley (USA) (Unl).sms | Menu / selection | NTSC | Export | 1200 | Alternating | **PASS** |
| 196 | Slap Shot (USA).sms | Title screen | NTSC | Export | 720 | None | **PASS** |
| 197 | Smurfs, The (Europe).sms | Menu / selection | PAL | Export | 960 | Alternating | **PASS** |
| 198 | Snail Maze (USA).sms | Gameplay | NTSC | Export | 960 | None | **PASS** |
| 199 | Solomon no Kagi - Oujo Rihita no Namida (Japan) (En) (1.0).sms | Title screen | NTSC | Japan | 480 | None | **PASS** |
| 200 | Sonic Blast (Brazil).sms | Title screen | NTSC | Export | 1200 | None | **PASS** |
| 201 | Sonic Chaos (Europe).sms | Title screen | PAL | Export | 1200 | None | **PASS** |
| 202 | Sonic Spinball (Europe).sms | Menu / selection | PAL | Export | 480 | None | **PASS** |
| 203 | Sonic the Hedgehog (USA).sms | Title screen | NTSC | Export | 480 | None | **PASS** |
| 204 | Sonic the Hedgehog 2 (Europe) (Rev-A).sms | Gameplay | PAL | Export | 1200 | Alternating | **PASS** |
| 205 | Sonic the Hedgehog Frenzy (Sonic the Hedgehog 2 modification) (10-17-20).sms | Gameplay | NTSC | Export | 1200 | Alternating | **PASS** |
| 206 | Space Gun (Europe).sms | Title screen | PAL | Export | 480 | None | **PASS** |
| 207 | Space Harrier (USA).sms | Title screen | NTSC | Export | 960 | None | **PASS** |
| 208 | Space Harrier 3-D (USA).sms | Title screen | NTSC | Export | 480 | None | **PASS** |
| 209 | Special Criminal Investigation (Europe).sms | Title screen | PAL | Export | 480 | None | **PASS** |
| 210 | SpellCaster (USA).sms | Title screen | NTSC | Export | 960 | None | **PASS** |
| 211 | Spider-Man vs. The Kingpin (USA).sms | Title screen | NTSC | Export | 960 | None | **PASS** |
| 212 | Spy vs. Spy (USA).sms | Title screen | NTSC | Export | 480 | None | **PASS** |
| 213 | Star Wars (Europe).sms | Gameplay | PAL | Export | 2640 | Alternating | **PASS** |
| 214 | Street Fighter II' (Brazil).sms | Gameplay | NTSC | Export | 2640 | Alternating | **PASS** |
| 215 | Streets of Rage (Europe).sms | Menu / selection | PAL | Export | 1200 | Alternating | **PASS** |
| 216 | Streets of Rage 2 (Europe).sms | Title screen | PAL | Export | 480 | Alternating | **PASS** |
| 217 | Strider (USA).sms | Title screen | NTSC | Export | 960 | None | **PASS** |
| 218 | Strider II (Europe).sms | Title screen | PAL | Export | 480 | None | **PASS** |
| 219 | Submarine Attack (Europe).sms | Title screen | PAL | Export | 480 | None | **PASS** |
| 220 | Super Monaco GP (USA).sms | Title screen | NTSC | Export | 480 | None | **PASS** |
| 221 | Super Off Road (Europe).sms | Title screen | PAL | Export | 720 | None | **PASS** |
| 222 | Super Space Invaders (Europe).sms | Gameplay | PAL | Export | 2640 | Alternating | **PASS** |
| 223 | Super Tennis (USA).sms | Title screen | NTSC | Export | 240 | None | **PASS** |
| 224 | T2 - The Arcade Game (Europe).sms | Gameplay | PAL | Export | 2640 | Alternating | **PASS** |
| 225 | Taz-Mania (Europe).sms | Title screen | PAL | Export | 1200 | None | **PASS** |
| 226 | Tecmo World Cup '93 (Europe).sms | Title screen | PAL | Export | 1200 | None | **PASS** |
| 227 | Teddy Boy (USA).sms | Title screen | NTSC | Export | 480 | None | **PASS** |
| 228 | Terminator 2 - Judgment Day (Europe).sms | Gameplay | PAL | Export | 2640 | Alternating | **PASS** |
| 229 | Terminator, The (Europe).sms | Title screen | PAL | Export | 480 | Alternating | **PASS** |
| 230 | Thunder Blade (USA).sms | Title screen | NTSC | Export | 480 | None | **PASS** |
| 231 | Time Soldiers (USA).sms | Title screen | NTSC | Export | 480 | None | **PASS** |
| 232 | Tom and Jerry - The Movie (Europe).sms | Title screen | PAL | Export | 480 | None | **PASS** |
| 233 | TransBot (USA).sms | Title screen | NTSC | Export | 480 | None | **PASS** |
| 234 | Ultima IV - Quest of the Avatar (Europe).sms | Title screen | PAL | Export | 960 | None | **PASS** |
| 235 | Ultimate Soccer (Europe).sms | Menu / selection | PAL | Export | 960 | Alternating | **PASS** |
| 236 | Vigilante (USA).sms | Title screen | NTSC | Export | 480 | None | **PASS** |
| 237 | Virtua Fighter Animation (Brazil).sms | Title screen | NTSC | Export | 1200 | None | **PASS** |
| 238 | Voyage - A Sorceress' Vacation (Alex Kidd in Miracle World modification) (1.02 Build 693).sms | Title screen | NTSC | Export | 960 | None | **PASS** |
| 239 | WWF WrestleMania Steel Cage Challenge (Europe).sms | Menu / selection | PAL | Export | 1200 | Alternating | **PASS** |
| 240 | Waimanu - Scary Monsters Saga (USA) (Unl).sms | Title screen | NTSC | Export | 480 | None | **PASS** |
| 241 | Wanted (USA).sms | Title screen | NTSC | Export | 480 | None | **PASS** |
| 242 | Weka Invaders (USA) (Unl).sms | Menu / selection | NTSC | Export | 480 | None | **PASS** |
| 243 | Where in the World Is Carmen Sandiego (USA).sms | Title screen | NTSC | Export | 1200 | None | **PASS** |
| 244 | Wimbledon (Europe).sms | Title screen | PAL | Export | 480 | None | **PASS** |
| 245 | Wimbledon II (Europe).sms | Title screen | PAL | Export | 480 | None | **PASS** |
| 246 | Wing Warriors (USA) (Unl).sms | Menu / selection | NTSC | Export | 480 | None | **PASS** |
| 247 | Winter Olympic Games - Lillehammer '94 (Europe).sms | Menu / selection | PAL | Export | 960 | Alternating | **PASS** |
| 248 | Wonder Boy (USA) (Rev-A).sms | Title screen | NTSC | Export | 480 | None | **PASS** |
| 249 | Wonder Boy III - The Dragon's Trap (USA).sms | Title screen | NTSC | Export | 480 | None | **PASS** |
| 250 | Wonder Boy in Monster Land (USA).sms | Title screen | NTSC | Export | 240 | None | **PASS** |
| 251 | Wonder Boy in Monster World (Europe).sms | Title screen | PAL | Export | 480 | None | **PASS** |
| 252 | Woody Pop (Japan).sms | Title screen | NTSC | Japan | 480 | None | **PASS** |
| 253 | World Class Leaderboard Golf (Europe).sms | Menu / selection | PAL | Export | 1200 | None | **PASS** |
| 254 | World Cup USA 94 (Europe).sms | Menu / selection | PAL | Export | 960 | Alternating | **PASS** |
| 255 | World Grand Prix (USA).sms | Title screen | NTSC | Export | 240 | None | **PASS** |
| 256 | X-Men - Mojo World (Brazil).sms | Title screen | NTSC | Export | 1200 | None | **PASS** |
| 257 | Xenon 2 - Megablast (Europe) (Rev-A).sms | Menu / selection | PAL | Export | 1200 | None | **PASS** |
| 258 | Ys - The Vanished Omens (USA).sms | Title screen | NTSC | Export | 960 | None | **PASS** |
| 259 | Zaxxon 3-D (USA).sms | Title screen | NTSC | Export | 480 | None | **PASS** |
| 260 | Zillion (USA) (Rev-A).sms | Title screen | NTSC | Export | 480 | None | **PASS** |
| 261 | Zillion II - The Tri Formation (USA).sms | Title screen | NTSC | Export | 480 | None | **PASS** |
| 262 | Zool - Ninja of the ''Nth'' Dimension (Europe).sms | Title screen | PAL | Export | 1200 | None | **PASS** |
