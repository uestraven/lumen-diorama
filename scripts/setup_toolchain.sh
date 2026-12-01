#!/usr/bin/env bash
# Project LUMEN - install the pinned build dependencies.
#
# Downloads and verifies the Arm GNU Toolchain, clones the Pico SDK at a pinned
# tag, and initialises the TinyUSB submodule (without which the SDK silently
# builds with no USB support, which would leave the diagnostic console dead).
#
# Idempotent: already-installed components are verified and skipped.
#
# Requires: curl, git, tar, sha256sum. Does not require root.

set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
# shellcheck source=scripts/lumen_env.sh
source "$SCRIPT_DIR/lumen_env.sh"

say() { printf '\n==> %s\n' "$*"; }
warn() { printf 'warning: %s\n' "$*" >&2; }
die() { printf 'error: %s\n' "$*" >&2; exit 1; }

for tool in curl git tar sha256sum; do
    lumen_have "$tool" || die "$tool is required but not installed"
done

mkdir -p "$LUMEN_TOOLCHAIN_DIR/dl"

# --- Arm GNU Toolchain --------------------------------------------------
say "Arm GNU Toolchain $LUMEN_ARM_TOOLCHAIN_VERSION"

ARCHIVE="$LUMEN_TOOLCHAIN_DIR/dl/$LUMEN_ARM_TOOLCHAIN_ARCHIVE"

if [[ -x "$PICO_TOOLCHAIN_PATH/bin/arm-none-eabi-gcc" ]]; then
    echo "already installed at $PICO_TOOLCHAIN_PATH"
else
    if [[ -f "$ARCHIVE" ]]; then
        echo "archive already downloaded"
    else
        echo "downloading $LUMEN_ARM_TOOLCHAIN_URL"
        curl -fsSL --retry 3 -o "$ARCHIVE.part" "$LUMEN_ARM_TOOLCHAIN_URL"
        mv "$ARCHIVE.part" "$ARCHIVE"
    fi

    echo "verifying checksum"
    actual="$(sha256sum "$ARCHIVE" | cut -d' ' -f1)"
    if [[ "$actual" != "$LUMEN_ARM_TOOLCHAIN_SHA256" ]]; then
        die "checksum mismatch for $ARCHIVE
  expected $LUMEN_ARM_TOOLCHAIN_SHA256
  actual   $actual
Refusing to install. Either the download was corrupted or the pinned
version in scripts/lumen_env.sh is out of date."
    fi
    echo "checksum OK"

    echo "extracting to $PICO_TOOLCHAIN_PATH"
    mkdir -p "$PICO_TOOLCHAIN_PATH"
    tar -xf "$ARCHIVE" -C "$PICO_TOOLCHAIN_PATH" --strip-components=1
fi

# The published toolchain binaries need glibc 2.27 or newer. On an older host
# the compiler driver runs but `ld` and `as` fail at the point of use, which
# produces a confusing error much later. Detect it here and fix it now.
say "Checking the toolchain runs on this host"
if ! "$PICO_TOOLCHAIN_PATH/bin/arm-none-eabi-ld" --version >/dev/null 2>&1; then
    warn "the toolchain's binutils will not run on this host (usually an old glibc)"
    host_glibc="$(ldd --version 2>/dev/null | head -1 | grep -oE '[0-9]+\.[0-9]+$' || echo unknown)"
    echo "host glibc: $host_glibc"

    # Look for a newer glibc already on the machine. Homebrew's is the usual
    # source on a long-term-support distribution.
    newer_glibc=""
    for candidate in /home/linuxbrew/.linuxbrew/Cellar/glibc/*/lib "$HOME/.linuxbrew/Cellar/glibc/*/lib"; do
        if [[ -x "$candidate/ld-linux-x86-64.so.2" ]]; then
            newer_glibc="$candidate"
        fi
    done

    if [[ -z "$newer_glibc" ]]; then
        die "no newer glibc found to retarget against.
Options:
  * build on a host with glibc 2.27 or newer,
  * install Homebrew and 'brew install glibc patchelf',
  * or pin an older Arm toolchain release in scripts/lumen_env.sh."
    fi

    lumen_have patchelf || die "patchelf is required to retarget the toolchain
(try: brew install patchelf)"

    echo "retargeting the toolchain against $newer_glibc"
    brew_lib=""
    if [[ -d /home/linuxbrew/.linuxbrew/lib ]]; then
        brew_lib=/home/linuxbrew/.linuxbrew/lib
    fi
    EXTRA_LIBS="$brew_lib" bash "$SCRIPT_DIR/patch_toolchain_glibc.sh" \
        "$PICO_TOOLCHAIN_PATH" "$newer_glibc"
else
    echo "OK"
fi

"$PICO_TOOLCHAIN_PATH/bin/arm-none-eabi-gcc" --version | head -1

# --- Pico SDK -----------------------------------------------------------
say "Raspberry Pi Pico SDK $LUMEN_PICO_SDK_TAG"

if [[ -d "$PICO_SDK_PATH/.git" ]]; then
    echo "already cloned at $PICO_SDK_PATH"
else
    echo "cloning $LUMEN_PICO_SDK_URL"
    git clone --quiet "$LUMEN_PICO_SDK_URL" "$PICO_SDK_PATH"
fi

git -C "$PICO_SDK_PATH" fetch --quiet --tags origin
git -C "$PICO_SDK_PATH" -c advice.detachedHead=false checkout --quiet "$LUMEN_PICO_SDK_TAG"
echo "pinned to $(git -C "$PICO_SDK_PATH" describe --tags --always) ($(git -C "$PICO_SDK_PATH" rev-parse --short HEAD))"

# TinyUSB is required for the USB CDC console. Without it the SDK prints a
# warning and builds a firmware with no serial interface at all - a failure that
# only shows up when the owner plugs the board in and sees no device.
say "TinyUSB submodule"
if [[ -f "$PICO_SDK_PATH/lib/tinyusb/src/tusb.h" ]]; then
    echo "already initialised"
else
    git -C "$PICO_SDK_PATH" submodule update --init --depth 1 lib/tinyusb
fi
echo "tinyusb at $(git -C "$PICO_SDK_PATH/lib/tinyusb" rev-parse --short HEAD)"

say "Done"
cat <<EOF
Installed:
  Arm toolchain : $PICO_TOOLCHAIN_PATH
  Pico SDK      : $PICO_SDK_PATH

Next:
  scripts/verify_deps.sh      check every dependency
  scripts/run_tests.sh        build and run the host-native tests
  scripts/build_firmware.sh   build the diagnostic firmware
EOF
