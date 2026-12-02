#!/usr/bin/env bash
# Project LUMEN - repository hygiene checks.
#
# Looks for the things that are embarrassing to discover after a commit:
# machine-specific absolute paths, anything that looks like a credential,
# committed build output, tabs-vs-spaces drift, and missing licence headers.
#
# Exits non-zero if anything is found.

set -uo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
# shellcheck source=scripts/lumen_env.sh
source "$SCRIPT_DIR/lumen_env.sh"

cd "$LUMEN_ROOT"

problems=0
note() { printf '  %s\n' "$*"; }
section() { printf '\n== %s\n' "$*"; }

# Prefer tracked files, so build output and the toolchain are excluded. Before
# the first commit there are none, so fall back to a filtered find - otherwise
# this script would silently check nothing and report "clean".
FILES=()
if git rev-parse --git-dir >/dev/null 2>&1; then
    mapfile -t FILES < <(git ls-files)
fi
if [[ "${#FILES[@]}" -eq 0 ]]; then
    echo "note: no tracked files yet; scanning the working tree instead"
    mapfile -t FILES < <(find . -type f \
        -not -path './build/*' -not -path './.git/*' -not -path './dist/*' \
        | sed 's|^\./||')
fi
if [[ "${#FILES[@]}" -eq 0 ]]; then
    echo "error: no files found to check" >&2
    exit 1
fi
printf 'Checking %d tracked file(s)\n' "${#FILES[@]}"

section "Machine-specific absolute paths"
# A home-directory path baked into source makes the repository unusable for
# anyone else and leaks the author's username.
#
# /home/linuxbrew is deliberately NOT matched: it is Homebrew's fixed, documented
# prefix on Linux, identical on every machine, and the setup scripts legitimately
# probe for it. Only genuinely per-user paths are a problem.
PATH_PATTERN='(/home/(\.?[a-z0-9_.-]+)/|/Users/[A-Za-z0-9_.-]+/|/local/home/)'
hits=0
for f in "${FILES[@]}"; do
    [[ -f "$f" ]] || continue
    case "$f" in
        *.md) continue ;;  # documentation may legitimately show example paths
        scripts/check_hygiene.sh) continue ;;  # contains the patterns it searches for
    esac
    if grep -nE "$PATH_PATTERN" "$f" 2>/dev/null \
        | grep -vE '/home/linuxbrew/' > /dev/null; then
        grep -nE "$PATH_PATTERN" "$f" 2>/dev/null \
            | grep -vE '/home/linuxbrew/' | sed "s|^|  $f:|" | head -5
        hits=$((hits + 1))
    fi
done
if [[ "$hits" -eq 0 ]]; then
    note "none found in source or build files"
else
    note "FAIL: $hits file(s) contain machine-specific paths"
    problems=$((problems + 1))
fi

section "Credentials and secrets"
# Deliberately broad patterns; a false positive is cheap, a committed key is not.
pattern='(AKIA[0-9A-Z]{16}|BEGIN [A-Z ]*PRIVATE KEY|ghp_[A-Za-z0-9]{36}|xox[baprs]-[A-Za-z0-9-]{10,}|(password|passwd|secret|api[_-]?key|token)[[:space:]]*[:=][[:space:]]*["'"'"'][^"'"'"']{8,})'
hits=0
for f in "${FILES[@]}"; do
    [[ -f "$f" ]] || continue
    # Skip this script, which necessarily contains the patterns it searches for.
    [[ "$f" == "scripts/check_hygiene.sh" ]] && continue
    if grep -nEi "$pattern" "$f" >/dev/null 2>&1; then
        grep -nEi "$pattern" "$f" | sed "s|^|  $f:|" | head -3
        hits=$((hits + 1))
    fi
done
if [[ "$hits" -eq 0 ]]; then
    note "none found"
else
    note "FAIL: $hits file(s) match a credential pattern - review each one"
    problems=$((problems + 1))
fi

section "Committed build output"
bad=0
for f in "${FILES[@]}"; do
    case "$f" in
        build/*|dist/*.uf2|dist/*.elf|dist/*.map|dist/*.bin|dist/*.hex|dist/*.dis|*.o|*.a)
            note "FAIL: $f should not be tracked"
            bad=$((bad + 1))
            ;;
    esac
done
if [[ "$bad" -eq 0 ]]; then
    note "none tracked"
else
    problems=$((problems + 1))
fi

section "Tabs in C/C++ sources"
hits=0
for f in "${FILES[@]}"; do
    case "$f" in
        *.c|*.cpp|*.h|*.hpp)
            if grep -Pn '\t' "$f" >/dev/null 2>&1; then
                note "$f contains tabs"
                hits=$((hits + 1))
            fi
            ;;
    esac
done
if [[ "$hits" -eq 0 ]]; then
    note "none (project style is spaces)"
else
    note "WARNING: $hits file(s) contain tabs"
fi

section "Trailing whitespace"
hits=0
for f in "${FILES[@]}"; do
    case "$f" in
        *.c|*.cpp|*.h|*.hpp|*.cmake|*.txt|*.sh|*.py|*.pio)
            if grep -n '[[:space:]]$' "$f" >/dev/null 2>&1; then
                hits=$((hits + 1))
            fi
            ;;
    esac
done
if [[ "$hits" -eq 0 ]]; then
    note "none"
else
    note "WARNING: $hits file(s) have trailing whitespace"
fi

section "Licence headers on project-owned sources"
missing=0
for f in "${FILES[@]}"; do
    case "$f" in
        *.cpp|*.h|*.pio)
            # Only project-owned sources; build output is not tracked.
            case "$f" in build/*|dist/*) continue ;; esac
            if ! head -12 "$f" | grep -q 'SPDX-License-Identifier'; then
                note "no SPDX header: $f"
                missing=$((missing + 1))
            fi
            ;;
    esac
done
if [[ "$missing" -eq 0 ]]; then
    note "all present"
else
    note "WARNING: $missing file(s) without an SPDX header"
fi

section "Every test file is actually built"
# A test source that is not listed in tests/CMakeLists.txt compiles for nobody
# and runs for nobody, while the suite still reports a healthy pass count. This
# happened once: test_stats.cpp sat unbuilt through the whole of M0.
unbuilt=0
for f in tests/test_*.cpp; do
    [[ -f "$f" ]] || continue
    base="$(basename "$f")"
    if ! grep -q "$base" tests/CMakeLists.txt; then
        note "FAIL: $base exists but is not listed in tests/CMakeLists.txt"
        unbuilt=$((unbuilt + 1))
    fi
done
if [[ "$unbuilt" -eq 0 ]]; then
    note "all $(ls tests/test_*.cpp 2>/dev/null | wc -l) test file(s) are in the build"
else
    problems=$((problems + 1))
fi

section "Required documentation"
for d in CLAUDE.md README.md docs/PROJECT_PLAN.md docs/PROJECT_STATUS.md \
         docs/hardware/HARDWARE_REFERENCE.md docs/hardware/SOURCES.md \
         docs/hardware/GPIO_SAFETY_AUDIT.md \
         docs/architecture/ARCHITECTURE.md docs/architecture/DISPLAY_ARCHITECTURE.md \
         docs/architecture/MEMORY_BUDGET.md docs/milestones/M0.md \
         docs/milestones/M0_PHYSICAL_VALIDATION.md docs/RISKS.md; do
    if [[ -f "$d" ]]; then
        note "present: $d"
    else
        note "FAIL: missing $d"
        problems=$((problems + 1))
    fi
done

printf '\n'
if [[ "$problems" -gt 0 ]]; then
    printf 'RESULT: %d problem(s) found.\n\n' "$problems"
    exit 1
fi
printf 'RESULT: clean.\n\n'
