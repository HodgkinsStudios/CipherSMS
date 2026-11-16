# Contributing to CipherSMS

Thank you for your interest in improving CipherSMS. The project is accuracy-oriented and uses C++17, CMake, and a GTK3/SDL2 Linux frontend. **A public software license has not yet been selected; do not assume general reuse rights.** Contribution acceptance and licensing terms should be confirmed with the project owner before submitting code.

## Development workflow

1. Review the [build guide](docs/BUILD_AND_VALIDATION.md) and the [accuracy audit](docs/SYSTEM_COMPLETENESS_ACCURACY_AUDIT.md).
2. Keep the shared core and GUI separate, preserve the public C ABI and v1 save-state compatibility unless breaking changes are explicitly approved.
3. Prefer one hardware subsystem per accuracy pass. Avoid per-game hacks or unsupported claims of cycle/dot accuracy.
4. Add synthetic tests for new behavior and, when possible, cite independent hardware evidence or permitted diagnostic ROM observations.
5. Run `./build.sh` and document test results. Where GUI behavior changes, build and interactively check `./build_emulator.sh` on Ubuntu.
6. In a pull request, describe the hardware issue, evidence, implementation approach, verification results and remaining uncertainties.

## Reporting issues

Include the CipherSMS version/source revision, operating system, build mode, specific ROM or test suite (without attaching copyrighted data), steps to reproduce, expected/actual behavior and relevant logs. Mark an outcome **unverified** rather than inventing a pass/fail if the diagnostic cannot be completed.

Do not upload proprietary ROMs, BIOS files, passwords or other private data to issues or pull requests. Include hashes of your own media when needed for reproducibility.
