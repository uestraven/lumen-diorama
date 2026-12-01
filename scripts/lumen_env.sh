#!/usr/bin/env bash
# Project LUMEN - shared environment for the build scripts.
#
# Source this, do not execute it:
#     source scripts/lumen_env.sh
#
# Everything the build needs is pinned here in one place, so there is no
# dependence on undocumented global shell configuration. Every value can be
# overridden from the environment if a developer keeps their tools elsewhere.

# Repository root, resolved from this script's own location so the scripts work
# from any working directory.
_lumen_this="${BASH_SOURCE[0]:-$0}"
LUMEN_ROOT="${LUMEN_ROOT:-$(cd "$(dirname "$_lumen_this")/.." && pwd)}"
export LUMEN_ROOT

# --- Pinned dependency versions -----------------------------------------
# Changing any of these is a deliberate act that must be recorded in
# docs/hardware/SOURCES.md along with the new checksum.
export LUMEN_PICO_SDK_TAG="${LUMEN_PICO_SDK_TAG:-2.3.1}"
export LUMEN_PICO_SDK_URL="${LUMEN_PICO_SDK_URL:-https://github.com/raspberrypi/pico-sdk.git}"

export LUMEN_ARM_TOOLCHAIN_VERSION="${LUMEN_ARM_TOOLCHAIN_VERSION:-14.2.rel1}"
export LUMEN_ARM_TOOLCHAIN_ARCHIVE="${LUMEN_ARM_TOOLCHAIN_ARCHIVE:-arm-gnu-toolchain-14.2.rel1-x86_64-arm-none-eabi.tar.xz}"
export LUMEN_ARM_TOOLCHAIN_URL="${LUMEN_ARM_TOOLCHAIN_URL:-https://developer.arm.com/-/media/Files/downloads/gnu/14.2.rel1/binrel/arm-gnu-toolchain-14.2.rel1-x86_64-arm-none-eabi.tar.xz}"
export LUMEN_ARM_TOOLCHAIN_SHA256="${LUMEN_ARM_TOOLCHAIN_SHA256:-62a63b981fe391a9cbad7ef51b17e49aeaa3e7b0d029b36ca1e9c3b2a9b78823}"

# Minimum host tool versions. Checked by verify_deps.sh.
export LUMEN_MIN_CMAKE="3.20"
export LUMEN_MIN_PYTHON="3.8"

# --- Install locations ---------------------------------------------------
export LUMEN_TOOLCHAIN_DIR="${LUMEN_TOOLCHAIN_DIR:-$HOME/.lumen-toolchain}"
export PICO_SDK_PATH="${PICO_SDK_PATH:-$LUMEN_TOOLCHAIN_DIR/pico-sdk}"
export PICO_TOOLCHAIN_PATH="${PICO_TOOLCHAIN_PATH:-$LUMEN_TOOLCHAIN_DIR/arm}"

# Put the pinned ARM toolchain first, so a different arm-none-eabi-gcc already
# on PATH cannot silently be used instead.
if [[ -d "$PICO_TOOLCHAIN_PATH/bin" ]]; then
    export PATH="$PICO_TOOLCHAIN_PATH/bin:$PATH"
fi

# Homebrew, if present, supplies cmake, ninja and a modern glibc on hosts whose
# own packages are too old. Harmless when absent.
if [[ -d /home/linuxbrew/.linuxbrew/bin ]]; then
    export PATH="/home/linuxbrew/.linuxbrew/bin:$PATH"
elif [[ -d "$HOME/.linuxbrew/bin" ]]; then
    export PATH="$HOME/.linuxbrew/bin:$PATH"
fi

# --- Build output locations ---------------------------------------------
export LUMEN_BUILD_HOST="${LUMEN_BUILD_HOST:-$LUMEN_ROOT/build/host}"
export LUMEN_BUILD_HOST_ASAN="${LUMEN_BUILD_HOST_ASAN:-$LUMEN_ROOT/build/host-asan}"
export LUMEN_BUILD_FIRMWARE="${LUMEN_BUILD_FIRMWARE:-$LUMEN_ROOT/build/firmware}"
export LUMEN_FIRMWARE_OUT="${LUMEN_FIRMWARE_OUT:-$LUMEN_BUILD_FIRMWARE/firmware}"
export LUMEN_DIST="${LUMEN_DIST:-$LUMEN_ROOT/dist}"

# The host compiler. Amazon Linux 2's system GCC is 7.3, which does not
# implement enough of C++17; a newer one is selected when available.
if [[ -z "${CC:-}" ]] && command -v gcc-16 >/dev/null 2>&1; then
    export CC=gcc-16
    export CXX=g++-16
fi

lumen_have() { command -v "$1" >/dev/null 2>&1; }

# Compare dotted versions: lumen_version_ge 3.22 3.20 -> true
lumen_version_ge() {
    [[ "$(printf '%s\n%s\n' "$2" "$1" | sort -V | head -1)" == "$2" ]]
}
