> **THIS ARCHIVE WAS DESTROYED AND REBUILT, 2026-12-04.**
>
> | | |
> |---|---|
> | **Original, LOST** | `LUMEN_E06B_ART_HANDOFF.zip`, **3,592,643 B**, 52 files, SHA-256 **`004c7f9f41061855ae8ac70f83f5117983d0356457c22499eff9ab0a15ee84ca`** |
> | Cause | `scripts/package_release.sh` wiped `dist/` during the E06-B.1 release. The archive had **no committed generator** |
> | **Recovered** | `LUMEN_E06B_ART_HANDOFF_RECOVERED.zip`, **3,619,823 B**, 59 files, SHA-256 **`a1d1e2db05fb6451277b8642e701de29263b25b466f9d9a34f7f14126a0d32a2`** |
> | Payload | **all 51 files verified BYTE-IDENTICAL** to the original, individually, against the per-file digests carried inside the art agent's own delivery |
> | Container | **NOT byte-identical, and not claimed to be.** Entry order, timestamps and compression differ |
> | Generator | `tools/build_e06b_handoff.py` + `tools/art_handoff_lib.py` — committed, deterministic, verified identical across two runs |
> | Preserved | `/home/paulcoh/workplace/lumen/art-archives/LUMEN_E06B_ART_HANDOFF_RECOVERED.zip` |
>
> **Do not compare the two archive checksums — they differ by construction.**
> The copy the art agent received was never affected.
>
> The recovered archive adds `RECOVERY_NOTE.md`, `VERIFICATION.md` (the per-file
> proof) and a `repository_current/` directory carrying the documents that have
> been **corrected since** the original was built — rather than substituting the
> newer text for what the art agent actually received.
>
> Audit: `docs/ARTIFACT_AUDIT.md`. Policy: `CLAUDE.md` §9.

# E06-B — Engineering Reference Package, Handoff Record

**Export and validation only.** No firmware modified, no artwork generated, no
accepted scenery touched.

| | |
|---|---|
| **Location** | **`dist/LUMEN_E06B_ART_HANDOFF.zip`** |
| **Size** | **3,592,643 bytes** (3.43 MiB) |
| **SHA-256** | **`004c7f9f41061855ae8ac70f83f5117983d0356457c22499eff9ab0a15ee84ca`** |
| Archive root | `LUMEN_E06B_ART_HANDOFF/` |
| **Files** | **52** — 51 content files plus `SHA256SUMS.txt` |
| Source commit | recorded in `regions.json` → `generated_from_commit` |

**`dist/` is git-ignored**, so the archive is not committed; this record is the
committed half, and the checksum identifies the exact bytes.

---

## Contents

### Engineering documentation — `01_contract/`

| | |
|---|---|
| `M1A_E06B_ART_PROMPT.md` | **The artistic commission.** The art agent's entry point |
| `M1A_E06B_CONTRACT.md` | **The authoritative technical contract** |
| `COORDINATE_SYSTEM.md` | Canvas, origin, rect convention, atlas layout, RGB565, staging bands |
| `MANIFEST_SCHEMA.md` | The overlay schema, for reference — a sprite is a `sprite_sheet`, not an overlay |
| `REFERENCE_MOVING_OBJECTS.md` | The architecture, including **§1a: why animated background restoration is the blocking requirement** |
| `REFERENCE_ENVIRONMENT_ACCEPTANCE.md` | What is already accepted and locked |
| `REFERENCE_HARDWARE_BASELINE.md` | The quantitative hardware record **as it stood when this archive was built** — the twelve-element session. A **partial fourteen-element** record was supplied afterwards (`M1A_E06A_TELEMETRY.md`); the archive was not rebuilt for it, because its contents are an art handoff and none of the artistic guidance changes |

### Visual references — `02_visual_reference/`

Native resolution and enlarged: the **original approved background**
byte-identical; five activity zones against the fourteen locked rectangles; Z1
and Z2 at 3×; **the crossing map** showing where a 14 × 12 sprite would overlap
an animated rectangle (orange one, red two); and **the flowers element at 6×**
so the sprite scale can be judged against real flower heads.

### The accepted environment — `03_approved_environment/`

The live manifest plus **every approved atlas and permitted-change mask** for
E01–E04, E05 willow and flowers, and the E06-A passing breeze, with timing
metadata for both vegetation groups. Sufficient to preview a butterfly against
the real animated scene.

### `regions.json`

Authoritative for coordinates. Carries the coordinate system, the five activity
zones with **per-zone crossing counts against every animated element**, all
fourteen locked rectangles, the crossing-cost distribution, the sprite proposal
with its **derivation from flower-head sizes**, the anchor caveat, the three
**blocking renderer requirements**, the absent foreground-occlusion capability,
and entry/departure edges.

---

## Validation performed

Run **twice** — against the staging tree and against the archive **extracted
into a clean directory** — both with **zero failures**.

| Check | Result |
|---|---|
| Every internal reference resolves | **pass** |
| All 14 locked rectangles exported, matching the live manifest exactly | **pass** |
| **Per-zone crossing counts recomputed from the manifest and matched** | **pass** — all five zones |
| Zone clear-flags correct; all zones inside the canvas | **pass** |
| Crossing counts sum to the position total (219,023 = 467 × 469) | **pass** |
| Sprite proposal self-consistent against the flower-head reference | **pass** — tile ≥ median head width, ≤ largest head |
| **Background and approved assets byte-identical** | **pass** — 10 files by SHA-256 |
| Every manifest-referenced atlas and mask present | **pass** — 25 files |
| Diagram dimensions | **pass** |
| **All 51 `SHA256SUMS.txt` entries verify** | **pass** |
| `SHA256SUMS.txt` covers every file | **pass** — 51 listed, 51 present |
| Archive integrity (`unzip -t`) | **pass** |
| Checksums re-verified **from inside the extracted archive** | **pass** — 51 / 51 |

---

## Confirmation

**The art agent can explore E06-B using only this package.** No repository path
is relied upon, which the validator's first check proves. The commission
(`01_contract/M1A_E06B_ART_PROMPT.md`) is inside it.

| What the commission needs | Where it is |
|---|---|
| What to draw, and why | `01_contract/M1A_E06B_ART_PROMPT.md` |
| **The sprite scale, and its derivation** | `regions.json` → `sprite_proposal`, and `flower_scale_6x.png` |
| Where butterflies can go | `regions.json` → `activity_zones`, and the zone diagrams |
| **Where they would cross animated artwork** | `annotated_crossing_map_480.png`, and the per-zone counts |
| The format and the anchor caveat | contract §7, `regions.json` → `sprite_proposal.anchor` |
| What is locked | `REFERENCE_ENVIRONMENT_ACCEPTANCE.md` |
| The animated scene to preview against | `03_approved_environment/` |
| Acceptance criteria | contract §10 |

---

## Status

| | |
|---|---|
| This export | **COMPLETE AND VERIFIED** |
| **E06-B** | **EXPLORATORY. Not commissioned, not authorised** |
| Butterfly artwork | **NOT GENERATED** |
| Firmware | **UNMODIFIED** |
| The accepted scenery | **UNCHANGED** — byte-identity verified |
| Birds, aquatic life, falling leaves, weather, characters, candidates A and C, M1-B | **NOT STARTED** |
| **Candidate B** | **NOT the final selection** |
