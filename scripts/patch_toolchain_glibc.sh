#!/usr/bin/env bash
# Project LUMEN - make the official Arm GNU Toolchain runnable on a host whose
# glibc is older than the toolchain was built against.
#
# WHY THIS EXISTS
#
# Arm publishes the arm-none-eabi toolchain as prebuilt x86_64 Linux binaries
# linked against glibc 2.27 or newer. On a distribution with an older glibc -
# Amazon Linux 2 ships 2.26, RHEL/CentOS 7 ships 2.17 - the compiler driver
# itself runs, but the binaries it execs (`ld`, `as`, `cc1`) fail with:
#
#     ld: /lib64/libc.so.6: version `GLIBC_2.27' not found
#
# The usual answers are to upgrade the distribution, run in a container, or
# build the toolchain from source. None is available or proportionate here, so
# this script retargets the toolchain's dynamic linker at a newer glibc that is
# already installed elsewhere on the machine (Homebrew's, by default).
#
# This is a host-environment workaround, not a change to the firmware or the
# build. The resulting binaries are byte-identical to a build on a newer
# distribution, because only the host tools' loader changed.
#
# If your host's glibc is new enough, you do not need this script at all;
# scripts/setup_toolchain.sh only invokes it when it detects an old glibc.
#
# Usage:
#   scripts/patch_toolchain_glibc.sh <toolchain-root> <newer-glibc-lib-dir>
#
# Example:
#   scripts/patch_toolchain_glibc.sh ~/.lumen-toolchain/arm \
#       /home/linuxbrew/.linuxbrew/Cellar/glibc/2.39_2/lib

set -euo pipefail

TOOLCHAIN_ROOT="${1:-}"
GLIBC_LIB="${2:-}"

if [[ -z "$TOOLCHAIN_ROOT" || -z "$GLIBC_LIB" ]]; then
    echo "usage: $0 <toolchain-root> <newer-glibc-lib-dir>" >&2
    exit 2
fi

LOADER="$GLIBC_LIB/ld-linux-x86-64.so.2"
if [[ ! -x "$LOADER" ]]; then
    echo "error: no dynamic loader at $LOADER" >&2
    exit 1
fi

# patchelf itself may be a binary from the same newer-glibc prefix, in which
# case it cannot run under the system loader either. Invoke it through the
# loader explicitly so this script does not depend on patchelf being runnable.
PATCHELF_BIN="${PATCHELF:-$(command -v patchelf || true)}"
if [[ -z "$PATCHELF_BIN" ]]; then
    echo "error: patchelf not found; install it (brew install patchelf)" >&2
    exit 1
fi

# Extra library directories to search, so the toolchain also finds libstdc++
# and friends from the same prefix.
EXTRA_LIBS="${EXTRA_LIBS:-}"
SEARCH_PATH="$GLIBC_LIB"
if [[ -n "$EXTRA_LIBS" ]]; then
    SEARCH_PATH="$SEARCH_PATH:$EXTRA_LIBS"
fi

run_patchelf() {
    "$LOADER" --library-path "$SEARCH_PATH" "$PATCHELF_BIN" "$@"
}

patched=0
skipped=0
failed=0

# Every host executable the toolchain might exec: the user-facing drivers, the
# binutils, and the compiler proper under libexec.
mapfile -t candidates < <(
    find "$TOOLCHAIN_ROOT" \
        -type f -perm -u+x \
        \( -path '*/bin/*' -o -path '*/libexec/*' \) \
        -print 2>/dev/null | sort
)

echo "Scanning ${#candidates[@]} executables under $TOOLCHAIN_ROOT"

for f in "${candidates[@]}"; do
    # Only dynamically linked ELF executables have an interpreter to change;
    # scripts and static binaries are skipped.
    if ! run_patchelf --print-interpreter "$f" >/dev/null 2>&1; then
        skipped=$((skipped + 1))
        continue
    fi
    if run_patchelf --set-interpreter "$LOADER" --set-rpath "$SEARCH_PATH" "$f" 2>/dev/null; then
        patched=$((patched + 1))
    else
        echo "  warning: could not patch $f" >&2
        failed=$((failed + 1))
    fi
done

echo "patched=$patched skipped=$skipped failed=$failed"

if [[ "$patched" -eq 0 ]]; then
    echo "error: nothing was patched; the toolchain is probably still unusable" >&2
    exit 1
fi

# Prove it worked rather than assuming.
echo
echo "Verifying:"
"$TOOLCHAIN_ROOT/bin/arm-none-eabi-gcc" --version | head -1
"$TOOLCHAIN_ROOT/bin/arm-none-eabi-ld" --version | head -1
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
printf 'int main(void){return 0;}\n' > "$tmp/t.c"
"$TOOLCHAIN_ROOT/bin/arm-none-eabi-gcc" \
    -mcpu=cortex-m33 -mthumb -march=armv8-m.main+fp+dsp -mcmse \
    -mfloat-abi=softfp -nostdlib -o "$tmp/t.elf" "$tmp/t.c"
echo "test link: OK"
