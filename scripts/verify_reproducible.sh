#!/usr/bin/env bash
# Project LUMEN - check that the firmware build is reproducible.
#
# Builds the firmware twice from scratch in separate directories and compares
# the resulting images byte for byte. A difference means something
# non-deterministic has crept in - a timestamp, a path baked into the binary,
# an unordered link - and that the checksum we publish to the owner is not a
# meaningful identifier for the source.
#
# This takes a few minutes because it does two clean builds.

set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
# shellcheck source=scripts/lumen_env.sh
source "$SCRIPT_DIR/lumen_env.sh"

cd "$LUMEN_ROOT"

A="$LUMEN_ROOT/build/repro-a"
B="$LUMEN_ROOT/build/repro-b"
rm -rf "$A" "$B"

build_into() {
    local dir="$1"
    cmake -S "$LUMEN_ROOT" -B "$dir" -G Ninja \
        -DLUMEN_TARGET=firmware \
        -DCMAKE_BUILD_TYPE=Release \
        -DLUMEN_WERROR=ON \
        -DPICO_BOARD=lumen_rp2350_lcd_4 \
        -DPICO_PLATFORM=rp2350-arm-s > "$dir.configure.log" 2>&1
    cmake --build "$dir" > "$dir.build.log" 2>&1
}

printf '==> Build 1 of 2\n'
build_into "$A"
printf '==> Build 2 of 2\n'
build_into "$B"

ua="$A/firmware/lumen-m0.uf2"
ub="$B/firmware/lumen-m0.uf2"
ba="$A/firmware/lumen_m0_diagnostics.bin"
bb="$B/firmware/lumen_m0_diagnostics.bin"

printf '\n==> Comparing\n'
status=0

compare() {
    local label="$1" x="$2" y="$3"
    if [[ ! -f "$x" || ! -f "$y" ]]; then
        printf '  %-12s MISSING\n' "$label"
        status=1
        return
    fi
    local hx hy
    hx="$(sha256sum "$x" | cut -d' ' -f1)"
    hy="$(sha256sum "$y" | cut -d' ' -f1)"
    if [[ "$hx" == "$hy" ]]; then
        printf '  %-12s IDENTICAL  %s\n' "$label" "$hx"
    else
        printf '  %-12s DIFFERENT\n' "$label"
        printf '    build 1: %s\n' "$hx"
        printf '    build 2: %s\n' "$hy"
        status=1
    fi
}

compare "lumen-m0.uf2" "$ua" "$ub"
compare "firmware.bin" "$ba" "$bb"

printf '\n'
if [[ "$status" -ne 0 ]]; then
    cat <<'EOF'
RESULT: the build is NOT reproducible.

Usual causes, in order of likelihood:
  * a __DATE__ / __TIME__ or build-timestamp macro,
  * an absolute source path embedded in an assertion or log string,
  * link order that depends on filesystem enumeration order.

To find it:
  arm-none-eabi-objdump -s build/repro-a/firmware/lumen_m0_diagnostics.elf > a.txt
  arm-none-eabi-objdump -s build/repro-b/firmware/lumen_m0_diagnostics.elf > b.txt
  diff a.txt b.txt | head -40
EOF
    exit 1
fi

printf 'RESULT: byte-identical across two clean builds.\n'
printf 'The published SHA-256 therefore identifies the source, not the build run.\n\n'
