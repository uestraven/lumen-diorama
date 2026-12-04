# E06-A — Passing Breeze: approved canopy artwork

**Variation C, approved by the owner 2026-12-04.** Variations A and B were
**excluded as standalone configurations**; A1 and A2 remain approved
**components** of C, and no standalone A or B production configuration exists.

**This replaces the E05-B canopy**, whose 195-pixel moving footprint the owner
found too subtle. The retired element's artwork is preserved in
`historical/` and in `assets/e05_vegetation/`, and is **not linked into the
firmware**.

---

## Production assets

| File | |
|---|---|
| `e06a_canopy_main.png` | **A1**, 92 × 768 — 16 source frames of 92 × 48, origin `[126,26]` |
| `e06a_canopy_tip.png` | **A2**, 60 × 512 — 16 frames of 60 × 32, origin `[218,0]` |
| `e06a_canopy_lower.png` | **A3**, 54 × 928 — 16 frames of 54 × 58, origin `[86,74]` |
| `e06a_canopy_*_mask.png` | Permitted-change masks: 2,530 / 1,299 / 1,073 px |
| `timing_and_placement.json` | The art agent's authoritative timing, offsets and per-region measurements |
| `checks.json` | The art agent's own verification record |
| `PACKAGE_SHA256SUMS.txt` | 391 entries, all verified |
| `ART_AGENT_README.md` | The art agent's delivery notes |

**The firmware stores fewer frames than these atlases hold.** The importer
deduplicates in RGB565 and derives the sequence from the pixels:

| | Source | Runtime | Sequence |
|---|---|---|---|
| **A1 main** | 16 | **9** | `[0,0,0,1,2,3,4,5,4,6,7,8,0,0,0,0]` |
| **A2 tip** | 16 | **10** | `[0,0,1,2,3,4,5,6,5,7,8,9,0,0,0,0]` |
| **A3 lower** | 16 | **10** | `[0,0,1,2,3,4,5,6,5,7,8,9,0,0,0,0]` |

**122,448 B saved — 40.4%** of the raw 302,976 B.

## Timing — one cycle, ordered offsets

| | Phase | Gust | Resting hold | **Cycle** | **Offset** | Role |
|---|---|---|---|---|---|---|
| **A3 lower** | 200 ms | 3,200 ms | 2,800 ms | **6,000 ms** | **1,000 ms** | **leads** |
| **A1 main** | 200 ms | 3,200 ms | 2,800 ms | **6,000 ms** | **500 ms** | +500 ms |
| **A2 tip** | 200 ms | 3,200 ms | 2,800 ms | **6,000 ms** | **0 ms** | +500 ms again |

> **A larger offset LEADS.** The offset is added before the modulo, so an
> element with a larger offset sits further along its cycle. That is what makes
> the gust travel outward from the trunk.

**The visible departure spacing is 700 ms then 300 ms**, not 500 and 500 —
because A1's sequence has three leading rest steps where A2's and A3's have two,
so A1 begins moving one 200 ms step later than its offset alone implies. **The
order is the approved one; the spacing is the artwork's.**

## Measured

| | Rect | Area | Bands | px/band | **Moving footprint** | Mask | Max displacement |
|---|---|---|---|---|---|---|---|
| **A1** | `[126,26,92,48]` | 4,416 | 5 | **883** | **1,088 px** | 2,530 | 2.65 px |
| **A2** | `[218,0,60,32]` | 1,920 | 3 | 640 | **748 px** | 1,299 | 2.90 px |
| **A3** | `[86,74,54,58]` | 3,132 | 5 | 626 | **527 px** | 1,073 | 2.60 px |
| | | **9,468** | **13** | | **2,363 px** | | |

| Against the E05 references | |
|---|---|
| The retired canopy, which **failed** | 195 px |
| The flowers, which **passed** | 404 px |
| The design target | 600 px |
| **Every region here clears both references**, and the three together move **12×** the retired element's footprint | |

### Silhouette extent, verified

Leaves move **into** sky, which is the point — but the canopy's outline must not
read as growing. Measured per frame against the resting frame's own foliage
extent:

| | Max left extension | Max right extension | Summed leaf-run width |
|---|---|---|---|
| A1 | 0 px | **4 px** | +1.1% |
| A2 | 0 px | **3 px** | +1.9% |
| A3 | **8 px** | 2 px | +2.0% |

**A leaf leaning, not a canopy growing.** `annotations/*_silhouette_extent.json`
carries the art agent's per-row record.

## The property these assets are built on

> **Frame 0 and the final source frame are byte-identical to the approved
> background over the whole rectangle — mask included.**

Proven at build time for all three. Rest *is* the approved art, the sway cannot
leave a residue, and restoration is exact by construction.

## Sources, preserved

| | |
|---|---|
| `SOURCE_frames/A1,A2,A3/` | The 48 individual frame PNGs. **Verified equivalent to the atlases**, zero pixel mismatches |
| `SOURCE_editable/` | The art agent's layered originals |
| `SOURCE_masks/` | Per region: `permitted`, `actual_rgb565`, `selected_foliage`, `protected_structure` |
| `annotations/` | A 480-px permitted-mask overlay, a 960-px region diagram, and per-region silhouette-extent JSON |
| `previews_small/` | Rest-versus-peak stills and native/enlarged loops for C and the baseline |
| `historical/` | **The four delivered manifests** — baseline, A, B and C — and the A and B preview loops. **Unselected variation metadata, preserved as the brief requires** |

**The full-scene previews are not committed** — they are 230 MB of the 251 MB
package. The archive stays outside the repository; see
`docs/art/M1A_E06A_INTEGRATION.md`.

## Not in E06-A

Any change to the willow or the flowers, which the owner approved at their
delivered intensity. Any change to the eight water animations or the chimney
smoke. Butterflies, birds, falling leaves, aquatic life, weather, characters.

**Candidate B remains the owner's preliminary artistic preference, not the final
resolution-strategy selection.**
