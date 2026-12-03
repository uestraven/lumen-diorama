#!/usr/bin/env bash
# Project LUMEN - verify the host-side tools.
#
# The C++ test suite covers the firmware and the engine. The asset pipeline is
# Python and would otherwise have no coverage at all - which matters, because a
# converter that silently mangles an asset produces a bug the owner sees on
# glass and blames on the renderer.
#
# Run from the repository root, or anywhere: paths are resolved from the script.

set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
# shellcheck source=scripts/lumen_env.sh
source "$SCRIPT_DIR/lumen_env.sh"

cd "$LUMEN_ROOT"

fail=0

printf '==> tools/asset_import.py self-test\n'
if python3 -I tools/asset_import.py self-test; then
    printf '    PASS\n'
else
    printf '    FAIL\n'
    fail=1
fi

printf '\n==> tools/asset_import.py compiles and its CLI responds\n'
for cmd in "schema" "--help"; do
    if python3 -I tools/asset_import.py $cmd > /dev/null 2>&1; then
        printf "    ok   %s\n" "$cmd"
    else
        printf "    FAIL %s\n" "$cmd"
        fail=1
    fi
done

printf '\n'
if [[ "$fail" -ne 0 ]]; then
    printf 'RESULT: tool checks FAILED.\n'
    exit 1
fi
printf 'RESULT: tool checks passed.\n'
printf '\nReminder: these verify the CONVERTER, not the artwork. Whether an asset\n'
printf 'looks right is the owner'"'"'s judgement on the panel.\n'
