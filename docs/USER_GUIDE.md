# CipherSMS v0.1 — User guide

CipherSMS is an experimental Sega Master System emulator for Ubuntu Linux. Desktop UI behavior described below comes from the current GTK3/SDL2 frontend source; the GUI has not yet been interactively acceptance-tested on this runner.

## Launching

From the repository root, after installing the [dependencies](BUILD_AND_VALIDATION.md):

```bash
./build_emulator.sh
./build-emulator/CipherSMS
```

The normal interface has **File** and **Config** menus above a resizable game display.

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

The library offers *portable v1 save-state APIs* to integrators. The v0.1 GTK frontend does not expose save/load-state menu items. Do not confuse battery SRAM with emulator save states.

## Limits to be aware of

- Rendering and audio are still being refined for accuracy; some games or diagnostic tests may fail.
- ZIP64, split and encrypted ZIPs are not supported.
- The GUI source exists but has not yet passed interactive acceptance in this environment; joystick, audio-device, resize and game-loading behavior require hands-on verification.
- No Windows/macOS binary or portability claim is made by this release.

See [accuracy audit](SYSTEM_COMPLETENESS_ACCURACY_AUDIT.md) and [validation results](VALIDATION_RESULTS.md) for evidence and outstanding work.
