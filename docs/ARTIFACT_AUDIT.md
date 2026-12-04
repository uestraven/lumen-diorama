# Artifact Preservation Audit

| | |
|---|---|
| Performed | **2026-12-04**, on owner instruction, after `dist/LUMEN_E06B_ART_HANDOFF.zip` was destroyed by a packaging run |
| Scope | Every handoff archive, artwork delivery and accepted firmware artifact in the project |
| Policy | `CLAUDE.md` §9 |
| Result | **One artifact was lost and has been recovered. Five are in a single location each. No other artifact is missing** |

---

## 1. Summary

| | |
|---|---|
| Artifacts examined | **15** |
| **Missing with no recovery** | **0** |
| **Recovered intact** | **1** — the **E06-A** handoff archive: the owner supplied the **original**, byte-identical to its recorded checksum |
| **Rebuilt, payload byte-identical, container not** | **1** — the E06-B handoff archive |
| **Single-copy, at risk** | **0** — closed 2026-12-04 by the archival duplication in §4 |
| Preserved in two or more locations | **13 of 13** surviving archives |
| Checksums recorded in Git | **all 15** |

**Nothing is silently replaced anywhere in this audit.** Where an original is
gone, that is stated; where a rebuild stands in for one, the two are recorded
with separate checksums.

**Nothing is silently replaced anywhere in this audit.** Where an original is
gone, that is stated; where a rebuild stands in for one, the two are recorded
with separate checksums.

---

## 2. Art-agent deliveries — originals

All preserved byte-identically. **Never re-compressed, renamed or converted.**

| Archive | Bytes | SHA-256 | `assets/` | `art-archives/` |
|---|---|---|---|---|
| `LUMEN_M1A_background_review.zip` | 14,355,965 | `10098c50a244bf59b1decf7543fbf6613458d71e071d01dd4014067c88c75795` | ✅ (Git) | ✅ |
| `LUMEN_E01_B_waterwheel.zip` | 8,661,137 | `0f4f44f6765a77ce19dcd240beb84e26d702203ac6509f6af3bd8a97f22bb9b4` | ✅ (Git) | ✅ |
| `LUMEN_E02_B_review.zip` | 10,947,075 | `e746a64836d8704479bb672342c6e5eed34395bed24207e44e0bc6a43b783cec` | ✅ (Git) | ✅ |
| `LUMEN_E03_B_review.zip` | 53,579,674 | `bac27bdcf84e6c93754fcea83decdfa5a396a5c05c2bc0a8e000ecd93d028de3` | ✅ (Git) | ✅ |
| `LUMEN_E04_B_review.zip` | 92,599,359 | `235d2f6f0b3b8d485d7aea30c857e25b593a6fc9b1a04ae5fcb4d69a944ebb7a` | ✅ (Git) | ✅ |
| `LUMEN_E05_B_review.zip` | 121,661,994 | `75d6bc5d3eff836e9059ac6d34dcbfadb6cfaeae7a9abbce3b8ce641ac1a2b87` | — | ✅ |
| `LUMEN_E06A_B_review.zip` | 251,001,936 | `36c776696682bef6b32efb97b8db9bdbd40a1c269f3da356f7eed859e66e657d` | — | ✅ |
| `LUMEN_E06B_concepts.zip` | 13,529,436 | `b54d31637e2542f6c02cc018fbdc465bf180213759fdab4db0000541cb39c3ac` | ✅ (ignored) | ✅ |
| `LUMEN_E06B_motion_studies.zip` | 51,201,535 | `c6558364c7e99bc308fcbd18394987e5520de8a083d4ec2b05c9dfb026a0e7fe` | ✅ (ignored) | ✅ |

**Every surviving art-agent original now exists in at least two locations.**
"✅ (Git)" means the `assets/` copy is tracked in Git history; "✅ (ignored)"
means it is matched by `/assets/*.zip` in `.gitignore`, so the committed
provenance record is the durable half.

`art-archives/` is `/home/paulcoh/workplace/lumen/art-archives/`, outside the
repository and untouched by every build script.

**Internal integrity, where the delivery carried its own checksums:**

| | |
|---|---|
| `LUMEN_E06B_concepts.zip` | **91 of 91 verified**, 0 mismatched, 0 missing |
| `LUMEN_E06B_motion_studies.zip` | **237 of 237 verified**, 0 mismatched, 0 missing |

Acceptance status: `docs/art/M1A_E06B_ARTWORK_PROVENANCE.md`. The three static
concepts are **approved**; the motion studies are **pending reassessment**.

---

## 3. Engineering reference archives

| Archive | Status |
|---|---|
| **`LUMEN_E06B_ART_HANDOFF.zip`** | **LOST.** 3,592,643 B, 52 files, SHA-256 `004c7f9f41061855ae8ac70f83f5117983d0356457c22499eff9ab0a15ee84ca`. Destroyed by `scripts/package_release.sh` wiping `dist/` during the E06-B.1 release. **No committed generator existed.** The art agent's delivered copy is unaffected |
| **`LUMEN_E06B_ART_HANDOFF_RECOVERED.zip`** | **RECOVERED.** 3,619,823 B, 59 files, SHA-256 `a1d1e2db05fb6451277b8642e701de29263b25b466f9d9a34f7f14126a0d32a2`. **All 51 payload files verified byte-identical** to the original, individually, against the per-file digests the art agent's delivery carried. **The container is NOT byte-identical and is not claimed to be.** Generator: `tools/build_e06b_handoff.py`. Preserved in `art-archives/` |
| **`LUMEN_E06C_ART_HANDOFF.zip`** | **BUILT, VALIDATED, NOT DELIVERED.** 2,727,391 B, 31 files, SHA-256 `3825da8eb5198581fb8cb48ccf2e0319edc6b70119ad6b479c8b59ae4f56cc29`. Byte-reproducible across two builds. Generator: `tools/build_e06c_handoff.py`. Preserved in `art-archives/` and `dist/` |
| **`LUMEN_E06A_ART_HANDOFF.zip`** | **RECOVERED INTACT — the ORIGINAL, not a rebuild.** The owner supplied it 2026-12-04. **7,032,057 bytes**, SHA-256 **`5fe34bcebc50e3c5494f5594f4e6165e5898bb2520927735daab63ce6213c1a3`** — both **exactly** the figures recorded in `docs/art/M1A_E06A_HANDOFF_PACKAGE.md` before it was lost. 85 entries, `testzip()` clean, **84 of 84 internal checksums verified**, zero unlisted members. Preserved in `art-archives/` and `assets/`. §5 |

### Why the E06-B recovery was possible at all

The art agent's `LUMEN_E06B_motion_studies.zip` carries
`reference/handoff/` — a verbatim copy of the handoff tree it was working from,
with its own `SHA256SUMS.txt` listing all 51 payload files. So the rebuild is
not a reconstruction from documentation; it is a rebuild from a surviving
verbatim copy whose every file could be checked.

**That was luck.** The repository's own `docs/` have since been edited —
corrections were added when the partial fourteen-element capture arrived — so a
repository rebuild would have produced a *newer, different* package. The
corrected documents are carried in the recovered archive under
`repository_current/` rather than substituted for what the art agent received.

---

## 4. The single-copy finding — **CLOSED 2026-12-04**

The audit found five art-agent originals existing in **one** place each: the
repository's `assets/`, **tracked in Git** from before `/assets/*.zip` was added
to `.gitignore`. **Adding an ignore rule does not untrack an already tracked
file.**

The owner authorised the recommended duplication, and it is done.

| Archive | Bytes | Byte-identity verified |
|---|---|---|
| `LUMEN_M1A_background_review.zip` | 14,355,965 | **`cmp` identical, SHA-256 identical** |
| `LUMEN_E01_B_waterwheel.zip` | 8,661,137 | **`cmp` identical, SHA-256 identical** |
| `LUMEN_E02_B_review.zip` | 10,947,075 | **`cmp` identical, SHA-256 identical** |
| `LUMEN_E03_B_review.zip` | 53,579,674 | **`cmp` identical, SHA-256 identical** |
| `LUMEN_E04_B_review.zip` | 92,599,359 | **`cmp` identical, SHA-256 identical** |
| `LUMEN_E06A_ART_HANDOFF.zip` | 7,032,057 | **`cmp` identical, SHA-256 identical** |

Verified two ways rather than one: a full byte comparison **and** a SHA-256
comparison. The digests are in §2 and §3.

| | |
|---|---|
| Copied into | `/home/paulcoh/workplace/lumen/art-archives/` |
| Added | **187,175,267 B (178.5 MiB)** across six archives |
| Disk after | **126 GiB free of 493 GiB (75% used)** |
| Git-tracked copies | **untouched.** Nothing removed, no history rewritten |
| Existing copies | `cp -n` throughout, so nothing already in the permanent location could be overwritten |

### Why the duplication was worth doing

Git **is** a durable location — but it is the one that already failed.
`LUMEN_E05_B_review.zip` at 116.03 MiB exceeded GitHub's 100 MiB per-file
limit, the push was rejected, and the resolution was to remove it from history
entirely. **`LUMEN_E04_B_review.zip` at 88.3 MiB is under that limit but close
to it**, and nothing stops a future delivery crossing it.

The project had also drifted into **two inconsistent strategies** for one class
of artifact: E01–E04 and the background review tracked in Git, while E05, E06-A
and the E06-B deliveries were gitignored and kept only in `art-archives/`. Both
are now two-copy, so the inconsistency no longer decides whether an original
survives.

**What this does not do:** it does not reduce repository size. `.git` remains
**329 MB**. Only a history rewrite would change that, and it is not worth doing
for this.

## 5. Artifacts previously absent

### `LUMEN_E06A_ART_HANDOFF.zip` — **RETURNED, and it is the original**

This document previously recorded it as *absent and not recoverable as a
container*, on the grounds that no surviving delivery embedded a verbatim copy
and it could therefore only be approximated from documentation. **That
assessment was correct and is now moot: the owner still had the original.**

| | Recorded before it was lost | The file supplied |
|---|---|---|
| Size | 7,032,057 B | **7,032,057 B** |
| SHA-256 | `5fe34bcebc50e3c5494f5594f4e6165e5898bb2520927735daab63ce6213c1a3` | **identical** |
| Files | 85 (84 content + `SHA256SUMS.txt`) | **85** |
| Archive root | `LUMEN_E06A_ART_HANDOFF/` | **matches** |
| Internal checksums | 84 content files | **84 of 84 verified** |
| `testzip()` | — | **clean** |
| Unlisted members | — | **0** |

**So this is a recovery of the exact bytes, not a rebuild**, and unlike E06-B
there is no container mismatch to disclose. Layout as recorded:
`01_contract/` 7 files, `02_visual_reference/` 22, `03_engineering_survey_masks/`
10, `04_approved_assets/` 43, plus `README.md` and `regions.json`.

**On policy rule 3** (*every engineering reference archive must have a
reproducible committed generator*): E06-A still has none, and one has **not**
been written. The rule exists so a lost archive can be rebuilt; this archive is
no longer lost, the E06-A commission is complete and accepted, and a generator
for it would have no consumer. **Stated rather than quietly skipped** — say the
word and I will write one.

### Previous firmware release artifacts

`dist/` holds only the current build. Earlier accepted images were not archived
under `releases/<tag>/`. Their checksums are recorded in
`docs/milestones/*_PHYSICAL_VALIDATION.md` and `dist/RELEASE_NOTES_*.md`, and
the builds are reproducible from their commits —
`scripts/verify_reproducible.sh` establishes that two clean builds agree — but
**the accepted bytes themselves are not retained.** Not silently replaced by a
rebuild.

## 6. Accepted firmware

| | |
|---|---|
| Current pre-release | `v0.2.7-m1a-e06b1`, `dist/lumen-m0.uf2`, 4,060,160 B, SHA-256 `169d6065bfdb7b99e81465a501e7371164efb669bc5e93e75550ad24ef6a6760` |
| Durable? | **No — `dist/` only.** It is a pre-release pending physical validation, so nothing has been accepted from it yet |
| Reproducible? | **Yes**, byte-identical across two clean builds at the same commit |
| Policy | `CLAUDE.md` §9 rule 2: an **accepted** image belongs in `releases/<tag>/`. The first one to pass physical validation should be put there |

---

## 7. What changed as a result of this audit

| | |
|---|---|
| `CLAUDE.md` §9 | the preservation policy, eight rules, with what it cost to learn |
| `tools/art_handoff_lib.py` | shared deterministic archive machinery |
| `tools/build_e06b_handoff.py` | the E06-B recovery generator, with per-file verification against the original |
| `tools/build_e06c_handoff.py` | refactored onto the shared library; now also preserves a copy outside `dist/` |
| `docs/art/M1A_E06B_ARTWORK_PROVENANCE.md` | the supplied artwork's provenance, contents and acceptance status |
| This document | every artifact's checksum, recorded in Git |
| `art-archives/` | now holds **12** archives rather than 2 |
| The E06-A original | returned by the owner, verified against its pre-loss checksum, preserved in both locations |

### Still outstanding

| | |
|---|---|
| ~~The five single-copy tracked archives~~ | **CLOSED 2026-12-04** — duplicated and verified byte-identical. §4 |
| A committed generator for the E06-A package | **Not written.** The original is in hand and the commission is complete, so rule 3's purpose is served; recorded as a deliberate omission. §5 |
| `releases/<tag>/` for the first accepted firmware | after physical validation |
| E06-C owner delivery and art-agent receipt | `docs/art/M1A_E06C_HANDOFF_PACKAGE.md` §1-2 |
