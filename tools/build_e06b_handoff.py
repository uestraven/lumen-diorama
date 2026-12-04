#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Project LUMEN - RECOVER the lost E06-B engineering reference archive.

WHAT WAS LOST, AND WHAT WAS NOT

`dist/LUMEN_E06B_ART_HANDOFF.zip` - 3,592,643 bytes, 52 files, SHA-256
004c7f9f41061855ae8ac70f83f5117983d0356457c22499eff9ab0a15ee84ca - was
destroyed when `scripts/package_release.sh` wiped `dist/` during the E06-B.1
release. It had no committed generator, so the container could not be rebuilt.

**The CONTENTS were never lost.** The art agent's delivered archives each carry
a verbatim copy of the handoff tree they were working from, with its own
`SHA256SUMS.txt` listing all 51 payload files. So the recovery is not a
reconstruction from documentation - it is a rebuild from a surviving verbatim
copy whose every file can be checked against the original per-file digest.

WHY THE EMBEDDED COPY AND NOT THE REPOSITORY

Both are authoritative, but they answer different questions. The repository's
`docs/` have been EDITED since the archive was built - corrections were added to
the environment-acceptance and hardware-baseline records when the partial
fourteen-element capture arrived - so rebuilding from them would produce a
package that is *better* and *different*. The embedded copy reproduces what the
art agent actually received, which is what "recover the lost archive" means.

The corrected documents are carried alongside, under `repository_current/`, so
nothing newer is hidden.

WHAT THIS DOES NOT CLAIM

**The regenerated archive is NOT byte-identical to the original.** The 51
payload files are byte-identical - verified individually against the original
digests - but the zip container differs in entry order, timestamps and
compression, so the archive SHA-256 differs. Both checksums are recorded
separately in docs/art/M1A_E06B_HANDOFF_PACKAGE.md.

INPUT THAT IS NOT IN GIT

The source is `LUMEN_E06B_motion_studies.zip`, an owner-supplied original held
outside the repository (it is 51 MB). The script looks for it in both known
locations and fails loudly rather than silently producing a smaller package.
"""
from __future__ import annotations

import importlib.util
import os
import sys
import zipfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def _lib():
    spec = importlib.util.spec_from_file_location(
        "art_handoff_lib", os.path.join(ROOT, "tools", "art_handoff_lib.py"))
    m = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(m)
    return m


lib = _lib()

ARCHIVE = os.path.join(lib.DIST, "LUMEN_E06B_ART_HANDOFF_RECOVERED.zip")
PRESERVE_DIR = os.path.expanduser("~/workplace/lumen/art-archives")

# The surviving verbatim copies, in preference order. Both are owner-supplied
# originals, byte-verified; either will do.
SOURCES = [
    ("assets/LUMEN_E06B_motion_studies.zip", "reference/handoff/"),
    (os.path.join(PRESERVE_DIR, "LUMEN_E06B_motion_studies.zip"),
     "reference/handoff/"),
    ("assets/LUMEN_E06B_concepts.zip",
     "LUMEN_E06B_concepts/reference/01_contract/"),
]

# The original archive, for the record. Recorded, never claimed to be matched.
ORIGINAL = {
    "name": "LUMEN_E06B_ART_HANDOFF.zip",
    "bytes": 3592643,
    "sha256": "004c7f9f41061855ae8ac70f83f5117983d0356457c22499eff9ab0a15ee84ca",
    "files": 52,
}

# Documents that have been CORRECTED in the repository since the original
# archive was built. Carried alongside the verbatim copies so the newer text is
# available without overwriting what the art agent received.
CURRENT = [
    ("repository_current/M1A_E06B_PAUSE.md", "docs/art/M1A_E06B_PAUSE.md"),
    ("repository_current/REFERENCE_HARDWARE_14_ELEMENT_PARTIAL.md",
     "docs/milestones/M1A_E06A_TELEMETRY.md"),
    ("repository_current/REFERENCE_SHARED_RENDERER.md",
     "docs/milestones/M1A_E06B1_INTEGRATION.md"),
    ("repository_current/BUTTERFLY_ARTWORK_PROVENANCE.md",
     "docs/art/M1A_E06B_ARTWORK_PROVENANCE.md"),
]

RECOVERY_NOTE = """# RECOVERY NOTE — read this first

This archive is a **recovery** of `LUMEN_E06B_ART_HANDOFF.zip`, which was
destroyed on the development host when a release-packaging run wiped `dist/`.

## It is not the original file

| | |
|---|---|
| **Original** `LUMEN_E06B_ART_HANDOFF.zip` | 3,592,643 bytes, 52 files |
| Original SHA-256 | `004c7f9f41061855ae8ac70f83f5117983d0356457c22499eff9ab0a15ee84ca` |
| **This archive** | a different file with a different checksum |

**Do not compare the two archive checksums — they will not match**, and that is
expected rather than a problem. The container differs; the contents do not.

## The contents are byte-identical, and that is verified

The 51 payload files under `handoff/` are reproduced from a verbatim copy that
the art agent's own delivery carried
(`LUMEN_E06B_motion_studies.zip`, `reference/handoff/`), and **every one was
checked against the original per-file SHA-256 recorded in that copy's
`SHA256SUMS.txt`**. The result is recorded in
`VERIFICATION.md` in this archive.

## Why it was rebuilt from the delivery rather than from the repository

Both sources are authoritative. The repository's documents have been **edited
since** — corrections were added when a partial fourteen-element hardware
capture arrived — so a repository rebuild would be newer and different. This
one reproduces what the art agent actually received.

The newer documents are in `repository_current/`, so nothing is hidden.

## Butterflies are paused, not cancelled

The three static concepts are **approved**. The motion studies are **retained
pending owner reassessment — neither approved nor rejected**. See
`repository_current/M1A_E06B_PAUSE.md` and
`repository_current/BUTTERFLY_ARTWORK_PROVENANCE.md`.
"""


def find_source():
    for rel, prefix in SOURCES:
        p = rel if os.path.isabs(rel) else os.path.join(ROOT, rel)
        if os.path.isfile(p):
            return p, prefix
    return None, None


def main():
    src, prefix = find_source()
    if src is None:
        print("error: no surviving verbatim copy of the E06-B handoff found.",
              file=sys.stderr)
        print("       Looked for, in order:", file=sys.stderr)
        for rel, _p in SOURCES:
            print("         " + rel, file=sys.stderr)
        print("       These are owner-supplied originals held outside Git.",
              file=sys.stderr)
        print("       Recovery cannot proceed without one; nothing was written.",
              file=sys.stderr)
        return 1

    print("source: %s" % os.path.relpath(src, ROOT)
          if src.startswith(ROOT) else "source: %s" % src)
    print("  tree: %s" % prefix)

    members = {}
    original_digests = {}
    with zipfile.ZipFile(src) as z:
        names = [n for n in z.namelist()
                 if n.startswith(prefix) and not n.endswith("/")]
        if not names:
            print("error: %s contains no %s tree" % (src, prefix),
                  file=sys.stderr)
            return 1
        sums_name = prefix + "SHA256SUMS.txt"
        if sums_name in z.namelist():
            for line in z.read(sums_name).decode("utf-8").splitlines():
                line = line.strip()
                if not line:
                    continue
                parts = line.split(None, 1)
                if len(parts) == 2:
                    original_digests[parts[1].lstrip("./").strip()] = parts[0]
        for n in names:
            rel = n[len(prefix):]
            if rel == "SHA256SUMS.txt":
                continue          # ours is regenerated for the new tree
            members["handoff/" + rel] = z.read(n)

    # Verify every recovered file against the ORIGINAL per-file digest.
    verified = mismatched = unlisted = 0
    report_lines = []
    for name in sorted(members):
        rel = name[len("handoff/"):]
        want = original_digests.get(rel)
        got = lib.sha256_bytes(members[name])
        if want is None:
            unlisted += 1
            report_lines.append("| `%s` | — | not listed in the original |" % rel)
        elif want == got:
            verified += 1
            report_lines.append("| `%s` | `%s` | **byte-identical** |"
                                % (rel, want))
        else:
            mismatched += 1
            report_lines.append("| `%s` | `%s` | **MISMATCH, got `%s`** |"
                                % (rel, want, got))

    if mismatched:
        print("error: %d recovered file(s) do not match the original digests"
              % mismatched, file=sys.stderr)
        return 1

    verification = [
        "# Verification of the recovered E06-B payload", "",
        "Every file under `handoff/` was checked against the **original** "
        "per-file SHA-256 recorded in the art agent's delivered copy.", "",
        "| | |", "|---|---|",
        "| Files recovered | **%d** |" % len(members),
        "| **Byte-identical to the original** | **%d** |" % verified,
        "| Mismatched | **%d** |" % mismatched,
        "| Present but not listed in the original | %d |" % unlisted,
        "",
        "The original archive's own checksum is **not** reproduced and is not "
        "claimed to be: the container differs. Original "
        "`%s`, %d bytes, %d files."
        % (ORIGINAL["sha256"], ORIGINAL["bytes"], ORIGINAL["files"]),
        "", "## Per file", "",
        "| File | Original SHA-256 | Result |", "|---|---|---|",
    ] + report_lines + [""]
    members["VERIFICATION.md"] = "\n".join(verification).encode("utf-8")
    members["RECOVERY_NOTE.md"] = RECOVERY_NOTE.encode("utf-8")

    present = [(d, s) for d, s in CURRENT
               if os.path.isfile(os.path.join(ROOT, s))]
    members.update(lib.read_repo_files(present))
    skipped = [d for d, s in CURRENT
               if not os.path.isfile(os.path.join(ROOT, s))]

    purpose = {
        "RECOVERY_NOTE.md": "READ FIRST - what this is, and why its checksum differs from the original",
        "VERIFICATION.md": "per-file proof that the payload is byte-identical to the original delivery",
    }
    for name in members:
        if name.startswith("handoff/"):
            purpose[name] = "verbatim from the original E06-B delivery"
        elif name.startswith("repository_current/"):
            purpose[name] = "CORRECTED since the original archive was built"

    members = lib.finalise(members, purpose,
                           "E06-B Recovered Archive Inventory")
    lib.write_archive(ARCHIVE, members)
    lib.report(ARCHIVE, members)
    print("  payload verified byte-identical: %d of %d files" %
          (verified, verified + mismatched + unlisted))
    if skipped:
        print("  note: not yet present, omitted: %s" % ", ".join(skipped))

    rc = lib.validate(ARCHIVE)
    if rc == 0:
        dest = lib.preserve_copy(ARCHIVE, PRESERVE_DIR)
        print("  preserved outside dist/: %s" % dest)
    return rc


if __name__ == "__main__":
    sys.exit(main())
