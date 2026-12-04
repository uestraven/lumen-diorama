#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Project LUMEN - shared machinery for deterministic art handoff archives.

WHY THIS EXISTS

`dist/` is disposable build output and `scripts/package_release.sh` wipes it on
every run. `dist/LUMEN_E06B_ART_HANDOFF.zip` was destroyed that way because it
was assembled ad hoc with no committed generator, and its 3,592,643 bytes could
not be rebuilt.

Policy now (CLAUDE.md S9): **every engineering reference archive has a
reproducible committed generator.** This module is the machinery they share, so
a new package is a file list plus some prose rather than a new copy of the
zip-writing, checksumming and validation logic.

DETERMINISM, AND WHAT IT BUYS

Entries are written in sorted order with a fixed 1980-01-01 timestamp and fixed
permissions, so two runs at the same commit produce byte-identical archives.
That is what makes a published SHA-256 identify the SOURCE rather than the build
run - the same property scripts/verify_reproducible.sh establishes for the
firmware - and it is what turns "regenerate it" into an actual remedy for a lost
archive rather than a replacement for one.
"""
from __future__ import annotations

import hashlib
import os
import shutil
import sys
import tempfile
import zipfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DIST = os.path.join(ROOT, "dist")

# The earliest timestamp a zip can represent. Fixed, for reproducibility.
FIXED_DATE = (1980, 1, 1, 0, 0, 0)


def sha256_bytes(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def sha256_file(path: str) -> str:
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for chunk in iter(lambda: f.read(1 << 16), b""):
            h.update(chunk)
    return h.hexdigest()


def read_repo_files(pairs):
    """pairs is [(archive_path, repo_relative_path)]. Missing files are fatal."""
    missing = [src for _dst, src in pairs
               if not os.path.isfile(os.path.join(ROOT, src))]
    if missing:
        print("error: missing source files:", file=sys.stderr)
        for m in missing:
            print("  " + m, file=sys.stderr)
        raise SystemExit(1)
    return {dst: open(os.path.join(ROOT, src), "rb").read()
            for dst, src in pairs}


def build_inventory(members, purpose, title):
    """A markdown table of every member, its size and its purpose.

    `members` must already contain everything except INVENTORY.md and
    SHA256SUMS.txt, both of which are counted but cannot list themselves.
    """
    lines = ["# %s" % title, "",
             "Every file in this archive, with its purpose.", "",
             "| File | Bytes | Purpose |", "|---|---|---|"]
    for name in sorted(members):
        lines.append("| `%s` | %d | %s |"
                     % (name, len(members[name]), purpose.get(name, "")))
    lines += ["", "| | |", "|---|---|",
              "| Files, including `INVENTORY.md` and `SHA256SUMS.txt` | %d |"
              % (len(members) + 2),
              "| Total bytes, excluding those two | %d |"
              % sum(len(v) for v in members.values()),
              "",
              "`SHA256SUMS.txt` covers every file above and `INVENTORY.md`. It "
              "cannot list its own digest.",
              ""]
    return "\n".join(lines).encode("utf-8")


def write_archive(path: str, members: dict) -> None:
    """Deterministic zip: sorted entries, fixed timestamp, fixed permissions."""
    os.makedirs(os.path.dirname(path), exist_ok=True)
    if os.path.exists(path):
        os.remove(path)
    with zipfile.ZipFile(path, "w", zipfile.ZIP_DEFLATED, compresslevel=9) as z:
        for name in sorted(members):
            info = zipfile.ZipInfo(name, date_time=FIXED_DATE)
            info.compress_type = zipfile.ZIP_DEFLATED
            info.external_attr = 0o644 << 16
            z.writestr(info, members[name])


def finalise(members: dict, purpose: dict, title: str) -> dict:
    """Add INVENTORY.md then SHA256SUMS.txt, in that order."""
    members = dict(members)
    members["INVENTORY.md"] = build_inventory(members, purpose, title)
    sums = ["%s  %s" % (sha256_bytes(members[n]), n) for n in sorted(members)]
    members["SHA256SUMS.txt"] = ("\n".join(sums) + "\n").encode("utf-8")
    return members


def validate(path: str) -> int:
    """Extract to a temporary directory and verify every listed checksum."""
    tmp = tempfile.mkdtemp(prefix="lumen_handoff_")
    try:
        with zipfile.ZipFile(path) as z:
            bad = z.testzip()
            if bad is not None:
                print("error: corrupt member %s" % bad, file=sys.stderr)
                return 1
            names = sorted(z.namelist())
            z.extractall(tmp)
        listed = {}
        for line in open(os.path.join(tmp, "SHA256SUMS.txt"), encoding="utf-8"):
            line = line.rstrip("\n")
            if not line:
                continue
            digest, name = line.split("  ", 1)
            listed[name] = digest
        failures = []
        for name, digest in listed.items():
            p = os.path.join(tmp, name)
            if not os.path.isfile(p):
                failures.append("missing after extraction: " + name)
            elif sha256_file(p) != digest:
                failures.append("checksum mismatch: " + name)
        for n in names:
            if n != "SHA256SUMS.txt" and n not in listed:
                failures.append("present but not listed: " + n)
        print("validation: %d members, %d checksums listed" % (len(names),
                                                               len(listed)))
        if failures:
            for f in failures:
                print("  FAIL " + f, file=sys.stderr)
            return 1
        print("  clean extraction, every checksum verified")
        print("  archive SHA-256 %s" % sha256_file(path))
        print("  archive bytes   %d" % os.path.getsize(path))
        return 0
    finally:
        shutil.rmtree(tmp, ignore_errors=True)


def report(path: str, members: dict) -> None:
    print("built %s" % os.path.relpath(path, ROOT))
    print("  files   %d" % len(members))
    print("  bytes   %d (archive), %d (uncompressed)"
          % (os.path.getsize(path), sum(len(v) for v in members.values())))
    print("  SHA-256 %s" % sha256_file(path))


def preserve_copy(path: str, dest_dir: str) -> str:
    """Copy the archive to a location scripts/package_release.sh cannot reach.

    The whole point of the policy: the archive must never exist only inside
    dist/. Returns the destination path.
    """
    os.makedirs(dest_dir, exist_ok=True)
    dest = os.path.join(dest_dir, os.path.basename(path))
    shutil.copy2(path, dest)
    if sha256_file(dest) != sha256_file(path):
        raise SystemExit("error: preserved copy does not match the source")
    return dest
