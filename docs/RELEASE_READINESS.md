# CipherSMS v0.1 — Release readiness

**Document purpose:** distinguish *GitHub source preparation* from a fully verified binary or broadly compatible emulator release. No GitHub repository, tag or Release is created by the preparation package itself.

## Preparation completed

- [x] Public-facing README with the approved CipherSMS artwork at the top
- [x] C++17 source tree, CMake/Makefile/Code::Blocks projects and two build scripts preserved
- [x] Public build guide, user guide, API documentation and reviewed hardware accuracy audit
- [x] Diagnostic screenshots retained and correctly described as historical emulator captures
- [x] `CHANGELOG.md`, release notes, contribution guidance, notices and `.gitignore`
- [x] GitHub Actions CI configuration provided (remote execution not yet observed)
- [x] No user ROM/BIOS bytes or generated binaries in the repository source archive
- [x] Preserved `libCipherSMS.so`, public 37-symbol interface, v1 save-state format and ZIP loading
- [x] Fresh v0.1 Release 39/39, sanitizer 39/39 and Makefile test validation; no hardware implementation changes

## Blocking or owner-dependent checks before publication

- [ ] **License choice:** the owner must select and add a `LICENSE` file. Do not assume MIT/GPL/Apache or label this open-source without authorization.
- [ ] **Ubuntu GUI build:** install GTK3/SDL2 dev packages and run `./build_emulator.sh`; confirm both binary and library are produced.
- [ ] **Interactive smoke:** load a user-owned raw ROM and a single-ROM ZIP, verify menu/reset/BIOS persistence, keyboard and SDL controller hot-plug, audio, scaling and normal exit.
- [ ] **CI verification:** push to the intended GitHub repository and confirm the GitHub Actions workflow passes on the hosted runner.
- [ ] **Tag/version:** choose repository URL, v0.1 or v0.1.0 tag convention, and add the actual URL to README clone instructions.
- [ ] **Legal review:** check trademarks, artwork and third-party dependencies/attribution for the planned distribution.
- [ ] **Binary publishing (optional):** if publishing executable artifacts, build and test on the target distro and document runtime GTK3/SDL2/zlib dependencies and distribution policy.

## Accuracy and compatibility gates

A **source release** can disclose ongoing hardware limitations if documentation is accurate. It cannot legitimately claim universal compatibility, cycle-perfect Z80, dot-accurate VDP, analog PSG authenticity or a complete Master System implementation without independent hardware/ROM evidence. The 39 regression tests demonstrate only their tested conditions. Do not convert that number into an accuracy percentage.

## Evidence and terminology

- **Verified here:** tests actually run against this source snapshot, output captured and recorded in [validation results](VALIDATION_RESULTS.md).
- **Historical verification:** CP16/CP17 outcomes preserved as historical, not treated as new results.
- **Unverified:** GTK runtime, broader game compatibility and real-hardware timing.

A GitHub-ready **source tree** is assembled; user decisions and environment-specific checks remain before a public GitHub release is published.
