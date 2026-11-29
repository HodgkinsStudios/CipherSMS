#!/usr/bin/env bash
# Build ONLY the runnable GTK3/SDL2 emulator and its required shared core library.
# No regression binaries, developer tools, or compatibility scanners are produced.
set -euo pipefail
cd "$(dirname "$0")"
cmake -S . -B build-emulator -DCMAKE_BUILD_TYPE=Release \
  -DCIPHERSMS_BUILD_FRONTEND=ON \
  -DCIPHERSMS_REQUIRE_FRONTEND=ON \
  -DCIPHERSMS_BUILD_TESTS=OFF \
  -DCIPHERSMS_BUILD_TOOLS=OFF -DCIPHERSMS_BUILD_PORTABLE=OFF
cmake --build build-emulator --parallel "${CIPHERSMS_BUILD_JOBS:-2}" --target CipherSMS CipherSMS_Frontend
test -s build-emulator/libCipherSMS.so
test -x build-emulator/CipherSMS
printf 'Runnable emulator: %s/build-emulator/CipherSMS\n' "$PWD"
