# M1-A Character Animation Contract

> **SUPERSEDED IN PART, 2026-12-04.** This contract describes a **20-frame**
> character and an "anchor on the lowest drawn row" rule. Both are out of date:
>
> | This document | The approved CH02 delivery |
> |---|---|
> | 20 frames | **36** — 4 directions x (1 idle + 8 walks) |
> | anchor on the lowest drawn row | **a FIXED anchor at [16, 46]**; 18 of 36 frames reach it and none draws below it |
> | "a four-direction sheet cannot be drawn by either" | **closed.** `MovingObject::col` and `compose_region()` now select the atlas column |
> | importer compatibility uncertain | **certified**: 36 of 36 frames reconstruct exactly from the built blob |
>
> What still holds: four directions in the order down, left, right, up;
> directions across and frames down; independently authored left and right
> artwork with mirroring excluded; one sheet and one palette per character; the
> ground-plane anchor used for placement, depth sorting and shadows with the
> raster bounding box used for nothing; and no dynamic perspective scaling.
>
> Current records: `docs/art/M1A_CH02_ARTWORK_PROVENANCE.md` (the delivery and
> its acceptance), `docs/art/M1A_CH02_PILOT.md` (integration, locomotion,
> navigation), `docs/art/M1A_CH02_OCCLUSION_CONTRACT.md`.

**The technical asset and rendering contract for directional character
animation.** Agreed before production sprite sheets are commissioned, so that
finished work cannot be invalidated by a format change.

**Specification only. Nothing here is implemented.** §7 lists exactly what would
have to change in the importer and renderer, with signatures, so that
implementation is mechanical rather than exploratory.

> **Revised 2026-12-03 for Motion Study 04.** The owner's approved anatomical
> walk reference has **eight** walking frames, not four, so a character is
> **nine rows × four directions = 36 frames**. Atlases, flash figures and the
> handoff below are revised accordingly. Approval record, motion parameters, the
> four-way distinction between movement and animation, and the distance-phasing
> evaluation: **`M1A_MOTION_STUDY_04.md`**.

---

## 1. Owner approvals, recorded

| | |
|---|---|
| **CH01 — Miller** | Candidates **A, B and C approved** |
| **CH02 — Traveler** | Candidates **A, B and C approved** |
| **CH03 — Gardener** | Candidates **A, B and C approved** |
| **All nine submitted character designs** | **APPROVED** — owner, 2026-12-03 |
| The earlier refinement request for Candidate C's Traveler | **Superseded** by the owner's final approval |
| **Motion Study 04** | **APPROVED** as an anatomical motion reference, 2026-12-03. Right-facing walk; eight frames. Parameters and reconciliation: `M1A_MOTION_STUDY_04.md` |
| **Candidate B right-facing Traveler** | **APPROVED** by the owner, 2026-12-03 |
| **Candidate B Traveler, the other three directions** (toward, left, away) | **DELIVERED** as a complete four-direction package. **Owner artistic approval PENDING** |
| The nine right-facing frames in that package | **Byte-identical** to the approved pilot — independently reported |
| CH01 Miller and CH03 Gardener animation; candidates A and C animation | **NOT produced** |
| Preferred artistic direction | **Candidate B** — the owner's continued preference |
| All three candidates | **Remain active** |
| **Final candidate selection** | **NOT MADE.** No resolution strategy is selected |

**Three characters per candidate, three candidates, nine approved designs.**

> **The approved design files are not in this repository.** The approval is
> recorded on the owner's word; the artwork itself has not been received, so no
> statement anywhere in this document describes what the nine designs look like.
> Two consequences are flagged where they arise: the per-character symmetry
> determinations in §6 and the palette counts in §5 can only be answered by the
> art agent.

---

## 2. The contract in one table

| | Candidate A | Candidate B | Candidate C |
|---|---|---|---|
| Authored frame | **16 × 24** | **32 × 48** | **16 × 24** |
| `logical_scale` | **2** | **1** | **2** |
| Displayed frame | 32 × 48 | 32 × 48 | 32 × 48 |
| **Authored atlas** | **64 × 216** | **128 × 432** | **64 × 216** |
| **Displayed atlas** | 128 × 432 | 128 × 432 | 128 × 432 |
| Directions | 4 | 4 | 4 |
| Rows per direction | **9** — 1 idle + 8 walk | 9 | 9 |
| **Frames per character** | **36** | **36** | **36** |
| Scaling | exact 2× nearest neighbour | native 1:1 | exact 2× nearest neighbour |
| Storage format | indexed 8bpp | **indexed 8bpp** | indexed 8bpp |
| Palette | ≤ 32 incl. key, per character | ≤ 32 incl. key, per character | ≤ 32 incl. key, per character |
| Flash per character | **13,888 B** | **55,360 B** | **13,888 B** |

**Every candidate displays a 32 × 48 character and a 128 × 432 atlas.** They
differ only in how much resolution is authored into that space. That is the
whole point of the comparison and it is why one renderer path serves all three.

**Note that B's sprites are indexed, not RGB565**, even though B's *background*
is raw RGB565. A sprite needs a transparency key, and a 32-colour figure has no
use for 65,536 colours. Confirmed in `M1A_ANIMATION_SPEC.md` §3.

---

## 3. Sheet layout — directions across, frames down

### The grid

```
            <------------------ 4 directions = 4 x frame_width ------------------>

            +----------------+----------------+----------------+----------------+
   row 0    |    toward      |     left       |     right      |     away       |
   IDLE     |     IDLE       |     IDLE       |     IDLE       |     IDLE       |
            +================+================+================+================+
   row 1    |   walk  1      |   walk  1      |   walk  1      |   walk  1      |
   row 2    |   walk  2      |   walk  2      |   walk  2      |   walk  2      |
   row 3    |   walk  3      |   walk  3      |   walk  3      |   walk  3      |
   row 4    |   walk  4      |   walk  4      |   walk  4      |   walk  4      |
   row 5    |   walk  5      |   walk  5      |   walk  5      |   walk  5      |
   row 6    |   walk  6      |   walk  6      |   walk  6      |   walk  6      |
   row 7    |   walk  7      |   walk  7      |   walk  7      |   walk  7      |
   row 8    |   walk  8      |   walk  8      |   walk  8      |   walk  8      |
            +----------------+----------------+----------------+----------------+

            column 0          column 1         column 2         column 3
            down               left             right            up
```

- **Column = direction.** **Row = frame.** Row 0 is the idle frame; rows 1–8 are
  the approved eight-frame walk cycle.
- Atlas is exactly `frame_width × 4` wide and `frame_height × 9` tall.
  **No padding, no gutters, no margin.**
- `4 × 9 = 36` frames per character.
- **Motion Study 04 was authored right-facing.** Column 2 is therefore the
  reference column; the other three are the same gait seen from the other three
  sides, and **not** mirror copies of it (§6).

### Exact dimensions

| | A and C | B |
|---|---|---|
| Frame | 16 × 24 | 32 × 48 |
| Atlas width | 16 × 4 = **64** | 32 × 4 = **128** |
| Atlas height | 24 × 9 = **216** | 48 × 9 = **432** |
| **PNG** | **64 × 216** | **128 × 432** |

A PNG of any other size is **rejected** by the importer, which computes both
products and compares.

### Direction enumeration

The owner's names and the project's enumeration are the same four directions
under different words. **The mapping is fixed:**

| Column | Owner's name | Project name | Meaning |
|---|---|---|---|
| **0** | **toward** | `down` | Facing the viewer — the character's face |
| **1** | **left** | `left` | Moving toward −x |
| **2** | **right** | `right` | Moving toward +x |
| **3** | **away** | `up` | Facing away — the character's back |

`DIRECTIONS = ("down", "left", "right", "up")` in `tools/asset_import.py`, and
the order is **not** configurable. A sheet whose columns disagree renders a
character walking left while facing away — a defect that looks like a simulation
bug and is correspondingly hard to find. The optional `direction_order` field is
checked against the fixed order, so stating it converts a silent error into a
build failure. **Include it.**

### Frame ordering and the idle frame

| Row | Content | Shown when |
|---|---|---|
| **0** | **Idle** | The character is stationary |
| 1–8 | **The approved eight-frame heel-to-toe cycle**, alternating limbs | The character is moving |

Motion Study 04 fixes what those eight poses are; this contract fixes only where
they sit in the atlas. The approved cadence is **150 ms per pose, 1,200 ms per
cycle, 100 steps per minute, 40 displayed pixels of travel per cycle** —
recorded, with its consistency checked, in `M1A_MOTION_STUDY_04.md` §1.

**The idle frame is a dedicated row, not the first frame of the walk.** This is a
change from the earlier draft contract, which had four frames with row 0 doing
double duty, and the owner's version is better: a stopped character showing a
full stride is the commonest pixel-art tell, and sharing row 0 forces the walk
cycle to begin from a standing pose it would not otherwise choose.

| Rule | |
|---|---|
| Row 0 must be a pose that **holds indefinitely** | Feet together or planted. It is on screen whenever the character is not walking, which for a village is most of the time |
| Rows 1–8 must **loop seamlessly** | Row 8 → row 1 with no jump |
| Row 0 need not be in the walk cycle at all | It is not part of the loop |

**A separate idle *animation* — breathing, a glance — is out of scope here.** If
it is wanted later it is a second sprite sheet with its own name and palette, not
extra rows in this one, because idle and walk advance on different clocks and the
renderer cannot distinguish them inside one sheet. §5 explains why that also
costs a second palette.

**Row 0 is also what a stopped character shows under distance-phased
animation.** When a character stops, accumulated distance stops advancing and
the walk phase freezes — so the renderer must switch to row 0 rather than hold
the frozen walk pose. That is a renderer rule, not a property of the phase
table, and it is recorded in `M1A_MOTION_STUDY_04.md` §4 among the degenerate
cases.

---

## 4. Anchors, timing and movement

### Foot anchor — coordinates and scaling convention

```
   frame_width
  <----------->
  +-----------+    ^
  |    ###    |    |
  |   #####   |    |
  |    ###    |    |  frame_height
  |   #####   |    |
  |   ## ##   |    |
  |   #   #   |    |
  +---^-------+    v
      |
      foot_anchor = [x, y]   AUTHORED frame coordinates
                             y on the character's LOWEST DRAWN ROW
```

| | |
|---|---|
| Field | `foot_anchor: [x, y]` |
| **Coordinate space** | **Authored frame pixels**, origin at the frame's top-left. **Not** physical pixels, **not** sheet coordinates |
| Range | `0 ≤ x < frame_width`, `0 ≤ y < frame_height` — enforced |
| Scaling convention | The renderer multiplies by `logical_scale`. **The art agent never applies the scale** |
| Candidate A and C | anchor in 16 × 24 space, e.g. `[8, 23]` |
| Candidate B | anchor in 32 × 48 space, e.g. `[16, 47]` |

> **The anchor must be identical in all thirty-six frames.** It is where the
> character *stands*, and depth sorting uses its y. If it moves between frames,
> the character's depth changes as it walks and it will pass through scenery
> mid-stride. A walk cycle that bobs must move the **body** within the frame, not
> the anchor.

### The lowest-opaque-row rule, reconciled

**The delivered Candidate B Traveler uses `foot_anchor: [16, 46]`, and its lowest
opaque row varies from 42 to 46 across the 36 frames — only 14 coincide with row
46.** An older rule in this project said the anchor "should sit on the
character's lowest drawn row". The two need reconciling, and the resolution is
that **the older rule was right for a static sprite and wrong for an anatomical
walk cycle.**

> **A varying lowest opaque row is not a defect. It is what a heel-to-toe walk
> cycle looks like.** At mid-stance a foot is flat and the figure reaches its
> lowest row; during swing the rear foot lifts and the lowest row rises. A cycle
> whose lowest row never varied would be a cycle in which no foot ever left the
> ground.

**No approved character pixels are to be changed to satisfy the older rule.**
The rule changes instead.

### The corrected rule

The anchor represents the **ground plane**: where the feet touch when the
character stands. So:

| Condition | Verdict | Why |
|---|---|---|
| Any frame draws **below** the anchor — `lowest_row > anchor_y` | **ERROR** | A foot beneath the ground plane. The character sinks into the scenery |
| The **idle** frame's lowest row **≠** the anchor row | **WARNING** | A standing character floats or sinks by the difference. Standing is flat-footed, so these should coincide |
| A **walk** frame's lowest row is **above** the anchor | **CORRECT. No complaint** | A lifted foot. Expected in 22 of 36 frames |

**Against the delivered atlas:** anchor y = 46 and the maximum lowest row is 46,
so **nothing is drawn below the anchor and the error condition does not fire.**
The anchor is at the bottom of the figure's range, which is exactly where a
ground plane belongs. The 14 frames that coincide with row 46 are the
flat-footed ones; the other 22 have a foot lifted.

**One check cannot be made from here:** whether the **four idle frames** (row 0
of each direction) have their lowest row at exactly 46. If an idle frame's lowest
row is 42, a *standing* Traveler floats four pixels. That is the warning
condition above, it is the only anchor question that matters for this package,
and it needs the files — which are not in this repository.

### What the current importer actually checks

**Stated plainly, because §5 of the owner's review asks for it:**

| | |
|---|---|
| Today | `foot_anchor` must be inside the frame (**error**), and a **frame-0-only warning** if `anchor_y < lowest_row` |
| Against the delivered atlas | The warning **would not fire** — 46 is not above 46 — so the package passes today's check |
| **Not implemented** | The all-frames sinking **error**, the idle-frame float **warning**, and the explicit no-complaint case for lifted feet |
| Consequence | **Today's pass is not evidence.** It is a weaker check that happens not to object |

### The five positions, distinguished

The owner asked for these to be separated, and conflating any two of them
produces a specific visible defect:

| # | Position | Varies? | Used for | Conflating it would cause |
|---|---|---|---|---|
| **1** | **Fixed placement anchor** — `[16, 46]` | **Never** | Mapping the sprite into world space | — |
| **2** | **Anatomical contact position** — where the planted foot is in *this* pose | **Per frame** | Deriving `walk_phase_px` and **nothing else** | Positioning by it → the character jitters forwards and backwards every frame |
| **3** | **Raster bounding rectangle** — the tight box of opaque pixels | **Per frame**, 42–46 at the bottom and horizontally as arms and stride swing | **Nothing.** Reporting and duplicate detection only | Using it for the dirty rect → a rect that changes shape per frame, so the previous one must be remembered exactly, for a saving of a few hundred pixels. **Use the full 32 × 48 frame box** |
| **4** | **Depth-sorting position** | **Never** — it **is** the anchor's y | Ordering characters and scenery front to back | Using the bounding box → depth changes as feet lift, so a character crosses in front of the bridge mid-stride |
| **5** | **Contact shadow placement** | **Never** — anchored at **1** | Placing the ground shadow | Following the bounding box → the shadow rises and falls with the feet, reading as if glued to the foot rather than lying on the ground |

**Three of the five are the same fixed point**, and that is the design: placement,
depth sorting and shadow placement all read the anchor. Only the contact position
and the bounding rectangle vary per frame, and neither is allowed anywhere near
placement.

### Potential visible floating or sinking — what physical testing must look for

| Symptom | Cause | Magnitude |
|---|---|---|
| **A standing character floats** | An idle frame's lowest row above the anchor | Up to **4 displayed px** — 8.3% of the 48-px figure |
| **A standing character sinks** | An idle frame drawing below the anchor | Would be an **error** at import |
| **The figure bobs vertically while walking** | Correct, if the body rises and falls. **Wrong** if the whole figure shifts | Judged on the panel |
| **Feet appear to hover during swing** | **Correct anatomy** — the foot is off the ground | Up to 4 px, expected |
| **Depth order flips mid-stride** | Depth sorting read something other than the anchor | Obvious and binary |
| **The shadow detaches from the feet** | Shadow placed by bounding box rather than anchor | Obvious |

> **The hardest of these to judge is the first**, because a four-pixel float on a
> stationary character is subtle, persistent, and easy to look at for a week
> without naming. It is worth looking for deliberately, standing the Traveler
> still next to a known ground feature — the bridge deck or the path edge — rather
> than hoping to notice it.

`docs/milestones/M1A_TRAVELER_PILOT.md` makes it a named check.

### Animation timing metadata — **a new manifest field**

> **Not currently supported.** The manifest schema has no timing field of any
> kind. §7 specifies the addition.

The owner requires **independent movement and animation timing**. Two separate
numbers with two separate owners:

| | Owned by | Where it lives |
|---|---|---|
| **Movement speed** — pixels per second | The **simulation** | Code, M1-C. Not an asset property |
| **Animation cadence** — ms per walk frame | The **artwork** | A manifest field, advisory |

Proposed fields, carrying Motion Study 04's approved values:

```json
"walk_frame_ms": 150,
"walk_cycle_px": 40,
"walk_phase_px": [5, 5, 5, 5, 5, 5, 5, 5]
```

| Field | Meaning |
|---|---|
| `walk_frame_ms` | **150** — the approved baseline pose duration. **Advisory**: the fallback when distance phasing is unavailable, and the cadence for an animated-but-stationary character |
| `walk_cycle_px` | **40** — approved travel per complete cycle, in **displayed** pixels |
| `walk_phase_px` | Eight per-frame distances. Must be **positive** and **sum to `walk_cycle_px`**, or phase and distance drift apart and the feet slide slowly |

`walk_phase_px` and `walk_cycle_px` are in **displayed** pixels — the one
deliberate exception to the authored-coordinates convention used by
`foot_anchor`. The reason: the gait is the same gait in all three candidates, so
40 displayed pixels per cycle is the approved figure for A, B and C alike, and a
displayed-pixel table lets the approved numbers be copied once rather than
converted by hand to 20 authored pixels for A and C and 40 for B. **Flagged
rather than left implicit**, because an unflagged inconsistency in a coordinate
convention is how off-by-two bugs are born.

The idle frame needs no timing — it is one frame.

**A warning that follows from independence, and matters artistically.** If
cadence is fixed in milliseconds while speed varies, a character moving slowly
cycles its feet faster than it travels and appears to **skate**. The alternative
is *distance-phased* animation: advance the walk frame every *n* pixels of travel
rather than every *n* milliseconds, which makes the feet track the ground by
construction at any speed.

**Recommendation: distance-phased, with `walk_frame_ms` retained as the
cadence hint for an idle-but-animated character and as the fallback.** This is
an **M1-C renderer decision, not an art decision**.

The owner's approved **contact-adjusted** translation makes this more than a
preference, and `M1A_MOTION_STUDY_04.md` §4 works it through. The short version:

> Contact adjustment must adjust **phase**, never **position**. Advancing world
> position by each pose's own contact distance reduces foot slip at the cost of a
> character that **surges and hesitates eight times per cycle**. Advancing
> position smoothly and selecting the pose whose contact distance matches the
> distance already travelled reduces foot slip **and** keeps world velocity
> smooth. The nonuniformity lives entirely in a table that selects poses;
> position never reads it.

**What it achieves, stated without overclaiming.** Distance phasing **reduces**
foot skating; it does not eliminate it. The pose set is discrete, so each of the
eight poses is held across 5 displayed pixels of travel and a planted foot slides
up to one phase interval before the next pose takes over — **up to 5 displayed
px, or ±2.5 px about the interval midpoint.** What phasing buys is that the slip
is **bounded and speed-independent**, where time-based animation lets it
accumulate without limit. **Whether the residual slip is visible is not
established and requires physical validation** —
`M1A_MOTION_STUDY_04.md` §4a.

**Speed independence applies to slip, not to naturalness.** Cadence is fixed by
speed and stride together: with the approved 40-pixel stride,
`steps/min = 120 × speed ÷ 40`. So 33.33 px/s is 100 steps/min and **10 px/s is
30 steps/min, which is not a walk.** The approved study baseline is retained at
**33.33 px/s**, and **25–33 px/s is to be investigated as the initial production
range** — 75 to 100 steps/min, stroll to brisk. Below about 23 px/s the approved
stride stops reading as walking, and shortening the stride means different
artwork rather than different timing.

**Calm comes from behaviour, not from slow walking:** purposeful destinations,
pauses, activities and resting. `M1A_MOTION_STUDY_04.md` §2.

**What the art agent needs to supply for this to be possible at all:** which of
rows 1–8 have a foot genuinely **planted**, and ideally where. See §11.

### Direction selection, including diagonals

The simulation produces a movement delta; the renderer picks a column.

```
   dir = (|dx| > |dy|) ? (dx < 0 ? left : right)
       : (|dy| > |dx|) ? (dy < 0 ? up   : down)
       : KEEP THE CURRENT FACING          <-- the important case
```

**Dominant axis, with the tie holding the current facing.** The tie-break is not
a detail:

> On a perfect diagonal `|dx| == |dy|`, a naive rule picks a fresh direction
> every frame and the character **flickers between two facings at the frame
> rate**. That is a visible defect, it would be reported as a flickering sprite,
> and this project has already spent a milestone round on flickering sprites.

Hysteresis — keeping the current facing until one axis clearly dominates — costs
one comparison and one byte of per-character state. **Four-direction facing
cannot express a diagonal**, so the honest mitigation is at the art/route level:
routes are axis-aligned, and the importer already warns about diagonal route
segments for exactly this reason.

---

## 5. Palettes, transparency and storage

### Per-character palettes — one sheet, one palette

| Scheme | Palettes | Flash | Verdict |
|---|---|---|---|
| **All 36 frames in one atlas** | **1 per character**, 32 × 2 = **64 B** | minimal | **Required** |
| Walk and idle as separate sheets | 2 per character, 128 B | +64 B, and the two can **drift apart** | Avoid |
| One palette shared by all characters | 1 total | saves 128 B | **Rejected** — 32 colours across three characters means they cannot have distinct clothing |

**Deliver one sheet per character.** The 64 bytes are irrelevant; the reason is
palette identity. Two sheets for one character means two independently quantised
palettes, and if a colour lands at a different index in each, the character
changes shade when it stops walking. One sheet makes that impossible.

| Limit | Value |
|---|---|
| Colours per character, **including** the transparency key | **32** |
| Raisable deliberately | `"palette_limit": N` in the manifest |
| **The importer refuses to quantise** | If a sheet needs 33 colours it **fails** and names the first excess colour and its coordinate |

> **How many colours the nine approved designs actually use is unknown** — the
> files are not in this repository. If any exceeds 32, say so and raise the limit
> deliberately rather than reducing the art to fit. Silently merging an artist's
> colours is not a tool's decision.

### Transparency key

| | |
|---|---|
| Key | **magenta `#FF00FF`**, RGB565 `0xF81F` |
| **Palette index** | **always 0** — guaranteed by the importer and covered by its self-test |
| Acceptable in the PNG | fully transparent (alpha 0) **or** painted the key colour |
| **Hard edges only** | **No anti-aliasing against transparency** |

The renderer composites by **skipping** key pixels. There is no alpha blending,
so a half-transparent pixel becomes either fully drawn or fully skipped, and an
anti-aliased edge becomes a hard magenta fringe. The importer samples for
near-key pixels and warns with coordinates, because that pattern is almost always
anti-aliasing.

### Flash

| | Per character | 3 characters | Ten characters (M3) |
|---|---|---|---|
| **A** 64 × 216 indexed + palette | **13,888 B** | 41,664 B | 138,880 B |
| **B** 128 × 432 indexed + palette | **55,360 B** | **166,080 B** | 553,600 B |
| **C** 64 × 216 indexed + palette | **13,888 B** | 41,664 B | 138,880 B |
| **All three candidates, 3 characters each** | | **249,408 B** | |

| Flash budget | Bytes | Share of 16 MB |
|---|---|---|
| Current firmware, incl. three backgrounds | 1,102,396 | 6.57% |
| **+ all nine 36-frame atlases** | **1,351,804** | **8.06%** |

**Flash is not a constraint and will not become one.** Going from four walk
frames to the approved eight added **110,592 B — 0.66% of flash.** Ten
characters at B's resolution is 553,600 B, **3.30%**. Do not compromise the art
for it.

### SRAM — **zero**

| | Bytes |
|---|---|
| Character atlases in SRAM | **0** |

Frames are read **from flash in place**, one region at a time, into the
11,520-byte staging band that already exists. No sprite cache, no decompression
buffer, no second framebuffer. Static SRAM stays at 488,052 B with 19,852 B
uncommitted after the **16 KiB reserve, which is preserved**.

**This is the property that must not be traded away.** It holds only because the
sprites are flash-resident and memory-mapped — see §7's note on why no SD-backed
variant of this contract is possible.

---

## 6. Mirroring and asymmetry

### Horizontal mirroring — declarable, **not implemented**

| | |
|---|---|
| Importer | **Supports** declaring it: `directions: 3` + `mirror_left_from_right: true` |
| **Renderer** | **DOES NOT IMPLEMENT A HORIZONTAL FLIP.** Neither `draw_indexed` nor `draw_asset_region` can mirror |

> **This is an unsupported feature, stated rather than assumed.** A manifest
> declaring a 3-direction mirrored sheet validates and builds today, and the
> renderer would draw the wrong thing. §7 includes the flip in the one renderer
> change required; it is a source-x reversal and costs no SRAM.

**Requirement, not a recommendation: mirroring is not used.** The owner requires
**independently authored left-facing and right-facing artwork**, so all four
columns are authored. Three reasons now coincide: the owner's requirement;
asymmetric accessories jumping sides; and Motion Study 04 being a specific
right-facing gait rather than a bilaterally symmetric abstraction.

The declarable path stays in the importer for some future symmetrical prop, and
`draw_asset_frame()`'s `mirror` parameter stays in the specification so the
capability is not lost — **neither is used by the character set.**
`M1A_MOTION_STUDY_04.md` §6a.

### Asymmetric accessories

Mirroring a figure moves everything it carries to the other side. A satchel on
one shoulder, a tool in one hand, a hat at an angle, a parting in the hair — all
jump sides as the character turns, which reads as a glitch rather than as a turn.

| Character | Symmetrical enough to mirror? |
|---|---|
| CH01 Miller | **Unknown to this repository** |
| CH02 Traveler | **Unknown to this repository** |
| CH03 Gardener | **Unknown to this repository** |

**The design files are not here, so these cannot be answered and are not
guessed at.** They are also now **moot**: with mirroring excluded by requirement
and all four columns authored, asymmetry is a free artistic choice rather than a
constraint. A traveller with a pack on one shoulder is a better character than a
symmetrical one.

---

## 7. Required importer and renderer changes

**Identified, specified, and not implemented.** Three changes, two of them small.

### Already supported — no change needed

| Requirement | Status |
|---|---|
| Directions across, frames down | **Supported** — `w == fw × dirs`, `h == fh × frames` |
| 4 directions in the fixed order | **Supported** — `directions: 4`, `direction_order` checked |
| 5 frames per direction | **Supported** — `frames` is just a number; 5 validates today |
| Foot anchor in authored coordinates, with the lowest-row warning | **Supported** |
| Transparency key at palette index 0 | **Supported**, and self-tested |
| 32-colour limit, refusing to quantise | **Supported** |
| Per-character palette from one sheet | **Supported** — one palette per asset entry |
| `logical_scale` 1 or 2 | **Supported** |
| Flash linkage, blob packing, header generation | **Supported** |

### Change 1 — animation timing and phase metadata (importer)

Add to sprite-sheet entries, emit in the generated `Entry`, and validate:

| Field | Validation |
|---|---|
| `walk_frame_ms` | positive, sane (say 40–1000 ms) |
| `walk_cycle_px` | positive |
| `walk_phase_px` | a list of exactly `frames - 1` positive values **summing to `walk_cycle_px`** |

The sum check is the one that earns its keep: a table that does not sum to the
cycle distance makes phase and distance drift apart over time, and the symptom is
feet that slide **slowly** — the kind of defect that is invisible for the first
few seconds of looking.

**Also in change 1: duplicate-pose reporting.** Hash the 36 frames and report
pixel-identical ones **within each direction column** as an **advisory note, not
an error** — repeated poses are permitted where the resolution cannot express
intermediate motion, and the tool's job is to state the fact and let a person
judge whether it was intentional or an export slip. Identical frames *across*
directions must not be reported; they are expected.
`M1A_MOTION_STUDY_04.md` §6.

Perhaps 60 lines in total, including self-checks.

### Change 2 — a transparent index on `AssetImage` (engine)

```cpp
// engine/include/lumen/asset_image.h
struct AssetImage {
    …
    int transparent_index = kNoTransparency;  // 0 for sprites, none for backgrounds
};
```

**`AssetImage` has no transparency concept at all today**, because it was written
for opaque backgrounds. Without this, a sprite drawn through the asset path
paints its magenta key.

### Change 3 — frame-and-flip drawing (engine) — **the only real one**

**Neither existing function can draw a frame out of a 4-direction sheet.**
Precisely:

| Function | Has | Lacks |
|---|---|---|
| `draw_indexed()` | frame selection, transparency, clipping | Frames are **stacked vertically in one column** — `frame_offset(f) = f*w*h` — so it cannot address a column. And it is **hard-coded to `kScale`**, so it is **2×-only and cannot draw candidate B** |
| `draw_asset_region()` | both formats, 1× and 2×, three-way clipping, host-tested | **No source-rect selection**, and no transparency |

So the change is one new engine function:

```cpp
// Draw one frame of a sprite sheet. `src` is in AUTHORED sheet coordinates:
//   src = { dir * frame_w, frame * frame_h, frame_w, frame_h }
// `dst_x, dst_y` are PHYSICAL. `mirror` reverses source x, for a 3-direction
// sheet's left column. Returns the physical rectangle touched.
Rect draw_asset_frame(Surface& dst, const AssetImage& img, const Rect& src,
                      int dst_x, int dst_y, bool mirror = false);
```

| Property | Why it matters |
|---|---|
| Lives in `engine/` | No SDK headers, so it is **host-testable** — and a transposition or an off-by-one in frame addressing produces a sheared or wrong-facing character, which on the panel looks like an art problem |
| One function, all three candidates | The difference between A, B and C is **data** — `scale` and `format` — not control flow. That is how `draw_asset_region()` was built and why four mutations were caught by its tests |
| `draw_indexed()` is **not** modified | It serves the M0 diagnostic sprites and their regression tests. Leave it alone |

**Estimated: the function, plus 15–20 tests covering non-square frames, each
direction column, the mirror path, clipping at all four edges, and the 1× and 2×
paths.** Non-square and asymmetric fixtures are mandatory — a square fixture hid
a width/height transposition in `draw_asset_region()` until a 64×16 case was
added.

### Not required, and worth saying so

| | |
|---|---|
| A second framebuffer | Not needed. Not permitted |
| A sprite cache in SRAM | Not needed — flash is memory-mapped |
| Changes to the staging band, dirty regions or beam-aware commit | **None.** Characters are already composed this way |
| Alpha blending | Not for characters. Key-colour skipping suffices |
| microSD | **No implementation authorised.** And it could not help: §9a of `STORAGE_ARCHITECTURE.md` — sprite frames are frame-critical reads, so they are flash-resident by rule |

---

## 8. Contact shadow — evaluated, and feasible

**Owner's requirement: a small independently rendered contact shadow beneath each
character, which must not compromise staged composition or introduce visible
flickering.** Both conditions can be met, and the second one is where the work is.

### The mechanism: darken what is already there

A shadow should *darken the ground*, not *paint a grey blob* — a fixed-colour
blob is wrong over a path and wrong over grass, and worse, wrong differently as
the character walks between them. Darkening needs blending, which the renderer
does not have.

**Except for the one case that needs no blending: halving.** In RGB565:

```c
dst = (dst >> 1) & 0x7BEF;     // halve R, G and B independently
```

| | |
|---|---|
| Mask | `0x7BEF` clears bits 4, 10 and 15 — the bits that would bleed across field boundaries |
| **Verified** | **Exact for all 65,536 RGB565 values**, checked exhaustively: the result equals `(r>>1, g>>1, b>>1)` for every input |
| Cost | load, shift, and, store — **no multiply, no alpha parameter, no second source** |

A 50% darkening is a strong shadow; a softer one can stipple it (darken every
other pixel in a checker) at no extra cost. Both read correctly over any terrain
because they are a function of the terrain.

### Why it does not compromise staged composition

Compose order inside each dirty region becomes:

```
background  ──►  SHADOW DARKEN  ──►  smoke  ──►  characters, depth sorted
                 (in the staging band, in place)
```

The region is **still composed complete** before any of it reaches the
framebuffer, which is the property that fixed the M0-F blinking and is the one
that must not be touched. The shadow is one more layer inside that compose, and:

| | |
|---|---|
| Atomicity | Unchanged — the band is committed in one pass, as now |
| Beam-aware commit | Unchanged |
| **Equivalence** | A shadow derived **only from character position** keeps full-region and incremental composition bit-identical — and the existing equivalence tests assert exactly that, so a mistake here **fails a host test** rather than reaching the panel |

### Where the flicker risk actually is

**Not in the darkening. In the dirty rectangle.**

> If the shadow extends below the character's footprint and the dirty rectangle
> does not grow to include it, the shadow is drawn but never erased. The
> character walks away and **leaves a trail of shadow residue** — which is the
> same class of defect as the M0-F blinking, from the opposite direction.

Two options, and the first is strongly preferred:

| Option | Dirty-rect impact | Verdict |
|---|---|---|
| **Shadow inside the authored frame** — the art agent draws it into all nine rows, within the 16 × 24 or 32 × 48 box | **None.** It is part of the sprite | **Simplest** — but it must be *key-colour* shaped, and an authored shadow cannot darken varying terrain |
| **Shadow drawn by the renderer** beneath the anchor, as a small mask | The mover rect **must grow** to cover it | **Recommended for quality**, and the growth is the whole implementation risk |

Concrete numbers for the second option, a 24 × 6 physical ellipse under the feet:

| | |
|---|---|
| Character rect today | 32 × 48 physical |
| With the shadow | 32 × **52** |
| Movement per update at 30 FPS, at the approved 33.33 px/s | **1.11 px**, so old ∪ new is 34 × 52 |
| Ten characters, old ∪ new rects | 17,680 px = **7.7% of the panel** |
| Dirty **rectangle count** | **unchanged at 22** for ten characters, water and smoke — old and new overlap heavily at 1.11 px and merge. Still inside `kMaxDirtyRegions = 24` |
| Darkening cost, ten characters | 24 × 6 × 10 px at ~5 cycles ≈ **48 µs** |

**Checked against the approved speed rather than assumed.** 33.33 displayed px/s
is three to six times the M0 diagnostic movers' 5–10 px/s, so it was worth
recomputing; the effect is 7.2% → 7.7% of the panel and **no change to the
rectangle count, the staging band or the frame budget.**

48 µs against a mean update of 21,389 µs is **0.2%**. The cost is irrelevant; the
correctness of the rectangle is everything.

### Acceptance criteria for the shadow

| | |
|---|---|
| 1 | The shadow footprint is **inside the mover's dirty rectangle**, asserted by a host test |
| 2 | Full-region and incremental composition remain **bit-identical** with shadows enabled — the existing equivalence tests, extended |
| 3 | **A character that has moved leaves no shadow residue** — the existing residue test, extended, with multi-second steps so characters actually travel |
| 4 | Owner confirms no visible flicker or trail on the panel |
| 5 | Disable-able by one flag, so it can be A/B'd on glass |

**Not implemented, and not during M1-A.** The darkening primitive belongs in
`engine/` with the rest of the pixel arithmetic.

### Dynamic perspective scaling

**Not introduced.** Characters render at exactly 2× (A, C) or 1× (B), nearest
neighbour, at a fixed size. Per the owner's instruction, and it is also the right
default: non-integer sprite scaling on a 240-logical-pixel canvas destroys the
pixel grid that the art is authored on.

---

## 9. Artistic consistency requirements

Across all thirty-six frames of a character, these must **not** change:

| | Why it is an engineering requirement, not a style note |
|---|---|
| **Character identity** | |
| **Clothing** | |
| **Proportions** | A changing silhouette changes the footprint, and the dirty rectangle is computed from a fixed one |
| **Accessories** | |
| **Palette identity** | One sheet, one palette (§5). A colour at a different index means the character changes shade mid-walk |
| **General artistic style** | |
| **Foot anchor** | §4. A moving anchor changes depth mid-stride |
| **Frame dimensions** | Enforced by the importer |

**The approved backgrounds are used without modification.** No repaint, resize,
recolour or sharpen — the same rule that has applied since they were submitted.

**The nine approved designs are preserved as approved.** This contract specifies
the *container*: a sheet layout, a frame order, an anchor convention and a
palette budget. It asks for no change to any design, and the earlier refinement
request for Candidate C's Traveler is **superseded** by the owner's approval and
must not be reintroduced.

---

## 10. Validation criteria

### Automated — the importer, before anything is built

```bash
tools/asset_import.py validate assets/manifest_candidate_b.json
```

| Check | Error or warning |
|---|---|
| Atlas is exactly `fw × 4` by `fh × 9` | **Error**, naming the expected product |
| `directions == 4`, `frames == 9`, `direction_order` matches the fixed order | **Error** |
| `foot_anchor` inside the frame | **Error** |
| Anchor on the lowest drawn row of frame 0 | **Warning**, with the row number |
| ≤ 32 colours including the key | **Error**, naming the first excess colour and its coordinate |
| Palette index 0 is the key | Guaranteed by construction, self-tested |
| Near-key pixels | **Warning** — almost always anti-aliasing |
| **Pixel-identical poses within a direction** | **Note, never an error.** Permitted at low resolution; reported for artistic review |
| `walk_phase_px` sums to `walk_cycle_px` | **Error** |
| PNG colour type, bit depth, interlace | **Error** |

### Automated — host tests, once the renderer change exists

| | |
|---|---|
| Frame addressing | Every one of the 36 `(direction, frame)` pairs resolves to the right source rectangle, on a **non-square, asymmetric** fixture |
| Scale paths | 1× and 2× both correct, including at odd destination offsets |
| Clipping | All four edges, and fully-clipped |
| Mirror path | Source-x reversal correct, if implemented |
| Transparency | Index 0 skipped, never painted |
| Equivalence | Incremental composition bit-identical to a full compose, over hundreds of updates |
| Residue | A character that has moved leaves nothing behind — **with multi-second steps**, since characters move 5–10 px per *second* |

> The residue test is specified with long steps deliberately. An earlier version
> stepped 17–40 ms, which moved characters a fraction of a pixel, and it **passed
> against a renderer that never erased the previous position at all.** A test
> that cannot fail is worse than no test.

### Physical — the owner, on the panel

| | |
|---|---|
| Each character walks in all four directions, identifiably | |
| The eight-frame cycle reads as a walk, not a shuffle | The approved anatomy, on glass |
| **Residual foot slip is not objectionable** at the chosen production speed | Distance phasing **bounds** slip to ~5 displayed px per pose; it does not eliminate it, and **only the panel can say whether that is visible** |
| The gait reads as walking across the investigated 25–33 px/s range | 75–100 steps/min |
| Idle pose holds without twitching | |
| No residue, trail or flicker behind a moving character | |
| No shade shift between idle and walking | palette identity |
| Depth sorting correct against bridge, fence and foreground | the anchor |
| No visible direction flicker on diagonal routes | §4's hysteresis |
| Ten characters smooth | `visual bench`, against the current floor |

**Host tests cannot establish freedom from flickering.** That is physical, and it
is the owner's judgement — as it was for every visual question in M0.

---

## 10a. The current specification set — supersedes any older copy

**The delivered art package includes an outdated copy of the 20-frame
contract.** That document is superseded. The authoritative set, as of
2026-12-03:

| Document | Authority on |
|---|---|
| **`docs/art/M1A_CHARACTER_CONTRACT.md`** — this file | Atlas layout, dimensions, **36 frames**, anchors, palettes, transparency, flash and SRAM, the contact shadow, required code changes |
| **`docs/art/M1A_MOTION_STUDY_04.md`** | Approved gait parameters, the four-way architectural separation, distance phasing, **directional stride and the ground/screen projection**, repeated poses, independent left/right authorship |
| **`docs/art/M1A_ASSET_SPEC.md`** | Canvases, formats, backgrounds, regions, the manifest schema, budgets |
| **`docs/art/M1A_ANIMATION_SPEC.md`** | Direction enumeration, water-phase overlays, animation-region metadata |
| **`docs/milestones/M1A_TRAVELER_PILOT.md`** | What the importer accepts **today**, and the physical pilot plan |

**Anything stating 20 frames, 5 rows, 64 × 120 or 128 × 240 for a character
atlas is out of date.** The current figures are **36 frames, 9 rows, 64 × 216
(A and C) and 128 × 432 (B)**.

> **Before the next delivery, take the manifest requirements from
> `M1A_TRAVELER_PILOT.md` §3 rather than from this document's examples.** That
> section separates what the importer *accepts today* from what is only
> specified — and the difference matters, because the phase fields are currently
> **accepted and silently ignored** rather than rejected.

---

## 11. Concise handoff — for the art agent

**Deliver per character, per candidate: one PNG and one manifest entry.**

```
                     Candidate A        Candidate B        Candidate C
  PNG size           64 x 216           128 x 432          64 x 216
  Frame              16 x 24            32 x 48            16 x 24
  Layout             4 columns (toward, left, right, away) x 9 rows
  Row 0              IDLE - a pose that holds. NOT a stride
  Rows 1-8           the APPROVED 8-frame heel-to-toe cycle, loops row 8 -> row 1
  Gait               150 ms/pose, 1200 ms/cycle, 100 steps/min,
                     40 DISPLAYED px of travel per cycle  (Motion Study 04)
  Colours            <= 32 including magenta #FF00FF. The importer will NOT quantise
  Transparency       alpha 0 or #FF00FF. HARD EDGES - no anti-aliasing
  foot_anchor        authored frame coords, the GROUND PLANE, IDENTICAL in all 36.
                     No frame may draw BELOW it. Walk frames may draw above it -
                     that is a lifted foot. The IDLE row should sit exactly on it
  Repeats OK         identical poses within a column are PERMITTED where the
                     resolution cannot carry an intermediate. Say which repeat;
                     the importer reports them for review, not as errors
  Do not             apply the 2x scale, pad the atlas, flatten your layers,
                     mirror column 2 to make column 1, or invent a difference
                     the pixels cannot express
```

```json
{
  "name": "ch01_miller_walk",
  "kind": "sprite_sheet",
  "file": "ch01_miller_walk.png",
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

*(Candidate A and C: `frame_width` 16, `frame_height` 24, `foot_anchor` `[8, 23]`,
`logical_scale` 2. `walk_cycle_px` and `walk_phase_px` stay at 40 and eight 5s
for all three candidates — they are in **displayed** pixels, §4. The three
`walk_*` fields are the ones the importer does not accept yet — §7, change 1.)*

**The eight uniform 5s are a deliberate placeholder.** They mean "uniform
distance phasing", which is a complete and correct fallback. Replace them with
the gait's real contact distances only if you can supply them — and they must
still sum to 40.

### Run this before delivering

```bash
tools/asset_import.py validate assets/manifest_candidate_b.json
```

Errors are blocking. **Warnings you have read and consciously accepted are
fine — say so in the submission**, as the background submission did for the
resampling caveat. Silence about a warning reads as not having run the tool.

### Six things that will bite

1. **Row 0 must not be a stride.** A stopped character shows it, and a village is
   mostly stopped characters.
2. **The anchor must not move between frames.** Bob the body, not the anchor.
3. **One sheet per character, not one per animation** — two sheets means two
   palettes and a character that changes shade when it stops.
4. **No anti-aliasing against transparency.** It becomes a hard magenta fringe.
5. **Keep your layered sources.** Sixteen seasonal and time-of-day variants are a
   planning target (`M1A_ASSET_SPEC.md` §6); re-lighting layers is a fraction of
   re-deriving geometry, and a flattened file throws that away.
6. **Don't apply the 2× scale.** Author at 16 × 24 for A and C; the renderer
   scales.
7. **Don't build column 1 by mirroring column 2.** Motion Study 04 was authored
   right-facing, so column 2 is the reference — but the renderer cannot mirror
   (§6), and a left column that is a flipped right column moves every accessory
   to the wrong side. Author all four.

### Open questions for the art agent

| # | Question |
|---|---|
| 1 | Does any of the nine designs exceed **32 colours**? If so, which, and by how many — so the limit can be raised deliberately rather than the art reduced |
| 2 | Is any character asymmetric in a way that matters (satchel, tool, parting)? Informational — four authored directions make it free |
| 3 | **How many of the eight poses are distinguishable at 16 × 24?** Repeated poses are **permitted** where the resolution cannot carry an intermediate — do not invent a difference the pixels cannot express. Just say which rows repeat, so the count can inform the candidate comparison: it is exactly what A's resolution trades away. `M1A_MOTION_STUDY_04.md` §6 |
| 4 | Should the **contact shadow** be authored into the frames, or rendered? §8 recommends rendered |
| 5 | **Which of rows 1–8 have a foot genuinely planted, and where?** This is what makes distance phasing possible, and it is the only input `walk_phase_px` needs. Uniform 5s are a valid answer if the contact data is not available |
| 6 | Does the eight-frame cycle read across the investigated **25–33 px/s** range — 75 to 100 steps/min? Distance phasing bounds foot slip at any speed, but a cycle can still *read* better at one pace than another |

---

## 12. Status and scope

| | |
|---|---|
| All nine character designs | **APPROVED** by the owner, 2026-12-03 |
| **Motion Study 04** | **APPROVED as an anatomical motion reference** — `M1A_MOTION_STUDY_04.md` |
| **Candidate B right-facing Traveler** | **APPROVED** by the owner, 2026-12-03 |
| **Candidate B Traveler, toward / left / away** | **DELIVERED** as a complete four-direction atlas; independently reported preliminary validation passed. **Artistic approval PENDING — not approved** |
| Physical Traveler pilot | **PLANNED** — `docs/milestones/M1A_TRAVELER_PILOT.md`. Implementation waits on approval of the complete directional artwork |
| The remaining 3 columns, 2 characters and candidates A and C | **NOT produced** |
| Contact-adjusted translation | The owner's **preference**. **Not an approved runtime implementation** |
| The 36-frame contract and the four-way separation | **APPROVED** by the owner, 2026-12-03 |
| Distance phasing with nonuniform distances | **Evaluated and recommended.** Not implemented; an M1-C decision. **Reduces foot skating; does not eliminate it** — unvalidated physically |
| Production walking range | **25–33 px/s to investigate.** 33.33 px/s retained as the approved study baseline |
| Repeated raster poses | **Permitted**, reported for artistic review |
| Left- and right-facing artwork | **Independently authored.** Mirroring excluded by requirement |
| All three candidates | **Remain active** |
| Candidate C Traveler refinement request | **SUPERSEDED** by that approval |
| Preferred artistic direction | **Candidate B**, the owner's continued preference |
| **Final candidate selection** | **NOT MADE** |
| This contract | **Specification only.** Nothing implemented |
| Importer and renderer changes | **Identified and specified** — §7. Not written |
| Contact shadow | **Evaluated and feasible** — §8. Not written |
| Dynamic perspective scaling | **Not introduced**, per the owner |
| microSD | **No implementation authorised**, and it could not serve frame-critical sprites anyway |
| M1-B, M1-C, M1-D | **NOT STARTED** |

**Preserved unchanged:** single native 480 × 480 RGB565 framebuffer; the
11,520-byte staging band and staged complete-region composition; beam-aware
commits; 15 MHz pixel clock, divider 5, 57.726 Hz; 150 MHz rated, no
overclocking; the **16 KiB SRAM reserve**; flash-resident frame-critical assets;
no frame-critical SD reads; all accepted M0 functionality.

**M1-A stops at this handoff.**
