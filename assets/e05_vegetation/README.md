# E05 — Vegetation Movement, approved artwork and sources

> **2026-12-04: the canopy element here is RETIRED.** The owner found its
> 195-pixel moving footprint too subtle, and **E06-A Variation C replaces it**
> with three regions moving 2,363 pixels between them —
> `assets/e06a_canopy/`. `e05_canopy.png`, its mask and its 14 source frames are
> **preserved here and are no longer linked into the firmware**.
>
> **The willow and the flowers are unaffected**: the owner approved their
> intensity specifically, and their artwork and timing are locked.

**Delivered by the art agent, approved by the owner for integration 2026-12-04:**

> *"this iteration is approved for integration. i think they are on the subtler
> side and we can add more life."*

**Approval to integrate, not final acceptance of the movement intensity.** The
artwork here is the approved baseline; its amplitude must not be changed without
a further artistic review. See `docs/art/M1A_ENVIRONMENTAL_VITALITY.md`.

---

## Production assets

| File | |
|---|---|
| `e05_willow.png` | 43 × 1022 — **14 source frames** of 43 × 73, origin `[405,83]` |
| ~~`e05_canopy.png`~~ | 40 × 462 — 14 source frames of 40 × 33, origin `[159,35]`. **RETIRED, not in the firmware.** Superseded by `assets/e06a_canopy/` |
| `e05_flowers.png` | 40 × 455 — **13 source frames** of 40 × 35, origin `[144,432]` |
| `e05_*_mask.png` | Permitted-change masks, one frame each: 1,559 / 328 / 596 px |
| `timing_advisory.json` | The art agent's phase durations, resting holds and cycle offsets. **Integrated as delivered** |
| `art_agent_checks.json` | The art agent's own measurements |
| `PACKAGE_SHA256SUMS.txt` | 219 entries, all verified |

**The firmware stores fewer frames than these atlases hold.** The importer
deduplicates in RGB565 and derives the logical-phase → runtime-frame sequence
from the pixels: 14 → 9, 14 → 6, 13 → 9, saving **63,710 B (39.5%)**.

| | Source | Runtime | Sequence |
|---|---|---|---|
| willow | 14 | **9** | `[0,0,0,1,2,3,4,5,6,7,0,8,0,0]` |
| canopy | 14 | **6** | `[0,0,0,1,2,3,4,2,5,0,0,0,0,0]` |
| flowers | 13 | **9** | `[0,0,1,2,3,4,5,6,7,0,8,0,0]` |

## Timing, as approved

| | Phase | Gust | Resting hold | Cycle | Offset |
|---|---|---|---|---|---|
| **E05-A willow** | 200 ms | 2,800 ms | **2,200 ms** | **5,000 ms** | 0 |
| **E05-B canopy** | 220 ms | 3,080 ms | **3,100 ms** | **6,180 ms** | 440 ms |
| **E05-C flowers** | 220 ms | 2,860 ms | **3,300 ms** | **6,160 ms** | 880 ms |

**The canopy's 3,100 ms hold is 14.09 phases of 220 ms.** It is carried exactly
as a duration; rounding it to a whole number of phases would change an approved
timing.

## The property these assets are built on

> **Frame 0 and the final source frame are byte-identical to the approved
> background over the whole rectangle — mask included.**

Proven at build time for all three (`_validate_rest_frames()` in
`tools/asset_import.py`). It is what makes the scene at rest the approved artwork
pixel for pixel, a sway incapable of leaving a residue, and restoration exact by
construction rather than by care.

**No other element class is asked for this and none could satisfy it**: water
and smoke never rest, so their frame 0 is a motion phase.

## Sources, preserved

| | |
|---|---|
| `SOURCE_frames/` | The 41 individual frame PNGs. **Verified equivalent to the atlases**, zero pixel mismatches |
| `SOURCE_editable/` | 41 OpenRaster files — the art agent's layered originals |
| `SOURCE_*_actual_footprint.png` | The *measured* moving footprint, against the *declared* permitted mask: 875 / 195 / 404 px against 1,559 / 328 / 596 |
| `SOURCE_build_e05.py` | The art agent's own build script, for reference |
| `annotations/` | A 480×480 permitted-change overlay, a 960-px region diagram, and rest-versus-breeze comparisons |
| `previews_small/` | Per-element loops at native and enlarged scale |

**The full-scene animated previews are not committed** — they are 114 MB of the
116 MiB package, and the package itself exceeds GitHub's 100 MiB per-file limit.
The archive is kept beside the repository at
`../art-archives/LUMEN_E05_B_review.zip`, SHA-256
`75d6bc5d3eff836e9059ac6d34dcbfadb6cfaeae7a9abbce3b8ce641ac1a2b87`.

`PACKAGE_SHA256SUMS.txt` here carries all **219** per-file checksums, so every
committed asset above stays verifiable against the original delivery without
needing the archive.

## Measured

| | Max tip displacement | Moving footprint | Share of its rectangle |
|---|---|---|---|
| willow | 2.65 px | 875 px | 27.9% |
| canopy | **1.95 px** | **195 px** | 14.8% |
| flowers | 2.05 px | 404 px | 28.9% |
| **All three** | | **1,474 px** | **0.64% of the panel** |

**This is the baseline a future iteration is compared against**, which is why it
is recorded here rather than inferred later.

## Not animated, and not commissioned

The great tree's main canopy (24,700 px for the top-left box alone), the blossom
tree, the riverbank bank below the pool, the garden beds, the cottage ivy and
window boxes, the hillside and the conifers.

**The riverbank's tall white flower spires are deliberately left still:** their
tops, `y 370–389`, belong to the locked `e03_c_pool` rectangle and are proven
stationary there, so a swaying spire would break at `y = 390`. The delivered
flowers element sits at `y 432–466` and avoids the collision rather than
contesting it.

**Reconciliation against the contract:** `docs/art/M1A_E05_INTEGRATION.md` §2.
