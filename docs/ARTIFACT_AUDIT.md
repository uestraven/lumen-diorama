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
| Artifacts examined | **14** |
| **Missing with no recovery** | **0** |
| **Lost and recovered** | **1** — the E06-B handoff archive, payload byte-identical, container not |
| **Single-copy, at risk** | **5** — the E01–E04 and background review archives. §4 |
| Preserved in two or more locations | 6 |
| Checksums recorded in Git | **all 14**, as of this document |

**Nothing is silently replaced anywhere in this audit.** Where an original is
gone, that is stated; where a rebuild stands in for one, the two are recorded
with separate checksums.

---

## 2. Art-agent deliveries — originals

All preserved byte-identically. **Never re-compressed, renamed or converted.**

| Archive | Bytes | SHA-256 | Locations |
|---|---|---|---|
| `LUMEN_M1A_background_review.zip` | 14,355,965 | `10098c50a244bf59b1decf7543fbf6613458d71e071d01dd4014067c88c75795` | repo `assets/` **only** ⚠️ |
| `LUMEN_E01_B_waterwheel.zip` | 8,661,137 | `0f4f44f6765a77ce19dcd240beb84e26d702203ac6509f6af3bd8a97f22bb9b4` | repo `assets/` **only** ⚠️ |
| `LUMEN_E02_B_review.zip` | 10,947,075 | `e746a64836d8704479bb672342c6e5eed34395bed24207e44e0bc6a43b783cec` | repo `assets/` **only** ⚠️ |
| `LUMEN_E03_B_review.zip` | 53,579,674 | `bac27bdcf84e6c93754fcea83decdfa5a396a5c05c2bc0a8e000ecd93d028de3` | repo `assets/` **only** ⚠️ |
| `LUMEN_E04_B_review.zip` | 92,599,359 | `235d2f6f0b3b8d485d7aea30c857e25b593a6fc9b1a04ae5fcb4d69a944ebb7a` | repo `assets/` **only** ⚠️ |
| `LUMEN_E05_B_review.zip` | 121,661,994 | `75d6bc5d3eff836e9059ac6d34dcbfadb6cfaeae7a9abbce3b8ce641ac1a2b87` | `art-archives/` only |
| `LUMEN_E06A_B_review.zip` | 251,001,936 | `36c776696682bef6b32efb97b8db9bdbd40a1c269f3da356f7eed859e66e657d` | `art-archives/` only |
| **`LUMEN_E06B_concepts.zip`** | 13,529,436 | `b54d31637e2542f6c02cc018fbdc465bf180213759fdab4db0000541cb39c3ac` | **both** ✅ |
| **`LUMEN_E06B_motion_studies.zip`** | 51,201,535 | `c6558364c7e99bc308fcbd18394987e5520de8a083d4ec2b05c9dfb026a0e7fe` | **both** ✅ |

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
| `LUMEN_E06A_ART_HANDOFF.zip` | **ABSENT, and its loss is not recoverable as a container.** See §5 |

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

## 4. The finding the owner should decide on: five single-copy archives

Five art-agent originals exist in **one** place each — the repository's
`assets/` — and they are **tracked in Git**, from before `/assets/*.zip` was
added to `.gitignore`. **Adding an ignore rule does not untrack an already
tracked file.**

| | |
|---|---|
| Tracked archives | `LUMEN_M1A_background_review`, `E01_B_waterwheel`, `E02_B_review`, `E03_B_review`, `E04_B_review` |
| Combined size | **180,143,210 B (171.8 MiB)** |
| `.git` directory | **329 MB** |
| Largest single file | **`LUMEN_E04_B_review.zip` — 92,599,359 B** |

Two consequences:

**They are preserved, but only by Git**, which is a real durable location — and
it is the one that already failed once. `LUMEN_E05_B_review.zip` at 116.03 MiB
exceeded GitHub's 100 MiB per-file limit, the push was rejected, and the
resolution was to remove it from history. **`E04_B_review` at 88.3 MiB is under
that limit but close to it**, and nothing stops a future delivery crossing it.

**The later archives took the opposite approach** — E05, E06-A and the two
E06-B deliveries are gitignored and live in `art-archives/` — so the project
currently has **two inconsistent preservation strategies** for the same class of
artifact.

### Recommendation, for the owner to accept or decline

**Copy the five tracked archives into `art-archives/` as well**, leaving the Git
copies alone. That costs 172 MiB of disk, changes no history, risks nothing, and
makes every original two-copy. **It does not reduce repository size** — only a
history rewrite would, and that is not worth doing for this.

**Not done yet: it duplicates 172 MiB without being asked.** Say the word.

---

## 5. Artifacts absent with no recovery path, reported rather than replaced

| | |
|---|---|
| **`dist/LUMEN_E06A_ART_HANDOFF.zip`** | Built during E06-A preparation and recorded in `docs/art/M1A_E06A_HANDOFF_PACKAGE.md`. **Not present.** Same cause as E06-B: `dist/` is wiped and it had no committed generator. **No verbatim copy of it is embedded in any surviving delivery**, so unlike E06-B it cannot be rebuilt with per-file verification — only approximated from the documentation. **Not attempted.** The E06-A commission is complete and accepted, so the archive has no remaining function; recorded for completeness, not as a gap to fill |
| Previous firmware release artifacts | `dist/` holds only the current build. Earlier accepted images were not archived under `releases/<tag>/`. The checksums are recorded in `docs/milestones/*_PHYSICAL_VALIDATION.md` and `dist/RELEASE_NOTES_*.md`, and the builds are reproducible from their commits — `scripts/verify_reproducible.sh` establishes that two clean builds agree — but **the accepted bytes themselves are not retained** |

**Neither has been silently replaced by a rebuild.**

---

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
| `art-archives/` | now holds 6 archives rather than 2 |

### Still outstanding

| | |
|---|---|
| The five single-copy tracked archives | §4 — awaiting the owner's decision |
| `releases/<tag>/` for the first accepted firmware | after physical validation |
| E06-C owner delivery and art-agent receipt | `docs/art/M1A_E06C_HANDOFF_PACKAGE.md` §1-2 |
