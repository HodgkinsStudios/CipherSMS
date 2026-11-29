#!/usr/bin/env bash
# Build the dependency-light frontend, with optional X11 window.
set -euo pipefail
cd "$(dirname "$0")"
mode=${1:-x11}
case "$mode" in x11) x11=ON;; headless) x11=OFF;; *) echo 'Usage: ./build_portable.sh [x11|headless]' >&2; exit 2;; esac
cmake -S . -B "build-portable-$mode" -DCMAKE_BUILD_TYPE=Release -DCIPHERSMS_BUILD_FRONTEND=OFF -DCIPHERSMS_BUILD_TESTS=OFF -DCIPHERSMS_BUILD_TOOLS=OFF -DCIPHERSMS_BUILD_PORTABLE=ON -DCIPHERSMS_PORTABLE_X11="$x11"
cmake --build "build-portable-$mode" --parallel "${CIPHERSMS_BUILD_JOBS:-2}" --target CipherSMS_Portable
printf 'Runnable: %s/build-portable-%s/CipherSMS_Portable\n' "$PWD" "$mode"
