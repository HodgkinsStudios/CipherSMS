# Changelog

All notable developer-visible changes to CipherSMS are collected here. This is an experimental emulator; version tags do not promise complete hardware accuracy.

## [0.1.0] — source release candidate (2026-11-15)

### Present in v0.1
- Standalone `libCipherSMS.so` C++17 core with a public C ABI and separate GTK3/SDL2 desktop frontend.
- Z80, SMS cartridge/mappers, Mode 4 and selected legacy video paths, sprite handling, PSG output, SRAM and portable v1 save states in the core API.
- Single-ROM ZIP loading (stored or Deflate), with ROM candidate selection and CRC/size checks.
- Separate full-test and emulator-only build scripts, CMake/Makefile and Code::Blocks support.
- 39 internal CTest suites; recorded CP17 Release and ASan/UBSan runs passed all suites.

### Release preparation
- Removed old local checkpoint artifacts, streamlined technical documentation and retained representative diagnostic captures.
- Added GitHub-facing README, approved logo/icon assets, user and build guides, status and compatibility caveats, CI workflow and contribution documentation.
- Updated frontend window title to identify v0.1 rather than an earlier checkpoint.

### Known limitations
- GUI build and interactive operation have not been verified in the preparation environment.
- Timing-sensitive VDP/CPU/PSG behavior, legacy video modes and broad game compatibility remain under development.
- The frontend does not yet expose the core's portable save-state API as a menu function.
- A project license must be selected by the owner before public publishing.

For measured results, see [validation ledger](docs/VALIDATION_RESULTS.md); for hardware coverage, see [accuracy audit](docs/SYSTEM_COMPLETENESS_ACCURACY_AUDIT.md).
