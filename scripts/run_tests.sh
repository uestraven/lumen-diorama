#!/usr/bin/env bash
# Project LUMEN - build and run the host-native tests.
#
#   scripts/run_tests.sh          warnings-as-errors build, then run
#   scripts/run_tests.sh --asan   also run under AddressSanitizer + UBSan
#   scripts/run_tests.sh --only-asan
#
# IMPORTANT: passing these tests says nothing about how the RP2350 behaves.
# They exercise the platform-independent engine only. See docs/milestones/M0.md.

set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
# shellcheck source=scripts/lumen_env.sh
source "$SCRIPT_DIR/lumen_env.sh"

run_plain=1
run_asan=0
case "${1:-}" in
    --asan) run_asan=1 ;;
    --only-asan) run_plain=0; run_asan=1 ;;
    "") ;;
    *) echo "usage: $0 [--asan|--only-asan]" >&2; exit 2 ;;
esac

cd "$LUMEN_ROOT"

if [[ "$run_plain" -eq 1 ]]; then
    printf '\n==> Configuring host build\n'
    cmake --preset host
    printf '\n==> Building\n'
    cmake --build --preset host
    printf '\n==> Running tests\n'
    "$LUMEN_BUILD_HOST/tests/lumen_tests"
fi

if [[ "$run_asan" -eq 1 ]]; then
    printf '\n==> Configuring sanitizer build\n'
    cmake --preset host-asan
    printf '\n==> Building\n'
    cmake --build --preset host-asan
    printf '\n==> Running tests under ASan + UBSan + LSan\n'
    # halt_on_error so the first fault fails the run rather than being buried.
    ASAN_OPTIONS="detect_leaks=1:halt_on_error=1:abort_on_error=1" \
    UBSAN_OPTIONS="print_stacktrace=1:halt_on_error=1" \
        "$LUMEN_BUILD_HOST_ASAN/tests/lumen_tests"
fi

printf '\n==> Host tests complete\n'
printf 'Reminder: these are host tests. They cannot establish anything about\n'
printf 'the RP2350, the ST7701S panel, the PIO timing or the real frame rate.\n'
