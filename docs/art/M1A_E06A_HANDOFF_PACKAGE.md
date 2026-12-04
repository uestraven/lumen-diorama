# E06-A — Engineering Reference Package, Handoff Record

**Export and validation only.** No firmware modified, no artwork generated, no
region redesigned, no approved asset changed. The specifications established in
`11209e9` are reproduced, not reinterpreted.

---

## 1. The package

| | |
|---|---|
| **Location** | **`/home/paulcoh/workplace/lumen/art-archives/LUMEN_E06A_ART_HANDOFF.zip`** — the permanent location, plus `assets/LUMEN_E06A_ART_HANDOFF.zip` |
| **Size** | **7,032,057 bytes** (6.71 MiB) |
| **SHA-256** | **`5fe34bcebc50e3c5494f5594f4e6165e5898bb2520927735daab63ce6213c1a3`** |
| **Source commit** | **`11209e9f8fdf1fafa103f82c5861c2e68cb9b7d5`** |
| Archive root | `LUMEN_E06A_ART_HANDOFF/` |
| **Files** | **85** — 84 content files plus `SHA256SUMS.txt` |
| Internal checksums | `SHA256SUMS.txt`, covering all 84 content files |

> **LOST AND RETURNED, 2026-12-04.** This archive was built into `dist/` and
> destroyed when `scripts/package_release.sh` wiped that directory during the
> E06-B.1 release. Unlike the E06-B package, no surviving delivery embedded a
> verbatim copy, so it was recorded as unrecoverable-as-a-container and **no
> rebuild was attempted**.
>
> **The owner still had the original and supplied it.** Verified against the
> figures recorded above, before the loss: **7,032,057 bytes** and SHA-256
> **`5fe34bce…13c1a3`**, both exact; 85 entries; `testzip()` clean; **84 of 84
> internal checksums verified**; zero unlisted members.
>
> **So these are the exact original bytes, not a rebuild** — there is no
> container mismatch to disclose, which is the difference between this and
> `M1A_E06B_HANDOFF_PACKAGE.md`.
>
> It now lives in `~/workplace/lumen/art-archives/` **and** `assets/`, per
> `CLAUDE.md` §9. Audit: `docs/ARTIFACT_AUDIT.md` §5.

**`dist/` is disposable build output and is git-ignored** — which is exactly how
this archive came to be destroyed. The archive is not committed; this record is
the committed, traceable half: the checksum above identifies the exact bytes,
and the package is reproducible from commit `11209e9`.

---

## 2. What is inside

### Engineering documentation — `01_contract/`

| File | |
|---|---|
| `M1A_E06A_ART_PROMPT.md` | **The artistic commission.** The art agent's entry point |
| `M1A_E06A_CANOPY_REFINEMENT.md` | **The authoritative technical contract** |
| `COORDINATE_SYSTEM.md` | **Written for this package.** Canvas, origin, rect convention with all four rectangles worked out to inclusive x/y ranges, atlas layout, RGB565 conversion, and the 12-row staging band with each region's band count and px/band |
| `MANIFEST_SCHEMA.md` | **Written for this package.** Every key an `animation_overlay` / `element_class: "vegetation"` entry accepts, what the importer proves, what fails the build, and the three production entries as worked examples with their derived sequences |
| `M1A_E05_PARTIAL_ACCEPTANCE.md` | The owner's per-element verdict |
| `M1A_E05_TELEMETRY.md` | The measured hardware baseline |
| `REFERENCE_M1A_E05_CONTRACT.md` | The E05 contract, for background |

Timing and phase-offset requirements, asset-format requirements, acceptance
criteria and resource estimates are all inside the contract and the coordinate
and schema references; the variation composition specifications are in both the
contract (§4) and `regions.json` (`variations`).

### Visual references — `02_visual_reference/`

| | |
|---|---|
| `background_candidate_b_480.png` | **The original approved background, byte-identical** |
| `annotated_all_regions_480.png` | **Native resolution** — candidates, the twelve locked rectangles, the current element in magenta, and every sky-adjacent foliage pixel on the panel |
| `annotated_candidates_3x.png` | **Enlarged**, 3× |
| `annotated_locked_rectangles_480.png` | **The twelve locked animation rectangles alone** |
| `annotated_moving_vs_protected_480.png` / `_3x.png` | **Proposed moving foliage in green against protected trunk and branches in yellow** |
| `variation_a_480.png` / `_4x.png`, `variation_b_*`, `variation_c_*` | One pair per variation, native and enlarged |
| `band_cost_3x.png` | The regions with **staging-band boundaries** drawn |
| `crops/A1_region_plain.png`, `_4x.png`, `_survey_annotated_4x.png` | **Per-region crops** — and likewise A2 and A3. The plain crops are **verified exact crops of the approved background, 0 differing pixels** |

### Engineering survey masks — `03_engineering_survey_masks/`

**Nine masks, three per region: foliage, bark (protected) and sky.**

> `03_engineering_survey_masks/README.md` states in its first line that these
> are **diagnostic classifications, not permitted-change masks**, prints the
> three colour thresholds so they can be judged, and lists what each
> misclassifies. The distinction the brief asks for is made in the directory
> name, the README title, every filename (`_SURVEY_`) and the package README's
> precedence table.

### Existing approved assets — `04_approved_assets/`

| | |
|---|---|
| `manifest_candidate_b.json` | **The live production manifest**, 13 entries, byte-identical |
| `background/background.png` | byte-identical |
| `e01_waterwheel/`, `e02_water/`, `e03_water/`, `e04_smoke/` | **Every approved atlas and permitted-change mask** |
| `e05_vegetation/` | Willow and flower atlases and masks, plus `timing_advisory.json` |
| `e05_canopy_baseline/` | **The current canopy**: atlas, permitted-change mask, all **14 source frames**, and the measured actual-footprint mask |

**Timing for every element is in the manifest** (`period_ms`, `rest_hold_ms`,
`phase_offset_ms`), with `cycle = frames × period_ms + rest_hold_ms` stated in
the schema reference. That is sufficient to reconstruct the full twelve-element
animated environment independently.

---

## 3. `regions.json` — the machine-readable specification

Authoritative for coordinates. Per region it carries the identifier, the
`[x,y,w,h]` rectangle, tile area, **staging-band count and band row range**,
px/band, the survey counts (foliage, sky, sky-adjacent foliage, bark), the
protected scenery note, applicable variations, and the overlap validation
result. It also exports all twelve locked rectangles, the coordinate-system
definition, the targets, the format rules and the three variations.

**The baseline is distinguished explicitly** — `is_current_production: true` on
`E05B_canopy_baseline`, and a `baseline_vs_replacement` block recording that
**A1 contains the baseline rectangle, they overlap by 1,320 px, and they must
never be simultaneously active.** They ship as mutually exclusive run-time
variants of one element slot, on the `env currents 200 | 280` precedent.

---

## 4. Specifications preserved from `11209e9`

| | |
|---|---|
| Variation A | **A1** `[126,26,92,48]` |
| Variation B | **A1 + A2** `[218,0,60,32]` |
| Variation C | **A1 + A2 + A3** `[86,74,54,58]` |
| **Target moving footprint** | **≥ 600** meaningful RGB565 pixels |
| **Stretch** | **≈ 875** |
| Format | **Complete opaque RGB565 tiles** |
| **Frame 0 and the final logical phase** | **byte-identical to the approved background crop**, whole rectangle |
| Resting holds | **explicit durations**, not frame counts |
| Deduplication | **deterministic**, derived from the pixels in RGB565, first-occurrence order |
| All approved environmental artwork | **preserved** |

**The artistic commission is not reinterpreted.** The prompt in the package is
the one issued at `11209e9`, unmodified.

---

## 5. Validation performed

A validator was run **twice** — once against the staging tree and again against
the archive **extracted into a clean directory** — and both passed with **zero
failures**.

| Check | Result |
|---|---|
| Every file referenced by `README.md` and `regions.json` exists in the archive | **pass** |
| Region coordinates in `regions.json` match the authoritative contract | **pass** — A1, A2, A3 and the baseline, including areas and band counts |
| Each candidate rectangle appears **verbatim** in the contract text | **pass** |
| All twelve locked rectangles exported, matching the live manifest exactly | **pass** |
| **A2 and A3 disjoint from every locked rectangle** | **pass** |
| **A1 overlaps only `e05_canopy`, by exactly 1,320 px** | **pass** |
| **A1 / A2 / A3 pairwise disjoint** | **pass** |
| Crop and mask dimensions match the machine-readable rectangles | **pass** — 1× and 4× crops, nine survey masks |
| **Plain crops are exact crops of the approved background** | **pass** — 0 differing pixels for all three |
| 480 × 480 diagrams are 480 × 480 | **pass** |
| **Background and all approved assets byte-identical to the repository** | **pass** — 16 files compared by SHA-256 |
| Every atlas and mask the manifest references is present | **pass** — 25 files |
| 14 canopy source frames present; canopy atlas 40 × 462 | **pass** |
| **All 84 `SHA256SUMS.txt` entries verify** | **pass** |
| `SHA256SUMS.txt` covers every file on disk | **pass** — 84 listed, 84 present |
| Archive integrity (`unzip -t`) | **pass** |
| Checksums re-verified **from inside the extracted archive** | **pass** — 84 / 84 OK |

---

## 6. Confirmation

**The art agent can complete E06-A production using only this package and the
previously issued artistic prompt** — which is itself inside the package at
`01_contract/M1A_E06A_ART_PROMPT.md`.

| What production needs | Where it is |
|---|---|
| What to draw, and why | `01_contract/M1A_E06A_ART_PROMPT.md` |
| Exact rectangles | `regions.json`, `01_contract/COORDINATE_SYSTEM.md` |
| What must not move | `02_visual_reference/annotated_moving_vs_protected_*.png`, the `_SURVEY_bark_protected` masks, `regions.json` → `protected_scenery` |
| The background to crop frame 0 from | `02_visual_reference/background_candidate_b_480.png` |
| What the three variations are | `regions.json` → `variations`, contract §4 |
| Timing and offsets | contract §5, `MANIFEST_SCHEMA.md`, `04_approved_assets/manifest_candidate_b.json` |
| The manifest to deliver | `01_contract/MANIFEST_SCHEMA.md` |
| Acceptance criteria | contract §10 |
| The full environment, to preview against | `04_approved_assets/` |

**No repository path is relied upon.** Every reference in the package resolves
inside the archive, which is what the validator's first check proves.

---

## 7. Status

| | |
|---|---|
| This export | **COMPLETE AND VERIFIED** |
| E06-A artwork | **NOT COMMISSIONED, NOT GENERATED** |
| Candidate regions | **UNCHANGED from `11209e9`** |
| Firmware | **UNMODIFIED** |
| Approved assets | **UNCHANGED** — byte-identity verified |
| Wildlife, subsequent milestones | **NOT STARTED** |
| Candidates A and C | **RETAINED** |
| **Candidate B** | **NOT the final selection** |
