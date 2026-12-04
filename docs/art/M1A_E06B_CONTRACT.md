# M1-A E06-B — Butterflies: Feasibility and Technical Contract

**Prepared 2026-12-04, after the fourteen-element fixed environment was
artistically accepted.**

**Documentation and feasibility assessment only. No artwork is generated, no
firmware is modified, no behaviour is implemented, and nothing here is
authorised.**

> **E06-B would be the first ambient wildlife in Willowbrook, and the first
> moving object of any kind.** That makes it an architecture decision wearing a
> butterfly costume: everything it needs, ten inhabitants will need too.

| | |
|---|---|
| Objective | Small, independently moving living creatures, **without disturbing the accepted environment** |
| **The blocking requirement** | **Restoring a sprite's previous position must reproduce the current environmental animation frame** — §4 |
| Status | **FEASIBLE**, after two renderer changes that no artwork can substitute for |

---

## 1. Sprite scale, derived from the artwork

**A realistic butterfly is unusable, and the arithmetic says so.**

| | |
|---|---|
| Character sprite, from the approved contract | ≈ **32 × 48 px**, anchor `[16,46]` |
| A 48-pixel person at 1.7 m | **≈ 28 px per metre** |
| A real butterfly, 7 cm wingspan | **≈ 2.0 px** |

**Two pixels cannot read as a living thing**, and the project already has the
measured threshold to prove it: the E05 canopy moved **195 px** and was rejected
as too subtle.

### So the scale comes from the flowers instead

Measured on the approved background, individual violet flower heads in the
riverbank planting:

| | |
|---|---|
| Head size, median | **12 × 9 px** |
| Head size, largest | **16 × 18 px** |
| Heads inside the animated `e05_flowers` rectangle | **3**, at 14 × 14 to 15 × 18 px |
| Violet pixels in the riverbank zone | 709 |

| | |
|---|---|
| **Proposed sprite tile** | **14 × 12 px**, with a **wingspan of 10–12 px** inside it |
| Why | A butterfly **comparable to a flower head** is the scale the scene already uses for small objects. Smaller than a head reads as a speck; much larger reads as a bird |
| **Stated plainly** | **This is a deliberate stylisation, about 6× life size.** The alternative is invisible |
| **Not prescribed** | The final dimensions are the art agent's, from the artwork. 12 × 10 and 16 × 14 are both costed in §6 |

> **Avoid oversized insects.** 16 × 14 is the upper bound we would accept
> without further review: at that size a butterfly is as tall as the largest
> flower head in the scene and begins to compete with it.

---

## 2. Activity zones, measured against the fourteen elements

In `assets/e06b_prep/`. **Diagnostic annotations, not artwork.**

| Zone | Rect | What it is | **Animated rectangles a 14 × 12 sprite would cross** |
|---|---|---|---|
| **Z1** | `[44,386,150,92]` | **The riverbank flowers** — the densest planting in the scene | **`e05_flowers` in 2,300 positions**, `e03_c_pool` in 404 |
| **Z2** | `[376,206,104,76]` | **The garden and trellis** — vegetable beds, fence, climbing vine | **none** |
| **Z3** | `[196,286,96,74]` | **The cottage front path** — open ground, the bench | **none** |
| **Z4** | `[340,86,80,96]` | The blossom tree | `e05_willow` in 1,050 |
| **Z5** | `[386,146,80,60]` | The hillside white flowers by the willow | `e05_willow` in 560 |

### Hovering, landing and corridors

| | |
|---|---|
| **Hovering** | Above a flower head, 4–10 px clear of it. Z1 and Z5 have the most heads; Z2's trellis has pink climbers at its top edge |
| **Landing** | **On** a flower head or the fence rail in Z2. A landed butterfly is **two static rectangles and then nothing** — far cheaper than one in flight, and a natural way to spend most of its lifetime |
| **Flight corridors** | The open ground between Z3 and Z2, and the path from Z1 up the bank. **73.3% of all sprite positions on the panel cross no animated rectangle at all** |
| **Entry and departure** | The panel edges. Left and right edges at `y 280–420` cross nothing; the bottom edge crosses `e03_a_outflow` and `e05_flowers`; the top edge crosses the canopy. **Prefer the left and right edges below the bridge** |
| **Foreground occlusion** | **None is available.** The importer supports an `occlusion_mask` and emits a packed bitmask, but **no renderer reads it and no candidate supplies one** (§3). So a butterfly cannot pass *behind* the mill, the fence or the tree — it can only pass in front |

> **The honest consequence:** until occlusion exists, every butterfly is in front
> of everything. For a creature that flies above flowers in open ground that is
> acceptable; for one that crosses the fence rail or the trellis it will look
> wrong, and **Z2's fence is the first place that would show.**

---

## 3. Capability review — what already exists

**Re-verified against the source.** Full detail:
`docs/architecture/MOVING_OBJECTS.md`.

| Mechanism | Status | Where |
|---|---|---|
| **Independent object positions** | **EXISTS** — 8.8 fixed point, sub-pixel | `engine/include/lumen/scene.h`, `kFixedShift` |
| **Transparent sprite rendering** | **EXISTS** — `transparent_index`, honoured by the blitter | `engine/include/lumen/asset_image.h` |
| **Animation frame selection** | **EXISTS** — source-rect selection from an atlas, four-direction sheets | `draw_asset_frame()` |
| | and a drift-free clock with sequences, holds and offsets | `lumen/anim_phase.h` |
| **Old and new dirty rectangles** | **EXISTS** — both added every update, by design | `engine/src/still_scene.cpp`, `collect_dirty()` |
| **Overlapping dirty regions** | **EXISTS** — transitive merge to bounding box, with host tests | `engine/include/lumen/dirty.h` |
| **Background restoration** | **EXISTS for a static background.** **NOT for an animated one** — §4 | |
| **Staged composition** | **EXISTS** — 11,520-byte band, complete-region compose | `firmware/renderer/staging.h` |
| **Beam-aware commits** | **EXISTS**, and now with per-band and per-region timing | `commit_physical_region()` |
| **Multiple moving objects** | **EXISTS in prototype** — ten movers crossing paths through animated water and smoke, **physically validated at M0-F** | `still_scene.cpp` |
| Depth ordering | **EXISTS** — stable sort by ascending y, tested separately | `depth_order()` |
| Flash-resident sprites, zero SRAM | **EXISTS** | |

### What does not exist

| Gap | Severity |
|---|---|
| **A composer that draws every overlapping element at its current frame** | **BLOCKING** — §4 |
| **A shared commit loop** | **BLOCKING** — risk R45 |
| A bounded object pool with lifetimes | Needed for spawn/despawn |
| Off-screen spawn and despawn | Needed |
| Variable-interval event scheduling | Needed — §5 |
| **Foreground occlusion in the renderer** | Importer **yes**, renderer **no**, artwork **none** |
| `kMaxDirtyRegions` headroom | At the limit with ten inhabitants — §6 |

> **No separate butterfly renderer is proposed, and none should be built.** The
> assessment's conclusion is that inhabitants, wildlife and particles are **one
> mechanism with different behaviours** — an inhabitant is a moving object with
> no lifetime. A wildlife-only sprite path would duplicate the character
> renderer, which the brief forbids.

---

## 4. Animated background restoration — the principal requirement

> **When a butterfly leaves a position overlapping an active environmental
> animation, that position must be restored to the element's CURRENT frame.
> Restoring the static background is wrong.**

| | |
|---|---|
| Why the existing composer cannot | `compose_band()` takes **one** atlas and **one** frame index. For an arbitrary region it names no atlas, so it draws **the static background only** |
| What that produces | A rectangle of **frozen, out-of-phase artwork** trailing the sprite, correcting itself only when that element's phase next changes — up to **4.8 s** for `e03_c_pool`, **6 s** for the canopy |
| **This is separate from the double-write problem** | A single, correctly ordered committer would still restore the wrong pixels. §1 of `MOVING_OBJECTS.md` is about *who writes*; this is about *what is drawn* |

### The four-layer composition the brief asks about

| | Exists? |
|---|---|
| 1. Static background | **yes** |
| 2. **Current opaque environmental animation tiles** | **NO — the missing step** |
| 3. Independently moving transparent sprites | **yes**, as a primitive; not wired into this path |
| 4. Appropriate foreground occlusion | **NO** — importer only |

**The missing step is about ten lines**: a loop over the element table, an
intersect test, and `draw_asset_frame()` — which already clips. The expensive
part is not the function but making `env_tick()` a *contributor* to one shared
loop instead of its own committer.

### Simultaneous change, assessed

| Case | Correct under the shared loop? |
|---|---|
| Sprite moves, nothing else | **Yes** — the composer draws each overlapped element at its current frame |
| An element changes, no sprite moves | **Yes** — as today, plus any sprite inside it |
| **Both in the same update** | **Yes** — the merge unions the rectangles, the composer draws background, both elements at their **new** frames, then the sprite at its **new** position, and the region is written **once** |
| Two sprites overlapping | **Yes** — transitively merged, composed in `(layer, y)` order |

**All four are the same code**, because M0-F already settled that a dirty region
is composed **complete**. Extending "complete" from *background plus one
element* to *background plus every overlapping element plus every overlapping
sprite* changes the scope, not the principle.

### How much of the panel is affected

A 14 × 12 sprite, over all 219,023 top-left positions:

| | Positions | Share |
|---|---|---|
| Crosses **no** animated rectangle | 160,553 | **73.3%** |
| Crosses **one** | 53,844 | **24.6%** |
| Crosses **two** | 4,626 | **2.1%** |
| Three or more | 0 | **0%** |

> **A quarter of the panel needs it, never more than two elements at once for a
> sprite this size — and the worst of it is exactly where a butterfly belongs.**
> Z2 and Z3 cross nothing, so a pilot confined to them would need none of this.
> But that is a butterfly that never visits a flower, and deferring the problem
> only postpones it.

---

## 5. Event model

**Keep activation separate from rendering** — the separation E04 established for
smoke and `M4_WIND_STATE.md` for vegetation.

| Requirement | Proposed mechanism |
|---|---|
| **Occasional appearances** | A per-spawner next-event time, **derived from a counter rather than accumulated** — the discipline `AnimPhase` already uses |
| **Variable intervals** | `next = now + min_ms + (rng() % span_ms)`. A 40–120 s interval produces quiet by construction |
| **Independent lifetimes** | `life_ms` on the object, decremented by the tick's `dt`. A butterfly that lands spends most of its life stationary |
| **A small active population** | A fixed-size pool. **Spawn fails silently when full** — an invisible butterfly is nothing; a heap allocation in the render path is forbidden |
| **Natural quiet periods** | Fall out of the interval distribution, not out of a schedule |
| **Deterministic seeded sequences** | A small explicit PRNG per spawner, seeded from a constant in tests. **Host-testable in full**, which is where determinism must be proven |
| **Off-screen spawn and despawn** | Spawn just outside an edge, despawn on crossing out or on `life_ms` expiry |
| **Future policy influence** | One seam — `env_wildlife_set_activity(level)` — on the `env_smoke_set_active()` pattern. **M4 replaces a caller, never the renderer** |
| **No RTC dependency** | **Forbidden**, as for smoke and vegetation. A butterfly must not vanish because the clock is unset |

### The one-butterfly pilot

| | |
|---|---|
| **Recommended** | **One butterfly, one design, in Z1** |
| Why Z1 and not Z2 | Z2 needs no new composition and is therefore a weaker test. **Z1 exercises the animated-restore path on the element most likely to expose it** — `e05_flowers`, a 6,160 ms cycle |
| What it proves | The composer, the pool, the spawner and the lifetime, on the smallest possible workload |
| What it leaves | Two butterflies is then a pool size, not a feature |

---

## 6. Resource and performance projections

**Baseline: the accepted fourteen-element environment. Where no equivalent
fourteen-element measurement exists, the E05 twelve-element record
(`M1A_E05_TELEMETRY.md`, 733 s) is used and labelled.**

### Measured baseline

| | |
|---|---|
| Worst unmerged dirty area | **44,456 px (19.30%)** — build-time constant, **not yet measured at fourteen** |
| **Measured at twelve elements** | worst total update **15,565 µs**, worst compose **12,434 µs**, worst framebuffer write **873 µs** (a sum), **0 DMA errors**, **0 stall recoveries**, stack **2,240 B of 8,192**, **21,128 B free above the reserve** |
| Measured cost per dirty pixel, twelve elements | **0.429 µs** of total update, **0.024 µs** of framebuffer write |
| Flash | **11.85%** |

### Estimated — butterflies

| | Tile | Unmerged worst (prev + cur) | Typical merged at 2 px/frame |
|---|---|---|---|
| 12 × 10 | 120 px | 240 px | ≈ 148 px |
| **14 × 12** | **168 px** | **336 px** | **≈ 196 px** |
| 16 × 14 | 224 px | 448 px | ≈ 252 px |

| Combined worst case | Dirty px | Share |
|---|---|---|
| **Fourteen elements, today** | **44,456** | **19.30%** |
| + one butterfly | 44,792 | 19.44% |
| + two butterflies | 45,128 | 19.59% |
| **+ two butterflies + ten inhabitants** | **62,808** | **27.26%** |
| *the figure `M1A_PLAN.md` §5 costed* | *57,600* | *25%* |

**Butterflies are nearly free in pixels.** One adds **0.14 points**; two add
0.29. The ten inhabitants are the expense, and they are unchanged by this.

### Synchronisation and composition cost — where it is not free

| | |
|---|---|
| **A 12-px-tall sprite spans one or two bands** depending on alignment; a merged prev+cur region 14 px tall is **two bands typically** |
| Measured at twelve elements | **2.50% of band commits blocked**, worst **1,874 µs** |
| So one butterfly adds | **≈ 2 band-commits per update while in flight** — and each is a fresh opportunity to block |
| **The cost that is NOT in the pixel count** | A region overlapping an element must now compose **background + that element + the sprite** instead of background + one element. **Composition dominated the measured worst update** — 12,434 µs of 15,565 — so adding a layer to the overlapping 24.6% of positions is the figure to watch |
| **Linear extrapolation is not a bound** | At 0.429 µs/px, 45,128 px scales to **≈19.4 ms — 58% of the 33,333 µs target**. That is the **optimistic** figure: it ignores the extra band commits and the extra composition layer |

### Flash

| | |
|---|---|
| Indexed 8bpp, 14 × 12, 6 frames | **1,008 B per design** |
| **Three designs** | **≈ 3 KB — 0.018% of flash** |
| Verdict | **Negligible.** Flash is at 11.85% |

### SRAM

| | |
|---|---|
| Per object, estimated | ≈ **24 B** |
| **A pool of 8** | **192 B — 1.0%** of the 19,088 B usable after the reserve |
| Spawner state | A next-event time and a PRNG per spawner, ≈ 12 B |
| **Resident sprite artwork** | **0** — flash-resident, read in place |
| **16 KiB reserve** | **PRESERVED** |

### Dirty-region capacity — the real constraint

| | Rectangles before merging |
|---|---|
| Fourteen environmental elements | **14** |
| + one butterfly (prev + cur) | **16** |
| + two butterflies | **18** |
| **+ ten inhabitants** | **38 of 40 — at the limit** |
| `kMaxDirtyRegions` | **40** |

> **Two butterflies and ten inhabitants is 38 of 40.** Risk **R38** is already
> reopened for this; **raise the limit to 64** (+384 B of **stack**, projected
> 2,624 B of 8,192 from the measured 2,240) **and** bound the pool, so the limit
> is never what silently absorbs a design change.

### Overlap with other moving objects

| | |
|---|---|
| Two butterflies overlapping | **Transitively merged** by `DirtyList` — one region, composed once, in `(layer, y)` order. Cheaper than two separate commits |
| A butterfly over an inhabitant | Same mechanism; needs the **layer byte**, since a butterfly above a walking villager is not "behind" it merely by being higher on screen |
| Proposed layers | `water_below` < `ground` < `character` < `air` < `foreground_occluder` |

---

## 7. Sprite asset format

| | |
|---|---|
| **Storage** | **Indexed 8bpp with a transparency key** — the path `draw_asset_frame()` already honours via `transparent_index`. **Not** RGB565: the importer requires `format: "rgb565"` to be `opaque: true`, and a sprite is by definition not |
| Atlas layout | **One column, frames stacked downward**, `frame_width × (frame_height × frames)` — the same convention as every overlay |
| Multiple designs | **One atlas per design**, so each gets its own palette |
| Palette | ≤ 32 entries (`palette_limit`), index 0 the transparency key |
| **Anchor** | `foot_anchor` is **required** by the importer and must lie inside the frame. For a flying creature the useful point is the **wing-root centre**, so hovering pivots about the body rather than a tile corner |
| **What a centre anchor actually does today** | It **validates and builds** — but the importer emits a note on every build: *"foot_anchor y is above the lowest drawn row… depth sorting uses the anchor, so the character may sort in front of scenery it should be behind."* **The note is correct.** Depth sorting by anchor-y is meaningless for a flying object, which is exactly why the `layer` byte in §6 exists. §8 item 6 |
| Frames | 4–6 of wingbeat is enough; the wing cycle is **independent of movement**, which the existing per-object `AnimPhase` already gives |
| Mirroring | **Declarable and unimplemented.** Left- and right-facing artwork must be authored independently, as for characters |
| No alpha blending, no deformation, no procedural geometry | As everywhere else |

### Proposed manifest entry

```json
{
  "name": "e06b_butterfly_a",
  "kind": "sprite_sheet",
  "file": "e06b_butterflies/butterfly_a.png",
  "frame_width": 14,
  "frame_height": 12,
  "frames": 6,
  "foot_anchor": [7, 11],
  "palette_limit": 16,
  "logical_scale": 1
}
```

**`kind: "sprite_sheet"` already exists in the importer**, with
`frame_width`/`frame_height`/`frames`, `directions` (1, 3 or 4), a fixed column
order, `palette_limit` and the anchor check above. **A butterfly is a
`directions: 1` sheet**, which is the single-column layout the M0 diagnostic
sprites already use.

`foot_anchor` above is set to the frame's **lowest drawn row** (`[7, 11]`) to
keep the importer quiet. **That is a workaround, not the right answer**: the
pivot a hovering sprite wants is the wing-root centre, and depth should come
from the `layer` byte rather than from anchor-y. §8 item 6 proposes resolving
the two meanings rather than overloading one field.

---

## 8. Required changes, none implemented

| # | Change | Where | Blocking? |
|---|---|---|---|
| **1** | **A composer that draws every overlapping element at its current frame** | `firmware/renderer/environment.cpp` | **YES** — §4 |
| **2** | **A shared commit loop**; `env_tick()` becomes a contributor; elements draw on demand | `firmware/renderer/` | **YES** — R45 |
| **3** | `kMaxDirtyRegions` → 64, and a bounded pool | `engine/include/lumen/dirty.h` | **YES** at the ten-inhabitant workload |
| 4 | A `MovingObject` pool with `life_ms` and a `layer` byte | `engine/` | For wildlife |
| 5 | A seeded, variable-interval spawner | `engine/` | For wildlife |
| 6 | **Separate "pivot" from "depth anchor".** A flying sprite needs a centre pivot and a `layer`; the importer currently has one field doing both, and warns — correctly — when it is not on the lowest drawn row | `tools/asset_import.py`, `engine/` | **Not blocking** — a lowest-row anchor builds and is merely meaningless for depth. Fix before a flying object's depth matters |
| 7 | An activity seam, `env_wildlife_set_activity()` | `firmware/renderer/` | **NO** — M4 |
| 8 | Foreground occlusion in the renderer | `firmware/renderer/` | **NO**, but Z2's fence will want it |

**Not required and not proposed:** a particle engine, alpha blending, run-time
deformation, additional framebuffers, dynamic allocation, a generalised
rendering scheduler, or any change to the accepted scenery.

---

## 9. Proposed artistic commission

Summarised; the handoff is `docs/art/M1A_E06B_ART_PROMPT.md`.

| | |
|---|---|
| **Two or three distinguishable designs** | Different enough to tell apart at 14 × 12, which is a real constraint at that size |
| Behaviour | Enter naturally, travel on **smooth irregular paths**, **animate wings independently of movement**, approach flowers, **hover briefly**, optionally land, depart naturally, **remain absent during quiet periods** |
| **Avoid** | Oversized insects; constant visual activity; a bouncing-sprite look |
| **Not prescribed before artistic review** | Species, final sprite dimensions, event frequency |
| The scale anchor the art agent is given | **Flower heads are 12 × 9 px median, 16 × 18 px largest.** A butterfly should read as comparable to a head |

> **The test is the same one the environment has been held to: does the scene
> stay peaceful?** The owner is *satisfied* with the current vitality. E06-B's
> failure mode is not an invisible butterfly — it is a diorama that fidgets.

---

## 10. Proposed physical validation criteria

### Functional

| | |
|---|---|
| **No flicker or frozen artwork where a butterfly crosses an animated element** | **THE check.** Watch a butterfly cross the flowers specifically |
| No tearing or half-drawn sprite | |
| Correct draw order, stable between frames | |
| **Background restores exactly once every butterfly has gone** | `fbhash` against static Candidate B |
| **Dirty-list overflow never occurs** | Reported; non-zero is a finding |
| Skipped poses **zero** | |
| Spawn failure when the pool is full is silent and harmless | |
| Deterministic with a fixed seed, on the host | |
| **All fourteen elements unchanged** | |
| 30-minute soak with spawning and despawning throughout | |
| **Compact telemetry captured, `END` present** | |
| No RTC dependency | |

### Artistic

| | |
|---|---|
| **Does it read as alive, or as a sprite moving?** | The distinction that matters at 14 × 12 |
| **Is the scene still peaceful?** | The overriding question |
| Is the size right — or does it read as oversized? | |
| Is the flight path smooth and irregular, not mechanical? | |
| Does it visit flowers convincingly? | |
| **Is the frequency right?** | A butterfly every minute or two, not every ten seconds |
| Are the designs distinguishable? | |
| Does anything look wrong where it passes in front of the fence or the trellis? | The occlusion gap, §2 |

---

## 11. Recommended implementation sequence

| | | Why here |
|---|---|---|
| **1** | **One `env brief` capture on the accepted build** | Fourteen-element telemetry does not exist, and every projection above rests on twelve-element figures. **The format is now proven to survive a session** |
| **2** | **The composer and the shared commit loop** (changes 1 and 2) | **No artwork, host-testable, and required before any moving object.** Cheap now, expensive once two callers depend on the old shape |
| **3** | `kMaxDirtyRegions` → 64 and the bounded pool | Measured stack headroom supports it |
| 4 | Measure again | Before anything moves |
| 5 | **The `MovingObject` pool, the spawner, and ONE butterfly in Z1** | The smallest workload that exercises the animated-restore path |
| 6 | Measure again | The first moving-object measurement this project would have |
| 7 | A second butterfly, then a second design | A pool size and an atlas, not features |
| 8 | Foreground occlusion, if Z2 or the trellis is wanted | Needs a candidate to supply a mask |

> **Steps 1 to 3 produce nothing visible and are the most valuable items on the
> list.** One closes a register; the other two are the whole distance between
> this project and every moving object it will ever have.

---

## 12. Scope

| | |
|---|---|
| This assessment | **PREPARED. Not commissioned, not approved, not implemented** |
| Butterfly artwork | **NOT GENERATED** |
| Firmware | **UNMODIFIED** |
| The accepted fourteen-element scenery | **UNCHANGED** |
| Wildlife behaviour, a particle engine | **NOT IMPLEMENTED** |
| Birds, aquatic life, falling leaves | **NOT STARTED** |
| Character artwork production | **PAUSED**, not resumed |
| Weather simulation | **NOT STARTED** |
| Candidates A and C | **RETAINED, unanimated** |
| M1-B | **NOT STARTED** |
| **Candidate B** | **NOT the final selection** |

**Preserved by everything proposed here:** the single native 480 × 480 RGB565
framebuffer; the 11,520-byte staging band and staged complete-region
composition; beam-aware commits; the 15 MHz pixel clock; the **16 KiB SRAM
reserve**; conservative build-time SRAM accounting; flash-resident
frame-critical assets; no frame-critical microSD access; no continuous
full-screen redraw; the provisional **30 FPS** application target.

**Related:** `docs/architecture/MOVING_OBJECTS.md` (the architecture, and §1a for
the composition requirement), `M1A_E06A_ACCEPTANCE.md` (what was just
accepted), `M1A_ENVIRONMENT_ACCEPTANCE.md` (the fixed environment),
`M1A_E05_TELEMETRY.md` (the complete twelve-element record) and
`M1A_E06A_TELEMETRY.md` (the partial fourteen-element one — supplied as an owner
correction after this contract was written, which is why the text above cites
only the former), `docs/RISKS.md` R38 and R45.
