# Moving Objects — Shared Architecture Assessment

**Prepared 2026-12-04 as an assessment.**

> **SUPERSEDED IN PART, 2026-12-04.** The owner authorised E06-B.1, and the
> foundation this document proposed is now **implemented and host-validated
> pixel-exact**: the shared composer (§1a), the shared dirty list and commit
> loop (§1), the bounded pool (§6), the layer byte and the separated pivot /
> depth reference (§3), and `kMaxDirtyRegions` 64 (§4). Record:
> `docs/milestones/M1A_E06B1_INTEGRATION.md`. Handoff:
> `docs/milestones/M1A_E06B1_PHYSICAL_VALIDATION.md`.
>
> **Still not implemented:** foreground occlusion (§8 of the integration
> record — the importer carries a 1bpp mask, no renderer reads one, no candidate
> supplies one, so **sprites render in front of all scenery**), and
> `ObjLayer::kWaterBelow`, which needs a mask-restricted draw that does not
> exist.
>
> **Still not begun:** wildlife artwork, autonomous behaviour, the particle
> engine and character production. Nothing in the shipped build decides where a
> creature would go.
>
> The analysis below is preserved as written, including figures that the
> implementation has since replaced with measurements.

> **The question:** can inhabitants, wildlife and environmental particles share
> one moving-sprite rendering mechanism, rather than three?
>
> **The answer:** yes, and most of it already exists and has run on hardware.
> But there is one architectural conflict that must be resolved first, and it is
> not in the sprite code — it is in how the **environmental** renderer commits.

---

## 1. The conflict, stated first because everything else follows from it

E01–E05 rest on a property the owner's brief identifies precisely:

> *Unlike existing environmental elements, moving objects cannot be assumed to
> remain within permanently disjoint rectangles.*

**That is exactly right, and the consequence is larger than it looks.**

| | |
|---|---|
| What the twelve-element renderer does | Each element whose frame changed calls `commit_physical_region()` **independently**, composing *background + its own atlas frame* into the staging band and writing that rectangle |
| Why that is safe today | **All 66 rectangle pairs are disjoint**, asserted at compile time. No two elements can ever contend for a pixel, so no composition order exists and none is needed |
| What a butterfly breaks | It flies over the waterwheel. Its dirty rectangle overlaps the wheel's. Now **one region contains two owners**, and it must be composed **complete** — background, then the wheel's current frame, then the butterfly, in that order — and written **once** |
| What happens if it is not | The region is written twice. Between the two writes the panel is being scanned out, so the intermediate state is **visible**. That is the M0-F blink defect, reintroduced |

**So the environmental renderer and the moving-object renderer cannot remain
separate committers.** They must share one `DirtyList` and one composition
callback that knows about both.

| | |
|---|---|
| Is this hard? | **No.** `DirtyList` already merges transitively, `commit_physical_region()` already takes a composer callback, and the composer already draws background-then-content |
| Is it invasive? | **Yes, in one specific way**: `env_tick()` currently *is* the commit loop. It would become a *contributor* to a shared loop — it reports which rectangles changed and composes its tiles on request, instead of writing them itself |
| **Can it be deferred?** | **Only until the first moving object exists.** It is not optional, and it is cheaper to do before there are two callers than after |

---

## 1a. THE PRINCIPAL COMPOSITION REQUIREMENT, found 2026-12-04

> **When a moving sprite leaves a position that overlaps an animated element,
> restoring that position must reproduce the element's CURRENT animation frame.
> Restoring the static background is wrong.**

This is sharper than §1's double-write problem and it is a **separate** defect.
A single, well-ordered committer would still get it wrong, because the existing
composer does not know what to draw.

### Why the existing composer cannot do it

`compose_band()` in `firmware/renderer/environment.cpp` takes a `BandCtx`
naming **one** atlas and **one** frame index:

```cpp
void compose_band(Surface& stage, const Rect& window, void* ctx) {
    draw_asset_region(stage, kBackground, window);          // the static background
    if (c->atlas != nullptr) {
        draw_asset_frame(stage, *c->atlas, …, c->ox, c->oy); // ONE element, ONE frame
    }
}
```

| | |
|---|---|
| What it produces for an element's own rectangle | **Correct** — background plus that element's current frame |
| What it produces for an arbitrary region | **background only**, because no atlas is named |
| So erasing a butterfly that overlapped the flowers | leaves **static flowers** where the animated element should be |
| What that looks like | A rectangle of **frozen, out-of-phase artwork** trailing the sprite — and it corrects itself only when that element's own phase next changes, up to a full cycle later. For E03-C that is **4.8 s**; for the canopy, **6 s** |

### The measured scale of the problem

A **14 × 12** sprite, at every one of the 219,023 top-left positions on the
panel:

| | Positions | Share |
|---|---|---|
| Overlaps **no** animated rectangle | 160,553 | **73.3%** |
| Overlaps **one** | 53,844 | **24.6%** |
| Overlaps **two** | 4,626 | **2.1%** |
| Overlaps three or more | 0 | 0% |

**So a quarter of the panel is affected, and two-element overlap is real but
never more than two.** That bounds the composer: it must handle a region
intersecting **at most two** environmental elements for a sprite this size — but
the loop should be general, because a bird crossing the sky is larger.

### And the worst of it is exactly where a butterfly belongs

| Activity zone | Animated rectangles a 14 × 12 sprite would cross |
|---|---|
| **Z1 riverbank flowers** `[44,386,150,92]` | **`e05_flowers` in 2,300 positions**, `e03_c_pool` in 404 |
| **Z2 garden and trellis** `[376,206,104,76]` | **none** |
| **Z3 cottage front path** `[196,286,96,74]` | **none** |
| Z4 blossom tree `[340,86,80,96]` | `e05_willow` in 1,050 |
| Z5 hillside by the willow `[386,146,80,60]` | `e05_willow` in 560 |

> **The most natural place for a butterfly is on top of an animated element.**
> Z2 and Z3 are clear of everything, so a pilot confined to them would need
> none of this machinery — but it would also be a butterfly that never visits a
> flower, and deferring the problem only postpones it.

### What the composer must become

```
  for each merged dirty region, band by band:
      draw the static background
      for each ENVIRONMENTAL element intersecting this band, in element order:
          draw its CURRENT frame                     <- the missing step
      for each ACTIVE OBJECT intersecting it, in (layer, y) order:
          draw its current frame with transparency
      for each FOREGROUND OCCLUDER intersecting it:
          redraw the occluding background pixels over the sprite
      commit the band, once, beam-aware
```

**The missing step is one loop.** `draw_asset_frame()` already clips to the
`Surface`, `env_rect()` and the current frame index are already available
per element, and the atlas table is already there — so the function is about ten
lines:

```cpp
void compose_env_band(Surface& stage, const Rect& window, void*) {   // PROPOSED
    draw_asset_region(stage, kBackground, window);
    for (int i = 0; i < kEnvElementCount; ++i) {
        if (!g_el[i].enabled) continue;
        const Rect r = env_rect(static_cast<EnvElement>(i));
        if (!intersects(r, window)) continue;
        draw_asset_frame(stage, kAtlas[i], frame_src(i, g_el[i].phase.frame()),
                         r.x, r.y);
    }
}
```

**The hard part is not this function.** It is that `env_tick()` must stop
committing independently and become a contributor to one shared loop — §1 — and
that an element must draw on demand rather than only when its own phase changed.

### Correctness when both change in the same update

| Case | What the shared loop does |
|---|---|
| Sprite moves, no element changed | One merged region; the composer draws each overlapped element at its **current** frame. Correct by construction |
| An element changes, no sprite moved | As today, plus any sprite that happens to lie inside it |
| **Both change in the same update** | The merge unions both rectangles into one region and the composer draws background, then both elements at their **new** frames, then the sprite at its **new** position. **One write, correct end state, no intermediate state visible** |
| Two sprites overlapping each other | Transitively merged by `DirtyList`, composed in `(layer, y)` order |

> **The property that makes all four cases the same code is the one M0-F
> settled: a dirty region is composed COMPLETE, never background-then-objects.**
> Extending "complete" from *background plus one element* to *background plus
> every overlapping element plus every overlapping sprite* is a change of scope,
> not of principle.

---

## 2. What already exists, and what has run on hardware

**This is the surprising part: the M0-F diagnostic scene is a working prototype
of most of this, and the owner physically validated it** — ten movers crossing
paths through animated water and smoke at 30 FPS, reported as "worked
flawlessly" after the staged-composition fix.

**Re-verified against the source 2026-12-04**, for the E06-B assessment.

| Mechanism | Status | Where |
|---|---|---|
| **Sub-pixel positions** | **EXISTS** — 8.8 fixed point, logical pixels | `engine/include/lumen/scene.h`, `kFixedShift` |
| **Independent per-object motion** | **EXISTS** — per-mover speed, bounds, reversal | `engine/include/lumen/still_scene.h`, `StillMover` |
| **Previous + current dirty rectangles** | **EXISTS, and this is the important one** — both are added every update, and the merge collapses them | `engine/src/still_scene.cpp`, `collect_dirty()` |
| **Transitive rectangle merging** | **EXISTS**, with host tests | `engine/include/lumen/dirty.h` |
| **Depth ordering** | **EXISTS** — stable sort by ascending y, tested separately because overlapping sprites often share colours and an end-to-end test proves nothing | `engine/include/lumen/scene.h`, `depth_order()` |
| **Transparent sprite composition** | **EXISTS** for indexed sprites — `transparent_index`, honoured by `draw_asset_frame()` | `engine/include/lumen/asset_image.h` |
| **Sprite drawing from a flash atlas with a source rect** | **EXISTS** — built for four-direction character sheets | `draw_asset_frame()` |
| **Complete-region composition into staging** | **EXISTS**, and is the accepted architecture | `firmware/renderer/staging.h` |
| **Moving object over animated environment** | **EXISTS in prototype** — `collect_dirty()` already adds the pond rectangle when its phase changes *and* the movers' rectangles, and two movers walk through the pond rows deliberately | `still_scene.cpp` |
| **Flash-resident sprite assets, zero SRAM** | **EXISTS** — every asset is read from flash in place | `docs/art/M1A_ASSET_SPEC.md` §9 |
| Particle state with an active flag | **EXISTS in prototype** | `scene.h`, `Particle` |

### What does not exist

| Gap | Severity |
|---|---|
| **A shared commit loop** — §1 | **Blocking.** Required before the first moving object |
| **A composer that draws every overlapping element at its current frame** — §1a | **Blocking, and separate from the loop.** Without it, erasing a sprite restores the *static* background where an animated element should be |
| **Foreground occlusion in the renderer** | Medium. The **importer** supports `occlusion_mask` and emits a packed bitmask; **no renderer reads it, and no candidate supplies one**. So a character walking behind the mill is not yet possible |
| **A bounded object pool with lifetimes** | Medium. The prototype's movers are a fixed compile-time table that never spawn or despawn |
| **Off-screen spawn and despawn** | Medium. Nothing creates or retires an object |
| **Variable-interval event scheduling** | Medium. §6 |
| **Production sprite artwork** | Not an engineering gap — no character or wildlife artwork is commissioned |
| **`kMaxDirtyRegions` headroom** | **Blocking at the full workload.** §4 |

> **The honest summary: this is an integration problem, not an invention
> problem.** Eight of the twelve mechanisms exist and one of them — previous
> plus current rectangles, merged — is the single hardest thing about moving
> objects, and it has been working since M0-F.

---

## 3. The proposed shared mechanism

**One `MovingObject` abstraction, three users.** Nothing here duplicates the
character renderer; it *is* the character renderer, generalised at the only
point where inhabitants, wildlife and particles genuinely differ — their
behaviour.

```
  struct MovingObject {          // PROPOSED, not present
      std::int32_t x, y;         // 8.8 logical, as Villager already uses
      std::int32_t vx, vy;
      const AssetImage* atlas;   // flash-resident, indexed, transparency-keyed
      std::uint8_t  frames, dir;
      AnimPhase     phase;       // the E05 mechanism, unchanged
      std::uint16_t life_ms;     // 0 = permanent (an inhabitant)
      std::uint8_t  layer;       // depth class; ties broken by y
      bool          active;
  }
```

| | Who differs, and how |
|---|---|
| **Inhabitant** | `life_ms = 0`, driven by the simulation's routines, depth-sorted by y, casts a contact shadow |
| **Bird / butterfly** | `life_ms` set, spawned off-screen, free-flying, no shadow, depth class above the ground plane |
| **Falling leaf / blossom** | `life_ms` set, spawned at a canopy rectangle, gravity plus drift, despawns at the ground |
| **Fish rise** | `life_ms` short, spawned inside a water rectangle, **depth class below the water surface** — §5 |

**What they share:** position, velocity, an atlas, a phase, a dirty-rectangle
pair, a depth class, and a lifetime. That is the whole abstraction, and it is
small.

### Draw order

| | |
|---|---|
| **Within a layer** | Ascending y, stable — `depth_order()` as it stands |
| **Between layers** | A `layer` byte, compared first. Needed because a bird is not "behind" a character merely by being higher on screen |
| Proposed layers | `water_below` < `ground` < `character` < `air` < `foreground_occluder` |
| **Why a byte and not a float** | Ordering is a comparison, not a measurement, and an integer class cannot drift between frames. Two sprites flickering past each other is the defect `depth_order()`'s stability already prevents |

### Composition, per merged region

```
  for each merged dirty region:
      draw background
      for each ENVIRONMENTAL element intersecting it, in element order:
          draw its current frame, clipped to the region
      for each ACTIVE OBJECT intersecting it, in (layer, y) order:
          draw its current frame with transparency, clipped
      for each FOREGROUND OCCLUDER intersecting it:
          redraw the occluding background pixels over the sprite
      commit the region, once, beam-aware
```

| | |
|---|---|
| **Everything in that loop already exists** except the occluder step and the two inner iterations being driven from a shared list | |
| The `Surface` clip rectangle | **Already supports this** — a region compose is bit-identical to a full one, by design |
| **Foreground occlusion, cheaply** | Not a third draw pass over the sprite: redraw the background's occluding pixels *after* the sprite, using the packed bitmask the importer already produces. One bit per pixel, read from flash |

---

## 4. Dirty-region capacity — the arithmetic reopens R38

| | Rectangles before merging |
|---|---|
| Twelve environmental elements, today | **12** |
| After the canopy refinement (−1 +3) | **14** |
| 2 butterflies + 4 birds + 6 leaves, ×2 each | **+24 → 38** |
| Ten inhabitants, ×2 each | **+20 → 58** |
| **`kMaxDirtyRegions`** | **40** |

**The full workload exceeds the list by 18 entries.** Overflow is handled by
*widening* a region, which is correct but does more work — and a renderer that
silently does more work than a well-sized list would is exactly what the
constant was raised from 12 to 24, and then to 40, to avoid.

Two ways out, and they are not exclusive:

| | |
|---|---|
| **Raise the limit to 64** | `DirtyList` grows from 648 B to 1,032 B, **+384 B of stack** (it is a local in the tick function, not a global). Core-0 stack high-water was 2,020 B of 8,192 with one element, so the headroom is ample — but **that figure has never been re-measured**, which is its own problem |
| **Bound active objects by the budget** | With 14 environmental regions and ten inhabitants at 34 rectangles, only **3 concurrent moving objects** fit under 40. That is a real, derived bound — not a guess |
| **Recommendation** | **Both.** Raise to 64 *and* bound the object pool at 8, so the limit is never the thing that silently absorbs a design change |

> **Merging makes the typical case far smaller** — a character moving one pixel
> merges its two rectangles into one, and nearby objects merge with each other.
> But the list is sized for the *worst* case by design, because overflow does not
> fail, it degrades.

---

## 5. Interaction with animated environmental tiles

This is where moving objects meet the thing E01–E05 built, and there are three
distinct cases.

| Case | What it needs |
|---|---|
| **Object over an opaque environmental tile** — a butterfly above the waterwheel | The shared commit of §1. The tile is drawn first, the sprite over it. **The tile's own frame must be drawn even if its phase did not change this update**, because the region is being rewritten and composition is complete |
| **Object behind a tile** | A `layer` below the element. Nothing new beyond ordering |
| **Object inside a water surface** — a fish rising | **The hardest case.** The water tile is *opaque* and carries its own background, so a fish drawn before the tile is erased and one drawn after floats on top of the water rather than in it. Either the fish is drawn after and accepted as *at* the surface, or the water element gains a mask-restricted draw so a layer can sit behind it |
| | The mask-restricted draw is **already analysed and already declined once**: `M1A_E02_CONTRACT.md` §4 proves that drawing an opaque tile restricted to its permitted-change mask is bit-identical to drawing it whole. **E06-E aquatic life is the first proposal that would genuinely need it** |

### The rule that falls out

> **An environmental element must be able to draw its current frame on demand,
> not only when its phase changes.**

Today `env_tick()` draws a tile *because* its phase changed. Under a shared
commit it must also draw a tile *because something else* made its rectangle
dirty. That is a small change — `env_redraw()` already does exactly this for the
diagnostic commands — but it is the behavioural difference that makes the shared
loop correct, and it is worth naming before it is discovered as a bug.

---

## 6. A simple event system

The brief asks for infrequent events with variable intervals and natural quiet
periods, without a weather engine or NPC simulation. **The vegetation mechanism
already demonstrates the shape of the answer.**

| Requirement | Proposed mechanism |
|---|---|
| **Infrequent events** | A per-spawner next-event time, derived from a counter rather than accumulated — the same discipline `AnimPhase` uses |
| **Variable intervals** | `next = now + min_ms + (rng() % span_ms)` |
| **Deterministic seeded sequences** | A small explicit PRNG per spawner, seeded from a constant in tests and from the RTC *or a fixed fallback* in production. **The fallback matters: nothing may depend on RTC validity**, which `POWER_AND_TIME.md` requires and `M4_WIND_STATE.md` restates |
| **Independent lifetimes** | `life_ms` on the object, decremented by the tick's `dt` |
| **Bounded populations** | A fixed-size pool. **Spawn fails silently when full** — a dropped butterfly is invisible; a heap allocation in the render path is forbidden |
| **Natural quiet periods** | Fall out of the interval distribution. A spawner whose interval is 20–90 s produces quiet by construction, not by scheduling |

| | |
|---|---|
| **What this is not** | A weather engine, an NPC simulation, a behaviour tree, or a general scheduler |
| How big | A pool, a next-event time and a PRNG per spawner. Testable entirely on the host, which is where the determinism requirement is satisfied |
| **The one trap** | An event system seeded from the clock is untestable and an event system seeded from a constant is identical every power cycle. **Seed from the persisted world state** when M5 exists; until then, a constant, and say so |

---

## 7. Performance projections

**Baseline: the measured twelve-element E05 firmware. Everything added below is
calculated, not measured.**

### Sprite footprints, estimated

| | Size | Per object | Count | Unmerged worst | Typical merged |
|---|---|---|---|---|---|
| Butterfly | 12 × 12 | 144 px | 2 | 576 px | ≈ 294 px |
| Bird | 16 × 12 | 192 px | 4 | 1,536 px | ≈ 784 px |
| Falling leaf | 6 × 6 | 36 px | 6 | 432 px | ≈ 222 px |
| **Wildlife and leaves together** | | | **12** | **2,544 px — 1.10%** | |
| Inhabitant with contact shadow | 32 × 48 | 1,536 px | 10 | 30,720 px | **17,680 px** — the established figure |

### Combined worst case

| | Dirty px | Share | Flash read at 30 FPS |
|---|---|---|---|
| **Twelve elements, today — MEASURED ON HARDWARE** | **36,308** | **15.76%** | **2.18 MB/s** |
| + canopy refinement, full | 44,456 | 19.30% | 2.67 MB/s |
| + wildlife and leaves | 47,000 | 20.40% | 2.90 MB/s |
| **+ ten inhabitants** | **64,680** | **28.07%** | **4.49 MB/s** |
| *reference: the figure `M1A_PLAN.md` §5 costed* | *57,600* | *25%* | *3.46 MB/s* |

**Convention, stated so the figures are comparable:** an opaque environmental
tile reads **2 B per dirty pixel and no background**, because the tile replaces
the background. A moving object reads **3 B** — 2 B of background to restore
plus 1 B of indexed sprite source. That difference is why adding 17,680 px of
characters costs more bandwidth per pixel than adding 8,148 px of canopy.

| | SRAM traffic (6 B/px) | Plus the scanout |
|---|---|---|
| Full workload, worst | **11.64 MB/s** | 26.6 MB/s |

### What the measured baseline adds

**The twelve-element worst case is no longer a projection**
(`M1A_E05_TELEMETRY.md`): 36,308 px was reached on hardware and cost
**15,565 µs** of total update, **873 µs** of framebuffer write, **12,434 µs** of
composition, with **0 DMA errors** and **0 stall recoveries**.

| | |
|---|---|
| **Cost per dirty pixel, measured** | 15,565 µs / 36,308 px = **0.429 µs/px** of total update, and **0.024 µs/px** of framebuffer write |
| **What that licenses, crudely** | The full 64,680 px projection scales to ≈ **27.7 ms** of total update if cost is linear in area — **83% of the 33,333 µs budget at 30 FPS** |
| **Why that is a warning, not a number** | Cost is **not** linear in area. Moving objects read 3 B/px against a tile's 2, they add regions rather than enlarging one, and the per-region beam wait is paid per region: **4,065 beam waits with a worst of 1,874 µs** already dominate the 12,434 µs worst composition. **More regions costs more waiting, not just more pixels** |
| **The honest conclusion** | **The full moving-object workload has no measured headroom claim.** 46.7% of the budget at twelve static-rectangle elements does not establish that ten characters and twelve wildlife objects fit, and the linear extrapolation above is offered as the *optimistic* bound rather than an estimate |
| What would settle it | The staged increments in `M1A_E06_SCOPE.md` §9 — measure at each step rather than extrapolating across all of them |

**The full workload sits 30% above the last costed point**, which is a planning
figure rather than a limit — and the architecture's saving grace is unchanged:
**the scanout DMA reads SRAM, never flash**, so a slow flash read costs frame
rate, not stability.

### SRAM

| | Bytes |
|---|---|
| Free today (heap + margin) | **35,472** |
| **Usable after the 16 KiB reserve** | **19,088** |
| Per moving object, estimated | ≈ **24** |
| A pool of 8 | **192 B — 1.0% of the usable budget** |
| A pool of 32 | 768 B — 4.0% |
| Ten inhabitants with routine state | ≈ 320–640 B |
| `DirtyList` raised to 64 | **+384 B of STACK**, not static SRAM |
| **Resident sprite artwork** | **0** — flash-resident, read in place |

**SRAM is not the constraint.** The constraints are the dirty-region list (§4)
and the worst-case dirty area.

---

## 8. What to implement, in what order

| | | Blocking? |
|---|---|---|
| **1. The shared commit loop** | `env_tick()` becomes a contributor to a shared `DirtyList` and a shared composer; elements gain draw-on-demand | **YES.** Before the first moving object |
| **2. `kMaxDirtyRegions` → 64, and a bounded pool** | +384 B of stack; the pool bound derived from the list, not guessed | **YES** at the full workload |
| 3. The `MovingObject` pool, with lifetimes and a layer byte | Generalises `StillMover`; no new primitive | For wildlife |
| 4. Off-screen spawn and despawn, with a seeded interval | §6 | For wildlife |
| 5. Foreground occlusion in the renderer | The importer's bitmask exists; a candidate must supply a mask | For characters walking behind buildings |
| 6. Mask-restricted environmental draw | Already analysed; declined once | **Only** for E06-E aquatic life |
| 7. A contact shadow on the shared object | `(c >> 1) & 0x7BEF`, already specified and verified exhaustively | For characters |

> **Items 1 and 2 are the whole of the "do it before, not after" list.** Both
> are cheap now and expensive once two callers exist. Neither needs any artwork,
> and both are host-testable.

---

## 9. What this must not become

| | |
|---|---|
| A particle engine | **Excluded by the brief.** A bounded pool of authored sprites is not one |
| A duplicate of the character renderer | **This assessment's conclusion is that there should be ONE renderer**, which inhabitants use with `life_ms = 0`. Any wildlife-only sprite path would be the duplication the brief warns against |
| Run-time deformation or procedural geometry | **Excluded**, as for E05 |
| Alpha blending | **Not required.** Indexed sprites with a transparency key, as characters were always specified |
| Dynamic allocation in the render path | **Forbidden.** A full pool drops a spawn silently |
| An RTC dependency | **Forbidden.** §6 |

---

## 10. Status

| | |
|---|---|
| This assessment | **PREPARED. Nothing implemented** |
| The shared commit loop | **IDENTIFIED AS REQUIRED, not built** |
| `MovingObject` | **PROPOSED, not built** |
| The event system | **PROPOSED, not built** |
| Wildlife, particles, aquatic life | **NOT IMPLEMENTED** — `docs/art/M1A_E06_SCOPE.md` |
| Character production | **NOT STARTED** |
| Foreground occlusion | Importer **yes**, renderer **no**, artwork **none** |
| M1-B, M1-C, M1-D | **NOT STARTED** |

**Preserved unchanged by everything proposed here:** the single native 480 × 480
RGB565 framebuffer; the 11,520-byte staging band and staged complete-region
composition; beam-aware commits; the 15 MHz pixel clock; the **16 KiB SRAM
reserve**; flash-resident frame-critical assets; no frame-critical microSD
access; no continuous full-screen redraw; the provisional **30 FPS** target.

**Related:** `M1A_CHARACTER_CONTRACT.md` (the character renderer this
generalises), `M0F_BLINK_INVESTIGATION.md` §4 (why a region is composed
complete), `M1A_E02_CONTRACT.md` §4 (mask-restricted tile drawing),
`engine/include/lumen/dirty.h` (why merging is not optional).
