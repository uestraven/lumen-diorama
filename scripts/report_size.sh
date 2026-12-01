#!/usr/bin/env bash
# Project LUMEN - firmware size report.
#
# Prints the section sizes, the derived memory budget, and the artifact list
# with checksums. Called at the end of build_firmware.sh and useful on its own.

set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
# shellcheck source=scripts/lumen_env.sh
source "$SCRIPT_DIR/lumen_env.sh"

OUT="$LUMEN_FIRMWARE_OUT"
ELF="$OUT/lumen_m0_diagnostics.elf"

if [[ ! -f "$ELF" ]]; then
    echo "error: no firmware at $ELF; run scripts/build_firmware.sh" >&2
    exit 1
fi

SIZE="$PICO_TOOLCHAIN_PATH/bin/arm-none-eabi-size"
[[ -x "$SIZE" ]] || SIZE=arm-none-eabi-size

# Paths are reported relative to the repository root: this output is committed
# as dist/SIZE_REPORT.txt, and an absolute build path would leak the building
# user's home directory into version control.
strip_root() { sed "s|$LUMEN_ROOT/||g"; }

printf '\nSection sizes\n'
printf -- '-------------\n'
"$SIZE" -A "$ELF" | strip_root

printf '\nBerkeley summary\n'
printf -- '----------------\n'
"$SIZE" -B "$ELF" | strip_root

python3 -I "$SCRIPT_DIR/check_memory.py" --elf "$ELF" | strip_root

printf 'Artifacts\n'
printf -- '---------\n'
for f in lumen-m0.uf2 lumen_m0_diagnostics.uf2 lumen_m0_diagnostics.elf \
         lumen_m0_diagnostics.elf.map lumen_m0_diagnostics.bin \
         lumen_m0_diagnostics.hex lumen_m0_diagnostics.dis; do
    if [[ -f "$OUT/$f" ]]; then
        printf '  %-34s %10d bytes\n' "$f" "$(stat -c %s "$OUT/$f")"
    fi
done

printf '\nSHA-256\n'
printf -- '-------\n'
(cd "$OUT" && sha256sum lumen-m0.uf2 lumen_m0_diagnostics.elf 2>/dev/null | sed 's/^/  /')
printf '\n'
