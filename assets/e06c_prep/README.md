# E06-C Bird Preparation — Diagrams and Data

Everything here is **generated**, from the approved Candidate B background,
by two committed scripts:

```
python3 -I tools/e06c_survey.py      # the figures
python3 -I tools/e06c_diagrams.py    # the pictures
```

Both read the artwork **read-only** and write only into this directory. Re-run
them and nothing in `docs/art/M1A_E06C_CONTRACT.md` should change — that is the
point. The E03 river rectangles taught the lesson: a coordinate table did not
reveal that four of them overlapped something, and the annotated picture did.

---

## Diagrams

| File | What it shows |
|---|---|
| `annotated_sky_480.png` | **Look at this first.** Green is open sky a bird may occupy — 19,702 px, 8.55% of the panel, none of it below row 149. **Red is the trap:** 13,352 pixels that are sky-*coloured* but are not sky. The red region is the river. Yellow outlines mark the four animated elements that sit *inside* the sky; grey outlines the ten that do not |
| `annotated_corridors_480.png` | The three corridors at sprite height 12, in cyan, with the entry and exit openings in magenta. Dashed yellow marks animated elements a corridor crosses. The labels state the hard constraints: top edge open only x 276–479, right edge only rows 0–55, **no left-edge opening at any height, and no full-width crossing at all** |
| `annotated_corridor_c1_3x.png` | C1 — the pilot corridor — enlarged 3×. Rows 0–59, columns 246–479 |
| `annotated_clearance_c1_480.png` | How much altitude slack a bird has on C1: green the 12-row band, blue the sky above it, orange the sky below. The usable envelope is **y 10–29, 20 rows** |
| `bird_scale_6x.png` | The three proposed sizes as **plain boxes**, beside a 16×18 flower head and a 32×48 character, all at native scale enlarged 6×. Boxes deliberately: the silhouette is the art agent's decision and a shape drawn here would prejudge it |

### A diagram that was deleted, and why

An earlier `annotated_occlusion_risk_480.png` shaded "corridor pixels that
overlap scenery" and found **zero**. That looked like a result and was not one:
a corridor is *defined* as all-open-sky, so zero was arithmetically guaranteed.
It was replaced by `annotated_clearance_c1_480.png`, which answers a question
with a contingent answer.

---

## Data

| File | Contents |
|---|---|
| `survey.json` | Every surveyed figure: sky totals, per-band sky, per-height corridors, edge openings, leftward reach, the largest clear box, and the open-sky content of all fourteen animated rectangles |
| `sky_spans.json` | Per-column contiguous runs of open sky. **61 columns have more than one**, which is why a single "horizon" per column is the wrong model for this artwork |
| `clearance_c1.json` | Per-column altitude slack above and below C1's band |
| `open_sky_mask.pbm` | The open-sky mask itself, 1 bit per pixel. `1` (black) means **not** sky, per the PBM convention |

---

## How "open sky" is defined, and two definitions that failed

**Open sky is the sky-coloured region 4-connected to the top edge of the frame.**

Two earlier definitions were wrong in ways that would have become design:

**"Sky is blue."** Measured on this background, the tailrace at (116, 294) is
`(170, 213, 250)` and open sky at (300, 40) is `(113, 180, 252)` — **the water
is lighter and bluer than the sky.** A colour-only test called 40.9% of the
tailrace rectangle and 35.3% of the lower outflow "sky", which would have
authorised a flight corridor along the river at row 437.

**"Sky is everything above the first non-sky pixel in each column."** Inherits
that error wherever scenery sits above water, and adds another: it reports zero
sky for all 276 columns whose row 0 is foliage, when those columns have plenty
of sky lower down, reached sideways.

Connectivity fixes both. The river is blue but is not reachable from row 0
without passing through roofs, hills and foliage, so it is excluded **by
construction** rather than by a threshold that happens to work. 4-connected
rather than 8-connected, because a one-pixel diagonal thread is not a gap a
sprite can be drawn through.

---

## The headline figures

| | |
|---|---|
| Open sky | **19,702 px — 8.55%** of the panel |
| Sky-coloured pixels rejected by connectivity | **13,352** — the size of the mistake avoided |
| Deepest open-sky row | **149** |
| Columns with sky at row 0 | **204 of 480** (x 276–479) |
| Left-edge openings at h=12 | **none** |
| Right-edge openings at h=12 | rows **0–55** |
| Full-width crossing altitudes | **none**, at every height from 8 to 24 px |
| Widest corridor at h=12 | **234 px** at y 27–29, x 246–479 |
| Recommended corridor **C1** | y **10–29**, x **276–479** — **204 px** of travel with 20 rows of altitude freedom |
| Band-aligned altitudes on C1 | **y = 12 and y = 24** — one band commit instead of two |
| Largest rectangle entirely inside sky | **`[280, 0, 200, 41]` — 8,200 px.** Bounds a flock |
| Animated elements inside the sky | `e04_smoke` **95.1%**, `e06a_canopy_main` 45.6%, `e06a_canopy_lower` 41.2%, `e06a_canopy_tip` 26.2%. The other ten: **0%** |
