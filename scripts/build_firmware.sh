#!/usr/bin/env bash
# Project LUMEN - build the M0 diagnostic firmware.
#
#   scripts/build_firmware.sh            release build
#   scripts/build_firmware.sh --debug    no optimisation, full symbols
#   scripts/build_firmware.sh --clean    discard the build directory first
#
# Produces, in build/firmware/firmware/:
#   lumen-m0.uf2                  the artifact to drag onto RPI-RP2350
#   lumen_m0_diagnostics.elf      with symbols, for debugging
#   lumen_m0_diagnostics.elf.map  the linker map (memory budget evidence)
#   lumen_m0_diagnostics.dis      disassembly

set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
# shellcheck source=scripts/lumen_env.sh
source "$SCRIPT_DIR/lumen_env.sh"

preset=firmware
do_clean=0
for arg in "$@"; do
    case "$arg" in
        --debug) preset=firmware-debug ;;
        --clean) do_clean=1 ;;
        *) echo "usage: $0 [--debug] [--clean]" >&2; exit 2 ;;
    esac
done

cd "$LUMEN_ROOT"

if [[ ! -x "$PICO_TOOLCHAIN_PATH/bin/arm-none-eabi-gcc" ]]; then
    echo "error: ARM toolchain not found at $PICO_TOOLCHAIN_PATH" >&2
    echo "run scripts/setup_toolchain.sh first" >&2
    exit 1
fi
if [[ ! -f "$PICO_SDK_PATH/pico_sdk_init.cmake" ]]; then
    echo "error: Pico SDK not found at $PICO_SDK_PATH" >&2
    echo "run scripts/setup_toolchain.sh first" >&2
    exit 1
fi
if [[ ! -f "$PICO_SDK_PATH/lib/tinyusb/src/tusb.h" ]]; then
    echo "error: the Pico SDK's TinyUSB submodule is not initialised." >&2
    echo "Building anyway would silently produce firmware with no USB serial" >&2
    echo "console. Run scripts/setup_toolchain.sh to fix it." >&2
    exit 1
fi

if [[ "$do_clean" -eq 1 ]]; then
    printf '\n==> Removing %s\n' "$LUMEN_BUILD_FIRMWARE"
    rm -rf "$LUMEN_BUILD_FIRMWARE"
fi

printf '\n==> Configuring (%s)\n' "$preset"
cmake --preset "$preset"

printf '\n==> Building\n'
cmake --build --preset "$preset"

printf '\n==> Artifacts\n'
"$SCRIPT_DIR/report_size.sh"
