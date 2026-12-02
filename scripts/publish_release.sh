#!/usr/bin/env bash
# Project LUMEN - publish the M0 diagnostic firmware as a GitHub prerelease.
#
# Creates and pushes the tag, creates the prerelease, and uploads exactly four
# assets. Verifies the artifact checksum against the approved manifest FIRST and
# refuses to publish anything if it does not match.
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
#   scripts/publish_release.sh --dry-run    verify and print, change nothing

set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
# shellcheck source=scripts/lumen_env.sh
source "$SCRIPT_DIR/lumen_env.sh"

REPO="${LUMEN_RELEASE_REPO:-uestraven/lumen-diorama}"
TAG="${LUMEN_RELEASE_TAG:-v0.0.1-m0}"
TITLE="LUMEN M0 diagnostic firmware (pre-release)"
TARGET_COMMIT="${LUMEN_RELEASE_COMMIT:-5584985b552196c296c0f563cbedfd328d6cd398}"

# The approved artifact, from the M0 handoff.
APPROVED_SHA256="a94a714d13dd285d4a9d4dddf0f54fd7f7c68c1d6ddc6ee38d67725d48e0402a"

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
printf '  approved  %s\n  actual    %s\n' "$APPROVED_SHA256" "$actual"
[[ "$actual" == "$APPROVED_SHA256" ]] || die "checksum mismatch - refusing to publish.
The artifact in dist/ is not the approved M0 build."
echo "  checksum OK"

# And verify the whole manifest, so the metadata we publish is self-consistent.
( cd "$LUMEN_DIST" && sha256sum -c SHA256SUMS.txt >/dev/null ) \
    || die "dist/SHA256SUMS.txt does not verify"
echo "  manifest OK"

# --- 2. Assets ----------------------------------------------------------
GUIDE="$LUMEN_ROOT/docs/milestones/M0_PHYSICAL_VALIDATION.md"
NOTES="$LUMEN_DIST/RELEASE_NOTES_v0.0.1-m0.md"
ASSETS=(
    "$UF2"
    "$LUMEN_DIST/SHA256SUMS.txt"
    "$LUMEN_DIST/BUILD_METADATA.txt"
    "$GUIDE"
)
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
    [[ -f "$LUMEN_DIST/TAG_MESSAGE_v0.0.1-m0.txt" ]] \
        || die "missing dist/TAG_MESSAGE_v0.0.1-m0.txt"
    if [[ "$DRY_RUN" -eq 0 ]]; then
        git tag -a "$TAG" -F "$LUMEN_DIST/TAG_MESSAGE_v0.0.1-m0.txt" "$TARGET_COMMIT"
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

# --- 5. Create the prerelease and upload --------------------------------
say "Creating the prerelease"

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
    $APPROVED_SHA256

Gate B remains PENDING. No physical validation test has been performed.
EOF
