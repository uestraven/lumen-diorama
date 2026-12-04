# LUMEN — M1-A E06-C: Ambient Birds, Technical Contract

| | |
|---|---|
| Status | **PREPARATION ONLY.** Documentation, feasibility and artistic handoff |
| Authorised | Owner brief, 2026-12-04 — birds are the next artistic priority |
| Not authorised | Production bird artwork, autonomous behaviour, implementation |
| Depends on | `v0.2.7-m1a-e06b1`, the shared moving-object foundation — **birds reuse it; there is no bird renderer** |
| Every figure here | Computed by `tools/e06c_survey.py` from the approved Candidate B background. Re-run it; nothing is quoted from memory |

---

## 0. The finding that shapes everything else

**Willowbrook's sky is a wedge in the top-right corner, and a bird cannot cross
the panel.**

| Measured | |
|---|---|
| Open sky | **19,702 px — 8.55% of the panel** |
| Deepest sky row | **149.** There is no open sky below it, anywhere |
| Columns with sky at row 0 | **204 of 480** — only x 276–479 |
| Left-edge openings | **NONE at any sprite height** |
| Right-edge openings | rows **0–55** only |
| Altitudes at which any sprite crosses all 480 columns | **NONE, at every height from 8 to 24 px** |
| Widest corridor at h=12 | **234 px**, less than half the panel |

The great tree's foliage reaches row 0 on the left; the cottage, the mill and
the hillside close the middle and bottom. So the familiar ambient-bird
idea — *a bird drifts in from one side and out of the other* — **is not
available in this artwork**. Entry and exit must both happen in the top-right:
through the top edge between x 276 and 479, or through the right edge between
rows 0 and 55.

This is not a limitation to work around quietly. It is the single fact the
artistic commission has to be built on, because it determines what a bird's
path can be.

### Two classifier mistakes, recorded because they nearly became design

**"Sky is blue" does not work here.** Measured: the tailrace at (116, 294) is
`(170, 213, 250)` and open sky at (300, 40) is `(113, 180, 252)`. **The river is
lighter and bluer than the sky.** A colour-only classifier called 40.9% of the
tailrace rectangle and 35.3% of the lower outflow "sky", which would have
authorised a flight corridor along the river at row 437 — a bird swimming.

**"Sky is everything above the first non-sky pixel in each column" inherits the
same error** and adds another: it reports *zero* sky for all 276 columns whose
row 0 is foliage, when those columns have plenty of sky lower down, reached
sideways.

**Open sky is therefore defined structurally: the sky-coloured region
4-connected to the top edge of the frame.** The river is blue but is not
reachable from row 0 without passing through roofs, hills and foliage, so it is
excluded by construction rather than by a threshold that happens to work. 13,352
sky-coloured pixels are rejected by connectivity — and that figure is the size
of the mistake avoided.

`assets/e06c_prep/annotated_sky_480.png` shows accepted sky in green and
rejected sky-coloured pixels in red. The red region *is* the river.

---

## 1. The survey

### Sky by horizontal band

| Rows | Open sky | % of band |
|---|---|---|
| 0–29 | 6,485 px | 45.0% |
| 30–59 | 7,368 px | 51.2% |
| 60–89 | 4,300 px | 29.9% |
| 90–119 | 1,486 px | 10.3% |
| 120–149 | 63 px | 0.4% |
| 150–479 | **0 px** | **0.0%** |

### The skyline, and why a single horizon number is meaningless here

276 columns have no sky at row 0; the sky in those columns is reached laterally
from the right. 61 columns contain **more than one** separate run of sky — gaps
between a roof and an overhanging branch. Both facts make a per-column horizon
the wrong model, so the survey works from per-column **spans**
(`assets/e06c_prep/sky_spans.json`).

### Which approved animated elements sit **inside** the sky

| Element | Rect | Open sky inside | |
|---|---|---|---|
| `e04_smoke` | `[318,15,42,49]` | **1,957 px — 95.1%** | the plume is almost entirely sky |
| `e06a_canopy_main` | `[126,26,92,48]` | 2,014 px — 45.6% | |
| `e06a_canopy_lower` | `[86,74,54,58]` | 1,291 px — 41.2% | |
| `e06a_canopy_tip` | `[218,0,60,32]` | 503 px — 26.2% | |
| the other ten | | **0 px — 0.0%** | water, flowers, willow: all below the sky |

**So a bird in the sky will cross animated elements, and the shared compositor
is not optional.** This is exactly the case E06-B.1 was built for: a sprite
leaving a position over the smoke must have that rectangle restored to the
smoke's *current* frame, not to the static background.

---

## 2. Flight corridors

A corridor is a horizontal band in which a sprite of a given height fits
entirely inside open sky at every column along its length.

### The trade-off: length against altitude freedom

Measured at h=12, for corridors ending at the right edge:

| x range | Travel | Altitudes available (top row) |
|---|---|---|
| 246–479 | 234 px | **3** — y 27–29 |
| 276–479 | **204 px** | **20** — y 10–29 |
| 300–479 | 180 px | 30 — y 0–29 |

**x ≥ 276 is where the artwork itself puts the corridor**: 276 is exactly where
the top-edge opening begins, and it buys 20 rows of altitude freedom for 30 px
of travel. The extra 30 px of width at x=246 costs 17 of the 20 altitudes, which
would make "gently varying altitude" impossible.

### The three named corridors

| | Altitude (top row) | x range | Travel | Crosses |
|---|---|---|---|---|
| **C1 — main** | y 10–29, **recommend 24** | 276–479 | **204 px** | `e04_smoke` 42 columns, `e06a_canopy_tip` 2 columns |
| **C2 — low left wedge** | y ≈ 101 | 78–160 | 83 px | `e06a_canopy_lower` **54 of 83 columns** |
| **C3 — high right** | y 0–29 | 300–479 | 180 px | `e04_smoke` 42 columns |

**C1 is the pilot corridor.** 204 px of travel, 20 rows of altitude freedom,
both ends at a frame boundary, and 21.6% of its length over an animated
element — enough to exercise the shared compositor, not so much that a defect
would be hard to localise.

**C2 is not recommended for the pilot.** 65% of it is over the animated canopy,
it is only 83 px long, and it ends in mid-air at both ends — a bird would have
to appear and vanish inside the frame.

### Band alignment is a cost lever worth 2×

The staging band is 12 physical rows, and **synchronisation is paid per band,
not per region**. A 12-row sprite that straddles a band boundary costs two band
commits; one that sits inside a band costs one.

| Top row | Rows occupied | Bands | Corridor clear at x 276–479? |
|---|---|---|---|
| y = 12 | 12–23 | **1** | **yes** |
| y = 24 | 24–35 | **1** | **yes** |
| y = 27 | 27–38 | 2 | yes |
| y = 0, 36, 48 | | 1 | **no** — blocked |

**Two of the twenty available altitudes cost half the band commits of the other
eighteen: y = 12 and y = 24.** Recommend **y = 24** as the pilot's nominal
altitude, with excursions inside y 10–29 accepted as costing a second band.

This is a recommendation, not a constraint on the artwork: the art agent
authors frames, and the altitude is the renderer's choice.

---

## 3. Sprite scale, derived from this environment

The scene's scale is **28 px/m**, from a 48-px character at 1.7 m
(`M1A_E06B_CONTRACT.md` §1). At that scale:

| Species | Real body | Real wingspan | Body px | **Wingspan px, realistic** |
|---|---|---|---|---|
| Barn swallow | 17–19 cm | 32–35 cm | 4.9 | **9.2** |
| House sparrow | 14–16 cm | 19–25 cm | 4.2 | **6.2** |
| Collared dove | 30–34 cm | 47–55 cm | 9.0 | **14.3** |

**A realistic bird is 6–14 px of wingspan — usable, unlike the butterfly.** The
butterfly's realistic 2.0 px was unusable and forced a deliberate ~6×
stylisation. A dove at 14.3 px needs no stylisation at all; a sparrow at 6.2 px
needs a little.

### The ≥600 moving-pixel target does NOT transfer to birds

That figure was derived for **in-place vegetation sway** — the canopy's 195 px
failed, the flowers' 404 px passed, A3's 527 px against a hillside passed. It
measures the moving area of foliage that stays where it is.

**A bird translates.** It changes position by whole pixels every few frames and
crosses 204 px of panel. Translation across tens of pixels and 2 px of sway are
different perceptual cues, and nothing in the project's evidence licenses
applying a sway threshold to a moving object. A 18×10 sprite has ~90 opaque
pixels, far below 600, and will be plainly visible because it *moves across the
sky*.

**Stated as an explicit assumption to be tested on hardware, not as a
conclusion.** §9's acceptance criteria put it first.

### Recommended dimensions

| | Canvas | Drawn wingspan | Stylisation | Flash, both directions, 10 frames |
|---|---|---|---|---|
| **BR01 swallow** | **18 × 10** | 16 px | 1.7× | 1,800 B |
| **BR02 sparrow** | **14 × 10** | 12 px | 1.9× | 1,400 B |
| **BR03 dove** | **22 × 12** | 20 px | 1.4× | 2,640 B |
| **Maximum permitted** | **24 × 14** | | | |

All three species, both directions, 10 frames each, plus a 256-entry palette:
**6,352 B — 0.0379% of flash.** Artwork cost is not a consideration here.

A **consistent stylisation factor across species** matters more than hitting any
single figure: the sparrow must read as smaller than the dove by about the ratio
a viewer expects, which the realistic figures already give (6.2 : 9.2 : 14.3).
Do not flatten them to a common size.

`assets/e06c_prep/bird_scale_6x.png` shows all three against a 16×18 flower head
and a 32×48 character — **as plain boxes**. The silhouette is the art agent's
decision and a drawn shape here would prejudge it.

---

## 4. The three proposed directions, assessed against this artwork

**Proposed artistic directions, not approved production designs.**

| | Suitability here |
|---|---|
| **BR01 Swallow** | **Best fit for C1.** Agile, horizontal, fast flight suits a 204-px corridor crossed in a couple of seconds. A pointed silhouette reads at 16 px. Its natural flight is low and sweeping — which this artwork cannot offer, since there is no sky below row 149 |
| **BR02 Sparrow** | **Weakest at this scale.** 12 px of rounded silhouette against a textured canopy edge is the hardest of the three to read, and a lively wingbeat at 14×10 has few pixels to express it. A village sparrow belongs on a roof or a fence — which is perching, deferred |
| **BR03 Dove** | **Best readability, and gliding is nearly free.** 20 px of wingspan against sky is unmistakable, and a glide is one held frame: no redraw while the position changes only sub-pixel. Broad slow wings suit the project's "calm, not busy" constraint better than a swallow's flicker |

**Recommendation for the pilot: BR03 dove, or BR01 swallow.** The dove if
readability and calm are the priority; the swallow if the owner wants the
movement to feel like wildlife rather than ornament. **The sparrow is not
recommended as the first species** — not because it is wrong, but because its
strengths are perching and liveliness, and both are deferred.

The owner chooses. This is an engineering readability assessment, not an
artistic one.

---

## 5. Animation requirements

| Required | |
|---|---|
| **Left-facing and right-facing flight** | Authored independently. Horizontal mirroring is declarable in the manifest and **unimplemented in the renderer** — a mirrored sheet validates, builds and renders wrongly. For characters the owner already requires independent artwork; birds inherit that |
| **Wingbeat cycle** | 4 frames minimum: up, mid-down, down, mid-up. Not 2 — a two-frame beat reads as a flicker |
| **Wings-up and wings-down extremes** | Both present in the cycle, and both must read at native size |
| **Glide** | 1 held frame, wings extended. **The cheapest state in the system**: a held frame with sub-pixel motion marks nothing dirty |
| **Optional, for later** | Takeoff and landing, 2 frames each. Author them if convenient; nothing will read them in the pilot |

**Priority is horizontal flight with gently varying altitude.** C1 offers 20
rows of altitude freedom over 204 px of travel, so altitude variation is a
real, usable degree of freedom — not a decoration.

### Additional orientations are not justified

Diving, climbing and banking would each need their own authored frames, and the
corridor is 20 rows deep over 204 columns: the steepest path the artwork permits
is about 1 row of altitude per 10 of travel. **At that gradient a dedicated
climb pose would be indistinguishable from level flight.** Assessed and
excluded, not deferred.

### Pivot stability

**The pivot must not move during the wingbeat.** It is the point the object's
position places, and if it shifts between frames the bird jitters while hovering
in place — a defect the project has already paid for once, in the character
contract's fixed anchor.

| | |
|---|---|
| **Pivot** | The **body centre**, at the wing root. Identical in every frame of every species |
| **Depth reference** | Not meaningful for a flyer. `ObjLayer::kAir` decides order, and `layer` is compared **before** depth |
| **The importer's `foot_anchor`** | Carries both meanings and warns when they conflict. For a bird they *do* conflict: set it to the sprite's lowest drawn row to satisfy the depth check, and state the body-centre pivot separately. `MovingObject` holds the two apart — `object <slot>` prints them on separate lines |

### No runtime rotation or deformation

Not required and not available. **World-space trajectory is independent of
sprite animation**: the wingbeat advances on its own clock and the position
advances on the behaviour's, exactly as `AnimPhase` and `MovingObject` already
separate them. A bird's path may curve; its artwork never rotates.

---

## 6. Proposed ambient behaviour

**Not implemented. Not authorised. A specification for a later task.**

| | |
|---|---|
| **Individual bird** | The pilot. One bird, one corridor, one crossing |
| **Two together** | Same corridor, 20–40 px apart, altitudes differing by 3–6 rows, **independent wingbeat phases** |
| **Small flock, 3–5** | Needs a region, not a line. The largest rectangle entirely inside open sky is **`[280, 0, 200, 41]` — 8,200 px**, which holds five 18×10 sprites with natural spacing and room to drift |
| **Smooth paths** | Sub-pixel 8.8 position, already in `MovingObject`. Quarter-pixel steps cross a pixel boundary every fourth update, which is what makes motion smooth rather than steppy |
| **Natural spacing** | A minimum separation the spawner enforces; no collision system |
| **Gliding** | Occasional, 0.5–2 s, a held frame |
| **Variable intervals and quiet periods** | **The most important behavioural requirement.** *LUMEN is not a game the user plays. It is a world the user observes* — a bird every few seconds is traffic. Proposed: a crossing every **90–300 s**, with the interval drawn fresh each time |
| **Natural entry and exit** | Both ends of C1 are at a frame boundary, so a bird enters and leaves off-panel. **No fade, no pop** |

### Deferred, explicitly

Perching, nesting, ground movement, interaction with buildings. All need either
a surface the artwork does not currently offer a sprite, or behaviour that is
not ambient.

### The pilot is one bird

Pairs and flocks are **subsequent expansions subject to physical performance and
artistic approval**. The pool and the dirty list both have room (§8); what has
not been measured is anything at all on hardware.

---

## 7. Future simulation compatibility

**Activation policy stays independent of rendering**, on the seam that already
exists for smoke: `env_smoke_set_active()` is the precedent, and M4 replaces a
caller rather than reaching into the renderer.

| Future input | Compatible? | How |
|---|---|---|
| Time of day | Yes | the spawner's interval and species, chosen at spawn time |
| Seasons | Yes | which species are eligible |
| Weather | Yes | suppress spawning; a bird already in flight finishes its crossing |
| Wind | Yes | the trajectory's horizontal rate. **Never a sprite transform** — `M4_WIND_STATE.md`: a wind state *selects* between authored sequences, it never scales, shears or deforms a frame at run time |
| Ambient event scheduling | Yes | one more client of the same spawner |

**None of these is implemented, and none may be.**

### The pilot must work with no valid RTC

**Nothing in the bird path may consult the RTC.** Same reason as smoke and
vegetation: a bird that stopped appearing because the clock was unset would be a
visible symptom of a missing battery, which `POWER_AND_TIME.md` forbids. The
pilot's interval derives from elapsed time since boot, as every other animation
in the project does.

---

## 8. Resource analysis

### Capacity — and the pool binds before the dirty list

| Workload | Objects | Rects before merging | Pool | |
|---|---|---|---|---|
| 1 bird | 1 | 16 | 1/16 | |
| 2 birds | 2 | 18 | 2/16 | |
| 5 birds | 5 | 24 | 5/16 | |
| 5 birds + 10 inhabitants | 15 | 44 | 15/16 | |
| **5 birds + 10 inhabitants + 2 butterflies** | **17** | 48 | **17/16** | **OVER POOL** |

**`kMaxDirtyRegions = 64` is not the constraint; `kMaxMovingObjects = 16` is.**
The full projected population exceeds the pool by one slot while using only 48
of 64 dirty regions. A full pool **refuses** a spawn and returns −1, and
`scene report` counts refusals — so the failure is visible rather than silent,
and for ambient wildlife dropping a spawn is the correct behaviour.

**Do not raise the pool on the strength of this table.** The projection assumes
simultaneity that the behaviour specification is designed to avoid: quiet
periods, one bird at a time in the pilot, and flocks as a later expansion. The
right response when it is reached is a spawn priority — an inhabitant must never
lose a slot to a bird — not a bigger array.

### Memory

| | |
|---|---|
| Flash, all three species, both directions | **6,352 B — 0.0379%** of 16 MB |
| **Static SRAM** | **0 new bytes.** The pool is already allocated at 16 slots and already measured at 1,484 B. Artwork is flash-resident and read in place |
| Stack | **0 new bytes.** `DirtyList` is already 1,032 B at 64 regions |
| **The 16 KiB safety reserve** | **Untouched.** 32,944 B free, 16,560 B above the reserve |

A bird costs **no SRAM at all**. That is worth stating plainly, because it is
the property that makes the shared pool the right architecture.

### Composition and band cost — host estimates

| | |
|---|---|
| Sprite rectangles per update | 2 — previous and current. Merged when they overlap, which at quarter-pixel motion is most updates |
| **Band commits, band-aligned (y = 12 or 24)** | **1 per rectangle** |
| Band commits, misaligned (y = 27) | 2 per rectangle |
| Animated elements under C1 | `e04_smoke` over 42 of 204 columns, `e06a_canopy_tip` over 2 — **21.6% of the corridor** |
| Composition in those columns | background + smoke at its current frame + the sprite. The case E06-B.1 exists for |
| Dirty area per bird per update | ≤ 2 × 18 × 10 = **360 px, 0.16% of the panel**, before merging |

**Every figure in this subsection is a host estimate.** Nothing about
composition time, band cost, beam waits or achieved frame rate has been measured
with a bird on the board, because no bird exists. The measured references are
the twelve-element session and the **partial** fourteen-element record; the
E06-B.1 paced mode is the instrument that would produce the rest, and **no
capture from it has been supplied**.

### Paced application performance

The paced mode reports requested, achieved and drawn rates, missed deadlines,
worst overrun and worst update against the 33,333 µs budget at 30 FPS. The
nearest existing evidence is **18,709 µs worst update at fourteen elements with
nothing moving — 56.1% of the period** — and that was measured in the *unpaced*
environment mode, so it is not an achieved frame rate. **A bird's cost on top of
it is unmeasured.**

---

## 9. Occlusion, and the pilot's honest limitation

**Foreground occlusion remains unimplemented.** The importer can carry a
representation — `occlusion_mask`, one bit per pixel packed little-endian,
`y * width + x`, a set bit meaning *foreground occludes here*, 28,800 B for
480×480 — **no renderer has ever read one, and Candidate B supplies none.**
`SceneState::occlusion` is a named hook that is always null.

**Consequence: a bird draws in front of everything, including the great tree.**

### How the pilot avoids the problem instead of solving it

A corridor is *defined* as all-open-sky at every column, so a bird flying inside
one never overlaps scenery at all — and the question of what should be in front
of what never arises.

> **A note on a tautology I nearly published.** The first version of the
> occlusion diagram shaded "corridor pixels that overlap scenery" and found
> **zero**, which looked like a result. It is not: a corridor is defined as
> all-sky, so zero was arithmetically guaranteed. The diagram was replaced with
> the **altitude-clearance** profile, which answers a real question —
> `assets/e06c_prep/annotated_clearance_c1_480.png`.

So the real constraint is the **altitude envelope**, measured along C1:

| | |
|---|---|
| Sky above the band, minimum across C1 | **0 rows** at y=27 |
| Sky below the band, minimum across C1 | **2 rows** at y=27 |
| **Altitudes at which the whole corridor is clear** | **y 10–29 — 20 rows** |

**A bird must stay inside y 10–29 on C1.** Leaving that envelope puts the sprite
over the canopy or a roof with no occlusion mask, and it would visibly fly *in
front of* the great tree.

### Can a bird fly through a building?

**Not on C1 or C3, by construction** — every pixel of both is open sky. **C2 is
different**: 54 of its 83 columns pass over `e06a_canopy_lower`, so a bird there
would be drawn in front of the canopy. That is one reason C2 is excluded from
the pilot.

### Limitations of the first pilot, stated for the record

| | |
|---|---|
| Birds cannot cross the panel | No full-width corridor exists at any height |
| Entry and exit are both top-right | Top edge x 276–479, right edge rows 0–55 |
| Altitude is confined to y 10–29 on C1 | 20 of 480 rows |
| No bird may pass behind anything | Occlusion unimplemented; corridors avoid the question |
| No perching, landing or ground contact | Deferred |
| The left two-thirds of the sky is unusable for a crossing | It is reachable, but only as a dead end |

---

## 10. Shared-renderer compatibility

**Birds need no new rendering code.** Assessed against `v0.2.7-m1a-e06b1`:

| Mechanism | Status |
|---|---|
| Bounded object pool, 16 slots, no allocation | **exists** |
| Transparent indexed sprite blit with a key | **exists** |
| Sub-pixel 8.8 position | **exists** |
| Previous + current dirty rectangles | **exists** |
| Transitive rectangle merging | **exists** |
| `compose_region()` — background + every element at its **current** frame + sprites | **exists.** The reason a bird may cross the smoke |
| Staged, beam-aware commit | **exists** |
| Draw order with a layer byte — `ObjLayer::kAir` | **exists** |
| Appearance-change tracking, so a gliding bird costs nothing | **exists** |
| Paced mode reporting a real application rate | **exists** |
| **Foreground occlusion** | **does not exist** |
| **Spawn/despawn scheduling with intervals** | **does not exist** — behaviour, not rendering |
| **Spawn priority, so an inhabitant never loses a slot** | **does not exist**. Needed before the combined population, not before the pilot |

**Do not implement a separate bird renderer.** A bird is a `MovingObject` with
`ObjLayer::kAir`, a wing-root pivot, and a behaviour that lives outside the
renderer — the same statement already true of butterflies and inhabitants.

---

## 11. Physical acceptance criteria

To be run on the shared-renderer build once bird artwork exists. **Every one of
these is a question for the board, not for the host.**

### Artistic

1. The bird reads as a bird at native size, against sky **and** against the
   canopy edge.
2. The wingbeat reads as flight, not as a flicker.
3. The glide reads as a glide.
4. Altitude variation over the crossing reads as natural flight.
5. The crossing does not draw attention away from the scenery.
6. **Quiet periods feel like quiet, not like something broken.**
7. Entry and exit at the frame edge read as arrival and departure.

### Engineering

8. **No trail.** Nothing is left behind the bird anywhere on its path.
9. **Crossing the chimney smoke leaves the smoke animating** — not a frozen
   rectangle. This is the single most important engineering check, and C1 was
   chosen so that it happens on 42 of 204 columns.
10. No flicker in stationary scenery.
11. No tearing.
12. The bird is never drawn over the great tree or a roof.
13. `scene report` / `env brief`: `ovf 0`, `ndj 0`, `refused 0`.
14. Worst update inside the 33,333 µs budget, with **missed deadlines reported
    whatever they are**.
15. A 30-minute soak with no reset, `dmaerr 0`, `stall 0`.
16. **`memory` captured**, so the stack figure is a measurement.

### The assumption that must be tested first

17. **A ~90-opaque-pixel translating sprite is clearly visible**, despite being
    far below the ≥600 moving-pixel target that governs vegetation sway. If this
    fails, the sprite dimensions are wrong and §3 must be redone — which is why
    it is listed as an assumption rather than assumed.

---

## 12. Recommended implementation sequence

| | | Gate |
|---|---|---|
| **1** | **Complete the E06-B.1 physical validation.** It is the foundation birds reuse, and nothing has run on hardware | Owner session |
| **2** | Owner selects a species direction and approves the commission | Owner |
| **3** | Art agent delivers **one** species, **one** direction, wingbeat + glide | Artistic review |
| **4** | Integrate as a single bird on C1 at y=24, driven by a fixed deterministic path — no behaviour | Host tests, pixel-exact against the reference compositor |
| **5** | Physical validation of the single bird, including the smoke crossing | Owner session |
| **6** | Add the second direction and the bounded spawner with quiet periods | Owner session |
| **7** | Pairs, then flocks, each with its own measurement | Owner |
| **8** | Spawn priority, before birds and inhabitants coexist | — |
| **later** | Occlusion, perching, weather coupling | Not scheduled |

**Step 1 is a hard gate.** Building birds on an unvalidated foundation would
mean a bird defect and a renderer defect arriving together with no way to tell
them apart.

---

## 13. What this contract does not do

| | |
|---|---|
| Prescribe a species | Three directions assessed; the owner chooses |
| Approve any artwork | None exists. The scale diagram is plain boxes |
| Implement anything | No firmware was modified |
| Authorise behaviour | The spawner is specified, not written |
| Fix the sprite dimensions | 18×10 / 14×10 / 22×12 recommended, 24×14 the ceiling, all subject to §11.17 |
| Claim any hardware figure | Every performance number here is a host estimate |

**Related:** `docs/architecture/MOVING_OBJECTS.md`,
`docs/milestones/M1A_E06B1_INTEGRATION.md` (the foundation),
`docs/milestones/M1A_E06B1_PHYSICAL_VALIDATION.md` (the gate),
`docs/art/M1A_E06B_CONTRACT.md` (butterflies, paused — scale derivation in §1),
`docs/milestones/M1A_E05_TELEMETRY.md` and `M1A_E06A_TELEMETRY.md` (the two
hardware records), `docs/architecture/M4_WIND_STATE.md`,
`docs/architecture/POWER_AND_TIME.md`.
