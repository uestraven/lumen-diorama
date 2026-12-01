#!/usr/bin/env bash
# Project LUMEN - verify every build dependency and report its exact version.
#
# Prints a table and exits non-zero if anything required is missing or too old.
# Run this before reporting a build problem; it is also the fastest way to see
# what a given build was actually produced with.

set -uo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
# shellcheck source=scripts/lumen_env.sh
source "$SCRIPT_DIR/lumen_env.sh"

fail=0
warn=0

row() { printf '  %-22s %-10s %s\n' "$1" "$2" "$3"; }

check_required() {
    local name="$1" version="$2" detail="$3"
    if [[ -z "$version" ]]; then
        row "$name" "MISSING" "$detail"
        fail=$((fail + 1))
    else
        row "$name" "OK" "$version"
    fi
}

printf '\nLUMEN dependency check\n'
printf '======================\n\n'
printf 'Host\n'
row "os" "" "$(uname -s) $(uname -r)"
row "arch" "" "$(uname -m)"
if [[ -r /etc/os-release ]]; then
    row "distribution" "" "$(. /etc/os-release && echo "$PRETTY_NAME")"
fi
glibc="$(ldd --version 2>/dev/null | head -1 | grep -oE '[0-9]+\.[0-9]+$' || true)"
row "glibc" "" "${glibc:-unknown}"

printf '\nRequired tools\n'

# git
v="$(git --version 2>/dev/null | awk '{print $3}')"
check_required git "$v" "install git"

# cmake
v="$(cmake --version 2>/dev/null | head -1 | awk '{print $3}')"
if [[ -z "$v" ]]; then
    row cmake MISSING "install cmake >= $LUMEN_MIN_CMAKE"
    fail=$((fail + 1))
elif ! lumen_version_ge "$v" "$LUMEN_MIN_CMAKE"; then
    row cmake "TOO OLD" "$v (need >= $LUMEN_MIN_CMAKE)"
    fail=$((fail + 1))
else
    row cmake OK "$v  ($(command -v cmake))"
fi

# ninja
v="$(ninja --version 2>/dev/null)"
check_required ninja "$v" "install ninja-build"

# python3
v="$(python3 --version 2>/dev/null | awk '{print $2}')"
if [[ -z "$v" ]]; then
    row python3 MISSING "install python3 >= $LUMEN_MIN_PYTHON"
    fail=$((fail + 1))
elif ! lumen_version_ge "$v" "$LUMEN_MIN_PYTHON"; then
    row python3 "TOO OLD" "$v (need >= $LUMEN_MIN_PYTHON)"
    fail=$((fail + 1))
else
    row python3 OK "$v"
fi

printf '\nHost C++ compiler (for the native tests)\n'
hostcxx="${CXX:-c++}"
v="$("$hostcxx" --version 2>/dev/null | head -1)"
if [[ -z "$v" ]]; then
    row "$hostcxx" MISSING "no host C++ compiler"
    fail=$((fail + 1))
else
    row "$hostcxx" OK "$v"
    # The engine needs real C++17. GCC 7 claims -std=c++17 but is incomplete.
    if ! echo 'int main(){ if constexpr(true) return 0; return 1; }' | \
         "$hostcxx" -std=c++17 -x c++ - -o /dev/null 2>/dev/null; then
        row "c++17 support" "FAIL" "$hostcxx cannot compile C++17"
        fail=$((fail + 1))
    else
        row "c++17 support" OK "verified by compiling a test snippet"
    fi
fi

printf '\nCross toolchain (for the firmware)\n'
armgcc="$PICO_TOOLCHAIN_PATH/bin/arm-none-eabi-gcc"
if [[ ! -x "$armgcc" ]]; then
    row "arm-none-eabi-gcc" MISSING "run scripts/setup_toolchain.sh"
    fail=$((fail + 1))
else
    row "arm-none-eabi-gcc" OK "$("$armgcc" --version | head -1)"
    # The driver can run while the binutils it execs cannot; test the linker
    # too, because that is the failure mode on an old glibc.
    if "$PICO_TOOLCHAIN_PATH/bin/arm-none-eabi-ld" --version >/dev/null 2>&1; then
        row "arm-none-eabi-ld" OK "$("$PICO_TOOLCHAIN_PATH/bin/arm-none-eabi-ld" --version | head -1)"
    else
        row "arm-none-eabi-ld" FAIL "will not run on this host (see setup_toolchain.sh)"
        fail=$((fail + 1))
    fi
    # And prove a Cortex-M33 compile and link actually works.
    tmp="$(mktemp -d)"
    printf 'int main(void){return 0;}\n' > "$tmp/t.c"
    if "$armgcc" -mcpu=cortex-m33 -mthumb -march=armv8-m.main+fp+dsp -mcmse \
        -mfloat-abi=softfp -nostdlib -o "$tmp/t.elf" "$tmp/t.c" 2>/dev/null; then
        row "cortex-m33 link" OK "test program linked"
    else
        row "cortex-m33 link" FAIL "cannot link for Cortex-M33"
        fail=$((fail + 1))
    fi
    # newlib is needed for printf and the heap; brew's arm-none-eabi-gcc ships
    # without it, which is a trap worth checking for explicitly.
    if "$armgcc" -print-file-name=libc.a 2>/dev/null | grep -q '/'; then
        row "newlib (libc.a)" OK "$("$armgcc" -print-file-name=libc.a)"
    else
        row "newlib (libc.a)" FAIL "toolchain has no C library"
        fail=$((fail + 1))
    fi
    rm -rf "$tmp"
fi

printf '\nPico SDK\n'
if [[ ! -f "$PICO_SDK_PATH/pico_sdk_init.cmake" ]]; then
    row "pico-sdk" MISSING "run scripts/setup_toolchain.sh"
    fail=$((fail + 1))
else
    tag="$(git -C "$PICO_SDK_PATH" describe --tags --always 2>/dev/null || echo unknown)"
    sha="$(git -C "$PICO_SDK_PATH" rev-parse --short HEAD 2>/dev/null || echo unknown)"
    if [[ "$tag" == "$LUMEN_PICO_SDK_TAG" ]]; then
        row "pico-sdk" OK "$tag ($sha) at $PICO_SDK_PATH"
    else
        row "pico-sdk" "UNPINNED" "found $tag, expected $LUMEN_PICO_SDK_TAG"
        warn=$((warn + 1))
    fi
    if [[ -f "$PICO_SDK_PATH/lib/tinyusb/src/tusb.h" ]]; then
        row "tinyusb" OK "$(git -C "$PICO_SDK_PATH/lib/tinyusb" rev-parse --short HEAD)"
    else
        row "tinyusb" MISSING "USB serial console will not exist; run setup_toolchain.sh"
        fail=$((fail + 1))
    fi
fi

printf '\nOptional tools\n'
for t in sha256sum patchelf picotool openocd; do
    if lumen_have "$t"; then
        row "$t" OK "$(command -v "$t")"
    else
        row "$t" "absent" "not required for a normal build"
    fi
done

printf '\n'
if [[ "$fail" -gt 0 ]]; then
    printf 'RESULT: %d required item(s) missing or unusable.\n\n' "$fail"
    exit 1
fi
if [[ "$warn" -gt 0 ]]; then
    printf 'RESULT: usable, with %d warning(s).\n\n' "$warn"
    exit 0
fi
printf 'RESULT: all dependencies present and pinned.\n\n'
