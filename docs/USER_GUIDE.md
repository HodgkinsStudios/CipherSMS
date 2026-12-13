# CipherSMS desktop — v0.4.1

Launch `./build_emulator.sh` then `./build-emulator/CipherSMS`, or pass a ROM path on the command line. The custom SDL2 desktop is adapted from CipherNES: modern system/light/dark themes, optional Cairo typography, panels, fullscreen switching and input capture. The native file/folder chooser uses the GTK3 runtime; no GTK3 headers are needed.

## Menus

| Menu | Functions |
| --- | --- |
| File | Open ROM, import optional BIOS, mount/eject card or expansion, quit |
| Emulation | Pause/resume, reset, save/load state, slots 1–5, 100/50/25% speed |
| View | Windowed, fullscreen, stretched fullscreen, status bar, screenshot |
| Settings | Preferences, controller configuration, port connection/peripheral selection, mute and PSG/FM channels |
| Tools | Video recording and output settings, TAS record/replay, cheat management and Game Genie encoder/decoder |
| Help | Keyboard shortcuts and About |

Open **Settings → Preferences** for General (appearance/status), Video, Audio, Input, Emulation, Recording and Advanced (hardware profiles, mappers and media). Scroll the right-hand list to see additional options. With a loaded game, hardware profile changes ask for confirmation. Press Ctrl+F1, use Left/Right to choose a root menu, Up/Down to choose an item and Enter to activate it or enter its submenu. Left exits a submenu; Esc closes the menu. Menus and panels suspend emulation without changing the user's pause toggle (hardware changes retain their original reset semantics).

ROM, BIOS, card, expansion, TAS and AVI output folder selection use the native GTK desktop chooser (desktop portal when available). The native chooser runs in a separate short-lived process; the emulator resumes only after that process closes. Cancel leaves the current selection unchanged. ROM drag-and-drop is supported. Use `.sms`, `.bin`, `.rom`, or a ZIP containing exactly one compatible ROM. Unsupported encryption, ZIP64, split archives and multiple ROM entries are rejected. BIOS persists under the data directory; no BIOS or ROM is bundled. Hardware configuration changes reset the machine. Automatic region is a filename heuristic: `(Europe)` selects PAL, `(Japan)` selects Japan I/O. Adjust manually when needed. SMS1/SMS2, Export/Japan, PSG/Japanese FM/Mark III FM unit and all eight mapper choices are independent settings.

## Controls

| Function | Default |
| --- | --- |
| Port 1 D-pad / buttons 1 and 2 | Arrow keys / Z and X |
| SMS Pause (NMI) | P |
| Port 2 D-pad / buttons 1 and 2 | W S A D / G H |
| Open ROM | Ctrl+O |
| Keyboard menu navigation | Ctrl+F1 |
| Fullscreen | Esc cycles windowed, aspect-preserving, stretched; F11 toggles |
| Save state / load state / next slot | F5 / F8 / F6 |
| Screenshot | F9 |
| Video recording start / stop | F10 / F12 |
| Rewind / fast forward | Hold R / T (150%) |

When a controller is connected it takes priority for gameplay on the assigned port. Keyboard host shortcuts remain active. Controller configuration shows separate key and pad binding cells, supports mapped buttons, axes, joystick buttons/hats, and device selection. Select a cell, press the desired control, and Save. Reset Defaults and Unassign modify the working bindings; Return discards unsaved changes. ESC cancels capture. Emulation pauses while menus or panels are active. Physical controller compatibility requires device testing.

## Save data and capture

The data root defaults to `~/.local/share/HodgkinsStudios/CipherSMS` (or `$XDG_DATA_HOME/HodgkinsStudios/CipherSMS`). `config/desktop.ini` stores settings and mappings. The optional `ui` record stores appearance and status-bar visibility; older configuration records are unchanged. `BIOS/sms_bios.bin` retains the imported BIOS. `Saves/`, `SaveState/`, `Screenshots/`, `Videos/`, `TAS/`, and `Cheats/` hold SRAM, state slots, PNG images, AVI video, input movies and cheat files. Names contain a sanitized ROM filename and CRC of the selected file; different ZIP/raw packaging may produce different names. Existing v0.2 lower-case `saves/` files are tried on load; the old GTK binding file is not automatically migrated. Back up older saves before changing versions. The state format remains v15; mounted media must match. For best results load states under the same host device/profile settings.

PNG and AVI capture raw emulated pixels, not the desktop menus. AVI uses uncompressed video and 44.1 kHz mono PCM at the hardware rate. Recording stops if the video height changes or the writer reaches its size/I/O limit. Use Tools → Video recording → Choose output folder to select an alternative AVI folder. Restore default output folder restores the default `Videos/` directory. PNG screenshots still use `Screenshots/`. The AVI folder selection persists across launches. Rewind is always enabled during supported SDL2 desktop gameplay; there is no toggle or command-line disable option. Hold R (or the remapped Rewind binding) to rewind and release to resume. Older configurations with rewind disabled are accepted, but that preference is ignored; other saved settings are retained. Rewind stores up to 600 compressed states within 64 MiB; the actual duration depends on content. It is unavailable with analog/optical peripherals or video recording. Slow/fast playback resamples audio rather than preserving pitch. TAS records digital pad masks and an initial checked state (CSMTAS1); use the same loaded media, standard pads, cheats off and all audio channels enabled. Recording/replay run at nominal speed, and state loading is disabled during TAS. Rewind can branch the recording timeline. No cross-emulator movie compatibility is claimed.

Game Genie accepts SMS/Game Gear-compatible 6- or 9-digit hexadecimal ROM codes, optionally with dashes; the encoder supports addresses 0000–BFFF and optional comparison bytes. PAR accepts 6/8 hexadecimal digits for CPU-bus RAM writes C000–FFF7, applied once per frame; no mapper-control writes. Enable cheats explicitly after adding codes. Codes can alter gameplay and invalidate ordinary accuracy comparisons. They are disabled on new ROM loads.

## Portable frontend

The older X11/headless frontend remains separate. Build with `./build_portable.sh x11` or `./build_portable.sh headless`; use `--help` to inspect its own flags. For compatibility limits and verification scope, see [Compatibility](COMPATIBILITY.md).
