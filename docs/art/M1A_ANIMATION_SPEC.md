# M1-A Animation Specification — confirmed formats for character art

**For the art agent. Read this before producing any animation.** It answers the
four questions the owner required to be settled before final animation
production begins:

| # | Question | Answer | §|
|---|---|---|---|
| 1 | Which character movement directions are supported? | **Four: down, left, right, up.** Three with left mirrored is also accepted | §2 |
| 2 | How is a sprite sheet laid out? | **Directions across columns, animation frames down rows** | §3 |
| 3 | What is the water-phase manifest format? | `kind: "animation_overlay"`, phases stacked vertically, `origin` + `opaque` | §4 |
| 4 | What animation-region metadata is required? | A `regions` block: `water`, `smoke`, `walkable`, `occlusion` | §5 |

> **Partly superseded, 2026-12-03.** The owner's character contract, revised for
> the approved **Motion Study 04**, fixes the frame count at **9 rows per
> direction — one idle plus eight walk, thirty-six frames per character** — where
> this document originally specified four.
> **`M1A_CHARACTER_CONTRACT.md` is the authority** on frame count, idle
> representation, timing metadata, mirroring support and the contact shadow.
> Everything else here stands, and the sections below have been corrected in
> place.

**These are not proposals.** Every rule below is implemented as validation in
`tools/asset_import.py` and covered by its self-test (`scripts/check_tools.sh`).
If the importer accepts your manifest, the format is right; if it rejects it, the
message says what to change. **The tool is the specification** — this document
explains the reasoning, which the error messages cannot.

This supersedes nothing in `M1A_ASSET_SPEC.md`; it extends §5 and §6 of it with
the parts that only matter once something moves.

---

## 1. Scope, and what is still undecided

**What this settles:** the *format* of character and environment animation, so
production can start without a format change invalidating finished work.

**What this does not settle:**

| Still open | Who decides |
|---|---|
| Which candidate (A, B or C) is built on | **The owner.** Preliminary preference is B; the final selection is pending |
| Whether the backgrounds need revision first | **The owner** |
| How many characters, and who they are | M3. For M1-A, animation exists to make the comparison honest |
| Walk speed in pixels per second | Engineering, from the simulation; the art does not fix it |
| Seasonal and time-of-day variants, and seasonal costumes | A **planning target** only — sixteen principal backgrounds, `M1A_ASSET_SPEC.md` §6. Not authorised, and not to be produced now |
| Translucent weather effects — rain veils, fog | Need alpha blending, which the renderer does not have. `STORAGE_ARCHITECTURE.md` §9c. **Do not deliver assets that depend on translucency** |

**If the owner selects a candidate other than B, or asks for background
revisions, the formats in this document do not change.** That is the point of
settling them now: a sprite sheet authored to §3 is valid for any candidate, and
only its pixel dimensions follow from the choice.

> **Do not produce animation for all three candidates.** Wait for the owner's
> selection. Producing three sets triples the work and two thirds of it is
> discarded. The one thing worth doing before the selection is deciding what
> the characters *are*.

---

## 2. Character movement directions

### Four directions, named and ordered

```
down    toward the viewer      (the character's face)
left    toward -x
right   toward +x
up      away from the viewer   (the character's back)
```

**That order is fixed.** `DIRECTIONS = ("down", "left", "right", "up")` in the
importer, and the sheet's columns must be in it. A sheet whose columns disagree
renders a character walking left while facing up, which looks like a bug in the
simulation rather than a mistake in the art, and is correspondingly hard to
find. The importer checks an optional `direction_order` field against the fixed
order and rejects a mismatch, so you can state the order explicitly and have it
verified rather than trusted.

### Why four and not eight

Eight-direction facing is **rejected**, for reasons that are about the world
rather than the renderer:

1. **The routes are axis-aligned.** Willowbrook's paths run along the stream and
   across the bridge; the importer warns about diagonal route segments because
   four-direction facing renders them on the dominant axis and the character
   appears to slide. Diagonals are not needed because the paths do not have them.
2. **Twice the art for the least-seen frames.** Eight directions doubles every
   character's sheet, and the four diagonal sets are the ones a glancing viewer
   never resolves.
3. **It is a one-way door the art cannot reopen cheaply.** Going from four to
   eight later means re-authoring every character. Going from eight to four
   means throwing half of it away. Four is the direction that stays cheap.

Flash is not the reason — flash is not a constraint (§6). The reason is that
eight directions buys nothing the composition can show.

### Three directions, with left mirrored — **not used by the characters**

> **The owner requires independently authored left-facing and right-facing
> artwork** for the character set, and the renderer implements no horizontal
> flip. The mechanism below is retained for some future symmetrical prop.
> `M1A_MOTION_STUDY_04.md` §6a.

Permitted and reasonable: author `down`, `right`, `up` and set

```json
"directions": 3,
"mirror_left_from_right": true
```

The renderer flips the `right` column horizontally for `left`. This saves a
quarter of the work per character and is invisible for a symmetrical figure.

**Do not use it for an asymmetrical character** — a satchel on one shoulder, a
tool carried in one hand, a parting in the hair. Those jump sides as the
character turns, and it reads as a glitch. Mirroring is a judgement about the
character, not a global setting; mix mirrored and four-direction characters
freely in the same build.

The importer requires the flag when `directions` is 3 (so a sheet one column
short cannot be read as a four-direction sheet with a missing column) and
forbids it otherwise.

### One direction

`"directions": 1` is still valid, and is the layout the M0 diagnostic sprites
use. It is for something that never turns — a stationary animated prop, a bird
on a roof. It is **not** appropriate for a walking inhabitant.

### Idle, and what happens when a character stops

**Superseded by the owner's contract, 2026-12-03: row 0 is a dedicated idle
frame and rows 1–8 are the approved Motion Study 04 walk cycle — nine rows,
thirty-six frames per character.** See `M1A_CHARACTER_CONTRACT.md` §3, which is the authority.

The earlier draft had four rows with row 0 doing double duty as both the idle
pose and the first frame of the walk. The owner's version is better: sharing row
0 forces the walk cycle to begin from a standing pose it would not otherwise
choose, and a cycle bent to that constraint is a worse cycle.

**What has not changed is why row 0 matters.** A standing character shows row 0
of whichever direction it last faced, and a village is mostly standing
characters, so it must be a pose that holds — feet together or planted, never
mid-stride. A walk cycle whose idle frame is a full stride leaves stopped
characters frozen in one, which is the single most common pixel-art animation
tell.

If you want a distinct idle *animation* — breathing, a glance — deliver it as a
**second sprite sheet** with its own name (`ch01_miller_idle`), not as extra rows
in the walk sheet. Walk frames and idle frames advance on different clocks and a
renderer cannot tell them apart inside one sheet. Note the cost: a second sheet
means a **second independently quantised palette**, and a colour landing at a
different index means the character changes shade when it stops
(`M1A_CHARACTER_CONTRACT.md` §5).

---

## 3. Sprite-sheet representation

### Directions across, frames down

```
                  <------------ width = frame_width x directions ------------>

                  +--------------+--------------+--------------+--------------+
  ^               |  down        |  left        |  right       |  up          |
  |               |    IDLE      |    IDLE      |    IDLE      |    IDLE      |   <- row 0
  |               +--------------+--------------+--------------+--------------+
  |               |  down        |  left        |  right       |  up          |
  |               |   walk 1     |   walk 1     |   walk 1     |   walk 1     |
height =          +--------------+--------------+--------------+--------------+
frame_height      |   walk 2     |   walk 2     |   walk 2     |   walk 2     |
x 9 rows          +--------------+--------------+--------------+--------------+
  |               |   walk 3     |   walk 3     |   walk 3     |   walk 3     |
  |               |   walk 4     |   walk 4     |   walk 4     |   walk 4     |
  |               |   walk 5     |   walk 5     |   walk 5     |   walk 5     |
  |               |   walk 6     |   walk 6     |   walk 6     |   walk 6     |
  |               |   walk 7     |   walk 7     |   walk 7     |   walk 7     |
  v               |   walk 8     |   walk 8     |   walk 8     |   walk 8     |
                  +--------------+--------------+--------------+--------------+
```

- **Column index = direction**, in the fixed order of §2.
- **Row index = animation frame**, 0 first.
- The sheet is exactly `frame_width × directions` wide and
  `frame_height × frames` tall — **`frame_width × 4` by `frame_height × 9`**
  under the owner's contract. **No padding, no gutters, no margin.** The
  importer computes both products and rejects any other size.

### Why this way round

A frame is addressed as `(direction, frame)` → `(column, row)`, and the renderer
reads one frame per character per update. Putting directions across means the
four poses of the *same* animation frame are adjacent in memory, which is the
access pattern when several characters facing different ways are composed into
the same band. The alternative — frames across, directions down — is equally
easy to write and worse to read, and choosing arbitrarily would mean
re-authoring later to fix it.

Secondary reason, and the one you will feel: **a vertical strip is easier to
check**. Scroll down a column and you see one walk cycle. Scroll across a row
and you see the same instant from four sides. Both reviews are useful; this
layout makes both possible by scrolling in a straight line.

### Frame counts

| Animation | Rows | Note |
|---|---|---|
| **Idle** | **1** — row 0 | A pose that holds indefinitely |
| **Walk cycle** | **8** — rows 1–8 | The approved Motion Study 04 heel-to-toe cycle, alternating limbs, looping row 8 → row 1 |
| **Total per character** | **9 rows × 4 directions = 36 frames** | The owner's contract |
| Idle *animation* | 2–4, **separate sheet** | Optional, out of scope here; costs a second palette |
| Work animation (M3) | Not yet specified | Do not produce for M1-A |

**Eight walk frames is the owner's approved anatomical reference**, superseding
this document's earlier four. At candidate A and C's 16 × 24 some of the eight
may rasterise identically, and **that is permitted**: repeated poses are reported
for artistic review, never treated as defects. Which rows repeat is useful input
to the candidate comparison rather than a reason to change the count.
`M1A_MOTION_STUDY_04.md` §6.

### Dimensions per candidate

| | Frame size | Atlas size (4 directions × **9** rows) | `logical_scale` |
|---|---|---|---|
| **A** — classic 16-bit | 16 × 24 logical | **64 × 216** | `2` |
| **B** — native | 32 × 48 physical | **128 × 432** | `1` |
| **C** — mixed | 16 × 24 logical | **64 × 216** | `2` |

All three display a **32 × 48** character and a **128 × 432** atlas. They differ
only in how much resolution is authored into that space.

**Sprites are stored indexed 8bpp in every candidate, including B.** Only
backgrounds differ in format — B's background is raw RGB565, but a sprite needs
a transparency key and a 32-colour figure has no use for 65,536 of them. So the
palette limits in `M1A_ASSET_SPEC.md` §4 apply to B's characters exactly as they
do to A's.

A and C characters are authored at **logical** resolution and drawn at exact 2×;
every authored pixel becomes a 2×2 block. B characters are authored at
**physical** resolution, 1:1. These are the same figure at the same apparent
size — A and C simply have half the resolution to say it in.

### Foot anchor — unchanged, and still the thing that breaks silently

`foot_anchor: [x, y]` in **frame coordinates**, on the character's lowest drawn
row. Depth sorting uses the anchor's y, so a wrong anchor puts a character in
front of the bridge it should be behind. The importer warns if the anchor sits
above the lowest non-transparent row of frame 0.

**The anchor must be identical in every frame and every direction.** A walk
cycle that bobs should bob by moving the *body* up within the frame, not by
moving the anchor — the anchor is where the character stands, and if it moves,
the character's depth changes as it walks and it will pass through scenery
mid-stride. This is checked for frame 0 only; the rest is on you.

### Manifest entry

```json
{
  "name": "villager_miller_walk",
  "kind": "sprite_sheet",
  "file": "villager_miller_walk.png",
  "frame_width": 32,
  "frame_height": 48,
  "frames": 9,
  "directions": 4,
  "direction_order": ["down", "left", "right", "up"],
  "foot_anchor": [16, 47],
  "walk_frame_ms": 150,
  "walk_cycle_px": 40,
  "walk_phase_px": [5, 5, 5, 5, 5, 5, 5, 5],
  "logical_scale": 1
}
```

The three `walk_*` fields are the ones the importer does **not** accept yet —
`M1A_CHARACTER_CONTRACT.md` §7, change 1.

`direction_order` is optional and checked when present. Include it: it costs one
line and converts a silent mistake into a build failure.

---

## 4. Water-phase manifest format

### One asset, phases stacked vertically

Animated water, smoke and any other cycling environment overlay use
`kind: "animation_overlay"`:

```json
{
  "name": "water_millpond",
  "kind": "animation_overlay",
  "file": "water_millpond.png",
  "frame_width": 140,
  "frame_height": 102,
  "frames": 4,
  "origin": [45, 270],
  "opaque": true,
  "logical_scale": 1
}
```

```
   +------------------+
   |   phase 0        |   <- frame_width wide, frame_height tall
   +------------------+
   |   phase 1        |
   +------------------+
   |   phase 2        |
   +------------------+
   |   phase 3        |
   +------------------+
   width = frame_width exactly; ONE column
```

**Single column, phases downward.** Unlike a sprite sheet there is no direction
axis, so the sheet is exactly `frame_width` wide. The importer rejects anything
wider, because a two-column overlay would silently be read as a one-column
overlay of twice the height and half the phases.

### The fields, and why each is mandatory

| Field | Meaning | Why it cannot be defaulted |
|---|---|---|
| `origin` | `[x, y]` where the overlay's top-left sits on the background, in **that background's authored coordinates** | The overlay is a patch, not a full screen. Without an origin the renderer does not know where the pond is. Checked against the canvas so an off-canvas origin fails at build time, not as a corrupt band |
| `frames` | number of phases, **≥ 2** | One phase is a static asset; declaring it as an animation would make the renderer dirty that region forever for no visible change |
| `opaque` | `true` if every pixel is drawn, `false` if the overlay has transparency | This decides whether the renderer writes the whole patch unconditionally or tests every pixel against the transparency key first. Guessing it wrong is either a performance loss or a visible hole |

`opaque` is **required, not defaulted**, because both values are correct for
something: water fills its rectangle (`true`); smoke does not (`false`). A
default would be right half the time and wrong silently the other half. The
importer samples the image and rejects an `opaque: true` asset that has
transparent pixels — so a mis-declared water patch fails the build rather than
rendering with holes in it.

### Water: what belongs inside the rectangle

**Only pixels that change.** Everything inside an overlay rectangle is
recomposed on every phase change, so stationary scenery caught inside it is
redrawn repeatedly. Redrawing identical pixels is invisible *if* they are
genuinely identical — but any difference between phases, including a single
dithered pixel of bank or stonework, becomes a flicker at the phase rate. M0
spent an entire round on flicker of exactly this kind; do not reintroduce it
from the art side.

Practical consequence:

- **Several tight rectangles beat one loose one.** Three small pools cost less
  and risk less than one rectangle containing them, the banks and the bridge.
- **Mill wheel, stonework, reeds and banks stay in the background**, not in the
  overlay, unless they are themselves animating.
- The importer warns when a water region exceeds one sixth of the canvas. The
  preliminary estimates in `assets/m1a_review/preliminary_regions.json` trip
  this warning; they were visual estimates and are not approved data.

### Phase count and rate

| | Value | Note |
|---|---|---|
| Water phases | **4** | Must loop seamlessly: phase 3 → phase 0 with no jump |
| Smoke phases | 4–8 | A rising puff cycle; `opaque: false` |
| Phase rate | **engineering's decision, not the art's** | Expect roughly 2–6 phases/second. Do not author assuming a rate |

A four-phase loop that only reads correctly at one speed is a loop with a
timing bug in it. Check yours at 2/s and at 6/s.

### Smoke clearance

Smoke needs **at least 20 logical rows (40 physical) of clear sky above the
chimney**. `MIN_SMOKE_CLEARANCE = 20` in the importer, which warns below it.

**Candidate A currently has 19.** One row short, flagged to the owner in the
comparison procedure, not silently corrected — the artwork is not modified
without approval. If A is selected, either the chimney moves down a row or the
smoke is one row shorter; both are the owner's call, and neither is a problem
until A is selected.

---

## 5. Animation-region metadata

### The block

Regions go in the **candidate manifest**, not in a separate file, so the
importer validates them in the same pass that converts the art and they cannot
drift apart:

```json
{
  "schema": 1,
  "candidate": "B",
  "region_scale": 1,
  "regions": {
    "water": [
      { "name": "mill_cascade",   "rect": [98, 221, 62, 65] },
      { "name": "upstream_pool",  "rect": [45, 270, 140, 102] },
      { "name": "downstream_pool","rect": [287, 386, 193, 94] }
    ],
    "smoke": [
      { "name": "cottage_chimney", "rect": [299, 8, 24, 40], "clear_rows": 40 }
    ],
    "walkable": [
      { "name": "main_path", "width": 40,
        "polyline": [[256, 479], [256, 400], [420, 400], [420, 200]] }
    ],
    "occlusion": [
      { "name": "bridge_parapet", "rect": [180, 350, 200, 40] }
    ]
  },
  "assets": [ "..." ]
}
```

`region_scale`: **1** for regions in 480×480 physical coordinates, **2** for
240×240 logical. Declare it explicitly. A region list at the wrong scale is
off by a factor of two, which puts the pond in the sky, and is the kind of
mistake that is obvious on the panel and invisible in the JSON.

### The four kinds

| Kind | Shape | Required fields | What it is for |
|---|---|---|---|
| `water` | rectangle | `name`, `rect` | Where an animated water overlay sits. Tight — see §4 |
| `smoke` | rectangle | `name`, `rect`, `clear_rows` | The chimney mouth and the clear sky above it |
| `walkable` | polyline + width | `name`, `polyline`, `width` | Where characters may stand. **Routes, not navigation data** |
| `occlusion` | rectangle | `rect` | Scenery a character passes behind |

All coordinates are validated against the canvas; anything running outside it is
a build error, not a warning.

### Walkable routes

A polyline of at least two points plus a `width`. The polyline is the centre
line of the walkable strip; `width` is how far a character may stray either side.

The importer warns about two things:

- **A route narrower than a character** (16 logical / 32 physical). A character
  on a route narrower than itself overlaps the scenery on both sides
  permanently, which reads as the character walking through the hedge.
- **A diagonal segment.** Four-direction facing renders a diagonal on the
  dominant axis, so the character slides sideways while facing forward.
  Axis-aligned segments with corners look deliberate; diagonals look broken.

> **These are routes, not approved navigation data.** The importer checks they
> are well-formed and plausible; it cannot check that a character walking one
> looks right. That is M1-D's job, with sprites on the panel. The preliminary
> polylines in `assets/m1a_review/` are explicitly illustrative — the art agent
> said so — and several of their segments are diagonal.

### Occlusion

Two mechanisms, and you choose per candidate:

1. **Occlusion rectangles** in the regions block — cheap, coarse, and enough for
   a bridge parapet or a fence.
2. **An occlusion mask** (`kind: "occlusion_mask"`, a full 480×480 black/white
   image) — exact, and what you need for a tree whose leaves a character should
   pass behind in a ragged outline.

Deliver rectangles if they suffice. A mask costs 230,400 bytes of flash (which
is affordable) and your time (which is the real cost).

---

## 6. Budgets — still not the constraint

| | Flash | SRAM |
|---|---|---|
| Three candidate backgrounds, as shipped | 979,224 B (5.84%) | **0** |
| Ten characters, 4 directions × 4 frames, candidate B (32×48, indexed 8bpp) | ≈ 245,760 B | **0** |
| Ten characters, candidate A or C (16×24, indexed 8bpp) | ≈ 61,440 B | **0** |
| Water + smoke overlays, 4 phases | ≈ 150,000 B | **0** |
| **Everything above, together** | **≈ 1.4 MB — 8.5% of 16 MB** | **0** |

**Assets cost zero SRAM.** They are read from flash in place, a region at a
time, into the 11,520-byte staging band that already exists. There is no asset
cache, no decompression buffer and no second framebuffer, and there will not be
one — static SRAM is already 93% committed by the framebuffer.

So: **do not compromise the art for flash.** Twelve characters instead of ten,
six walk frames instead of four, a mask instead of rectangles — all affordable.
What is *not* affordable is SRAM, and nothing you deliver spends any.

The one real cost of more animation is **composition time**: every animated
region is recomposed when it changes, and that is CPU. The ten-character
benchmark exists to measure it, and the measured figures are in
`docs/milestones/M1A_PLAN.md` §6. It is not close to the limit yet.

---

## 7. Checking your work before handing it over

```bash
tools/asset_import.py validate assets/manifest_candidate_b.json
```

Every rule in this document is in there. It reports errors with the asset name
and the specific dimension that disagrees, and advisory notes for the things
that are legal but probably wrong (loose water rectangles, short smoke
clearance, narrow routes, diagonal segments, anchors above the lowest drawn
row).

```bash
tools/asset_import.py build assets/manifest_candidate_b.json
```

Converts, packs and emits the blob and header. If `build` succeeds, the firmware
will link it.

**An asset set that does not pass `validate` is not ready to hand over**, and a
note you have read and consciously accepted is fine — say so in the submission,
as the previous submission did for the resampling caveat. Silence about a note
reads as not having run the tool.

---

## 8. Open questions for the art agent

Answer these in the submission; none blocks starting work on the characters
themselves.

1. **Mirroring**: which characters are symmetrical enough for `directions: 3`?
2. **Walk frame count**: 4 for everyone, or 6 for a distinctive gait?
3. **Idle**: a separate idle sheet, or frame 0 standing in?
4. **Occlusion**: rectangles or a mask, per candidate?
5. **Water decomposition**: how many rectangles, and can each be tight enough to
   contain nothing stationary?
6. **Candidate A's chimney**: if A is selected, move the chimney or shorten the
   smoke?

---

## 9. What this document does not authorise

| | |
|---|---|
| Producing animation before the owner selects a candidate | §1. The selection is pending |
| Producing animation for all three candidates | §1 |
| Modifying the submitted backgrounds | Owner approval required, including the A chimney row |
| Treating the preliminary regions as approved | `assets/m1a_review/preliminary_regions.json` is visual estimation |
| Eight-direction facing | §2, rejected with reasons |
| Changing the formats above | They are implemented and tested; a change is a code change with the owner's agreement |
