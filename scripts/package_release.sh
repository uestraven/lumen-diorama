#!/usr/bin/env bash
# Project LUMEN - assemble the release artifacts the owner needs.
#
# Collects the firmware image, debugging artifacts, size report, memory budget
# and build metadata into dist/, with SHA-256 checksums for everything.
#
# Everything in dist/ is reproducible build output and is NOT committed; see
# .gitignore. The checksum file is committed so a rebuild can be compared.

set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
# shellcheck source=scripts/lumen_env.sh
source "$SCRIPT_DIR/lumen_env.sh"

OUT="$LUMEN_FIRMWARE_OUT"
ELF="$OUT/lumen_m0_diagnostics.elf"
UF2="$OUT/lumen-m0.uf2"

# Always rebuild from SCRATCH before packaging.
#
# Two reasons, and the second was found the hard way.
#
# 1. The firmware embeds the git commit (cmake/LumenVersion.cmake) so that a
#    diagnostic log the owner returns can be tied to an exact source revision.
#    Packaging a stale build would record one commit in BUILD_METADATA.txt while
#    the binary reported another.
#
# 2. An INCREMENTAL build of this project is not always byte-identical to a
#    clean one. Packaging the M0 closure candidate produced an artifact whose
#    checksum differed from two clean builds that agreed with each other - same
#    commit, same clean working tree, equivalent CMake caches. Wiping the build
#    directory and rebuilding reproduced the clean-build result exactly.
#
#    That matters because the published SHA-256 is supposed to be the checksum
#    anyone can reproduce, and scripts/verify_reproducible.sh only ever compares
#    two CLEAN builds to each other - so a published incremental artifact was
#    never actually covered by it. The root cause in the build graph is not
#    identified; recorded as R22. Building clean here makes the published
#    checksum verifiable regardless of it.
printf '==> Rebuilding from scratch so the artifact matches a clean build\n'
rm -rf "$LUMEN_BUILD_FIRMWARE"
cmake --preset firmware > /dev/null
cmake --build --preset firmware > /dev/null

if [[ ! -f "$UF2" ]]; then
    echo "error: no firmware at $UF2 after building" >&2
    exit 1
fi

# Cross-check rather than trust: read the commit back out of the built image.
embedded_commit="$(strings "$ELF" | grep -oE '^[0-9a-f]{12}$' | head -1 || true)"
head_commit="$(git -C "$LUMEN_ROOT" rev-parse --short=12 HEAD 2>/dev/null || echo unknown)"
if [[ -n "$embedded_commit" && "$embedded_commit" != "$head_commit" ]]; then
    echo "error: the built firmware reports commit $embedded_commit but HEAD is" >&2
    echo "       $head_commit. Refusing to package an artifact whose metadata" >&2
    echo "       would not match its contents." >&2
    exit 1
fi

# Clear out previous artifacts.
#
# dist/ holds tracked files - the checksum manifest, the build metadata and the
# release notes and tag messages for every published release - alongside
# untracked build output. The comment here used to warn that a bare `rm -rf`
# would delete tracked content, and then did exactly that: the notes for past
# releases came back only because they were committed, and the ones for the
# release being prepared were silently destroyed. So the tracked files are
# restored immediately afterwards.
rm -rf "$LUMEN_DIST"
mkdir -p "$LUMEN_DIST"
touch "$LUMEN_DIST/.gitkeep"
if git -C "$LUMEN_ROOT" rev-parse --git-dir >/dev/null 2>&1; then
    git -C "$LUMEN_ROOT" checkout -- dist 2>/dev/null || true
fi

printf '==> Collecting artifacts into %s\n' "$LUMEN_DIST"
cp "$UF2" "$LUMEN_DIST/lumen-m0.uf2"
cp "$ELF" "$LUMEN_DIST/lumen_m0_diagnostics.elf"
cp "$ELF.map" "$LUMEN_DIST/lumen_m0_diagnostics.map"
[[ -f "$OUT/lumen_m0_diagnostics.bin" ]] && cp "$OUT/lumen_m0_diagnostics.bin" "$LUMEN_DIST/"
[[ -f "$OUT/lumen_m0_diagnostics.hex" ]] && cp "$OUT/lumen_m0_diagnostics.hex" "$LUMEN_DIST/"
[[ -f "$OUT/lumen_m0_diagnostics.dis" ]] && cp "$OUT/lumen_m0_diagnostics.dis" "$LUMEN_DIST/"

printf '==> Generating size report\n'
"$SCRIPT_DIR/report_size.sh" > "$LUMEN_DIST/SIZE_REPORT.txt" 2>&1

printf '==> Generating memory budget (text and JSON)\n'
python3 -I "$SCRIPT_DIR/check_memory.py" --elf "$ELF" > "$LUMEN_DIST/MEMORY_BUDGET.txt" 2>&1 || true
python3 -I "$SCRIPT_DIR/check_memory.py" --elf "$ELF" --json > "$LUMEN_DIST/memory_budget.json" 2>&1 || true

printf '==> Recording build metadata\n'
{
    echo "LUMEN M0 diagnostic firmware - build metadata"
    echo "============================================="
    echo
    echo "Generated:            $(date -u '+%Y-%m-%dT%H:%M:%SZ') (packaging time, not build time)"
    echo
    echo "Source"
    echo "------"
    echo "NOTE: the commit below is the source the firmware was BUILT from."
    echo "      This file is itself committed afterwards, so the commit that"
    echo "      contains it is one later. That offset is expected: a checksum"
    echo "      manifest cannot contain its own commit hash."
    echo
    echo "      The firmware embeds its source commit, so rebuilding at any"
    echo "      LATER commit produces a different - and equally correct -"
    echo "      checksum. SHA256SUMS.txt describes the artifact built from the"
    echo "      commit named here, which is the one in dist/lumen-m0.uf2."
    echo "git commit:           $(git -C "$LUMEN_ROOT" rev-parse HEAD 2>/dev/null || echo unknown)"
    echo "commit in the binary: ${embedded_commit:-unknown} (read back from the ELF)"
    echo "git branch:           $(git -C "$LUMEN_ROOT" rev-parse --abbrev-ref HEAD 2>/dev/null || echo unknown)"
    # dist/ is this script's own output, so its state is excluded: it says
    # nothing about whether the SOURCE the artifact was built from is committed.
    dirty="$(git -C "$LUMEN_ROOT" status --porcelain -- . ':(exclude)dist' 2>/dev/null)"
    if [[ -n "$dirty" ]]; then
        echo "working tree:         DIRTY - this artifact does not correspond to a commit"
        echo
        echo "uncommitted changes (excluding dist/):"
        printf '%s\n' "$dirty" | sed 's/^/  /'
    else
        echo "working tree:         clean (excluding dist/, which is build output)"
    fi
    echo
    echo "Toolchain"
    echo "---------"
    echo "arm-none-eabi-gcc:    $("$PICO_TOOLCHAIN_PATH/bin/arm-none-eabi-gcc" --version | head -1)"
    echo "arm-none-eabi-ld:     $("$PICO_TOOLCHAIN_PATH/bin/arm-none-eabi-ld" --version | head -1)"
    echo "cmake:                $(cmake --version | head -1)"
    echo "ninja:                $(ninja --version 2>/dev/null || echo absent)"
    echo "python3:              $(python3 --version 2>&1)"
    echo
    echo "Pico SDK"
    echo "--------"
    # Reported relative to $HOME: this file is committed, and an absolute path
    # would leak the building user's home directory into version control. The
    # tag and commit below identify the SDK exactly anyway.
    echo "path:                 ${PICO_SDK_PATH/#$HOME/\$HOME}"
    echo "tag:                  $(git -C "$PICO_SDK_PATH" describe --tags --always 2>/dev/null || echo unknown)"
    echo "commit:               $(git -C "$PICO_SDK_PATH" rev-parse HEAD 2>/dev/null || echo unknown)"
    echo "tinyusb commit:       $(git -C "$PICO_SDK_PATH/lib/tinyusb" rev-parse HEAD 2>/dev/null || echo unknown)"
    echo
    echo "Build configuration"
    echo "-------------------"
    echo "board header:         firmware/boards/lumen_rp2350_lcd_4.h"
    echo "platform:             rp2350-arm-s (Cortex-M33, secure)"
    echo "target:               lumen_m0_diagnostics"
    echo "system clock:         150 MHz (SDK default; NOT overclocked)"
    echo
    echo "Host"
    echo "----"
    echo "uname:                $(uname -srm)"
    if [[ -r /etc/os-release ]]; then
        echo "distribution:         $(. /etc/os-release && echo "$PRETTY_NAME")"
    fi
    echo "glibc:                $(ldd --version 2>/dev/null | head -1 | grep -oE '[0-9]+\.[0-9]+$' || echo unknown)"
} > "$LUMEN_DIST/BUILD_METADATA.txt"

printf '==> Computing checksums\n'
(cd "$LUMEN_DIST" && sha256sum -- * > SHA256SUMS.txt 2>/dev/null || true)
# Drop the self-reference the glob picked up, the placeholder, and the release
# notes and tag messages.
#
# The notes are excluded because they cite the artifact's checksum, so they can
# only be written AFTER the manifest exists - which means a manifest covering
# them is stale the moment the notes are finished, and `sha256sum -c` then fails
# on a package that is perfectly correct. The manifest's job is the build
# output.
(cd "$LUMEN_DIST" && grep -vE '(SHA256SUMS\.txt|\.gitkeep|RELEASE_NOTES_.*\.md|TAG_MESSAGE_.*\.txt)$' \
    SHA256SUMS.txt > SHA256SUMS.tmp && mv SHA256SUMS.tmp SHA256SUMS.txt)

printf '\n==> Release package\n'
ls -la "$LUMEN_DIST"
printf '\nSHA-256 of the artifact the owner flashes:\n'
grep 'lumen-m0.uf2' "$LUMEN_DIST/SHA256SUMS.txt" | sed 's/^/  /'
printf '\nTo verify after copying elsewhere:\n'
printf '  cd dist && sha256sum -c SHA256SUMS.txt\n\n'
