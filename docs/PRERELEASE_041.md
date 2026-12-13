## CipherSMS 0.4.1 — Frontend modernization

This is a **pre-release** for Linux x86-64, focused on the SDL2 desktop UI. The emulation core and public ABI are unchanged from v0.4.0.

- Modern CipherNES-inspired menus, System/Light/Dark themes, optional Cairo typography and bitmap fallback.
- Seven-category preferences, direct SMS peripheral selection and hardware reset confirmation.
- Restyled input remapping, cheats, Game Genie tools, About and keyboard shortcuts.
- Existing settings, save states (v15), SRAM, BIOS, rewind, TAS and recording formats remain supported.
- Local release-candidate validation: 73/73 regression suites and 262/262 previously verified ROM entry RGB hashes reproduced (225,000 frames, zero CPU faults). This establishes tested entry compatibility, not full playthrough compatibility. The commercial ROM collection is not included in CI or distributed.

### Linux build

Extract the attached ZIP and run `./CipherSMS`. The portable frontend is included. See `README.txt` for runtime dependencies and `SHA256SUMS.txt` for archive verification. The GitHub Actions build must pass all 73 regression suites and the synthetic portable smoke test before publication.

### Pre-release limitations

Physical controllers, specialty peripherals, actual audio/monitor output and performance on lower-powered systems still require user testing. TAS replay and some optional-media/cheat UI paths have not been exhaustively verified. System appearance is sampled at launch.
