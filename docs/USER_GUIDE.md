# CipherSMS v0.2 — User guide

CipherSMS is an experimental Sega Master System emulator for Ubuntu Linux. Desktop UI behavior described below comes from the current GTK3/SDL2 frontend source; the GUI has not yet been interactively acceptance-tested on this runner.

## Launching

From the repository root, after installing the [dependencies](BUILD_AND_VALIDATION.md):

```bash
./build_emulator.sh
./build-emulator/CipherSMS
```

The normal interface has **File** and **Config** menus above a resizable game display. Under **Config → FM audio hardware (resets system)**, select PSG-only, Japanese Master System YM2413 or Mark III FM Sound Unit. The GTK frontend does not expose PAL/NTSC or SMS1/SMS2 selection; use the portable frontend for games requiring a specific hardware profile.

## Loading media

- **File → Load Sega Master System ROM** — select a `.sms`, `.bin`, `.rom` or `.zip` file.
- A ZIP file must have **exactly one** ROM entry with one of those extensions; stored or Deflate compression is supported. Archives containing multiple ROM candidates, encrypted/ZIP64/split archives, and unsupported formats are rejected. Decoding is done in memory.
- **File → Load SMS BIOS** — optional BIOS selection for a legally obtained compatible SMS BIOS. The application validates and copies the selected BIOS to the per-user data directory, then reloads it on subsequent launches.
- **File → Reset** — reset the current machine.
- **File → Exit** — close the program.

No commercial ROMs or BIOS binaries are included. A ZIP containing a *collection* of games is not directly loadable; select an individual game ZIP instead.

## Default controls

| Input | Keyboard | Typical SDL2 gamepad mapping |
| --- | --- | --- |
| Up / Down / Left / Right | Arrow keys | D-pad |
| Button 1 | Z | A |
| Button 2 | X | B |
| Pause / Start | P | Start |

The code automatically chooses a compatible controller when one is connected, falling back to keyboard input when disconnected. This behavior is implemented in source but still needs an interactive hot-plug test on Ubuntu.

### Remapping

Go to **Config → Input**, select a keyboard or gamepad binding, and press the desired input. **Reset** restores defaults in the dialog; **Save** applies and persists bindings; **Return** applies current values without persisting them. `Escape` cancels key-capture mode. Emulation is paused while the dialog is active.

## Where data is stored

The application uses the Linux XDG config/data directories. With their defaults:

| Content | Default location |
| --- | --- |
| Input bindings | `~/.config/HodgkinsStudios/CipherSMS/input.ini` |
| Imported BIOS | `~/.local/share/HodgkinsStudios/CipherSMS/BIOS/sms_bios.bin` |
| Battery-backed SRAM | `~/.local/share/HodgkinsStudios/CipherSMS/saves/<rom-filename>.sav` |

SRAM filenames use the **selected ROM/ZIP filename**, so moving a game between raw ROM and ZIP or renaming its file may create a different SRAM path. Back up saved data before renaming media.

The library offers *portable save-state APIs (v15 writes, v1–v14 reads)* to integrators. The v0.2 GTK frontend does not expose save/load-state menu items. Do not confuse battery SRAM with emulator save states.

## Limits to be aware of

- Rendering and audio are still being refined for accuracy; some games or diagnostic tests may fail.
- ZIP64, split and encrypted ZIPs are not supported.
- The GUI source exists but has not yet passed interactive acceptance in this environment; joystick, audio-device, resize and game-loading behavior require hands-on verification.
- No Windows/macOS binary or portability claim is made by this release.

See [compatibility and validation](COMPATIBILITY.md) for evidence and outstanding work.

## Portable X11 and headless frontend

The buildable portable X11/headless frontend accepts `--sms1` for original 315-5124 hardware and `--sms2` for 315-5246 hardware (default). Example: `./build-portable-x11/CipherSMS_Portable --sms1 --pal game.sms`. Revision choice affects VDP sprite zoom, address decoding and available display heights; it does not automatically select PAL or NTSC. The original GTK frontend has not yet gained a hardware-model option.


Build the alternative frontend with `./build_portable.sh x11` (requires X11 development headers for windowed operation) or `./build_portable.sh headless`.

```bash
./build-portable-x11/CipherSMS_Portable --pal --audio /path/to/game.sms
./build-portable-headless/CipherSMS_Portable --headless --frames 600 --screenshot frame.ppm --wav audio.wav /path/to/game.sms
```

Use `--help` for current options. The portable frontend supports independent SMS1/SMS2, PAL/NTSC, region, mapper and FM configuration. The X11 defaults are arrows, Z/X, Enter for hardware Pause, F2 reset, F3 host pause and Esc exit. Live audio is optional and requires the SDL2 runtime on Linux. Use `--sram` to specify persistent battery RAM. The experimental VDP bus mode is opt-in; retain the default for normal use. The portable frontend is a separate command-line-driven application, not the GTK menu interface.
