#!/usr/bin/env bash
set -euo pipefail
if [[ $# != 2 ]]; then echo 'Usage: package_linux_prerelease.sh BUILD_DIR OUTPUT_DIR' >&2; exit 2; fi
root=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)
build=$(realpath "$1")
mkdir -p "$2"
out=$(realpath "$2")
stage=$(mktemp -d)
trap 'rm -rf -- "$stage"' EXIT
install -m 755 "$build/CipherSMS" "$build/CipherSMS_Portable" "$stage/"
install -m 644 "$build/libCipherSMS.so" "$root/LICENSE" "$root/NOTICE.md" "$stage/"
install -m 644 "$root/third_party/emu2413/LICENSE" "$stage/EMU2413_LICENSE"
cat > "$stage/README.txt" <<'TEXT'
CipherSMS 0.4.2 pre-release — Linux x86-64
Extract all files into the same directory. Run ./CipherSMS or ./CipherSMS_Portable --help.
Runtime: SDL2 (desktop), GTK3 (native file chooser), optional Cairo (fonts), X11 (portable display).
Ubuntu 22.04 packages: libsdl2-2.0-0 libgtk-3-0 libcairo2 libx11-6 zlib1g.
On newer Ubuntu, GTK3 may be named libgtk-3-0t64.
Default user data: ~/.local/share/HodgkinsStudios/CipherSMS/ (absolute XDG_DATA_HOME overrides the base).
Portable: --no-sram disables automatic SRAM; bare capture filenames use the data folders.
No commercial ROMs or BIOS files are included. See LICENSE and NOTICE.md.
TEXT
archive=CipherSMS_0.4.2_Linux_x86_64.zip
rm -f -- "$out/$archive"
(cd "$stage" && zip -q -X "$out/$archive" CipherSMS CipherSMS_Portable libCipherSMS.so LICENSE NOTICE.md EMU2413_LICENSE README.txt)
(cd "$out" && sha256sum "$archive" > SHA256SUMS.txt)
