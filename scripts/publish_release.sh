#!/usr/bin/env bash
# Project LUMEN - publish a firmware release to GitHub.
#
# Creates and pushes the tag, creates the release, and uploads the artifact with
# the validation and reference documents. Verifies the artifact checksum against
# dist/SHA256SUMS.txt FIRST and refuses to publish anything if it does not match.
#
# The M0-F rounds were prereleases; v0.1.0-m0 is a full release, so the
# prerelease flag is off. Set it back for any future candidate.
#
# It does NOT rebuild the firmware. The artifact in dist/ is published as-is,
# because its checksum is what was approved and a rebuild at a later commit
# would legitimately produce a different one.
#
# AUTHENTICATION - one of:
#   gh auth login                  (then just run this script)
#   export GH_TOKEN=<token>        (a classic PAT with 'repo', or a fine-grained
#                                   token with Contents: read and write)
#
# Usage:
#   scripts/publish_release.sh              publish
#
# It does NOT build. The artifact in dist/ is published as-is, which is what
# preserves a physically accepted binary byte-for-byte.
#   scripts/publish_release.sh --dry-run    verify and print, change nothing

set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
# shellcheck source=scripts/lumen_env.sh
source "$SCRIPT_DIR/lumen_env.sh"

REPO="${LUMEN_RELEASE_REPO:-uestraven/lumen-diorama}"
TAG="${LUMEN_RELEASE_TAG:-v0.2.0-m1a-static}"
TITLE="${LUMEN_RELEASE_TITLE:-LUMEN v0.2.0: M1-A static background comparison (pre-release)}"
TARGET_COMMIT="${LUMEN_RELEASE_COMMIT:-$(git rev-parse HEAD)}"

# Optional pin. When LUMEN_APPROVED_SHA256 is set, the artifact must match it
# exactly or nothing is published - used when republishing a specific approved
# build. Unset (the normal case) the artifact is still checked against
# dist/SHA256SUMS.txt, which catches a corrupted or stale file.
APPROVED_SHA256="${LUMEN_APPROVED_SHA256:-}"

DRY_RUN=0
[[ "${1:-}" == "--dry-run" ]] && DRY_RUN=1

cd "$LUMEN_ROOT"

die() { printf 'error: %s\n' "$*" >&2; exit 1; }
say() { printf '\n==> %s\n' "$*"; }

# --- 1. Verify the artifact BEFORE anything else ------------------------
say "Verifying the approved artifact"

UF2="$LUMEN_DIST/lumen-m0.uf2"
[[ -f "$UF2" ]] || die "no artifact at $UF2
This script publishes the approved build; it does not create one. If dist/ is
empty, restore it from the release or rebuild deliberately - but note that a
rebuild at a different commit produces a different (equally valid) checksum,
which will NOT match the approved value this script checks against."

actual="$(sha256sum "$UF2" | cut -d' ' -f1)"
manifest="$(awk '$2=="lumen-m0.uf2"{print $1}' "$LUMEN_DIST/SHA256SUMS.txt")"
printf '  file      %s\n  manifest  %s\n' "$actual" "$manifest"
[[ -n "$manifest" ]] || die "dist/SHA256SUMS.txt has no entry for lumen-m0.uf2"
[[ "$actual" == "$manifest" ]] || die "the artifact does not match dist/SHA256SUMS.txt.
Re-run scripts/package_release.sh; do not publish a stale or corrupted file."
if [[ -n "$APPROVED_SHA256" ]]; then
    printf '  pinned    %s\n' "$APPROVED_SHA256"
    [[ "$actual" == "$APPROVED_SHA256" ]] || die "checksum does not match the pinned
LUMEN_APPROVED_SHA256 - refusing to publish."
fi
echo "  checksum OK"

# And verify the whole manifest, so the metadata we publish is self-consistent.
( cd "$LUMEN_DIST" && sha256sum -c SHA256SUMS.txt >/dev/null ) \
    || die "dist/SHA256SUMS.txt does not verify"
echo "  manifest OK"

# --- 2. Assets ----------------------------------------------------------
# Guides shipped as assets. The M0-F release carries the visual guide as well,
# because that is the document the owner works from next.
GUIDE="$LUMEN_ROOT/docs/milestones/M0_PHYSICAL_VALIDATION.md"
GUIDE2="$LUMEN_ROOT/docs/milestones/M0F_VISUAL_VALIDATION.md"
GUIDE3="$LUMEN_ROOT/docs/milestones/M0F_VISUAL_VALIDATION_2.md"
GUIDE4="$LUMEN_ROOT/docs/milestones/M0F_VISUAL_VALIDATION_3.md"
GUIDE5="$LUMEN_ROOT/docs/milestones/M0_FINAL_ACCEPTANCE.md"
GUIDE6="$LUMEN_ROOT/docs/milestones/M0_CLOSURE_CANDIDATE.md"
GUIDE7="$LUMEN_ROOT/docs/milestones/M0_FINAL_REPORT.md"
GUIDE8="$LUMEN_ROOT/docs/hardware/HARDWARE_REFERENCE.md"
GUIDE9="$LUMEN_ROOT/docs/milestones/M1A_STATIC_COMPARISON.md"
GUIDE10="$LUMEN_ROOT/docs/milestones/M1A_PLAN.md"
GUIDE11="$LUMEN_ROOT/docs/art/M1A_ASSET_SPEC.md"
NOTES="$LUMEN_DIST/RELEASE_NOTES_${TAG}.md"
ASSETS=(
    "$UF2"
    "$LUMEN_DIST/SHA256SUMS.txt"
    "$LUMEN_DIST/BUILD_METADATA.txt"
    "$GUIDE"
)
[[ -f "$GUIDE2" ]] && ASSETS+=("$GUIDE2")
[[ -f "$GUIDE3" ]] && ASSETS+=("$GUIDE3")
[[ -f "$GUIDE4" ]] && ASSETS+=("$GUIDE4")
[[ -f "$GUIDE5" ]] && ASSETS+=("$GUIDE5")
[[ -f "$GUIDE6" ]] && ASSETS+=("$GUIDE6")
[[ -f "$GUIDE7" ]] && ASSETS+=("$GUIDE7")
[[ -f "$GUIDE8" ]] && ASSETS+=("$GUIDE8")
[[ -f "$GUIDE9" ]] && ASSETS+=("$GUIDE9")
[[ -f "$GUIDE10" ]] && ASSETS+=("$GUIDE10")
[[ -f "$GUIDE11" ]] && ASSETS+=("$GUIDE11")
for a in "${ASSETS[@]}" "$NOTES"; do
    [[ -f "$a" ]] || die "missing $a"
done

say "Assets"
for a in "${ASSETS[@]}"; do
    printf '  %-34s %10d bytes\n' "$(basename "$a")" "$(stat -c %s "$a")"
done

# --- 3. Tag -------------------------------------------------------------
say "Tag $TAG at $TARGET_COMMIT"
git rev-parse --verify --quiet "$TARGET_COMMIT^{commit}" >/dev/null \
    || die "commit $TARGET_COMMIT not found locally"

if git rev-parse --verify --quiet "refs/tags/$TAG" >/dev/null; then
    existing="$(git rev-parse "$TAG^{commit}")"
    if [[ "$existing" != "$TARGET_COMMIT" ]]; then
        die "local tag $TAG already exists but points at $existing, not $TARGET_COMMIT.
Refusing to move an existing tag. Delete it deliberately if that is intended."
    fi
    echo "  local tag already exists and points at the right commit"
else
    [[ -f "$LUMEN_DIST/TAG_MESSAGE_${TAG}.txt" ]] \
        || die "missing dist/TAG_MESSAGE_${TAG}.txt"
    if [[ "$DRY_RUN" -eq 0 ]]; then
        git tag -a "$TAG" -F "$LUMEN_DIST/TAG_MESSAGE_${TAG}.txt" "$TARGET_COMMIT"
        echo "  created"
    else
        echo "  would create"
    fi
fi

if [[ "$DRY_RUN" -eq 1 ]]; then
    say "Dry run complete. Nothing was pushed or published."
    exit 0
fi

# --- 4. Push the commits and the tag -----------------------------------
say "Pushing"
git push origin HEAD:main
git push origin "refs/tags/$TAG"
echo "  pushed"

# --- 5. Create the release and upload -----------------------------------
say "Creating the release"

if command -v gh >/dev/null 2>&1; then
    if gh release view "$TAG" --repo "$REPO" >/dev/null 2>&1; then
        echo "  release $TAG already exists; uploading assets with --clobber"
        gh release upload "$TAG" "${ASSETS[@]}" --repo "$REPO" --clobber
    else
        gh release create "$TAG" "${ASSETS[@]}" \
            --repo "$REPO" \
            --title "$TITLE" \
            --notes-file "$NOTES" \
            --prerelease \
            --verify-tag
    fi
else
    [[ -n "${GH_TOKEN:-}" ]] || die "neither gh nor GH_TOKEN is available.
Install the GitHub CLI and run 'gh auth login', or export GH_TOKEN with a token
that has Contents: read and write on $REPO."

    api() { curl -sS -H "Authorization: Bearer $GH_TOKEN" \
                 -H "Accept: application/vnd.github+json" \
                 -H "X-GitHub-Api-Version: 2022-11-28" "$@"; }

    body="$(python3 -I -c '
import json,sys
print(json.dumps({
  "tag_name": sys.argv[1],
  "target_commitish": sys.argv[2],
  "name": sys.argv[3],
  "body": open(sys.argv[4], encoding="utf-8").read(),
  "draft": False,
  "prerelease": True,
}))' "$TAG" "$TARGET_COMMIT" "$TITLE" "$NOTES")"

    resp="$(api -X POST "https://api.github.com/repos/$REPO/releases" -d "$body")"
    upload_url="$(printf '%s' "$resp" | python3 -I -c '
import json,sys
d=json.load(sys.stdin)
u=d.get("upload_url")
if not u:
    sys.exit("release creation failed: "+json.dumps(d)[:400])
print(u.split("{")[0])')"

    for a in "${ASSETS[@]}"; do
        name="$(basename "$a")"
        echo "  uploading $name"
        api -X POST "$upload_url?name=$name" \
            -H "Content-Type: application/octet-stream" \
            --data-binary "@$a" > /dev/null
    done
fi

# --- 6. Report ----------------------------------------------------------
say "Published"
cat <<EOF
  Release page:
    https://github.com/$REPO/releases/tag/$TAG

  Direct download for the firmware:
    https://github.com/$REPO/releases/download/$TAG/lumen-m0.uf2

  Expected SHA-256:
    $actual

Gate B remains PENDING. No physical validation test has been performed.
EOF
