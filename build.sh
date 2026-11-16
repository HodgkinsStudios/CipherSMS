#!/usr/bin/env bash
# Build all available project targets, including optional test and diagnostic binaries,
# then run every registered regression test. Frontend builds when deps are installed.
set -euo pipefail
cd "$(dirname "$0")"
variant="${1:-release}"
case "$variant" in
  release)
    dir="build-full"; config=( -DCMAKE_BUILD_TYPE=Release ) ;;
  --sanitizers)
    dir="build-sanitized"
    config=( -DCMAKE_BUILD_TYPE=Debug
      -DCMAKE_C_FLAGS="-fsanitize=address,undefined -fno-omit-frame-pointer"
      -DCMAKE_CXX_FLAGS="-fsanitize=address,undefined -fno-omit-frame-pointer"
      -DCMAKE_EXE_LINKER_FLAGS="-fsanitize=address,undefined"
      -DCMAKE_SHARED_LINKER_FLAGS="-fsanitize=address,undefined" ) ;;
  *) echo "Usage: $0 [release|--sanitizers]" >&2; exit 2 ;;
esac
cmake -S . -B "$dir" "${config[@]}" \
  -DCIPHERSMS_BUILD_FRONTEND=ON \
  -DCIPHERSMS_BUILD_TESTS=ON \
  -DCIPHERSMS_BUILD_TOOLS=ON \
  -DCIPHERSMS_REQUIRE_FRONTEND=OFF
cmake --build "$dir" --parallel "${CIPHERSMS_BUILD_JOBS:-2}"
if [[ "$variant" == "--sanitizers" ]]; then
  ASAN_OPTIONS="${ASAN_OPTIONS:-detect_leaks=0}" \
  UBSAN_OPTIONS="${UBSAN_OPTIONS:-halt_on_error=1}" \
  ctest --test-dir "$dir" --output-on-failure --parallel "${CIPHERSMS_TEST_JOBS:-2}"
else
  ctest --test-dir "$dir" --output-on-failure --parallel "${CIPHERSMS_TEST_JOBS:-2}"
fi
printf 'Build and regression tests passed: %s\n' "$dir"
if [[ ! -x "$dir/CipherSMS" ]]; then
  printf 'Frontend not built: GTK3/SDL2 development packages missing. This is NOT a GUI verification.\n' >&2
fi
