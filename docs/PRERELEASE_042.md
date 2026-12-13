## CipherSMS 0.4.2 — User-data storage consistency

This Linux x86-64 **pre-release** retains the modern v0.4.1 frontend and standardizes generated application files under `~/.local/share/HodgkinsStudios/CipherSMS/` by default.

- Desktop saves, state slots, screenshots, videos, TAS, cheats, BIOS and configuration use dedicated directories; no working-directory fallback.
- Portable ROM SRAM shares the desktop save identity. Bare output filenames use the app's Saves, Screenshots or Audio directory. Use `--no-sram` for stateless runs.
- Absolute XDG overrides and deliberately selected custom output paths remain available. Existing data is not moved or deleted. See the user guide for migration from older folders.
- The emulation core, C ABI and save formats are unchanged. Local Release regression: 73/73; desktop and portable storage smoke tests passed. The 262/262 verified ROM-entry result is inherited from the v0.4.1 replay, not a new v0.4.2 ROM sweep.

Extract the attached Linux archive and run `./CipherSMS`; `CipherSMS_Portable` is also included. See the package README and `SHA256SUMS.txt`. GitHub Actions must pass the regression and storage smoke tests before publishing. Physical controllers, actual audio/monitor output and low-powered systems still require user testing.
