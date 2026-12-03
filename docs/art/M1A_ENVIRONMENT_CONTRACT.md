# M1-A Environmental Animation Contract

**The technical asset and rendering contract for environmental animation**,
agreed before artwork production begins.

> **LUMEN is primarily a living diorama. The environment must feel alive
> independently of its inhabitants.** Environmental animation is reprioritised
> ahead of further character animation production, by owner decision,
> 2026-12-03.

**Specification only. Nothing here is implemented.** §10 lists exactly what
would have to change, with signatures. §4 identifies four architectural
conflicts that must be settled **before** artwork is produced.

> **APPROVED by the owner, 2026-12-03, subject to clarifications**, all
> incorporated below. Three of them changed figures or conclusions in this
> document and are flagged where they land:
>
> | Clarification | Where |
> |---|---|
> | The waterwheel region is **`[76, 184, 86, 90]`**, 7,740 px, hub ≈ `[105, 230]` | §3a — **all budgets recalculated** |
> | The validator must check against an **explicit permitted-change mask**, not merely diff phases | §4b, §10 — **my phase-diff proposal was insufficient** |
> | **My 27.7%-against-25% comparison was wrong** | §7a — corrected, and the worst case is **above** the costed figure, not on it |
> | Evaluate **indexed and RGB565** for the wheel | §4b — measured: indexed cannot preserve pixel-identity here |
> | Waterfall/wheel **composition ordering**; the foreground wall must occlude | §4c — they **overlap by 42% of the tile** |
> | Masked overlays approved; **art agent supplies authoritative masks** | §3, §4a |
> | **Begin with the waterwheel alone**; do not commission everything at once | §13 |
> | **Do not claim a deferred update is imperceptible** without physical testing | §7b — claim withdrawn |

---

## 1. What is preserved

Nothing is discarded. Everything already approved stands:

| | |
|---|---|
| The three approved backgrounds | **Authoritative and unmodified** |
| Candidate B right-facing Traveler | **Approved** |
| Candidate B Traveler toward / away | **Delivered, pending final owner approval** |
| Candidate B Traveler left | Delivered, pending |
| All nine character appearances | **Approved** |
| The 36-frame character contract, Motion Study 04, the four-way separation | **Approved and unchanged** |
| All Traveler development work | **Retained. Nothing discarded** |
| All three artistic candidates | **Active** |
| All validation evidence | Retained |

**Reprioritisation is a change of order, not of scope.** Character animation
production pauses; character animation *specification* and the delivered Traveler
work are untouched and remain valid.

---

## 2. Asset identifiers, reconciled with project conventions

The owner's IDs are proposed; here they are mapped onto what the toolchain
actually accepts.

| Owner ID | Element | Project asset name(s) | Region kind |
|---|---|---|---|
| **E01** | Waterwheel rotation | `env_waterwheel` | `animated` **(new)** |
| **E02** | Waterfall | `env_waterfall` | `water` |
| **E03** | River currents and ripples | `env_river_upstream`, `env_river_downstream` | `water` |
| **E04** | Chimney smoke | `env_smoke_cottage` | `smoke` |
| **E05** | Selected vegetation movement | `env_vegetation_<place>` | `animated` **(new)** |

**Why the IDs cannot be the asset names.** `tools/asset_import.py` requires
asset names to be **lowercase alphanumeric with underscores** and rejects
anything else — `E01` fails validation today. The owner's IDs are retained as
**documentation labels**, which is what they are useful for; the manifest uses
the project names.

### Identifiers confirmed against the implementation

**The owner asks for confirmation that `env_waterwheel` and `env_waterfall` are
accepted. They are.** The rule in `tools/asset_import.py` is

```python
_require(name.replace("_", "").isalnum() and name.islower(),
         f"manifest: asset name {name!r} must be lowercase "
         f"alphanumeric with underscores")
```

Exercised against every name this contract uses:

| Name | Result |
|---|---|
| `env_waterwheel` | **ACCEPTED** |
| `env_waterfall` | **ACCEPTED** |
| `env_river_upstream` | **ACCEPTED** |
| `env_river_downstream` | **ACCEPTED** |
| `env_smoke_cottage` | **ACCEPTED** |
| `env_vegetation_left_tree` | **ACCEPTED** |
| `E01` | REJECTED — `islower()` is false |
| `env-waterwheel` | REJECTED — a hyphen is not alphanumeric |

One edge the rule has that is worth knowing: **a purely numeric name is
rejected**, because `"0001".islower()` is `False` when there are no cased
characters. So `env_1` is fine and `0001` is not. Harmless here, and noted so it
is not discovered by accident.

**Why one new region kind.** The existing kinds — `water`, `smoke`, `walkable`,
`occlusion` — are **validation classes**, not identity labels: `water` gets a
tightness check, `smoke` gets a chimney-clearance check. A waterwheel and moving
vegetation need neither, so they need a kind that means *"animated, on-canvas,
named, nothing further checked"*. **`animated`** is that kind. One new key, and
the semantics stay honest — the key says what gets checked.

**Ambient wildlife is deferred**, per the owner, and no asset name is reserved
for it.

---

## 3. Region data measured from the approved artwork

**Deliverable 4 asks for region diagrams based on the actual approved
backgrounds.** These are measured from
`assets/m1a_review/assets/candidate_b/background.png` — the approved Candidate B
artwork — not estimated.

> **Method and its limits.** Water-like pixels were identified by a colour
> heuristic (`b > r + 12 and b >= g - 10 and b > 60`) and grouped into
> 4-connected components. **The heuristic is indicative, not authoritative**: it
> also matches sky, which is excluded by inspection, and it will miss sunlit
> water and catch blue-grey stone. The *fill ratios* below are robust to that
> imprecision; the exact masks are not, and the authoritative masks come from
> the art agent.

### Measured water components (candidate B, 480×480 physical)

| Bounding rectangle | Water px | **Bbox fill** |
|---|---|---|
| `[20, 159, 196, 243]` — stream and upstream pool | 12,965 | **27.2%** |
| `[289, 385, 191, 95]` — downstream pool | 7,148 | **39.4%** |
| `[399, 120, 56, 37]` | 698 | 33.7% |
| `[333, 151, 37, 32]` | 573 | 48.4% |

The art agent's preliminary `downstream_pool` estimate was `[287, 386, 193, 94]`
against a measured `[289, 385, 191, 95]` — **agreement within two pixels on every
edge.** The preliminary estimates are sound as *bounding boxes*; §4 is about what
that is worth.

### The declared rectangles, and how much of them is water

| Declared region | Rectangle | Area | Water | **Fill** |
|---|---|---|---|---|
| `mill_cascade` | `[98, 221, 62, 65]` | 4,030 | 811 | **20.1%** |
| `upstream_pool` | `[45, 270, 140, 102]` | 14,280 | 7,745 | **54.2%** |
| `downstream_pool` | `[287, 386, 193, 94]` | 18,142 | 7,311 | **40.3%** |
| **TOTAL** | | **36,452** | **15,867** | **43.5%** |

```
upstream_pool [45,270,140,102] - water pixels per row

  row 270 |################                               |  49/140
  row 278 |###########                                    |  33/140
  row 286 |#########                                      |  29/140
  row 294 |####################                           |  60/140
  row 302 |######################                         |  66/140
  row 310 |#############################                  |  87/140
  row 326 |#################################              | 100/140
  row 342 |#############################                  |  88/140
  row 366 |#################################              |  99/140
```

### Measured regions for the other elements

| Element | Rectangle | Basis |
|---|---|---|
| **E01** waterwheel | **`[76, 184, 86, 90]` = 7,740 px** | **Supplied by the owner**, 2026-12-03, from independent inspection of the original background. Hub ≈ `[105, 230]`. **Provisional artistic bounds** |
| **E04** chimney smoke | `[299, 8, 24, 40]` = 960 px | Art agent's preliminary estimate. 40 physical rows of clearance = 20 logical, **exactly at the minimum** |
| **E05** vegetation | **NOT SUPPLIED** | "Selected" vegetation is an artistic choice. Estimated at 2 × 48 × 48 |

### 3a. The supplied waterwheel region, examined

Top-left origin, half-open bounds, so the tile spans **x 76…161, y 184…273**.
`86 × 90 = 7,740` — which matches the owner's stated tile area exactly.

**Still to be confirmed by the art agent**, per the owner: the complete moving
footprint and the stationary foreground coverage. Two observations from
inspecting the geometry, offered as questions rather than corrections:

| Observation | |
|---|---|
| **The hub is not centred in the rectangle** | Hub `[105, 230]` sits **29 px from the left edge and 57 px from the right** — a 2:1 asymmetry — while vertically it is near-centred at 46 above and 44 below. If the wheel is circular with a radius of about 29, the rectangle extends roughly 28 px further right than the wheel itself |
| A likely explanation | The rectangle includes the sluice or falling water to the wheel's right, which is consistent with §4c's finding that the declared waterfall lies almost entirely inside it. **If so the rectangle is correct and the wheel is simply off-centre within it** — worth confirming rather than assuming, because the moving footprint and the tile are not the same thing |

**The 7,740 px figure is used for every budget below**, replacing the earlier
64 × 64 estimate — an increase of **1.89×**.

---

## 4. Four architectural conflicts, identified before production

### 4a. Rectangular water regions are wrong here — **measured, not assumed**

**Owner's instruction: do not assume rectangular animation regions are
appropriate where stationary scenery intersects moving water.** The measurement
above settles it:

> **56.5% of the declared water rectangles — 20,585 of 36,452 pixels — is
> stationary scenery.** `mill_cascade` is only **20.1%** water: four fifths of
> that rectangle is mill structure and stonework.

| Consequence | |
|---|---|
| **Wasted work** | 56.5% of every water phase recompose redraws pixels that did not change |
| **The real risk — flicker** | Any difference between phases in those 56.5% appears as motion in scenery that should be still. A single dithered pixel of stonework differing between phases is a flicker at the phase rate. M0-F spent an entire round on flicker of exactly this kind |
| Rect coverage | The three declared rectangles cover **15.8% of the panel**; the water in them is **6.9%** |

**Resolution: masked overlays, not opaque rectangles.**

| | |
|---|---|
| Declare | `kind: "animation_overlay"`, **`"opaque": false`** |
| Author | Water pixels painted; **everything else the magenta key** |
| Render | Background composed first, then the overlay with key pixels skipped |
| Result | Stationary scenery comes from the background and **is never touched by a phase change.** Flicker in it becomes structurally impossible, not merely unlikely |

**This works with the existing renderer semantics** — it composites by skipping
key pixels — and with the existing `opaque` field, which exists precisely to
distinguish these two cases. The declaration was designed for this; it has simply
never been used.

**Cost of masking:** the overlay still *stores* its full bounding rectangle, so
flash is unchanged — key pixels cost a byte each. **Compose time falls by the
fill ratio**, and correctness improves categorically.

**Still worth splitting tight.** `[20, 159, 196, 243]` at 27.2% fill is a large
rectangle to carry for a thin stream. Two or three tighter rectangles cost less
compose time and less flash than one loose one, and the importer already warns
above one sixth of the canvas.

### 4b. The waterwheel needs a clean plate — or opaque complete tiles

**Owner's question: does the waterwheel require a separate clean background plate
behind its rotating structure? Answer: it needs one of two things, and the
simpler one is not the plate.**

The problem is specific to the wheel and does not arise for water:

> **The approved background already contains the wheel, in one fixed position.**
> So the pixels *behind* the wheel do not exist anywhere. When a spoke rotates
> away from a pixel, there is nothing to restore — the background holds a spoke
> there.

**Complete opaque animation tiles are approved in principle.** There is no
"restore the background" step at all: the region is overwritten completely every
phase, so no previous state can leak.

#### Indexed or RGB565 — measured, and the answer is forced

The owner asks for both to be evaluated. **The requirement that stationary
scenery remain pixel-identical to the original background decides it**, and the
measurement is unambiguous:

| | |
|---|---|
| Distinct **RGB888** colours in the crop `[76,184,86,90]` of the approved background | **7,260** |
| Distinct **RGB565** colours after conversion | **2,369** |
| Indexed 8bpp ceiling | **256** |

> **An exact palette is impossible.** 2,369 colours cannot be represented in 256
> palette entries without quantisation, and **any quantisation changes pixels** —
> which is precisely what "pixel-identical to the original background" forbids.
> The importer refuses to quantise, so an indexed wheel tile would **fail the
> build**, not degrade quietly.

| Representation | Flash, 8 frames | Pixel-identity | Importer support |
|---|---|---|---|
| **RGB565** | **123,840 B** | **Exact** | **NOT SUPPORTED for overlays today** — §10 |
| Indexed 8bpp | 61,920 B + palette | **Impossible here** (2,369 > 256) | Supported |

**Recommendation: RGB565, and it is not a close call.** It costs 61,920 B more —
**0.37% of flash** — and it is the only representation in which the stationary
scenery can be what the owner requires it to be.

**One importer finding:** `animation_overlay` assets currently fall through to
`quantise_palette()` and are **always** stored indexed. **Raw RGB565 overlays are
not supported at all.** That is a real gap, identified before artwork production,
and it is §10 change 2d.

> This does not generalise to every element. **Water masks should stay indexed**:
> a masked overlay paints only moving pixels, so there is no stationary scenery
> inside it to preserve, and a few dozen water colours fit a palette comfortably.
> RGB565 is specifically for **opaque tiles that contain approved background
> pixels.**

#### The validator must check a permitted-change mask, not diff phases

**The owner is right that my earlier proposal was insufficient**, and the reason
is worth stating because it is the kind of gap that looks closed:

> **Diffing animation phases against each other cannot detect a region that is
> wrong in the same way in every frame.** If all eight tiles render the stonework
> two shades darker than the background, every phase agrees with every other
> phase, the diff is empty, and the error is invisible to the check — while being
> plainly visible on the panel as a rectangle of slightly wrong stone that never
> moves.

**The correct check compares each frame against the background**, bounded by an
explicit mask:

| Input | |
|---|---|
| The approved background | Already in the same manifest |
| The tile's `origin` and dimensions | Already declared |
| **`permitted_change_mask`** — a 1-bit PNG, tile-sized, white where pixels may differ | **New. Supplied by the art agent** |

| Check | Severity |
|---|---|
| For every frame, every pixel **outside** the mask is **byte-identical** to the background at that position | **ERROR**, reporting the first offending coordinate |
| Pixels **inside** the mask that never differ from the background in any frame | **Note** — the mask is larger than the real moving footprint |
| The mask's bounding box versus the declared rectangle | **Note** — reported so the two can be reconciled |

**This subsumes the phase diff and is strictly stronger.** It also gives the art
agent something useful: the mask *is* the "complete moving footprint" the owner
asks them to confirm, expressed as data rather than as prose.

**The same check applies to masked overlays** (§3): a masked overlay's non-key
pixels must lie inside its permitted-change mask. One validator, both cases.

---

### 4c. The waterfall and the wheel overlap — composition order and the wall

**Measured, from the declared rectangles:**

| | |
|---|---|
| Wheel tile | `[76, 184, 86, 90]` = 7,740 px |
| Declared waterfall `mill_cascade` | `[98, 221, 62, 65]` = 4,030 px |
| **Overlap** | **`[98, 221, 62, 53]` = 3,286 px** |
| As a share of the wheel tile | **42%** |
| As a share of the cascade rectangle | **82%** |
| Union, if their dirty rects merge | `[76, 184, 86, 102]` = 8,772 px |

**The declared waterfall lies almost entirely inside the wheel tile.** That is
not a mistake in either rectangle — it is what a waterwheel *is*: water falling
onto a wheel. But it creates a genuine conflict with an opaque tile:

> **An opaque wheel tile drawn after the waterfall erases the waterfall inside
> the overlap. Drawn before it, the waterfall paints over the wheel's spokes.**
> Neither is right, because in the overlap the two elements are not layered —
> they are the same piece of moving machinery.

#### Two resolutions

| | A — keep separate, with disjoint masks | B — **merge into one element** |
|---|---|---|
| Structure | Wheel tile is transparent wherever the waterfall owns pixels; explicit composition order | One asset: the wheel **and the water on it**, 8 frames, one period |
| Ordering | Must be declared and correct: background → waterfall → wheel → foreground wall | **No ordering question exists** |
| Dirty cost | Rects merge anyway (82% overlap), so a change in either recomposes the **8,772 px union** | **7,740 px**, once per wheel phase |
| Independence | **Illusory.** Periods 125 ms and 150 ms both recompose the union, ≈ 0.49 times per update | Genuine |
| Physical truth | The water drives the wheel; their motion is **not independent** | Matches |
| Verdict | Workable, more moving parts | **Recommended** |

**Option B is recommended on physical grounds first and cost second.** A wheel
and the water striking it move together at the same rate; animating them as
independent elements with unrelated periods would look wrong even if it rendered
correctly. Merging also removes an ordering requirement rather than satisfying
it.

Under option B, **`env_waterfall` becomes the cascade *below and beside* the
wheel** — the 744 px of the declared rectangle outside the tile, or better, a
tighter rectangle the art agent declares for the part of the fall that is
genuinely separate from the wheel.

**This is the art agent's call**, because it changes what is authored: one
8-frame tile containing moving water, or an 8-frame wheel plus a separately
masked fall. The owner's requirement for correct composition ordering is
satisfied either way — by declaration under A, by construction under B.

#### The foreground stone wall

**Requirement: the foreground stone wall must remain stationary and correctly
occlude the wheel.**

| Approach | |
|---|---|
| **Recommended: the wall is inside the tile**, drawn as part of every frame | Occlusion is then **automatic and exact** — the wall's pixels are simply what the tile contains in front of the wheel. And because the wall is stationary scenery, it sits **outside the permitted-change mask**, so the validator proves byte-for-byte that it never moves |
| Alternative: an occlusion mask composed after the tile | Works, and needs a second asset plus an extra composition step for no benefit here |

**The wall is the clearest case for the permitted-change mask earning its keep.**
"Stationary and correctly occluding" becomes a checkable property rather than a
hope: wall pixels outside the mask, identical to the background in all eight
frames, **or the build fails.**

**A limited background reconstruction is required either way**, and the owner's
constraint bounds it: *reconstruction limited to regions necessary for
independent environmental animation.* The art agent must paint the scene behind
the wheel in order to draw eight frames of it, and that work stays inside the
wheel's own rectangle. **The environment is not regenerated**, and the
permitted-change mask is what proves it: every pixel outside the mask is the
original background, unaltered.

**The same question applies to any element that occludes scenery**: moving
vegetation in front of a fence, a waterfall in front of rock. Water on open water
does not have the problem, because water is its own background.

### 4d. Dirty-region capacity overflows — **a hard conflict**

| | |
|---|---|
| `kMaxDirtyRegions` | **24** (`engine/include/lumen/dirty.h`) |
| Ten characters | **20** rectangles — previous and current position each |
| E01–E05 as separate regions | **7** (wheel, waterfall, 2 river, smoke, 2 vegetation) |
| **Total** | **27** |

**27 > 24.** Overflow is handled by *widening* an existing region, which is
correct but does more work — and a renderer that silently does more work than a
well-sized list would is exactly what the benchmark was sized to avoid.

| Fix | Cost |
|---|---|
| Raise `kMaxDirtyRegions` to **40** | `DirtyList` grows from **392 B to 648 B** — **+256 B of STACK**, not static SRAM: the list is a local in `visual_tick()`, not a global |

**+256 B against 19,852 B uncommitted after the 16 KiB reserve.** The reserve is
untouched. This is a one-constant change with a test already asserting the list
does not overflow on the benchmark workload; that test should be extended to the
combined environmental workload.

**Identified now because it is cheap now.** Discovered after artwork exists it
would look like a performance problem.

---

## 5. The five elements

**Do not impose identical frame counts or animation speeds on every element.**
Each has its own character, and the periods below are deliberately unequal —
§7 explains why that matters for more than aesthetics.

| | Element | Kind | Frames | Period | Opaque? | Character |
|---|---|---|---|---|---|---|
| **E01** | Waterwheel | `animated` | **8** | 125 ms | **Yes** — complete tiles | Steady, continuous rotation. The only strictly periodic element |
| **E02** | Waterfall | `water` | **4** | 150 ms | **No** — masked | Fast, turbulent, short loop |
| **E03a** | River upstream | `water` | **4** | 220 ms | **No** — masked | Slow drift and ripple |
| **E03b** | River downstream | `water` | **4** | 260 ms | **No** — masked | Slower still, broader |
| **E04** | Chimney smoke | `smoke` | **6** | 180 ms | **No** — masked | Rising, dissipating, needs the most frames |
| **E05** | Vegetation | `animated` | **4** | 430–530 ms | **No** — masked | **The slowest.** A branch stirring, not a tree waving |

### Subtlety is a requirement, not a preference

**Environmental movement must be subtle, natural and appropriate for a peaceful
decorative diorama.** Two specific traps:

| Trap | Why it matters |
|---|---|
| **Vegetation that waves** | A tree in constant motion reads as wind, which reads as weather, which is M4 — and a diorama where everything moves all the time is busy rather than alive. **"Selected" vegetation means a few places, moving a little, slowly** |
| **A perfectly periodic loop** | The eye finds a 4-frame 600 ms loop quickly, and once found it cannot be unseen. Longer periods, unequal periods and asymmetric cycles all help. The waterwheel is the exception: a wheel *is* periodic, and should look it |

### Seamless looping

| | |
|---|---|
| Requirement | Last frame → first frame with **no visible jump** |
| Waterwheel | **Rotation must close exactly.** 8 frames over 360° is 45° per frame; frame 8 → frame 1 must continue the rotation, not restart it |
| Water | Phase 4 → phase 1 continuous. Easiest with a drifting pattern whose period divides the frame count |
| Smoke | **The hardest.** A rising puff that dissipates must not visibly restart. Consider a cycle where two puffs overlap in time |
| Specified check | The importer can report the **mean absolute difference between the last and first frames** against the mean between consecutive frames. A last→first difference much larger than the typical frame-to-frame step is a visible seam, reported as a note |

---

## 6. Composition order, overlap and occlusion

### Composition order within a region

Extends the existing complete-region compose, which is **not** changed:

```
   background (flash, or the opaque wheel tile)
      │
      ├── water overlays            E02, E03   masked
      ├── other animated overlays   E01, E05
      ├── smoke                     E04        masked
      ├── contact shadows                      (c >> 1) & 0x7BEF
      ├── characters, depth sorted by anchor y
      └── foreground occlusion
                │
                └──► one finished band copied into the framebuffer
```

**Order must be deterministic and declared, not incidental.** The existing
equivalence tests assert that a region composed incrementally is **bit-identical**
to the same region composed in full — a property that holds only if order is a
pure function of state. Manifest **declaration order within a kind** supplies the
tie-break.

### Overlapping animation regions

Overlap is expected: the waterfall meets the river; the wheel meets the
waterfall.

| | |
|---|---|
| Dirty regions | **Already handled.** `DirtyList` merges overlapping rectangles **transitively**, so overlapping regions become one compose |
| Composition | Handled by order above. A later overlay draws over an earlier one **within the same complete compose**, so no intermediate state is ever visible |
| **The real consequence** | **Overlapping regions with different periods force each other to recompose.** If the wheel and the waterfall overlap and their rects merge, a wheel phase change recomposes the waterfall region too — at the union's cost, not the wheel's |
| Guidance | **Keep overlapping elements' periods related**, or keep their rectangles disjoint. Two overlapping elements at 125 ms and 150 ms recompose their union at the *union* of their change times — roughly 15 times a second |

That is the strongest practical argument for tight masks: **tight rectangles
overlap less, so they stay independent.**

### Foreground occlusion

Unchanged from the existing design — occlusion rectangles in the `regions` block,
or a full 480 × 480 1-bit `occlusion_mask` for ragged outlines such as foliage.
An animated element **behind** an occluder composes before it; the occluder is
part of the background or the mask, so no new machinery is needed.

---

## 7. Independent timing, and a scheduling finding

### The periods are unequal on purpose

| Metric | Value |
|---|---|
| Expected environment dirty area **per update** | **7,220 px — 3.1% of the panel** |
| **Worst case: all elements change in the same update** | **46,474 px — 20.2% of the panel** |
| Expected elements changing per update | **≈ 1.1** |

So the typical update recomposes about one environmental element, and the worst
case recomposes all seven — a **6.6× spike**.

### Combined with ten characters

| | Dirty px | Share of panel |
|---|---|---|
| Ten characters with shadows | 17,680 | 7.7% |
| **+ environment, expected** | **24,900** | **10.8%** |
| **+ environment, worst case** | **64,154** | **27.8%** |

Recalculated with the supplied 7,740 px wheel tile and the merged wheel/waterfall
region of §4c.

### 7a. Correcting the 27.7%-against-25% comparison

**The owner asks for this comparison to be corrected. It was wrong twice.**

An earlier revision said the 27.7% worst case "sits right on the boundary" of the
25%-of-panel case `M1A_PLAN.md` §5 costed at 3.5 MB/s, and that it was "not over
the limit; at it". Both halves are wrong.

**Error 1 — the quantities are not comparable.** The 3.5 MB/s figure was derived
as *coverage × 2 bytes per pixel*, assuming **background reads only**, raw
RGB565:

```
0.25 × 230,400 px × 30 /s × 2 B = 3.46 MB/s
```

The real workload does not read 2 bytes per dirty pixel. It reads **a background
pixel plus an overlay or sprite source pixel** over most of the area, and an
opaque RGB565 tile reads 2 bytes while reading **no background at all**. So a
coverage percentage compared against that figure compares two different things.

**Error 2 — the direction.** Accounted properly, per element:

| Element | Dirty px | Flash B per px | Why |
|---|---|---|---|
| Wheel tile, opaque RGB565 | 7,740 | **2** | The tile replaces the background; **no background read** |
| Masked overlays — waterfall, river, smoke, vegetation | 38,734 | **3** | 2 (background restore) + 1 (indexed source) |
| Ten characters | 17,680 dirty, 15,360 sprite | **2 + 1 over the sprite** | Background restore plus indexed sprite source |

| | Flash read per update | **Rate at 30 FPS** |
|---|---|---|
| **Expected** | 70,316 B | **2.11 MB/s** |
| **Worst case** | 182,402 B | **5.47 MB/s** |

**Restated in the same 2 B/px convention the 25% figure used**, so the two are
finally comparable:

| | |
|---|---|
| The costed figure | 25% coverage → 3.46 MB/s |
| **This worst case** | **5.47 MB/s → equivalent to 39.6% coverage** |

> **So the worst case exceeds the previously costed workload by 58%, rather than
> sitting on it.** The expected case, at 2.11 MB/s, is comfortably *below* it —
> which is the more useful half of the correction, and was obscured by comparing
> the wrong quantities.

**What this does and does not mean.** 5.47 MB/s is still well under a W25Q128's
quad-mode capability, and the architecture's saving grace is unchanged: **the
scanout DMA reads SRAM, never flash**, so a slow flash read costs frame rate,
not stability. But the figure is **calculated, not measured**, XIP cache
behaviour under strided reads remains unmeasured (risk R18), and a worst case
58% above the last costed point is exactly what the per-update budget exists to
bound.

### Staging and SRAM traffic — the cost the earlier figures omitted

The owner asks for staging costs to be included. Per dirty pixel the renderer
writes 2 B into the staging band, then `blit_region` reads 2 B and writes 2 B
into the framebuffer: **6 B of SRAM traffic per dirty pixel.**

| | SRAM traffic | Plus the continuous scanout | Total |
|---|---|---|---|
| **Expected** | 4.48 MB/s | 26.6 MB/s | **31.1 MB/s** |
| **Worst case** | 11.55 MB/s | 26.6 MB/s | **38.1 MB/s** |

**Calculated, not measured**, and stated because the scanout is the thing that
must not starve — the same contention question R28 raises for microSD, here from
the renderer's own side. It is a small fraction of the striped SRAM's aggregate
bandwidth, but **this project does not claim a bus headroom figure it has not
measured.**

**All of it must be measured, not reasoned about** — §11.

### The recommended fix: a per-update area budget

> **Environmental phase changes have no deadline.** A water ripple can arrive one
> update late, and the project's own standard is that *latency does not matter;
> stability over weeks does.* So the worst case can simply be **refused**.

**Claim withdrawn, per the owner: a deferred update is not asserted to be
visually imperceptible.** An earlier revision called 33 ms of deferral
"invisible". That is an expectation, not a result — and deferral under load is
**systematic rather than random**, so it would bias toward the busiest moments
and could show as a stutter precisely when most is moving. **It is a physical
question**, and `M1A_ENVIRONMENT_COMPARISON.md` asks it directly rather than
assuming the answer.

| | |
|---|---|
| Mechanism | **Correct character composition and background restoration come first, always** — the owner's priority. Environmental regions then queue, ordered by how **overdue** their phase change is, and are admitted until a per-update **area budget** is exhausted. The rest wait one update |
| Effect | Converts an unbounded spike into a **bounded** per-update cost |
| Cost of deferral | Up to one update — **33 ms** — on an element whose period is 125–530 ms. **Visual effect unestablished** |
| **Starvation prevention** | Ordering by overdue-ness is the mechanism, and the owner requires it to be a **guarantee rather than a tendency**: a hard cap, so no element is deferred more than *k* consecutive updates and is admitted regardless of budget beyond that. That makes the bound explicit and testable |
| **Prototype first** | **Owner's direction: prototype the budget**, with bounded deferral and starvation prevention, rather than adopting it on paper |

**Proposed and to be prototyped, not adopted.** It is an M1-C design, recorded here because **the
manifest must carry enough information for it** — per-element period and
area — and retrofitting that would mean re-delivered manifests.

**Simpler mitigation available immediately:** choose **mutually
non-commensurate periods** and **stagger the starting phase offsets**, so
simultaneous changes are rare rather than merely unlikely. The periods in §5 are
already chosen with this in mind. It reduces the probability of a spike; it does
not bound it. **A budget bounds it.**

---

## 8. Flash and SRAM

### Flash — candidate B, indexed 8bpp

Recalculated with the supplied wheel rectangle, the merge of §4c and the RGB565
wheel representation of §4b.

| Element | Bbox px | Frames | B/px | Flash | Basis |
|---|---|---|---|---|---|
| **E01 wheel + its water**, opaque **RGB565** | **7,740** | 8 | 2 | **123,840 B** | **Owner-supplied** rectangle |
| E02 waterfall remnant, masked indexed | 744 | 4 | 1 | 2,976 B | §4c: the cascade outside the tile |
| E03a river upstream, masked indexed | 14,280 | 4 | 1 | 57,120 B | **Measured** bbox |
| E03b river downstream, masked indexed | 18,142 | 4 | 1 | 72,568 B | **Measured** bbox |
| E04 chimney smoke, masked indexed | 960 | 6 | 1 | 5,760 B | Art agent's estimate |
| E05 vegetation ×2, masked indexed | 2,304 each | 4 | 1 | 18,432 B | **ESTIMATE** |
| **TOTAL** | | | | **280,696 B** | **1.67% of 16 MB** |

| Flash budget | Bytes | Share |
|---|---|---|
| Firmware + three backgrounds today | 1,102,396 | 6.57% |
| + Candidate B Traveler atlas | 1,157,756 | 6.90% |
| **+ Candidate B environment** | **1,438,452** | **8.57%** |

**+77,928 B against the earlier estimate**, from two causes: the wheel tile is
**1.89× larger** than the 64 × 64 placeholder, and RGB565 doubles its per-pixel
cost. Both are consequences of real data replacing estimates, and together they
are **0.46% of flash.**

**Flash is not a constraint.** All three candidates' environments would be
roughly 600 KB — under 4%. **Do not compromise the art for flash**, and in
particular **do not shrink a mask to save bytes**: a tight mask is worth having
for compose time and flicker safety, not for storage.

Masked overlays store their full bounding rectangle, so **tightening a rectangle
saves flash too** — `[20, 159, 196, 243]` at 27.2% fill is 47,628 px of which
34,663 are key. Splitting it is worth doing for all three reasons at once.

### SRAM — zero for assets, +256 B for capacity

| | Bytes |
|---|---|
| Environmental assets in SRAM | **0** — flash-resident, read in place |
| `DirtyList` 24 → 40 regions | **+256 B of STACK, not static SRAM** — the list is a local in `visual_tick()`. Approved by the owner, now implemented |
| Staging band | **11,520, unchanged** |
| Second framebuffer | **none** |
| **Uncommitted SRAM after the change** | **unchanged by the dirty list.** Measured at 19,824 B after E01's own 28 B of globals |

### Staging band capacity — no conflict

| | |
|---|---|
| Band | 480 × 12 physical = **11,520 B**, full panel width |
| Tallest region, `[20,159,196,243]` | 243 rows = **21 bands**, committed band by band |
| Narrow regions | `blit_region()` copies **only the window width** per row, so a 24-px-wide smoke column costs 24 px per row, not 480 |
| Verdict | **Unchanged and sufficient.** No region can exceed the band's width because no region can exceed the panel's |

---

## 9. Background reconstruction — bounded

**The approved backgrounds remain authoritative. Reconstruction is limited to
regions necessary for independent environmental animation. The environment is not
regenerated.**

| Element | Reconstruction needed | Extent |
|---|---|---|
| **E01 waterwheel** | **Yes** — the scene behind the wheel does not exist in the background | Inside the wheel's rectangle only |
| **E05 vegetation**, where it occludes scenery | **Yes**, if the moving part hides something | Inside each vegetation rectangle only |
| **E02, E03 water** | **No** — water is its own background | — |
| **E04 smoke** | **No** — it rises into sky | — |

> **Every reconstructed pixel is a pixel of approved artwork being repainted.**
> It must match its surroundings exactly at the rectangle's edges, or the seam
> will be visible as a rectangle on screen — the one artefact guaranteed to look
> like a bug rather than like art. **Deliver reconstructions with a few pixels of
> overlap into unchanged artwork so the match can be verified**, and expect the
> importer to be extended to check edge continuity against the background.

---

## 10. Required importer and renderer changes

### Already supported — no change

| | |
|---|---|
| `animation_overlay` with `origin`, `frames ≥ 2`, `opaque` | Validated today, including rejecting `opaque: true` with transparent pixels |
| Masked (`opaque: false`) overlays | The declaration exists and is validated |
| `regions` block: `water`, `smoke`, `walkable`, `occlusion`, `region_scale` | Validated, with tightness and clearance notes |
| Water tightness warning above one sixth of canvas | Implemented — and the measured rects trip it |
| Flash linkage, blob packing, header generation | Implemented |
| Staged complete-region composition, transitive dirty merge, beam-aware commit | **Unchanged. Not touched by any of this** |

### Change 1 — importer (moderate)

| | |
|---|---|
| **a** | New region kind **`animated`** — named, on-canvas, no further checks |
| **b** | Per-element timing: `period_ms` per overlay, validated positive and sane |
| **c** | **Reject unknown manifest keys** (risk R35). Currently a timing field would be **silently dropped** |
| **d** | **`permitted_change_mask`** support, and the check that matters: for every frame, every pixel **outside** the mask must be **byte-identical to the background**. An **error**, not a note. This replaces the phase-diff proposal, which could not detect a region wrong in the same way in every frame (§4b) |
| **d2** | Notes alongside it: mask pixels that never change in any frame; the mask's bounding box against the declared rectangle |
| **e** | **Loop-seam note**: last→first frame difference against the typical consecutive-frame difference (§5) |
| **f** | **Mask fill ratio** reported per masked overlay, so a loose rectangle is visible as a number before it is visible as compose time |

### Change 2 — engine (small)

| | |
|---|---|
| **a** | `transparent_index` on `AssetImage` — already required by the character contract, and required here for every masked overlay |
| **b** | Overlay drawing with a source frame rect — the same `draw_asset_frame()` the character contract specifies. **One function serves both** |
| **d** | **RGB565 animation overlays.** `animation_overlay` assets currently fall through to `quantise_palette()` and are **always stored indexed**; raw RGB565 overlays are **not supported at all**. Required for the wheel tile, since §4b shows indexed cannot preserve pixel-identity there |
| **c** | `kMaxDirtyRegions` 24 → **40** (+256 B), and extend the no-overflow test to the combined workload |

### Change 3 — renderer (moderate, M1-C)

| | |
|---|---|
| **a** | An environmental element table: region, frames, period, opacity, order |
| **b** | Phase advance per element, and dirty-marking on phase change only |
| **c** | **The per-update area budget** of §7, if adopted |

**No change to the framebuffer, the staging band, the pixel clock, the commit
path, or any accepted M0 functionality.**

---

## 11. Acceptance criteria

### Automated — host tests

| | |
|---|---|
| Masked overlay composition | Key pixels **never written**; background shows through exactly |
| **Equivalence** | A region composed incrementally is **bit-identical** to a full compose, with every element enabled, over hundreds of updates |
| **Residue** | No element leaves anything behind after a phase change, with **multi-second** steps |
| Atomicity | Every intermediate framebuffer pixel ∈ {old, new} after each band copy |
| Dirty list | **Never overflows** on ten characters + all five elements |
| Determinism | Composition is a pure function of state; element order is declared, not incidental |
| Loop closure | Phase *n* → phase 0 addressing is correct for every frame count |

### Measured — on hardware

| | Target |
|---|---|
| Application rate, ten characters + full environment | **≥ 30 FPS sustained** (provisional target maintained) |
| Worst-case update | report; compare against 33,333 µs |
| **Worst exposed framebuffer write** | **inside 986 µs** — the baseline is 668 µs |
| Dirty area per update, mean and worst | against the predicted **10.8% / 27.8%** |
| **Flash read rate, mean and worst** | against the predicted **2.11 / 5.47 MB/s** — §7a, and the first thing to check, since the worst case is 58% above the last costed point |
| Deferrals, and **maximum consecutive deferrals per element** | must be **bounded**. A climbing maximum is a starvation defect |
| Regions merged per update | against 40 |
| **DMA errors** | **0** |
| **Stall recoveries** | **0** |
| Heap used | **0 bytes** |
| **SRAM reserve** | **≥ 16,384 B** — `scripts/check_memory.py` fails the build otherwise |

### Physical — the owner's judgement

| | |
|---|---|
| **No flicker in stationary scenery** near any animated region | The §4a risk, and the single most important check |
| No visible rectangle edges or seams | The §9 reconstruction risk |
| No residue or trails | |
| Loops not obviously periodic — except the wheel | |
| Movement **subtle and peaceful**, not busy | |
| The scene feels alive **with no characters present** | **The point of the whole reprioritisation** |

---

## 12. Handoff for the art agent

**Deliver per element: one PNG and one manifest entry.**

```
  Layout         ONE COLUMN, phases stacked downward. Width = frame_width exactly
  Masked         opaque:false - paint ONLY the moving pixels, everything else
                 magenta #FF00FF or alpha 0. HARD EDGES, no anti-aliasing
  Opaque         opaque:true  - complete tiles including the scene behind.
                 Stationary parts must be BYTE-IDENTICAL in every frame
  Tight          a rectangle only 20-54% filled wastes compose time AND invites
                 flicker. Split into two or three tighter ones
  Loop           last frame -> first frame with no visible jump
  Colours        <= 32 including the key, per asset. The importer will NOT quantise
  Origin         [x, y] where the patch sits on the background, in that
                 background's authored coordinates
```

```json
{
  "name": "env_river_upstream",
  "kind": "animation_overlay",
  "file": "env_river_upstream.png",
  "frame_width": 140,
  "frame_height": 102,
  "frames": 4,
  "origin": [45, 270],
  "opaque": false,
  "period_ms": 220,
  "logical_scale": 1
},
{
  "name": "env_waterwheel",
  "kind": "animation_overlay",
  "file": "env_waterwheel.png",
  "frame_width": 64,
  "frame_height": 64,
  "frames": 8,
  "origin": [112, 232],
  "opaque": true,
  "period_ms": 125,
  "logical_scale": 1
}
```

```json
"regions": {
  "water":    [ {"name": "env_waterfall",       "rect": [98, 221, 62, 65]},
                {"name": "env_river_upstream",  "rect": [45, 270, 140, 102]},
                {"name": "env_river_downstream","rect": [287, 386, 193, 94]} ],
  "smoke":    [ {"name": "env_smoke_cottage", "rect": [299, 8, 24, 40], "clear_rows": 40} ],
  "animated": [ {"name": "env_waterwheel",   "rect": [112, 232, 64, 64]},
                {"name": "env_vegetation_left_tree", "rect": [0, 0, 48, 48]} ]
}
```

`period_ms` and the `animated` kind are **not accepted by the importer yet** —
§10. And because the importer does **not currently reject unknown keys**,
`period_ms` would be **silently dropped** rather than refused (risk R35).

### Six questions

| # | |
|---|---|
| 1 | **Confirm the wheel's complete moving footprint and its stationary foreground coverage**, as a `permitted_change_mask`. The owner has supplied the rectangle `[76,184,86,90]` and a hub at `[105,230]`; the mask is what turns that into a checkable contract. **Note the hub sits 29 px from the left edge and 57 from the right** — if that is not intentional, the rectangle or the hub needs revising (§3a) |
| 2 | **One element or two?** §4c: the declared waterfall lies **82% inside** the wheel tile. Recommended is one merged element — wheel plus the water on it, 8 frames, one period — with `env_waterfall` becoming only the fall below and beside. Your call, because it changes what you author |
| 3 | **Which vegetation?** "Selected" is an artistic choice. Two or three small places, or more? **Not yet — see §13**|
| 3 | Can each water mask be **tight**? `mill_cascade` is 20.1% water as a rectangle — can it be two or three? |
| 4 | Does any element **occlude** scenery that must be reconstructed, besides the wheel? |
| 5 | Are the §5 frame counts and periods right for the look you want? **They are proposals** — do not treat them as fixed |
| 6 | For the wheel: **complete opaque tiles** (recommended) or **clean plate plus masked frames**? |

---

## 13. Status and scope

### Production sequence — the waterwheel alone, first

**Owner's direction: begin with Candidate B's waterwheel as the first
environmental animation pilot, and do not commission all environmental assets
simultaneously.**

| Step | |
|---|---|
| **1** | **E01 waterwheel only.** Candidate B. The mask, the eight RGB565 tiles, and nothing else |
| 2 | Importer and renderer changes it needs: RGB565 overlays, `permitted_change_mask`, `animated` region kind, `kMaxDirtyRegions` 40, unknown-key rejection |
| 3 | Physical pilot: one element on one background. `M1A_ENVIRONMENT_COMPARISON.md` §2 |
| 4 | **Only then** commission E02–E05, informed by what the wheel taught |
| 5 | Prototype the per-update budget once there is more than one element to schedule |

**Why one element first is the right call, beyond caution.** The wheel is the
*hardest* of the five and the only one that exercises every new mechanism at
once: an opaque tile, a background reconstruction, RGB565 overlay support, a
permitted-change mask, foreground occlusion, and an overlap with another element.
If it works, the other four are simpler cases of machinery already proven. If it
does not, nothing has been commissioned on a wrong assumption.

**It also keeps the budget honest.** The wheel alone is **123,840 B of flash,
7,740 px of dirty area and one region** — comfortably inside every limit, with no
scheduling question at all. The capacity findings of §4c and §7 only bite with
several elements, so they can be settled with real measurements from the wheel
before the rest exist.

| | |
|---|---|
| Environmental animation | **Reprioritised ahead of further character animation production** |
| Architecture | **APPROVED** by the owner, 2026-12-03, subject to the clarifications incorporated here |
| **First pilot** | **E01 waterwheel, Candidate B, alone** |
| E02–E05 | **Not commissioned** |
| This contract | **Specification only.** Nothing implemented |
| Three architectural conflicts | **Identified before production** — §4 |
| Asset IDs E01–E05 | **Reconciled** with project naming — §2 |
| Ambient wildlife | **Deferred** |
| The three approved backgrounds | **Authoritative, unmodified** |
| Background reconstruction | **Bounded to animated regions.** The environment is not regenerated |
| All Traveler work | **Retained.** Toward / away / left delivered, pending approval |
| All three environmental candidates | **Active** |
| Provisional 30 FPS application target | **Maintained** |
| Final artistic candidate | **NOT SELECTED** |
| M1-B, M1-C, M1-D | **NOT STARTED** |

**Preserved unchanged:** single native 480 × 480 RGB565 framebuffer; the
11,520-byte staging band and staged complete-region composition; beam-aware
commits; 15 MHz pixel clock; **the 16 KiB SRAM reserve**; flash-resident
frame-critical assets; no frame-critical microSD access; no continuous
full-screen redraw; all accepted M0 functionality.

**M1-A stops at this handoff.**
