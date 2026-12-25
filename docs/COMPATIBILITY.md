# CipherSMS — Game compatibility and historical evidence

[Documentation index](README.md) · [Project README](../README.md)

**Historical v0.4.2 storage-only validation:** All 73 local Release CTest suites passed; the core library is byte-identical to v0.4.1 in the same environment. The ROM evidence below is retained, not a new v0.4.2 sweep. See [storage verification](BUILD_AND_VALIDATION.md#v042-user-data-verification).

**Fresh v0.4.1 verification (2026-12-12 EST): 262/262 entries passed.** The 225,000-frame replay reproduced every previously reviewed RGB SHA-256 with zero CPU faults, using the same hardware profiles and input scripts. No new screenshots or new manual visual classifications were made. See [v0.4.1 replay CSV](COMPATIBILITY_041_REPLAY.csv) and [build validation](BUILD_AND_VALIDATION.md#v041-desktop-verification). The core binary and public ABI are unchanged.

**Historical v0.4 full ROM verification: 2026-12-02.** Source revision identified by the supplied GitHub ZIP archive: [61d958a](https://github.com/HodgkinsStudios/CipherSMS/commit/61d958a55450f4aebbe25d51ea9ae2ed9e2a8701). The fresh headless Release-core sweep covers every ROM image in the supplied *Cylum's Sega Master System ROM Collection (02-16-2021)*. The independent hardware diagnostics and performance measurements elsewhere on this page are inherited, not new measurements.

**v0.4.3 hardware baseline (CP009, December 14, 2026):** 262/262 startup RGB, initial PCM and measured RGB comparisons passed over 225,000 frames; zero CPU faults. [Replay CSV](COMPATIBILITY_043_REPLAY.csv) · [VDP results](validation/VDP_043.csv) · [Release validation](VALIDATION_043.md). This evidence is retained from the unchanged CP009 hardware implementation. Historical results are identified below.

## Scope

The documented collection contains 262 unique ROM images: 261 cartridges and one built-in-game BIOS. It is not exhaustive. Startup milestones do not establish full-game playability. See [hardware accuracy](ACCURACY.md) for diagnostic scope and references.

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

[Complete per-ROM compatibility table](#complete-rom-compatibility-table) · [Historical 2026-11-30 machine-readable results and SHA-256 evidence (CSV)](COMPATIBILITY.csv)

### Scope and methodology

- Recursively inspected the supplied collection's nested ZIP files and extracted all 262 .sms images; each had a unique SHA-256 and matched the exact historical visually reviewed inventory. No cartridge or built-in-game BIOS from that archive was excluded. The two text documents are not ROMs.
- Collection SHA-256: `1471e63de6a8be08ec9921bc88594c89b1e4012171e394274670551913e68f33`.
- Built the shared C++17 core in Release mode, with the desktop, portable frontend, regression targets and optional diagnostic executables disabled for this headless sweep. Used the public C ABI; the core and game data were not modified.
- Replayed each entry independently with its recorded SMS2, PAL/NTSC, Japan/Export and automatic mapper configuration. The Hang-On v3.4 image was mounted as BIOS rather than as a cartridge. 203 entries used no input; 59 used the generic alternating-button sequence (buttons 1 and 2, six-frame pulses at offsets 180 and 360, repeating every 360 frames).
- Executed from reset to each recorded reviewed entry frame, drained audio each frame, hashed the full framebuffer in memory using row-major RGB bytes. Every fresh hash exactly matched its previously visually reviewed reference, and every execution reached the selected frame without a reported CPU fault. No screenshots were saved, and no new manual visual classification was performed; this was an exact replay of the previously reviewed entry points.
- **PASS** means the exact previously reviewed visual entry was reproduced without a reported CPU fault. **FAIL** would indicate an execution failure or CPU fault; **REVIEW** would indicate a mismatching entry capture requiring further inspection. No nonblank-screen-only checks are counted as passes.
- The existing CSV preserves the historical 2026-11-30 evidence, including executed frames, RGB hashes, pixel-match flags, CPU-fault flags and entry statuses. The `rom_filename` column records the exact inner ZIP member filename. All 262 ROM SHA-256 values were independently recalculated on 2026-12-02 and are now included directly in the table below.
- This verifies entry compatibility for the supplied set, not exhaustive worldwide dumps, complete gameplay, every controller, audio fidelity, timing accuracy or physical hardware behavior. No ROM-specific core fixes were introduced. ROMs, BIOS files and screenshots are not distributed in this repository.

### Historical entry validation

The earlier visual classification used 329 execution trials (555,000 frames), extended captures and generic controller input as necessary; publisher logos and introductions alone did not qualify. Subsequent optimization and release replays preserved the exact reviewed entry pixels. The current sweep uses those recorded reference hashes to verify the same entry points on the CP009 hardware baseline for v0.4.3. Historical independent validation and hardware limitations follow below.

## Regression and accuracy baseline

| Validation | Result and scope |
| --- | --- |
| Release CTest | 82/82 suites in v0.4.3 candidate and CP009; 73/73 original v0.4.2 |
| Sanitizers | 82/82 local CP009 ASan/UBSan suites (C++ vptr excluded) |
| Independent CPU | 2,880 sampled SingleStepTests model-generated cases across 45 opcode forms; not exhaustive hardware traces |
| Exhaustive ALU / NMI | 2,097,152 mathematical ALU cases and 96 nested NMI/return cases pass |
| Independent VDP | 54/55 for each SMS1/SMS2 NTSC/PAL profile (216/220), offscreen-Y sprite collision outstanding |
| C ABI | 64 functions, retaining the original 37-symbol baseline; public ABI v1 |
| Save states | Format v15, reads v1–v14; actual older v14 snapshot restoration tested |
| FM | 50,000 matching native synthesis samples and 1,500 replay cases; 4 diagnostic configurations; 20 selected games with active FM |

## Performance

The core's nine-title single-core benchmark on a virtual AMD EPYC host improved from 743 to 803 unthrottled FPS (geometric mean, +8.1%). The portable X11 renderer's two paired paced tests reduced emulator-process CPU usage by approximately 74–75% (excludes X server CPU). On Xvfb with SDL dummy audio, 1,800 NTSC Sonic frames averaged 59.923 FPS; 1,500 PAL Terminator 2 frames averaged 49.701 FPS. No clock rebases, audio discards or CPU faults. Three NTSC late-work events recovered. WAV and final framebuffer matched headless execution exactly. No frame skipping was introduced. These are host-specific results; actual display, speakers, controller and slower hardware performance remain unverified.

## Hardware coverage and known limitations

- Z80 instruction and machine-cycle behavior, interrupt timing and undocumented state are implemented; pin-level WAIT/refresh and exhaustive external conformance remain incomplete.
- SMS1/SMS2 revisions, PAL/NTSC, Mode 4 and legacy modes are implemented. Exact fetch slots, offscreen-Y sprite collision and bus contention remain unresolved. The experimental VDP bus model is optional; immediate mode is the default.
- Sega, Codemasters, Korean, MSX, Nemesis, FourPak, Janggun and linear mapper profiles are implemented; some require manual selection. Rare boards and simultaneous media bus driving are not fully hardware verified.
- Optional banked BIOS, cartridge SRAM, card and expansion ROM routing are implemented. Only selected actual BIOS revisions were exercised; larger layouts also have synthetic tests.
- PSG and YM2413 FM synthesis are implemented; physical analog mixing, board-specific filters and chip timing remain unverified; optional AC-coupled desktop playback is experimental. Mark III FM-unit support is not a complete Mark III system profile.
- Joypads, Light Phaser, paddle, Sports Pad, SegaScope latch and Japanese rapid fire are represented; analog/optical timing and physical stereo presentation remain incomplete.
- California Games II boots in PAL; NTSC hardware behavior is still under review. DARC and Terminator 2 reach gameplay but VDP arbitration/raster fidelity remains under review. Super Space Invaders runs but revision-to-revision audio differences still need reference validation.
- The new SDL2 desktop was exercised on virtual X11 with dummy audio. Physical audio, controllers, display and full gameplay are not certified.

No single meaningful aggregate hardware-accuracy percentage can be derived from these tests.

## Desktop development verification (CP043)

The 262-entry pixel-exact replay passed after adding optional ROM patches and mixer controls, with zero CPU faults. All 71 Release suites passed, including host storage/cheat/rewind/TAS and optional core overlay checks. The CP044 frontend-only update passed all 72 Release suites and left the core binary byte-identical. CP045 passed all 73 Release suites with the native dialog lifecycle fix and retained the identical core binary. The inherited VDP and sanitizer results above are not fresh reruns of the external hardware diagnostics.

The CP042 comparison across 21 ROM/hardware configurations (7,560 frames per build) produced identical video and PCM hashes, serialized states, sample counts and fault flags with patches disabled and all channels enabled. Real X11 mouse/key automation verified two state slots, PNG capture, AVI (raw video and PCM at 44.1 kHz), keyboard remapping and persistence, hardware profile selection, TAS record/replay, display-mode switching and menu exit. A 900-frame NTSC run averaged 59.428 FPS and a 750-frame PAL run averaged 49.306 FPS with zero discarded audio bytes; each had one clock rebase. These results do not certify locked speed on physical hardware. Fullscreen presentation still requires verification on the target desktop environment. The two new regression suites are Release-tested; the complete new tree has not yet been sanitizer-tested.

## v0.4 release verification

The desktop-only rewind preference removal passed all 73 Release CTest suites. A separate Xvfb integration test with a synthetic loop ROM and legacy rewind-off configuration verified frame progression from 120 to 78 while holding rewind and to 114 after release, preserved the other checked settings, and confirmed the old disable flag is rejected. Core source, C ABI and serialized state format are unchanged. The latest 2026-12-02 headless ROM sweep is documented above. Physical hardware tests and new sanitizer runs were not repeated.

## Complete ROM compatibility table

Every row is an exact ROM filename from the supplied archive, ordered by the stable compatibility inventory ID. The SHA-256 column identifies the complete, unmodified extracted `.sms` file (not the outer ZIP, a screenshot, or a normalized ROM). A renamed file with the same SHA-256 is the same tested image. To check a file on Linux, run `sha256sum "game.sms"`; on Windows PowerShell, run `Get-FileHash -Algorithm SHA256 "game.sms"`. Entry frame counts are emulated frames since reset. **Export** identifies the non-Japanese region profile, not the ROM's marketing region. All rows use SMS2 and automatic mapper selection. **Alternating** indicates the generic input sequence described above.

| # | Exact ROM filename | ROM SHA-256 | Verified entry | Video | Region | Entry frame | Input | Status |
| ---: | --- | --- | --- | --- | --- | ---: | --- | --- |
| 1 | Action Fighter (USA) (Rev-A).sms | `fe687923698a9c96729ac25f404535dd9036e3951c60c032919c3977308e9a48` | Title screen | NTSC | Export | 480 | None | **PASS** |
| 2 | Addams Family, The (Europe).sms | `f6967779b78b91a4a5745f142aa5f49463f1d64ec15d6bea2e617323da60b90c` | Title screen | PAL | Export | 720 | None | **PASS** |
| 3 | Aerial Assault (USA).sms | `1b9dd558eafa8b0cd67d28b40abd47628d098785291a5f8a9aacf5c4f673e2f3` | Title screen | NTSC | Export | 480 | None | **PASS** |
| 4 | After Burner (USA).sms | `90740cfeb430b95b7460d67ed42260bf9f50a89b24e0ad3724d645c47ef783eb` | Title screen | NTSC | Export | 240 | None | **PASS** |
| 5 | Air Rescue (Europe).sms | `06ce7f3c78b6e2ab5693e46ff99f7a823d438ad30a1c02bb35930925568eae6d` | Gameplay | PAL | Export | 1920 | Alternating | **PASS** |
| 6 | Alex Kidd - High-Tech World (USA).sms | `16196c06ef309d09a931c39458742e6dc37c47849756e1a6b1e373418943abcb` | Title screen | NTSC | Export | 480 | None | **PASS** |
| 7 | Alex Kidd - The Lost Stars (USA).sms | `4f1cdeea47962ef5fb5cceeb40670e4975fb655cd11d618c2e153b0d24be3fff` | Title screen | NTSC | Export | 480 | None | **PASS** |
| 8 | Alex Kidd in Miracle World (USA) (Rev-A).sms | `6667e133818e36a214c81003e543f2c4c3ab5fa018ca313e3ac222a5a6e361c5` | Title screen | NTSC | Export | 480 | None | **PASS** |
| 9 | Alex Kidd in Miracle World 2 (Alex Kidd in Miracle World modification) (2.0).sms | `b98a1eccc50be0892b63d28dabe0f59daa471024302910e91674a49e06edbaeb` | Title screen | NTSC | Export | 480 | None | **PASS** |
| 10 | Alex Kidd in Shinobi World (USA).sms | `edf83509b8da0eab3c0ad82c86d36d5ada3c4830d218e2fd0a6b858359a67d33` | Gameplay | NTSC | Export | 1200 | Alternating | **PASS** |
| 11 | Alien 3 (Europe).sms | `01e1a84319d4c3c6462ffd79cc77733cfef62aca07cf6c111b5d3c4ed6a364e7` | Title screen | PAL | Export | 1200 | None | **PASS** |
| 12 | Alien Storm (Europe).sms | `6ce161836437106b3cef1e0e71e4045b97f4f2aeb851e9106a99751aba0abcc8` | Title screen | PAL | Export | 480 | None | **PASS** |
| 13 | Alien Syndrome (USA).sms | `836e15d88863bd02138dd68bcf635dc3129a88d0f829dac6d1b87ae864d447e9` | Title screen | NTSC | Export | 240 | None | **PASS** |
| 14 | Altered Beast (USA).sms | `2cdc32e0d63a429394b6219e24fb71f7611236c01fe38bcc45dbee9b83ce295d` | Title screen | NTSC | Export | 240 | None | **PASS** |
| 15 | Arcade Smash Hits (Europe).sms | `ace1bc59762b4272f29c21738f27f85ce48a30140e45b17c7edb469e3764ea0a` | Menu / selection | PAL | Export | 480 | None | **PASS** |
| 16 | Argos no Juujiken (Japan) (En) (1.0).sms | `e4282d45690a79d70105c7c74b9a4b24229fc84e9e6826e68451683cb0b84d2d` | Title screen | NTSC | Japan | 1200 | None | **PASS** |
| 17 | Assault City (USA).sms | `f92d56b05dc02eb3f3bef2f18b04639a53e01f513bf705ea8426718363afd0fb` | Title screen | NTSC | Export | 480 | Alternating | **PASS** |
| 18 | Asterix (Europe) (Rev-A).sms | `94ce5f10a2fb0add4740c0358087da540753ba6ac2a59b94ee5aad07ffeea914` | Gameplay | PAL | Export | 1920 | Alternating | **PASS** |
| 19 | Asterix and the Great Rescue (Europe).sms | `653240b82f8933290e3ee4be8464bfa6d1dcc1df6d6d07800d973e8c95798059` | Menu / selection | PAL | Export | 1440 | Alternating | **PASS** |
| 20 | Asterix and the Secret Mission (Europe).sms | `cd8feb01d666bb133ea35443104f026d9c818ad85cd1ea12577e27a937087762` | Title screen | PAL | Export | 960 | None | **PASS** |
| 21 | Astro Warrior (USA).sms | `0c0bea695c7376c10fb4f70d6ff8abfbb806c5ec62712c04d15280d57f99781b` | Title screen | NTSC | Export | 240 | None | **PASS** |
| 22 | Ayrton Senna's Super Monaco GP II (Europe).sms | `830ed08aeb01e042b01200d605419e1ec89364b6e2534dda8c04dfbc89aae383` | Title screen | PAL | Export | 480 | None | **PASS** |
| 23 | Aztec Adventure (USA).sms | `b3fd2d4d5bd30e7419080d1e4368cf4a47f9f892df188eb165435354f9e59531` | Title screen | NTSC | Export | 960 | None | **PASS** |
| 24 | Baku Baku Animal (Brazil).sms | `066c4719d6333432b2f1fe5bcffa52a59b2f215b17a281112bee7ed4af2eee0f` | Title screen | NTSC | Export | 1200 | None | **PASS** |
| 25 | Bank Panic (Europe).sms | `1f71d828b34afa62ffdd02a7adae69a2377bb4c3e2681172dc11f5bb9e955af5` | Title screen | PAL | Export | 240 | None | **PASS** |
| 26 | Batman Returns (Europe).sms | `1d1ef495ac2ebc6a387d749ca0941ab77563a28e06f204fd2a63e0e61d45e944` | Title screen | PAL | Export | 960 | None | **PASS** |
| 27 | Battle OutRun (Europe).sms | `478a931997ade2a6f487a181a9d527cecf4668b0129ae55f634347f5186a160d` | Title screen | PAL | Export | 480 | None | **PASS** |
| 28 | Battletoads in Battlemaniacs (Brazil).sms | `d5d4bdce3cdff017ec402c1d2512ebdc64d28438e006eaf766b8db89163c5852` | Menu / selection | NTSC | Export | 1920 | Alternating | **PASS** |
| 29 | Black Belt (USA).sms | `ee865e45a1dc570b40f9c245e3fb7f98e1f17889ae1c74f4d72bf359a57212eb` | Title screen | NTSC | Export | 480 | None | **PASS** |
| 30 | Blade Eagle 3-D (USA).sms | `ce73fc27f2e26507154c0a41e53a4c17e000f8e713e856f3109fbaa7e8dd32cb` | Title screen | NTSC | Export | 480 | None | **PASS** |
| 31 | Bomber Raid (USA).sms | `ea90ca2ba9a5db82f0ab920d70607246f06b45fa9790b600b5c51051b66209d5` | Title screen | NTSC | Export | 480 | None | **PASS** |
| 32 | Bonanza Bros. (Europe).sms | `38276196935326c1808d74a18416a1327f3a8c1eb0c8cfea3abbd10fd4f89d5e` | Title screen | PAL | Export | 480 | Alternating | **PASS** |
| 33 | Bruce Lee (USA) (Unl).sms | `95ce932b5f458f85e093bc094db225221da439b9369dca75c28fef099dbf2877` | Title screen | NTSC | Export | 480 | None | **PASS** |
| 34 | Bubble Bobble (Europe).sms | `310d5ef67a35d6af2b0f89f186f5d6df834904a09b4226207fbad1583ecc9a51` | Title screen | PAL | Export | 480 | None | **PASS** |
| 35 | Buggy Run (Europe).sms | `6b4c8ecdc646b739015bdca278b3fb2d08229cee85fb0581b5a8652cfc54aa61` | Title screen | PAL | Export | 480 | None | **PASS** |
| 36 | California Games (USA).sms | `586fe0e0bd11e5426b0d7999a77e0bc5cb21833a389b9ce41af8eac897da6340` | Title screen | NTSC | Export | 480 | None | **PASS** |
| 37 | California Games II (Europe).sms | `140c86d165f8759552078e22a91f0447c3abe62b44bea01b5f9e8c32007a35be` | Title screen | PAL | Export | 1200 | None | **PASS** |
| 38 | Captain Silver (USA).sms | `2bf77cd947a38c98f9676b166d31d4321c1ddbc309d5024b5b6be920e5008860` | Title screen | NTSC | Export | 480 | None | **PASS** |
| 39 | Castle of Illusion Starring Mickey Mouse (USA) (Rev-A).sms | `1ff8862cfff7f66bb4fdebea31eb84dc093315cf0271a166f218ac5b29d283d3` | Gameplay | NTSC | Export | 1920 | Alternating | **PASS** |
| 40 | Chase H.Q. (Europe).sms | `174f4a723e0ece21853d622ca0cd68f94000d8ef7c41f4e7d270944c85841cf5` | Title screen | PAL | Export | 480 | None | **PASS** |
| 41 | Cheese Cat-Astrophe Starring Speedy Gonzales (Europe).sms | `1fd1e93b88909b0827e98112ee6b72bc7a5ada80d1b9688f9e23165a1ab04d3d` | Title screen | PAL | Export | 1440 | Alternating | **PASS** |
| 42 | Choplifter (USA).sms | `f7983f2ea99660d2370e9e1cf21015dc590229d1bde5e4281b52b0799a00cca4` | Title screen | NTSC | Export | 240 | None | **PASS** |
| 43 | Chuck Rock (Europe).sms | `f03dc86ec568b08265a64d6158a8dc06c64052422841287ac0e288552bfb4021` | Title screen | PAL | Export | 720 | None | **PASS** |
| 44 | Chuck Rock II - Son of Chuck (Europe).sms | `0e5194c94171ee0c5fde08847249b0553fd581947bdef5c26f6d71eccc079efb` | Title screen | PAL | Export | 960 | None | **PASS** |
| 45 | Cloud Master (USA).sms | `bca9fb00047c72311d0ced2c667d17e2427d53546a3301ebc1808775d2abcee6` | Title screen | NTSC | Export | 480 | None | **PASS** |
| 46 | Columns (USA).sms | `4c0fc3e6cbaff5ae9e7bc1cef9af86d9cac4c039c60d7d03269bfcb0e9136727` | Title screen | NTSC | Export | 480 | None | **PASS** |
| 47 | Cool Spot (Europe).sms | `16e90e750d05bfabb9405df2247adcf0e66778396733a7c9cc25a3b789479b6d` | Gameplay | PAL | Export | 2640 | Alternating | **PASS** |
| 48 | Cosmic Spacehead (Europe).sms | `1377189c097116fd49f9298368fd3138a28fbe48a08ff7b097d9360ac891bb9b` | Title screen | PAL | Export | 720 | None | **PASS** |
| 49 | Cyber Shinobi, The (Europe).sms | `edb29432af461e1ae02eba9e27bf51bd7bbd0e39e9b4c01dac650ac8fce266c8` | Gameplay | PAL | Export | 1200 | Alternating | **PASS** |
| 50 | Cyborg Hunter (USA).sms | `62caa88da76d2ee5cbd6334254c46d8c6e150a0f56d2cbc1aea8bcc1adbc7d78` | Title screen | NTSC | Export | 1200 | None | **PASS** |
| 51 | DARC (USA) (Unl).sms | `2e9f69b75603a7263476889aa6de23feeea7cf3a7a3095e1d06d56d19ac9612d` | Menu / selection | NTSC | Export | 720 | None | **PASS** |
| 52 | Daffy Duck in Hollywood (Europe).sms | `3af003550ba2ca50d61258a5cf54641f48294932553d400788a31ed889105a04` | Gameplay | PAL | Export | 1920 | Alternating | **PASS** |
| 53 | Danan - The Jungle Fighter (Europe).sms | `6eba8f6923a0209c780080967f26610367b74a09769ce9fcf2f2261791da3951` | Gameplay | PAL | Export | 1200 | Alternating | **PASS** |
| 54 | Deep Duck Trouble Starring Donald Duck (Europe).sms | `32042fef0ac1f9a97da1c5622ed9df2ffadfc1b7f455c5dc3a281e088079e65d` | Gameplay | PAL | Export | 1920 | Alternating | **PASS** |
| 55 | Desert Speedtrap Starring Road Runner and Wile E. Coyote (Europe).sms | `eef6c62696aedc9c775d591a34c3393e2db23f369c69dfde6ed26e9f402fedf9` | Menu / selection | PAL | Export | 960 | Alternating | **PASS** |
| 56 | Desert Strike - Return to the Gulf (Europe).sms | `5465d58ebe359ea630bdb0f0454ef0fc3108d04eb941bfb32434429374926ad2` | Title screen | PAL | Export | 480 | None | **PASS** |
| 57 | Disney's Aladdin (Europe).sms | `68a05a87a8051e839e9e86259bcebf742c6e79547e79a80bb971dc473f9e0fc9` | Menu / selection | PAL | Export | 480 | Alternating | **PASS** |
| 58 | Disney's Ariel the Little Mermaid (Brazil).sms | `cfaf5af531c784313b864731cd48ab35fcfa98744f78fc58061da4d731268609` | Title screen | NTSC | Export | 480 | None | **PASS** |
| 59 | Disney's Bonkers Wax Up! (Brazil).sms | `f34b9445f1edcafb3622f8ad2fcc78e32b929880264956c147c8e7624c972d0b` | Title screen | NTSC | Export | 720 | None | **PASS** |
| 60 | Disney's The Jungle Book (Europe).sms | `04047aa0eb0999327fb2cbe46b7f8b3dd6f47b4ce73a07219d79654521f91df4` | Menu / selection | PAL | Export | 1200 | None | **PASS** |
| 61 | Double Dragon (USA).sms | `26290f94a597ad015da5b74e8d3649aa50b033c280c81fbfa460f947376b776a` | Title screen | NTSC | Export | 480 | None | **PASS** |
| 62 | Double Hawk (Europe).sms | `5c02e62bf46fff8d7d8d03a99f5646e566bf636f01ec7898ff384255a9e95590` | Menu / selection | PAL | Export | 1200 | Alternating | **PASS** |
| 63 | Dr. Robotnik's Mean Bean Machine (Europe).sms | `7d686c7a248a5baaaa32ea1d11076878497560abd77ab7d039771879e5084717` | Menu / selection | PAL | Export | 480 | Alternating | **PASS** |
| 64 | Dragon Crystal (Europe).sms | `37e780ae045ed9acdcfa796620c17996b3576ce9bd3447cef072b1178863e6b6` | Title screen | PAL | Export | 960 | None | **PASS** |
| 65 | Dynamite Duke (Europe).sms | `661423e13696c77a6caa3f63ec8ac21defb7517354a5a764c277d79dcd1ed602` | Title screen | PAL | Export | 240 | None | **PASS** |
| 66 | Dynamite Dux (Europe).sms | `dca692c031e5cc51c44d8bf27e3c488c649a227f0eb8900601fab9daff86afc7` | Title screen | PAL | Export | 480 | None | **PASS** |
| 67 | Dynamite Headdy (Brazil).sms | `866da1c6b5931900e97808e9239f31eebb2a1a2a69b276254a49d3acef0de962` | Title screen | NTSC | Export | 480 | None | **PASS** |
| 68 | ESWAT (USA) (Rev-A).sms | `03b91479edb1b542debdacc757a2837f060431f2f0349e3729597992794601e9` | Title screen | NTSC | Export | 480 | None | **PASS** |
| 69 | Earthworm Jim (Brazil).sms | `728017ef596ab4b1cd441820a8e788ec7999c482a2f7617a80288c496af8d5b9` | Title screen | NTSC | Export | 1200 | None | **PASS** |
| 70 | Ecco - The Tides of Time (Brazil).sms | `c941133bdab989bbd2313ec765e06a207e8c64911176023fff2b2463c5c61b30` | Title screen | NTSC | Export | 120 | None | **PASS** |
| 71 | Ecco the Dolphin (Europe).sms | `577a4e14b5a15f0d9f0c0140f5e8db5a7a06595570f3f4075229f0598c9a0869` | Title screen | PAL | Export | 480 | None | **PASS** |
| 72 | Enduro Racer (USA).sms | `e7c2955e5f1aea0cd5d97aed133e96fcc260e3dc5152bc3e12d93da28752d646` | Title screen | NTSC | Export | 480 | None | **PASS** |
| 73 | Excellent Dizzy Collection, The (Europe) (Beta).sms | `f9cfcad94d7fa8a863d7b9fbeda5ed02e29787f3b56bc6114aea900c2bb44831` | Menu / selection | PAL | Export | 480 | None | **PASS** |
| 74 | F1 (Europe).sms | `9e091da4e7f37fd7ac1f93607a5f04703350a46debf4004b598de98f301783a3` | Title screen | PAL | Export | 480 | None | **PASS** |
| 75 | Fantastic Dizzy (Europe).sms | `f0b9f293ec534f38e1028016e7e8bcb56a96591faa88d6e8ec5cab2bd5abfb3b` | Gameplay | PAL | Export | 1920 | Alternating | **PASS** |
| 76 | Fantasy Zone (USA) (Rev-A).sms | `d529aa91cc0e540c4e3afdf8d946c02cb80765d280286da0a4e2125e2c443311` | Title screen | NTSC | Export | 480 | None | **PASS** |
| 77 | Fantasy Zone - The Maze (USA).sms | `b51a350bfd5c5d8b5811b67c71f7c289eaeefa9469a18d7ae0d4c5858fa10e41` | Title screen | NTSC | Export | 480 | None | **PASS** |
| 78 | Fantasy Zone II - The Tears of Opa-Opa (USA).sms | `f32927dbf301897f9c5d4adddd18866bf53f1940bb544c2179b8356dac267d94` | Title screen | NTSC | Export | 480 | None | **PASS** |
| 79 | Final Bubble Bobble (Japan) (En) (1.0).sms | `480272c90ac31b61532a96f43b318e1b2365c03df310d02522e46df15ab0252e` | Title screen | NTSC | Japan | 480 | None | **PASS** |
| 80 | Fire & Forget II (Europe).sms | `aa5e07f30acaf77bf94ac009f2cc9fd5250bddb6983d23db6cf466ec576df0d7` | Title screen | PAL | Export | 480 | None | **PASS** |
| 81 | Flash, The (Europe).sms | `5755901cbaf2504a8536faf4d0b6eb2899cb1396ce17a76b125e63ef7e44ffe4` | Gameplay | PAL | Export | 1920 | Alternating | **PASS** |
| 82 | Flight of Pigarus (USA) (Unl) (1.11).sms | `4a323046cab3e83fd280ade7ad6569ccf8afddff26926647177965af4531fb14` | Menu / selection | NTSC | Export | 480 | None | **PASS** |
| 83 | Forgotten Worlds (Europe).sms | `57277bdf677037f917d6f09b5aeec18e782fd8717a27138b75c2ec570d1e6b9d` | Title screen | PAL | Export | 480 | None | **PASS** |
| 84 | G-LOC - Air Battle (Europe).sms | `7f13f71a99b2f84835daec9ee9ee328e29302804598f9152bcca02f82645eacd` | Title screen | PAL | Export | 480 | None | **PASS** |
| 85 | GP Rider (Europe).sms | `1a4ced33c57c286ade6bbd8a285fcb0bc7402280a9cccacf62992c1da07ea3fb` | Title screen | PAL | Export | 480 | None | **PASS** |
| 86 | Gain Ground (Europe).sms | `2a14b3e989e73efbf3a7ef9a530453528a08a1ce1e8716737f6ca90b2382fe3e` | Title screen | PAL | Export | 480 | None | **PASS** |
| 87 | Galactic Protector (Japan).sms | `2d16948696509309493d78c4cd7e9e8db407db593464e5a804155a1e12cf4067` | Title screen | NTSC | Japan | 480 | None | **PASS** |
| 88 | Galactic Revenge (USA) (Unl) (3.0).sms | `1ffd811ecd957cd5ac572db20e55a15e302d0bfb6c9e8f285f00cc0cdfad147c` | Menu / selection | NTSC | Export | 1200 | Alternating | **PASS** |
| 89 | Galaxy Force (USA).sms | `eced8be960638c11cb43e94c31145c720e37762e002bc32a85863cf3d9a3c760` | Title screen | NTSC | Export | 480 | None | **PASS** |
| 90 | Gangster Town (USA).sms | `8aa1d67465dc791d982dd203661b98bdd4267994afcabf6098dc06682084f485` | Title screen | NTSC | Export | 240 | None | **PASS** |
| 91 | Gauntlet (Europe).sms | `124fd4a5382dbf01567c6ff1b78a1db36996abbc900f0484197894a2ca7c9b28` | Menu / selection | PAL | Export | 1200 | None | **PASS** |
| 92 | Ghost House (USA).sms | `b5f3496cf6b81d7f691f9221a429a12a03465bba88f6be209d106d30b23d0120` | Title screen | NTSC | Export | 480 | None | **PASS** |
| 93 | Ghostbusters (USA).sms | `1fa94a8ba45284ba5098c8afd4eeadb712f2dba42973a59a19c1ca29925aba43` | Title screen | NTSC | Export | 480 | None | **PASS** |
| 94 | Ghouls 'n Ghosts (USA).sms | `d5730a00b6f54aa7a68d815db358f82aa4e8b45dd3bc8712b4f1de18658b8ffe` | Title screen | NTSC | Export | 240 | None | **PASS** |
| 95 | Global Defense (USA).sms | `bff3236bec8cc4660c480dac5e1e9844b1fa3b90b4705e53f8230fa02764caa2` | Title screen | NTSC | Export | 960 | None | **PASS** |
| 96 | Golden Axe (USA).sms | `3a2144c6d11a646141cefa5eccf3f73316de4185f4e7c2517844daef4c639333` | Title screen | NTSC | Export | 960 | None | **PASS** |
| 97 | Golden Axe Warrior (USA).sms | `164223b3c2e0e081f7908a6a6828b23f0e75934f215e98b1094958bb96ec51a4` | Menu / selection | NTSC | Export | 1200 | Alternating | **PASS** |
| 98 | Golfamania (Europe).sms | `932a7d945822091219532b78cd34d976bb67d74c0c08fd844e1b88cf831af32b` | Title screen | PAL | Export | 1200 | None | **PASS** |
| 99 | Golvellius - Valley of Doom (USA).sms | `44aa21976f45dc575c3f105faa9d3d5bf88147a75376c595a20b8a9a638b6731` | Title screen | NTSC | Export | 480 | None | **PASS** |
| 100 | Great Baseball (USA).sms | `50b09ec7b01262c5b4e43c4238585582c8bdd65a35e90bf1af71584cd8fe2c6e` | Title screen | NTSC | Export | 240 | None | **PASS** |
| 101 | Great Soccer (USA).sms | `5e48421736523148c910b9b347bea8a280cf4fcd8b2039ed0e79eae05c99067c` | Title screen | NTSC | Export | 480 | None | **PASS** |
| 102 | Hang-On (USA) (BIOS 3.4).sms | `1a73bc6e1a9973b98432774a1480b3ac1259027a97590d5e67d52745159abbbc` | BIOS title screen | NTSC | Export | 480 | None | **PASS** |
| 103 | Hokuto no Ken (Japan) (En) (1.0).sms | `fbda420f3e291c3951b3f3c977b9412e0d1ecb1592a07e199464d0f55f0fb971` | Title screen | NTSC | Japan | 480 | None | **PASS** |
| 104 | Hook (Europe) (Beta).sms | `b808228b7775b427d52c90ac098cd750baf80a9da6541f6cb5fe1b85a64a7157` | Gameplay | PAL | Export | 2640 | Alternating | **PASS** |
| 105 | Hoshi wo Sagashite... (Japan) (En) (1.0).sms | `f02a77d12bb201be364117f731afc573807cc8be1a48666b543203277912274f` | Menu / selection | NTSC | Japan | 480 | None | **PASS** |
| 106 | Incredible Hulk, The (Europe).sms | `375e811aef7c4e11f030f6cd559bb912a6d278f8ab42ed044282707e6f6ed455` | Gameplay | PAL | Export | 1920 | Alternating | **PASS** |
| 107 | Indiana Jones and the Last Crusade - The Action Game (Europe).sms | `6358bcc192353dee9a99e46bf41ef383c9a5f407dea0b01309fcd5ed5201ea2d` | Title screen | PAL | Export | 1200 | None | **PASS** |
| 108 | James ''Buster'' Douglas Knockout Boxing (USA).sms | `c32a4fb3f02cad579d1493a11ea42e7865e48a6cc5b9093af071688b2884f7ba` | Title screen | NTSC | Export | 480 | None | **PASS** |
| 109 | James Bond 007 - The Duel (Europe).sms | `d0f4ca1518f9be3fedf02b1e7fabe095794d68bfe41522a95d3cc950dbde27f8` | Title screen | PAL | Export | 960 | None | **PASS** |
| 110 | James Pond II - Codename RoboCod (Europe).sms | `89fb940a1e16b2afecbe1de34e5ebec8b7caf16873ebf448b1e81c1c7b820eee` | Title screen | PAL | Export | 720 | None | **PASS** |
| 111 | Joe Montana Football (USA).sms | `06929a9c89dcf2cb627aeb459883441bca9082fb654957cace7bbd959d02e0ef` | Title screen | NTSC | Export | 480 | None | **PASS** |
| 112 | Jurassic Park (Europe).sms | `ca5f5d33b0bcf7ee37262796cf3861bc2fddcc900c0af926ca8145c2edf16d52` | Title screen | PAL | Export | 480 | None | **PASS** |
| 113 | Kenseiden (USA).sms | `1d28f2a3742ab6d4745af05f73119dfbadd6691c595c553455c0736e8e0dfa41` | Title screen | NTSC | Export | 480 | None | **PASS** |
| 114 | King's Quest - Quest for the Crown (USA).sms | `303ae7188ee4940970d08210690ea072b2f908c902c95b095e7e41bcadbdc51b` | Menu / selection | NTSC | Export | 480 | None | **PASS** |
| 115 | Klax (Europe).sms | `adda2afbbfcadd5cc64bf069c60095ae095cdd3a092c056c991a1b6a594519ab` | Menu / selection | PAL | Export | 480 | Alternating | **PASS** |
| 116 | Kung Fu Kid (USA).sms | `9831c9562e3ca38833d4bbabb28cf5b625fc0b0ec0216b8d62e6d038cec707d0` | Title screen | NTSC | Export | 720 | None | **PASS** |
| 117 | Land of Illusion Starring Mickey Mouse (Europe).sms | `ed9b058a7672713c865d7f85dc1ae045807fdba76ed652e9a15030460f9af43f` | Title screen | PAL | Export | 5760 | None | **PASS** |
| 118 | Legend of Illusion Starring Mickey Mouse (Brazil).sms | `1beb0979ad791f145fd0722b4bd81d73e56f2a481494f3255cb06bbfc8d2c41b` | Title screen | NTSC | Export | 1200 | Alternating | **PASS** |
| 119 | Lemmings (Europe).sms | `0b7e8f3ecd357c8129a214ea9b5723c4191b9550a0e94b120f70954fd668ad0c` | Menu / selection | PAL | Export | 1200 | None | **PASS** |
| 120 | Lemmings 2 - The Tribes (Europe) (Beta).sms | `f41412a9a3a28d4f32ba54ffd695571856b70d2462378eea97717612dbf01a8c` | Menu / selection | PAL | Export | 1200 | Alternating | **PASS** |
| 121 | Line of Fire (Europe).sms | `58d15abf8001d1394341373fbe06c824e64dc9ff3dd20dcc59c9872939a3f8fd` | Gameplay | PAL | Export | 1200 | Alternating | **PASS** |
| 122 | Lion King, The (Europe).sms | `143c2df66aa363e0014bbebe2ddba3fee521f668494d999cb0e6a9c8b59250f2` | Menu / selection | PAL | Export | 1200 | None | **PASS** |
| 123 | Lord of the Sword (USA).sms | `6a9d4a337894059efc44c9be1c0c83f2836cdc7c2f92f5fd35377e4077458e57` | Title screen | NTSC | Export | 480 | None | **PASS** |
| 124 | Lucky Dime Caper Starring Donald Duck, The (Europe).sms | `609f1336cfef1fdc8f643625e7cef93d8cae15be3cf6dcac3df21417e8f10473` | Gameplay | PAL | Export | 1200 | Alternating | **PASS** |
| 125 | Marble Madness (Europe).sms | `16b9ce6aace97e9c14013690e671baf7ed28a3dfb10a975ba45c95d298abd742` | Title screen | PAL | Export | 480 | None | **PASS** |
| 126 | Master of Darkness (Europe).sms | `11b865beab9d885ed5495945242a3e2972e24163d22422c0cc49b635b31899cd` | Title screen | PAL | Export | 1200 | None | **PASS** |
| 127 | Masters of Combat (Europe).sms | `d97fe0568425f9dd8e7e5fe2892a8c436ef5b0d777f6e76717afb1b2f8fc7ada` | Title screen | PAL | Export | 720 | None | **PASS** |
| 128 | Maze Hunter 3-D (USA).sms | `fb025b111a4a0946b895b3c4904d631492775c815d4a14422500cc49c6848062` | Title screen | NTSC | Export | 480 | None | **PASS** |
| 129 | Megumi Rescue (Japan).sms | `d06ec2a0bb145f48695a07d4a6fe374e50ec3dff1a9287c5972b206b74e37c07` | Title screen | NTSC | Japan | 480 | None | **PASS** |
| 130 | Mercs (Europe).sms | `e5e4bf6c90999b20abedf04341a9d459eb755ef90f37b6490c3daa309f0fb4fb` | Title screen | PAL | Export | 240 | None | **PASS** |
| 131 | Michael Jackson's Moonwalker (USA).sms | `1b9c2fffeb533a086e078188e9747112b4320f7c9c5d5f1e98bd1ac7157ed3b6` | Title screen | NTSC | Export | 720 | None | **PASS** |
| 132 | Mickey's Ultimate Challenge (Brazil).sms | `9fedae62dc51e372849aa538d261e36db09df8af300bd1e60c23412d94d30987` | Menu / selection | NTSC | Export | 1200 | Alternating | **PASS** |
| 133 | Micro Machines (Europe).sms | `cfbc86deccdcd31b64f886b1c344cc017e39c665928820bdfa16ae65d281057a` | Title screen | PAL | Export | 480 | None | **PASS** |
| 134 | Miracle Warriors - Seal of the Dark Lord (USA).sms | `4b350644d70f6aa429e0feb62d3bfac4a16b438d7fae621eae2813d51ef9f1aa` | Menu / selection | NTSC | Export | 480 | None | **PASS** |
| 135 | Missile Defense 3-D (USA).sms | `aa6603336aad6296d98fae4c693ea2a01136c3581c052ae039dbdd0b7a5ac20e` | Title screen | NTSC | Export | 240 | None | **PASS** |
| 136 | Monopoly (USA).sms | `7d5bc6ad16ed9aa175452cf12ba4de5b51cee85982bd944a429cb3fbf19064c8` | Title screen | NTSC | Export | 480 | None | **PASS** |
| 137 | Montezuma's Revenge Featuring Panama Joe (USA).sms | `88119488556bb5ef721064e22bbb39aaa5b592afef676cce23ccd4e0afc9470f` | Title screen | NTSC | Export | 480 | None | **PASS** |
| 138 | Mortal Kombat (Europe).sms | `e1959459a7176b05e1aa2edc01bae4069c982901de781b4c246600c4084a3d2e` | Title screen | PAL | Export | 960 | None | **PASS** |
| 139 | Mortal Kombat 3 (Brazil).sms | `a03834a0107d9d13ff75efa751cf70872cc61c343fc908ecf305b2f8e0959716` | Title screen | NTSC | Export | 1200 | Alternating | **PASS** |
| 140 | Mortal Kombat II (Europe).sms | `ca8eb9142b42e55c8b8edb54a5aad0c4f62b98caede3c5e489e62d504f11073d` | Title screen | PAL | Export | 1200 | None | **PASS** |
| 141 | Ms. Pac-Man (Europe).sms | `eeb05419440751476c11c0e1c0d3b1e74734ff41b0e949c6f2fd34ce77f6647a` | Title screen | PAL | Export | 480 | None | **PASS** |
| 142 | My Hero (USA).sms | `4884bde83e1587f6d5f01750000ae879bebe7ebccc330ea1689d2d27b70c3436` | Title screen | NTSC | Export | 480 | None | **PASS** |
| 143 | NBA Jam (Europe) (Beta).sms | `a3b747c4f40d5e7418eabf51b226697989908d8f02f5b9d4d980f500452e0acc` | Menu / selection | PAL | Export | 2640 | Alternating | **PASS** |
| 144 | New Zealand Story, The (Europe).sms | `d1e9c377800133ae54cc262f9357481dbac52b20c3b771c546f897e93d4457e3` | Title screen | PAL | Export | 480 | None | **PASS** |
| 145 | Ninja Gaiden (Europe).sms | `0ada9ff26e9c89e5d1cc1b24e6a6872ca90b3a508fa01ddb6a4a2de10f7ab80a` | Title screen | PAL | Export | 7680 | None | **PASS** |
| 146 | Ninja, The (USA).sms | `56015cea41324003e2ed1b9f0fb35d6feb47d2461962df4cc89c5c5645eada85` | Gameplay | NTSC | Export | 1200 | Alternating | **PASS** |
| 147 | Olympic Gold - Barcelona '92 (Europe).sms | `b91042f46c03ba8c115e3e2045ecf02bd6a7da7631b4844b0999527f4b209903` | Menu / selection | PAL | Export | 960 | Alternating | **PASS** |
| 148 | Operation Wolf (Europe).sms | `9bd78846ab5a37494ab68fe49a1622df7e8dbf366bc0db68bdb064da0df6fc22` | Title screen | PAL | Export | 480 | None | **PASS** |
| 149 | OutRun (USA).sms | `069c130135d8b61393d89f26b233509d6f9de76b0fbac53087e698a7fda0ba88` | Gameplay | NTSC | Export | 480 | Alternating | **PASS** |
| 150 | OutRun 3-D (Europe).sms | `2f7da259301a0b878229f1ac04d8a0467f7f3da7f34000053260b0cf1975e8a6` | Gameplay | PAL | Export | 960 | Alternating | **PASS** |
| 151 | OutRun Europa (Europe).sms | `2e0da90a5c5d78d4ab6f732c45e62f5b133c7f73c79e953adc9f18bda3b55fe9` | Title screen | PAL | Export | 480 | None | **PASS** |
| 152 | Pac-Mania (Europe).sms | `4503b5ba3d200cdc4cd19d5905a66433b05c81d7e12bd407be036418c0f75d4a` | Title screen | PAL | Export | 720 | None | **PASS** |
| 153 | Paperboy (USA).sms | `684fa6059f1a17ac2b9d9255868d7c5eb2056c03c4c1061d477fd999bf5a145e` | Title screen | NTSC | Export | 240 | None | **PASS** |
| 154 | Penguin Land (USA).sms | `4e18938c4274266da1cdf352ef5b9b80b3050af662f283ec7c12bbd9bab65310` | Menu / selection | NTSC | Export | 480 | None | **PASS** |
| 155 | Phantasy Star (USA) (Rev-A).sms | `9e324e92bd833b45126861b6f1d2dcbb51251bdf3df6d563ab3a3ff784d8cf88` | Menu / selection | NTSC | Export | 480 | None | **PASS** |
| 156 | Phantasy Star - Retranslation (Phantasy Star modification) (1.02).sms | `b148a791734c618c732affdba9f1f30260a8d58ae02407a342da6486b907a51f` | Menu / selection | NTSC | Export | 480 | None | **PASS** |
| 157 | Pit Pot (Japan).sms | `be7c284c39c1e18e53f7a97d3950caf93550783cdddcdf9324f9b209353682b9` | Menu / selection | NTSC | Japan | 480 | None | **PASS** |
| 158 | Platform Explorer (USA) (Unl) (3.0).sms | `92ddd35e1ab6473bd7f97eb2551d9c0938802defb82130cd1c7bba6b8770e2ba` | Title screen | NTSC | Export | 480 | None | **PASS** |
| 159 | Populous (Europe).sms | `3193b630503c1bc811c20d770e681f961f8ff3440620aaa779cf5dcaf1ce71e8` | Title screen | PAL | Export | 480 | None | **PASS** |
| 160 | Poseidon Wars 3-D (USA).sms | `507d442b78c23e93d90ec029a8c16c36aa0e6960078d608d7aa7aced9e14b534` | Title screen | NTSC | Export | 480 | None | **PASS** |
| 161 | Positorb (USA) (Unl).sms | `003f092c380ea5ad17241ca806d12ecc90dc6b8e6f31ea6a0f2302c23e8f4795` | Title screen | NTSC | Export | 480 | None | **PASS** |
| 162 | Power Strike (USA).sms | `247fd3d9d16bbf293086567d55ad4d2dd4dff5fb839a3a2c85f59ad1124e73b1` | Title screen | NTSC | Export | 480 | None | **PASS** |
| 163 | Power Strike II (Europe).sms | `328c145c4f4ae53ff13d2debf4ce8d48711a6495bf734fdc5b98344a853adf7d` | Menu / selection | PAL | Export | 480 | Alternating | **PASS** |
| 164 | Predator 2 (Europe).sms | `0ab97ad6706e21e39c21417fb6efc6456d3171ad2e94d20718c6510abcaac272` | Title screen | PAL | Export | 960 | None | **PASS** |
| 165 | Prince of Persia (Europe).sms | `64b0598dfe53e6583d1f696c8b5fa2b381df6aa581dc1f58d908c169e20e59f2` | Title screen | PAL | Export | 480 | None | **PASS** |
| 166 | Prisonnier II (USA) (Unl).sms | `8572b26ebd7d3e4ce5cccb18464d20b6cce9d27469cbd82063c2d27c6e93b1e7` | Title screen | NTSC | Export | 480 | None | **PASS** |
| 167 | Pro Wrestling (USA).sms | `0ccfaecbed527bd9a28c01571f5ed4c43dc16d52a076f6418089c1737e2370ba` | Title screen | NTSC | Export | 480 | None | **PASS** |
| 168 | Psychic World (Europe).sms | `2e98a3068ef9f564057324de07da50e91bfd84f88f2e0b4c640c561f1782f438` | Gameplay | PAL | Export | 1200 | Alternating | **PASS** |
| 169 | Psycho Fox (USA).sms | `9bfef30584d177620b8c88a4182ad5578b6f196a0a543acb3476cf756f4a450a` | Title screen | NTSC | Export | 480 | None | **PASS** |
| 170 | Putt & Putter (Europe).sms | `a7979d3412e6a8b22a26078ce6b418c5999bc3ebefe5a4ba7353dcc707b2513a` | Title screen | PAL | Export | 480 | None | **PASS** |
| 171 | Quartet (USA).sms | `9f848633c19da7862c24a2dcf26e17abd67aa10d5a03294786698935b4f62951` | Title screen | NTSC | Export | 480 | None | **PASS** |
| 172 | Quest for the Shaven Yak Starring Ren & Stimpy (Brazil).sms | `9a95fe8b07eb25c94a22e2b21efaa753206c6ef093c3d27a0406b00eec45a7a1` | Title screen | NTSC | Export | 480 | None | **PASS** |
| 173 | R-Type (USA).sms | `8b9b80a16bc73457e93dd855d7398876bdb9b634387472ce1c0058906fc030d1` | Title screen | NTSC | Export | 480 | None | **PASS** |
| 174 | R.C. Grand Prix (USA).sms | `936cd05892fc7c855633939e2776e9b75712aa4eca1366a88d40f353e58daf1c` | Title screen | NTSC | Export | 480 | None | **PASS** |
| 175 | Rainbow Islands (Europe).sms | `3ca05749d952c8b1a6d772f08dc520cac7acd6a1e4698d163c6fc580af1b850f` | Title screen | PAL | Export | 480 | None | **PASS** |
| 176 | Rambo - First Blood Part II (USA).sms | `80e124c0177cb026db390d79e4d54259dc0ea7465cc6fb5c2cebc1f96f062b21` | Title screen | NTSC | Export | 480 | None | **PASS** |
| 177 | Rambo III (USA).sms | `10f53a81ed593f99715fbcdf2d7bf5cd563109c5f56f515d9751676e6405ec35` | Title screen | NTSC | Export | 720 | None | **PASS** |
| 178 | Rampage (USA).sms | `a286f5d6268236116da5bf94d771020d7c2f5b278ce777e1cb60d02a00d8010f` | Title screen | NTSC | Export | 480 | None | **PASS** |
| 179 | Rampart (Europe).sms | `59558b5da507c1fe9833d8fa2f5b79648e1999daa5263e651c2918d1819013b5` | Menu / selection | PAL | Export | 480 | None | **PASS** |
| 180 | Rastan (USA).sms | `7e310ada1a09ace30e9dd8f5738f095c0ec7821edc225221cbba130fb8cbadb3` | Title screen | NTSC | Export | 960 | None | **PASS** |
| 181 | Renegade (Europe).sms | `914ae3cf43a62437b0be3858f9e8879808a2a9c7ce3602aba3c542ffbe469fff` | Title screen | PAL | Export | 1200 | None | **PASS** |
| 182 | Rescue Mission (USA).sms | `89d51267f379ba697204ce329a9b476df32736d814e29f135d3a24b0d6651a9f` | Title screen | NTSC | Export | 240 | None | **PASS** |
| 183 | Road Rash (Europe).sms | `46d01d61fb8d4e039762a7088ebca27483a1a7b1b33b5907d42f0b624d86e301` | Gameplay | PAL | Export | 2640 | Alternating | **PASS** |
| 184 | RoboCop versus The Terminator (Europe).sms | `3c9f0fd40df6d27c05cf0f587566129fd37305919623a47f697993fb618ae9d0` | Gameplay | PAL | Export | 2640 | Alternating | **PASS** |
| 185 | Sagaia (Europe).sms | `6038714821cbd5cecc862527496463d9404e79ec814781655741863f66cadf99` | Title screen | PAL | Export | 240 | None | **PASS** |
| 186 | Satellite 7 (Japan).sms | `3e659f15fbcc6511dfeb2112762074a8441479bb33887d196eb343e124d14fe5` | Title screen | NTSC | Japan | 480 | None | **PASS** |
| 187 | Scramble Spirits (Europe).sms | `1a54d18344f5486babe81e246fd054ff7cfa9ef6db3b5f1bae739bd4803928ec` | Title screen | PAL | Export | 480 | None | **PASS** |
| 188 | Sega Chess (Europe).sms | `72faefe3fad4a662c62c27e76c4a15a8ff9c947a9848f89f4fa1bacbc59df8d8` | Gameplay | PAL | Export | 3600 | Alternating | **PASS** |
| 189 | Sensible Soccer - European Champions (Europe).sms | `85228395287d6bfe9f642e620ccf80de60aabc8e4e6d5cd92001d008895d1e92` | Menu / selection | PAL | Export | 3600 | Alternating | **PASS** |
| 190 | Shadow Dancer - The Secret of Shinobi (Europe).sms | `3b214981118a7c119796fffd80e6344423d79e488bfd77b6739a80c2f720df26` | Title screen | PAL | Export | 480 | None | **PASS** |
| 191 | Shadow of the Beast (Europe).sms | `5ad406bead72a2800b1949eb9705379a34db55a1a96f5b416587c8929282cf32` | Menu / selection | PAL | Export | 1920 | Alternating | **PASS** |
| 192 | Shanghai (USA).sms | `0cecc73789303bf14c92fae6ada1ee81154a07e2284c4e009600934889428ffc` | Title screen | NTSC | Export | 480 | None | **PASS** |
| 193 | Shinobi (USA) (Rev-A).sms | `dac4f1dcb41193cb42a96950444a87c5f2952ea66474c59a38c07b10ac411e47` | Title screen | NTSC | Export | 480 | None | **PASS** |
| 194 | Shooting Gallery (USA).sms | `56c02428e158a6791844c0e95c12befe73af127f64124d80137b8b349d3ac8c0` | Title screen | NTSC | Export | 480 | None | **PASS** |
| 195 | Silver Valley (USA) (Unl).sms | `9ff1ecfe8a387e50b6d18751350e66997ec9453dd6ffc9c06338755ecc49230c` | Menu / selection | NTSC | Export | 1200 | Alternating | **PASS** |
| 196 | Slap Shot (USA).sms | `cc3439edc2df00f633aa8b7c670d15d070b9e42c20a66c9c39d90fc575f6c85e` | Title screen | NTSC | Export | 720 | None | **PASS** |
| 197 | Smurfs, The (Europe).sms | `62c27d7c2d4d1ae2153e2d4d92ed899330c953a1aff6faac237161378f584b45` | Menu / selection | PAL | Export | 960 | Alternating | **PASS** |
| 198 | Snail Maze (USA).sms | `506427c6bae019098f01512c7e222e04f3c35b367509a7c66ec6a300eabcc43c` | Gameplay | NTSC | Export | 960 | None | **PASS** |
| 199 | Solomon no Kagi - Oujo Rihita no Namida (Japan) (En) (1.0).sms | `8b6278c2496d1d074bb5768b29e76bc37d3291268dab626b624ae7324068958b` | Title screen | NTSC | Japan | 480 | None | **PASS** |
| 200 | Sonic Blast (Brazil).sms | `71001852628379ffdddc2f911442ce7eb45353557e916898e72f2ac1ff50f855` | Title screen | NTSC | Export | 1200 | None | **PASS** |
| 201 | Sonic Chaos (Europe).sms | `eabc8db59746714262d2f91a921d054823484349099a9fcd04fd6e84a1fee607` | Title screen | PAL | Export | 1200 | None | **PASS** |
| 202 | Sonic Spinball (Europe).sms | `b2fd6f15790b785b58ddffc0954b579cb421ec6562219646f73e2b6973e910b0` | Menu / selection | PAL | Export | 480 | None | **PASS** |
| 203 | Sonic the Hedgehog (USA).sms | `6ad738965ece231427ee046b9905cfee470d5c01220afdd934da4673e4a2458b` | Title screen | NTSC | Export | 480 | None | **PASS** |
| 204 | Sonic the Hedgehog 2 (Europe) (Rev-A).sms | `b7bb3b55ca308ce0d235469f877d21f8188960aec5cd473349ab66cac089927d` | Gameplay | PAL | Export | 1200 | Alternating | **PASS** |
| 205 | Sonic the Hedgehog Frenzy (Sonic the Hedgehog 2 modification) (10-17-20).sms | `fb90a5f2a4bcd2fa25d5e5ffa4843168675af64b2f6ffba9738a5dba11112053` | Gameplay | NTSC | Export | 1200 | Alternating | **PASS** |
| 206 | Space Gun (Europe).sms | `c8c0e26af8c59a43c70cbabb3da00869d712ce3e6b2feedbeffac36d9ce42f60` | Title screen | PAL | Export | 480 | None | **PASS** |
| 207 | Space Harrier (USA).sms | `dcbd893e272e7e6917e401dd6a8bb1569d0918bbd0061a83fa2176415983e0e2` | Title screen | NTSC | Export | 960 | None | **PASS** |
| 208 | Space Harrier 3-D (USA).sms | `85a24e994a5b79fb2d75eee82ce6f66de0783dd872dae09c5a09012dfdccc96b` | Title screen | NTSC | Export | 480 | None | **PASS** |
| 209 | Special Criminal Investigation (Europe).sms | `d5c2e9681253ec4eeae87883fe6b38cc0dc8759a77622307b8112873ad6d6f78` | Title screen | PAL | Export | 480 | None | **PASS** |
| 210 | SpellCaster (USA).sms | `0d724c18d202063a9ec73689c0d42301d935a23474b0a703478afdb4fd594d21` | Title screen | NTSC | Export | 960 | None | **PASS** |
| 211 | Spider-Man vs. The Kingpin (USA).sms | `cbc3ccef0f16d33153239f2f6ce7bc96059b23383da06cd99f93b40316b8bfbe` | Title screen | NTSC | Export | 960 | None | **PASS** |
| 212 | Spy vs. Spy (USA).sms | `8d09029f8485d9e9e8ab575e41c24737eb25cad639a2f646ba3c2a092191b2b4` | Title screen | NTSC | Export | 480 | None | **PASS** |
| 213 | Star Wars (Europe).sms | `e6c625c1ad773eda0c4c07f27aa1f88ab462b73f32df3d5533021c90b854e10c` | Gameplay | PAL | Export | 2640 | Alternating | **PASS** |
| 214 | Street Fighter II' (Brazil).sms | `d459a09eb94752b91a86c46bb38ad5482f0d17c9886775bfb27c24593c356258` | Gameplay | NTSC | Export | 2640 | Alternating | **PASS** |
| 215 | Streets of Rage (Europe).sms | `ba7f52cafa8dc24b8b05f3ff2a445d6b1a6ecef81af1a3ed2cd3e0f3398a14d1` | Menu / selection | PAL | Export | 1200 | Alternating | **PASS** |
| 216 | Streets of Rage 2 (Europe).sms | `055947d304695242ded75c49df02d94d22d738f2196273cad495ad37f2f0cdc3` | Title screen | PAL | Export | 480 | Alternating | **PASS** |
| 217 | Strider (USA).sms | `300617f52af88db696e91eae551e145e2ae5eab8ad3eb06bd5ee2292d2578b6c` | Title screen | NTSC | Export | 960 | None | **PASS** |
| 218 | Strider II (Europe).sms | `3030c87c4120aeaf063950e120657cd9d4f06e9998e6577228128fd6e3fc694f` | Title screen | PAL | Export | 480 | None | **PASS** |
| 219 | Submarine Attack (Europe).sms | `116b416becd6ae175fd6f9970e5b322248fb86d458454c55ccb9263f27a38b6a` | Title screen | PAL | Export | 480 | None | **PASS** |
| 220 | Super Monaco GP (USA).sms | `c4fb0b4689726bc712c050c4fb13fc56891bbb38e55edc2cf6b2e7773035860a` | Title screen | NTSC | Export | 480 | None | **PASS** |
| 221 | Super Off Road (Europe).sms | `85a13e5c7f290306c3b20013379ca4e354d567fa3a3d36b6e79ee0658ecc91af` | Title screen | PAL | Export | 720 | None | **PASS** |
| 222 | Super Space Invaders (Europe).sms | `3aebda33a5314200a9ac751a9877173c26212d3d8101dabbf5263cb2196f7300` | Gameplay | PAL | Export | 2640 | Alternating | **PASS** |
| 223 | Super Tennis (USA).sms | `5fb097b508a482c29f12c2203a0a98a0dd7ce9873e7ef12fb7e0aeea250a99e2` | Title screen | NTSC | Export | 240 | None | **PASS** |
| 224 | T2 - The Arcade Game (Europe).sms | `0d2197ccd78dc02e8cba9c7e3eccb4e8feb7881a726c74447c98f16e1facef54` | Gameplay | PAL | Export | 2640 | Alternating | **PASS** |
| 225 | Taz-Mania (Europe).sms | `5d9c79d4d6c2bb4e7cccb8ac4719c7181d0d230e2c280bf36445856fbf89dfbf` | Title screen | PAL | Export | 1200 | None | **PASS** |
| 226 | Tecmo World Cup '93 (Europe).sms | `e529d830aaedff30a586b29d9ade0b46b0ddb3ed2d810066a601491d5af17124` | Title screen | PAL | Export | 1200 | None | **PASS** |
| 227 | Teddy Boy (USA).sms | `dc0525958743bb2e725df0413297bcc6b1b4b744e47f397eb88037aa5157b3aa` | Title screen | NTSC | Export | 480 | None | **PASS** |
| 228 | Terminator 2 - Judgment Day (Europe).sms | `e778167b07d5c39182d3db5570b2d3a420c8dc147edd89d4bab8c99b3902206c` | Gameplay | PAL | Export | 2640 | Alternating | **PASS** |
| 229 | Terminator, The (Europe).sms | `740bf7985e7266f01e8803b0bf61c88d01a673839744eafb3f8148d52976fb2a` | Title screen | PAL | Export | 480 | Alternating | **PASS** |
| 230 | Thunder Blade (USA).sms | `dd69a92212eb6dfdc6a639a862c97055276e31fc1bc4c41171051aa48fc6cff9` | Title screen | NTSC | Export | 480 | None | **PASS** |
| 231 | Time Soldiers (USA).sms | `f5181d3908c91669d2832437b1deb3836e12a3519597b77dcd7a8eb8d97c6182` | Title screen | NTSC | Export | 480 | None | **PASS** |
| 232 | Tom and Jerry - The Movie (Europe).sms | `581e78a2972b7009dc27381e8dbd9e4c0c76e63981e85e16941111a1e41d0116` | Title screen | PAL | Export | 480 | None | **PASS** |
| 233 | TransBot (USA).sms | `3bba00eb4d471c9edc694516f65102300666ca54bd2f2362184df0058583b7ca` | Title screen | NTSC | Export | 480 | None | **PASS** |
| 234 | Ultima IV - Quest of the Avatar (Europe).sms | `e8cf8d835cfb38a2fb83cf1de631fa72f9cca110f1f189a866cf7e1261ba0115` | Title screen | PAL | Export | 960 | None | **PASS** |
| 235 | Ultimate Soccer (Europe).sms | `b2e687cb80555294e022f5cfe2f37406bb5312365958c2d7e13c2f21d5692b4f` | Menu / selection | PAL | Export | 960 | Alternating | **PASS** |
| 236 | Vigilante (USA).sms | `fab0aa155212ff4183d85d28b2a8ede3acf6b178fdd84fd2119b21016af62466` | Title screen | NTSC | Export | 480 | None | **PASS** |
| 237 | Virtua Fighter Animation (Brazil).sms | `c074150921aecf5fff8c9dbf71bca6c0300fe9fd47a67bf1243d76ca4ce4363c` | Title screen | NTSC | Export | 1200 | None | **PASS** |
| 238 | Voyage - A Sorceress' Vacation (Alex Kidd in Miracle World modification) (1.02 Build 693).sms | `3bbc80ea3defb9aeed67c17e2a0ac7274026e833c43c61e0bc3536a3e2d076c3` | Title screen | NTSC | Export | 960 | None | **PASS** |
| 239 | WWF WrestleMania Steel Cage Challenge (Europe).sms | `17997df88516f86d9626f70301f2104f11b9e389e2131db510a3df47be11d6b1` | Menu / selection | PAL | Export | 1200 | Alternating | **PASS** |
| 240 | Waimanu - Scary Monsters Saga (USA) (Unl).sms | `64b625209423ba1e81c1989c3ebd34d4483d0ecdd5bba8402c5900110142d0d0` | Title screen | NTSC | Export | 480 | None | **PASS** |
| 241 | Wanted (USA).sms | `5fefba244c6ad6aa9f753aba31610b2183230492f4ec7814c403681afe3ade84` | Title screen | NTSC | Export | 480 | None | **PASS** |
| 242 | Weka Invaders (USA) (Unl).sms | `49030dd3b969178c2bcdb6351f8b455a57ffcc41920d837c47a8b4b98f0a1e65` | Menu / selection | NTSC | Export | 480 | None | **PASS** |
| 243 | Where in the World Is Carmen Sandiego (USA).sms | `a7c7ddd36bb66eed790c01e42f30acf788809a8d37e041f845f81e0987db38ac` | Title screen | NTSC | Export | 1200 | None | **PASS** |
| 244 | Wimbledon (Europe).sms | `7b661bdb6561cc9c79844e95549ddf8d469a699e983638650d64836e1afc9b73` | Title screen | PAL | Export | 480 | None | **PASS** |
| 245 | Wimbledon II (Europe).sms | `2e9dbf5e0c6b4edfc8e25eee6cb4608c85a2a428e0663ea825b97ada3fa748a5` | Title screen | PAL | Export | 480 | None | **PASS** |
| 246 | Wing Warriors (USA) (Unl).sms | `a2c2f543954532726af678ffd1f8d0ff9f4676338c4d9c7f1f09ca5ab3970520` | Menu / selection | NTSC | Export | 480 | None | **PASS** |
| 247 | Winter Olympic Games - Lillehammer '94 (Europe).sms | `a5cae978782f9c01b877f45888976bd58458acb905dd9e2f0ac5a8faa2b8c364` | Menu / selection | PAL | Export | 960 | Alternating | **PASS** |
| 248 | Wonder Boy (USA) (Rev-A).sms | `a13fa8164a0ab2d549d9a9bb3f998907c3f64b42eab9f4fae3d666abab510fdd` | Title screen | NTSC | Export | 480 | None | **PASS** |
| 249 | Wonder Boy III - The Dragon's Trap (USA).sms | `f2db2cbdaaedb3275fc6d334dc36514cbad969a5be62f63b93e14e7dbb7d9897` | Title screen | NTSC | Export | 480 | None | **PASS** |
| 250 | Wonder Boy in Monster Land (USA).sms | `425f24e06d0cacbaec17963bd145ee4e168ce89d972c7fd76e3cc36366d06c80` | Title screen | NTSC | Export | 240 | None | **PASS** |
| 251 | Wonder Boy in Monster World (Europe).sms | `3fd837cf02a45b3075c5dd2efb19389aeaaf5c1029f5d144d9809a8158ff11f4` | Title screen | PAL | Export | 480 | None | **PASS** |
| 252 | Woody Pop (Japan).sms | `5cde2716a76d16ee8b693dfe8f08da45d6f76faa945f87657fea9c5cfa64ae34` | Title screen | NTSC | Japan | 480 | None | **PASS** |
| 253 | World Class Leaderboard Golf (Europe).sms | `723b72e4cc7b6480bb055e782cc04c7997ccbb7ffacd2e8ed3637fdb5167087c` | Menu / selection | PAL | Export | 1200 | None | **PASS** |
| 254 | World Cup USA 94 (Europe).sms | `e92e47186cec5c419cc80107413b20bedf108bcc234a0a72515fe71be6886641` | Menu / selection | PAL | Export | 960 | Alternating | **PASS** |
| 255 | World Grand Prix (USA).sms | `d7a8e6a874c227f9c60e259f2c8c4371d1c01734a6420329ce0ec5b0f33685b4` | Title screen | NTSC | Export | 240 | None | **PASS** |
| 256 | X-Men - Mojo World (Brazil).sms | `ba54abcb1d2715b75c78ff7ab6e5b16819e2f31228a0af16b62241e250f62fce` | Title screen | NTSC | Export | 1200 | None | **PASS** |
| 257 | Xenon 2 - Megablast (Europe) (Rev-A).sms | `59f4878cf9f075ce7c1d13b29f22061e1d978a66344d889a29de70e5a9b2b6cc` | Menu / selection | PAL | Export | 1200 | None | **PASS** |
| 258 | Ys - The Vanished Omens (USA).sms | `02e9404e81bddd4ca21fef2b2711dfe562c3bd7b230bf042df3142362e29a6a9` | Title screen | NTSC | Export | 960 | None | **PASS** |
| 259 | Zaxxon 3-D (USA).sms | `4603df4c3b8ffb69f8cfa5555f1227ef2ca81863aa8cf48f7a899dfc26a87dac` | Title screen | NTSC | Export | 480 | None | **PASS** |
| 260 | Zillion (USA) (Rev-A).sms | `0e5509bea165457643e3ec7a8e5582e1daf36516a0e9cb467b2520c32d259200` | Title screen | NTSC | Export | 480 | None | **PASS** |
| 261 | Zillion II - The Tri Formation (USA).sms | `de988cb6535081ff2d3bb7446ae6eb2689ea0b9aefeb13acebe1f6e01e572a45` | Title screen | NTSC | Export | 480 | None | **PASS** |
| 262 | Zool - Ninja of the ''Nth'' Dimension (Europe).sms | `115787cc5f7352d70ad4c4b98c084156f7dc768045bc914b75c005af17b66989` | Title screen | PAL | Export | 1200 | None | **PASS** |
