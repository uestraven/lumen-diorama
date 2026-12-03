# M1-A Environmental Animation Contract

**The technical asset and rendering contract for environmental animation**,
agreed before artwork production begins.

> **LUMEN is primarily a living diorama. The environment must feel alive
> independently of its inhabitants.** Environmental animation is reprioritised
> ahead of further character animation production, by owner decision,
> 2026-12-03.

**Specification only. Nothing here is implemented.** §10 lists exactly what
would have to change, with signatures. §4 identifies three architectural
conflicts that must be settled **before** artwork is produced.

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
| **E04** chimney smoke | `[299, 8, 24, 40]` = 960 px | Art agent's preliminary estimate. 40 physical rows of clearance = 20 logical, **exactly at the minimum** |
| **E01** waterwheel | **NOT SUPPLIED** | A wheel cannot be found by colour. **The art agent must supply it.** Estimated at 64 × 64 for budgeting, flagged as an estimate everywhere it appears |
| **E05** vegetation | **NOT SUPPLIED** | "Selected" vegetation is an artistic choice. Estimated at 2 × 48 × 48 |

---

## 4. Three architectural conflicts, identified before production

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

| Option | What is delivered | Flash (64 × 64, 8 frames) | Verdict |
|---|---|---|---|
| **A — clean plate + masked wheel** | One opaque 64 × 64 plate of the scene *without* the wheel, plus 8 masked wheel frames | 4,096 + 8 × 4,096 = **36,864 B** | Correct. **Two assets, and a background reconstruction** |
| **B — opaque complete tiles** | 8 opaque 64 × 64 frames, each containing the wheel **and** the scene behind it | 8 × 4,096 = **32,768 B** | **Recommended.** One asset, no reconstruction of a separate plate, no restore problem to get wrong |

**Option B is simpler, smaller, and removes a failure mode.** There is no
"restore the background" step at all: the region is overwritten completely every
phase, so no previous state can leak.

**It appears to contradict §4a, and does not.** §4a's flicker risk is *differences*
between phases in parts that should be still. If the stationary parts of the
wheel tile are **byte-identical in all eight frames**, redrawing them is
invisible. The requirement is therefore checkable, and should be checked:

> **Specified validator:** for an opaque multi-frame overlay, compare all frames
> and report the **bounding box of pixels that differ**. That box is the real
> moving footprint. If it is much larger than the declared moving element — if
> stonework or water outside the wheel differs between frames — the frames were
> not authored from one fixed plate, and that is a flicker waiting to happen.

**Either way, a limited background reconstruction is required**, and the owner's
constraint bounds it: *reconstruction limited to regions necessary for
independent environmental animation.* For option B the reconstruction is
implicit — the art agent must paint the scene behind the wheel in order to draw
eight frames of it — and it stays inside the wheel's own rectangle. **The
environment is not regenerated.**

**The same question applies to any element that occludes scenery**: moving
vegetation in front of a fence, a waterfall in front of rock. Water on open water
does not have the problem, because water is its own background.

### 4c. Dirty-region capacity overflows — **a hard conflict**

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
| Raise `kMaxDirtyRegions` to **40** | `DirtyList` grows from **392 B to 648 B** — **+256 B** of static SRAM |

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
| Expected environment dirty area **per update** | **6,979 px — 3.0% of the panel** |
| **Worst case: all seven change in the same update** | **46,116 px — 20.0% of the panel** |
| Expected elements changing per update | **≈ 1.1** |

So the typical update recomposes about one environmental element, and the worst
case recomposes all seven — a **6.6× spike**.

### Combined with ten characters

| | Dirty px | Share of panel |
|---|---|---|
| Ten characters with shadows | 17,680 | 7.7% |
| **+ environment, expected** | **24,659** | **10.7%** |
| **+ environment, worst case** | **63,796** | **27.7%** |

**27.7% sits right on the boundary** of the 25%-of-panel case the M1-A plan
costed at 3.5 MB/s of flash read. It is not over the limit; it is at it, and it
is the first figure in this project where a worst case and a documented limit
coincide. **It must be measured, not reasoned about** — §11.

### The recommended fix: a per-update area budget

> **Environmental phase changes have no deadline.** A water ripple arriving
> 33 ms late is imperceptible. A character arriving late is also fine — *latency
> does not matter; stability over weeks does.* So the worst case can simply be
> **refused**.

| | |
|---|---|
| Mechanism | Characters compose first. Environmental regions queue, ordered by how **overdue** their phase change is, and are admitted until a per-update **area budget** is exhausted. The rest wait one update |
| Effect | Converts an unbounded 7-element spike into a **bounded** per-update cost |
| Cost of deferral | Up to one update — **33 ms** — on an element whose period is 125–530 ms. Invisible |
| Why ordering by overdue-ness | Prevents starvation: a large slow region cannot be perpetually outbid by small fast ones |

**Proposed, not decided.** It is an M1-C design, recorded here because **the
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

| Element | Bbox px | Frames | Flash | Basis |
|---|---|---|---|---|
| E01 waterwheel | 4,096 | 8 | 32,768 B | **ESTIMATE** — rectangle not supplied |
| E02 waterfall | 4,030 | 4 | 16,120 B | **Measured** bbox |
| E03a river upstream | 14,280 | 4 | 57,120 B | **Measured** bbox |
| E03b river downstream | 18,142 | 4 | 72,568 B | **Measured** bbox |
| E04 chimney smoke | 960 | 6 | 5,760 B | **Measured** bbox |
| E05 vegetation ×2 | 2,304 each | 4 | 18,432 B | **ESTIMATE** |
| **TOTAL** | | | **202,768 B** | **1.21% of 16 MB** |

| Flash budget | Bytes | Share |
|---|---|---|
| Firmware + three backgrounds today | 1,102,396 | 6.57% |
| + Candidate B Traveler atlas | 1,157,756 | 6.90% |
| **+ Candidate B environment** | **1,360,524** | **8.11%** |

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
| `DirtyList` 24 → 40 regions | **+256** |
| Staging band | **11,520, unchanged** |
| Second framebuffer | **none** |
| **Uncommitted SRAM after the change** | **19,596 B**, reserve intact |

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
| **d** | **Moving-footprint report** for opaque multi-frame overlays: the bounding box of pixels that differ across frames (§4b) |
| **e** | **Loop-seam note**: last→first frame difference against the typical consecutive-frame difference (§5) |
| **f** | **Mask fill ratio** reported per masked overlay, so a loose rectangle is visible as a number before it is visible as compose time |

### Change 2 — engine (small)

| | |
|---|---|
| **a** | `transparent_index` on `AssetImage` — already required by the character contract, and required here for every masked overlay |
| **b** | Overlay drawing with a source frame rect — the same `draw_asset_frame()` the character contract specifies. **One function serves both** |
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
| Dirty area per update, mean and worst | against the predicted 10.7% / 27.7% |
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
| 1 | **Where is the waterwheel?** Its rectangle is the one piece of region data that cannot be measured from the background. Everything in §8 depends on an estimate until it arrives |
| 2 | **Which vegetation?** "Selected" is an artistic choice. Two or three small places, or more? |
| 3 | Can each water mask be **tight**? `mill_cascade` is 20.1% water as a rectangle — can it be two or three? |
| 4 | Does any element **occlude** scenery that must be reconstructed, besides the wheel? |
| 5 | Are the §5 frame counts and periods right for the look you want? **They are proposals** — do not treat them as fixed |
| 6 | For the wheel: **complete opaque tiles** (recommended) or **clean plate plus masked frames**? |

---

## 13. Status and scope

| | |
|---|---|
| Environmental animation | **Reprioritised ahead of further character animation production** |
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
