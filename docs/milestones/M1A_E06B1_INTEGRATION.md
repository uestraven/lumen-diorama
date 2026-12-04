# LUMEN — M1-A E06-B.1: Shared Moving-Object Rendering Foundation

| | |
|---|---|
| Task | E06-B.1 — one composition and commit path for fixed environmental animation **and** independently moving transparent objects |
| Authorised | Owner brief, 2026-12-04. Implementation **and** synthetic diagnostic validation |
| Status | **Implemented. Host-validated pixel-exact. NOT validated on hardware.** |
| Release | `v0.2.7-m1a-e06b1`, pre-release |
| Stops at | The physical validation handoff — `M1A_E06B1_PHYSICAL_VALIDATION.md` |

**Production butterfly artwork and autonomous wildlife behaviour are not part
of this task and were not produced.** The sprites that move in this build are
synthetic engineering patterns in colours no Willowbrook palette contains. See
§7.

---

## 1. What was wrong, precisely

Two separate defects, repeatedly conflated during preparation. Both had to be
fixed and only one of them was the obvious one.

### 1a. The double write

The fourteen environmental elements each commit their own rectangle the moment
their phase changes. That is correct **only** because all 66 of their rectangle
pairs are disjoint — asserted at compile time in `environment.cpp` — so no pixel
ever has two owners in one update.

A moving object destroys that immediately. A butterfly over the waterwheel puts
two owners in one region. Two independent commits would write the shared pixels
twice, and between the two writes the framebuffer holds a half-finished state
that the scanout is reading continuously. That is the M0-F blink defect,
returning by a new route.

### 1b. The static restore — the one that is easy to miss

Erasing a moving sprite means recomposing the rectangle it vacated. The old
composer, `compose_band()`, took **one atlas and one frame index**:

```
draw background
draw this element's current frame
```

Asked to recompose an arbitrary region, it names no atlas, and so draws **the
static background only**. A butterfly leaving a position over the animated
flowers would leave a rectangle of frozen, out-of-phase artwork behind it,
correcting itself only when that element's phase next changed — up to 4.8 s for
the pool and 6 s for the retired canopy.

**A single correctly-ordered committer would still restore the wrong pixels.**
Fixing 1a does not fix 1b. They needed one change each, in the same place.

Measured, from the preparation survey: a 14×12 sprite overlaps an animated
rectangle in **26.7% of its 219,023 possible positions** — 24.6% one element,
2.1% two, none three. And the single most natural place for a butterfly, the
flowers, is one of them.

---

## 2. The rule

> **Never restore an animated region from its static background alone while that
> element is enabled. Compose the region COMPLETE, from the current scene state,
> every time.**

This is the M0-F conclusion extended rather than revised. A dirty region was
already composed complete — background then content, never
background-then-wait-then-content. What changes is the scope of *complete*: from
*background plus one element* to **background plus every intersecting element at
its current frame plus every intersecting sprite in draw order**.

---

## 3. What was built

### `engine/include/lumen/scene_compositor.h`, `engine/src/scene_compositor.cpp` (new)

```cpp
Rect compose_region(Surface& dst, const Rect& region, const SceneState& st);
int  env_layers_intersecting(const Rect& region, const EnvLayer* env, int count);
```

`SceneState` is a flat description — background, an array of `EnvLayer`
(atlas, rect, **current** frame, enabled), an optional `MovingObjectPool`, and a
named-but-unimplemented occlusion hook. Order, exactly:

1. the static background, over the whole region, always and first;
2. every **enabled** environmental layer intersecting the region, at its
   **current** frame, in layer-array order;
3. every **active, visible** moving object intersecting the region, in
   deterministic draw order, with transparency;
4. foreground occlusion — **not implemented**, see §8.

It lives in `engine/` and includes no SDK header, which is what makes §6
possible: the identical function composes one 480×12 staging band on the device
and the whole 480×480 scene on the host.

Step 1 is redundant for a region fully covered by an opaque tile. It is done
anyway: a staging band is not cleared before composition, and depending on the
artwork to cover every pixel is a property of the art rather than of the code.

### `engine/include/lumen/moving_object.h`, `engine/src/moving_object.cpp` (new)

A bounded pool, `kMaxMovingObjects = 16`, no allocation anywhere. One
representation for butterflies, the ten inhabitants and any future particle,
because to the renderer they are the same thing: a transparent sprite at a
sub-pixel position showing one frame of an atlas, needing its previous and
current bounds recomposed. They differ only in **behaviour**, which lives
outside this file. A wildlife-only sprite path would have duplicated the
character renderer, which is the thing the assessment said to avoid.

**The two anchors are held apart.** `pivot_x/pivot_y` is the visual anchor — the
point the object's position places. `depth_row` is the row used for depth
sorting. For a walking character both are the feet and the distinction is
invisible; for a hovering butterfly the pivot is the wing root and the depth row
is not meaningful, which is why `layer` exists and is compared **first**. The
importer's `foot_anchor` serves both purposes and warns when they conflict; this
struct is where the two meanings finally separate, and `object <slot>` prints
them on separate lines.

Draw order is layer, then `cur.y + depth_row` in scene coordinates, then the
spawn id. The id tiebreak is the part that matters: two objects at identical
depth must not swap order between frames.

A full pool **refuses** a spawn and returns −1. The caller decides whether that
matters — correct behaviour for ambient wildlife, a bug for an inhabitant, which
is why an index is returned rather than a bool. `scene report` counts refusals.

### `firmware/renderer/environment.{h,cpp}` (shared update and commit)

`env_tick()` was a loop that advanced each element and committed its rectangle
immediately. It is now two phases:

1. **Phase.** Every enabled element advances from the clock. A change
   synchronises that element's `EnvLayer` and adds its rectangle to **one**
   `DirtyList`. Nothing is drawn.
2. **Commit.** Every object that changed contributes its previous and current
   bounds; every despawn contributes the rectangle it vacated. Then each
   **merged** region is composed complete through `compose_region()` and written
   **once**.

New public surface:

```cpp
void env_attach_objects(const MovingObjectPool* pool);   // nullptr detaches
const SceneState& env_scene_state();
void env_commit_region(const Rect& region);   // any region, composed complete
int  env_layers_over(const Rect& region);
```

`env_disable()` and `env_redraw()` now go through the same path, so disabling an
element under a sprite no longer erases the sprite.

**For the fourteen-element environment with no moving objects, the merge is a
no-op** — the rectangles are disjoint — so the region count, the band count and
the dirty area are identical to the previous implementation's. That is what
makes this refactor comparable to the accepted baseline rather than a new
measurement.

### A defect found in this work, by its own test

The first implementation added every object's `prev` rectangle unconditionally.
`prev` is the erase mechanism and must never be skipped when the object did
move — but for a **parked** object `prev` equals `cur`, so its rectangle would
have been dirty on every single update: a continuous redraw of something that is
not changing, which is precisely the cost the resting-vegetation sequence
mechanism was engineered to avoid.

`MovingObject::needs_redraw` now records whether anything about the object's
*appearance* changed since `begin_update()`: the integer bounds moving, the
frame changing, or visibility changing. **Sub-pixel motion that crosses no pixel
boundary is not a change**, because it produces the identical pixels. Scenarios
F and G exist to make the distinction observable, and
`a_parked_sprite_contributes_no_dirty_rectangle` pins it.

A second defect in the same place: the dirty collection originally iterated
`draw_order()`, which returns only the **visible** objects — so an object that
had just been hidden, the one whose rectangle most needs recomposing, would
never have been erased. It now iterates every active slot.

### `engine/include/lumen/dirty.h` — `kMaxDirtyRegions` 40 → 64

Risk R38, reopened for this workload. The arithmetic, now asserted rather than
written down:

| | |
|---|---|
| Fourteen elements, all changing in one update (`env on` forces exactly that) | 14 |
| Sixteen objects × two rectangles each | 32 |
| **Worst case the pool can actually produce** | **46** |
| Old limit | 40 — **below it** |
| New limit | **64** |

The despawn case cannot coincide with the moved case: a despawned object has no
current position. 64 clears 46 with headroom for the element count to grow
without this constant being revisited, which is the mistake already made twice
(12 → 24 → 40).

Two `static_assert`s enforce it — `2 * kMaxMovingObjects <= kMaxDirtyRegions` in
`moving_object.h`, and `kEnvElementCount + 2 * kMaxMovingObjects <=
kMaxDirtyRegions` in `environment.cpp`.

**Overflow remains non-corrupting and is now detectable.** `add()` widens an
existing region rather than dropping one, so an over-full update is *larger*,
never wrong. `EnvStats::dirty_overflows` counts it and both `env brief` and
`scene report` print it, because an update that silently did more work than a
well-sized list would is an update that invalidates every measurement taken from
it. `EnvStats::dirty_not_disjoint` additionally checks the invariant `add()`
maintains: two overlapping committed regions would mean a pixel written twice in
one update, which is defect 1a.

---

## 4. Memory

Measured from the link map of the packaged build, not estimated.

| | E06-A `v0.2.6` | E06-B.1 | Δ |
|---|---|---|---|
| Total static SRAM | 489,080 B | **491,344 B** | **+2,264 B** |
| of which framebuffer | 460,800 B | 460,800 B | 0 |
| Free (heap + margin) | — | **32,944 B (32.2 KiB)** | |
| Safety margin requirement | 16,384 B | **met**, 16,560 B spare | |
| **Resident artwork SRAM** | **0** | **0** | Flash is memory-mapped |

Itemised, from the map:

| Symbol | Bytes | What it is |
|---|---|---|
| `diag::g_pool` | 1,484 | the 16-slot object pool (`.data`, because `visible` defaults true) |
| `fb::g_layer` | 392 | fourteen `EnvLayer` — the shared scene description |
| `diag::g_stats` | 104 | `ObjStats` |
| `diag::g_slot` | 48 | the scenario's slot indices |
| `fb::g_stats` growth | 36 | nine new `EnvStats` counters |
| `fb::g_scene` | 20 | the `SceneState` |
| `diag::g_scenario`, `fb::g_objects` | 8 | |
| Alignment and fill | ~172 | |

Flash, diagnostic sprite data: `kLargeData` **12,288 B**, `kSmallData`
**672 B**, `kPalette` **16 B** — **12,976 B** total, `constexpr` and therefore
initialised data in flash, costing no SRAM. The same property every production
asset has.

### Stack — a projection, not a measurement

`DirtyList` grows from 648 to **1,032 bytes**, +384 B. Every instance in the
firmware is a local — one in `visual_tick()`, one in `env_tick()`, and they are
not live at the same time — so the increase lands on the **stack**, not in
static SRAM, and the 16 KiB reserve is untouched.

Measured core-0 high-water with fourteen elements was **2,240 B of 8,192**. This
projects **2,624 B, 32.0%**. **That is arithmetic.** The figure must be
re-measured on hardware with `memory`; it is listed as an outstanding item in
the validation handoff.

---

## 5. What the host tests establish

`scripts/run_tests.sh --asan`: **508 tests, 508 passed, 22,730,327 assertions**,
clean under AddressSanitizer and UndefinedBehaviorSanitizer.

New: `tests/test_moving_object.cpp` (12 tests), `tests/test_scene_compositor.cpp`
(28 tests).

### The reference comparison

`compose_region()` can produce **any** region of the scene from the current
state. Applied to the whole screen it gives the scene as it should look; applied
to a set of dirty rectangles it gives what the renderer actually does. The
central test drives a logical scene through dirty-region bookkeeping and
compares the result against a **full render of the same state, pixel for pixel,
after every single step** — on a background whose every pixel encodes its own
coordinates and element atlases whose every pixel encodes (frame, x, y), so a
pixel restored from the wrong place or the wrong frame is a specific wrong
number rather than "something looks off".

**What that proves and what it does not.** Both sides call the same
`compose_region()`, deliberately. That is what makes it a test of the
**bookkeeping** — stale animated pixels, sprite trails, a region forgotten when
two things changed at once — rather than of the compositor against an
independent implementation. The compositor's own behaviour (transparency, draw
order, clipping, which frame) is asserted directly and separately, against
explicit expected values.

| §11 requirement | Where |
|---|---|
| No stale animated-background pixels | scenarios B, C, D, G, H + the random walk |
| No sprite trails | scenarios A, E, I, J, K |
| Correct transparency | `a_sprite_is_transparent_where_its_key_index_is` |
| Correct overlapping sprite composition | `overlapping_sprites_compose_in_draw_order`, scenario E |
| Correct environmental frame selection | `an_element_is_drawn_at_its_CURRENT_frame` (and the same region at frame 0 differs, so the check is not vacuous) |
| Correct draw order | layer-beats-depth, and stable at equal depth across 20 frames |
| Correct clipping | `a_partially_off_screen_sprite_is_clipped_not_wrapped`, scenario J |
| Exact restoration after despawning | scenario I — five appear/fly/disappear cycles, then `f == before` |
| Exact background restoration after disabling all animation | `the_environment_alone_is_unchanged_by_all_of_this` |
| Unchanged output with no moving objects | a null pool and an empty pool produce byte-identical frames |
| Adversarial transition sequences | scenario H; and a 180-step deterministic random walk interleaving motion, frame changes, spawns, despawns and irregular element phases, checked against a full render every step, ending back at the start frame exactly |

### The negative control

`the_OLD_background_only_restore_is_caught_by_this_harness` reproduces the old
behaviour on purpose — erase the vacated rectangle with the static background
alone — and asserts the comparison **fails**, with exactly
`|vacated ∩ element|` wrong pixels and no others. Without it, every test above
would be worthless if the harness could not detect the defect it exists to
prevent.

### Capacity

`the_combined_workload_fits_the_raised_region_limit` fills the pool, confirms the
17th spawn is refused with −1, moves all sixteen so previous and current are
disjoint, and checks the list neither overflows nor loses disjointness.
`an_overflowing_list_is_detectable_and_still_correct` contributes 144 rectangles
to a 64-slot list, confirms `overflowed()` is true, that every contributed
rectangle is still **covered** by some widened region, and that the composed
result still equals the reference.

### What they cannot establish — ever

That the PIO timing drives this panel; that 150 MHz is sufficient; the real
frame rate, refresh rate or render time; the beam-synchronised commit's
behaviour; that the board runs for 30 minutes without resetting. **No claim in
this document about hardware behaviour is supported by evidence, because none
has been gathered.**

---

## 6. Instrumentation

### The paced mode — risk R25, addressed where evidence permits

The environment mode is **not** frame-paced: `visual_tick()`'s `kEnvironment`
branch returns before the deadline check, so `env_tick()` runs free, the 33,333
µs budget is a production target rather than a limit that mode enforces, and the
only rate worth quoting from it is `drawn / elapsed`.

`VisualMode::kMovingObjects` enforces its deadline. `obj_step()` returns −1 when
a step is not due and does not run; a step that became due while the previous one
was still running is counted as a **missed deadline** with its overrun recorded.
So this mode produces, for the first time in the project, a genuine **application
frame rate** measured against a requested one:

| Reported | Meaning |
|---|---|
| `req` | requested FPS, default 30 — the production baseline |
| `ach` | steps that **ran** / elapsed — the achieved application rate |
| `drawn` | steps that **wrote at least one region** / elapsed |
| `miss`, `late` | deadlines missed, and the worst overrun in µs |
| `upd worst`, `mean` | per-step duration: scenario advance, phase advance, composition, every commit |
| `budget` | 33,333 µs at 30 FPS, printed beside the worst update so the comparison needs no arithmetic |

R25 is **not closed**: the figure exists and is printed, and no capture has been
supplied. It is closable by one `scene report` from the board.

### Region and area accounting

`env brief` gains one line, and `scene report` the same figures:

```
shared pre 46 post 31 obj 32 px 48210 lim 64 ovf 0 ndj 0
```

`pre` is rectangles **contributed**, `post` what was **committed** after
merging, `obj` the object contribution, `px` the merged area, `lim`
`kMaxDirtyRegions`. `ovf` and `ndj` must both be zero.

`last_dirty_px` (the sum of the changed elements' own rectangles, the figure the
twelve-element baseline used) and `last_merged_px` (what was actually written)
are reported **separately**, because they differ as soon as anything overlaps and
conflating them would silently break comparability with the accepted baseline.

### Three framebuffer-write durations, still three

R46's separation is preserved unchanged: worst single **band** (the only one
comparable to the 986 µs blanking interval), worst single **region**, and the
per-update **sum**. Both reports print `SUMISNOTCONTAINMENT` beside the sum.
**Blanking containment is not claimed**, and cannot be claimed from a duration
comparison.

### Capturable, with an END marker

`scene report` is ~17 lines and terminates with `END`, so truncation into a
bounded scrollback is detectable rather than silent — risk R47's mechanism,
reused. `scene status` is the readable form, ~45 lines.

---

## 7. The synthetic sprites

**`firmware/diagnostics/diag_sprites.{h,cpp}`. These are not butterflies, and
they are not candidates for anything.** Every property is chosen to make a
rendering defect obvious rather than to look like something:

- a **hard one-pixel white edge** round the drawn shape, so a clipping error off
  by one pixel is a nick in a straight line rather than a slightly different
  blur;
- **transparent corners**, so the tile's rectangle is *not* the drawn shape — a
  sprite drawn opaquely over its whole tile would hide the transparency bug this
  is meant to catch, and would cover its own stale-pixel trail;
- a **per-frame colour and marker pixel**, so the displayed frame is legible
  from a photograph and a disagreement between the frame index and the frame on
  the panel is visible without instrumentation;
- a **diagonal hatch whose phase advances with the frame**, so motion inside a
  stationary sprite is unmistakable — which is scenario F;
- a **footprint that changes between frames**, asserted at compile time, because
  a constant footprint would prove nothing in scenario F.

Two sizes, both measured rather than chosen:

| | Size | Why |
|---|---|---|
| Butterfly scale | **14 × 12**, 4 frames | `M1A_E06B_CONTRACT.md` §1: a realistic 7 cm wingspan at the scene's 28 px/m is **2.0 px** and unusable. The scene's own small objects — violet flower heads, 12×9 median, 16×18 largest — set the believable range |
| Inhabitant scale | **32 × 48**, 8 frames | `M1A_CHARACTER_CONTRACT.md`. Scenario L must hold at the projected workload, and a character sprite is **9.1×** the area |

Both are indexed 8-bit with palette entry 0 as the transparency key — what
production sprites will be — so the path exercised here is the one that will
carry real artwork.

**The final species, sprite dimensions and event frequency remain unprescribed.**
14×12 is the size the renderer was tested at, not a decision.

---

## 8. Occlusion is NOT implemented

Documented because the absence must not be mistaken for correctness.

**The importer's representation.** `tools/asset_import.py` accepts
`kind: "occlusion_mask"`: a 480×480 PNG that must be black, white or fully
transparent. It is built into **one bit per pixel, packed little-endian within
each byte**, index `y * width + x`, a set bit meaning *"foreground occludes a
character here"*, emitted with `format: "bitmask"`. 480×480 is **28,800 B**.
`M1A_ASSET_SPEC.md` §7 describes it to the art agent.

**The renderer path.** There is none. No renderer has ever read an occlusion
mask; `SceneState::occlusion` is a named hook that is always `nullptr`;
`compose_region()` step 4 is a comment. **Candidate B supplies no mask at all.**

**The consequence, stated plainly: diagnostic sprites render IN FRONT OF ALL
SCENERY.** A sprite behind the willow trunk will be drawn over it. Both reports
print `occlusion NOTIMPLEMENTED`, `scene status` says so in a sentence, and the
header comment on `SceneState::occlusion` says it so that nobody concludes from
its absence that sprites are correctly occluded.

`ObjLayer::kWaterBelow` is likewise declared and **unused**: drawing beneath an
opaque water tile needs a mask-restricted draw that does not exist.

---

## 9. The twelve scenarios

Every scenario's motion is a pure function of a step counter, so a re-run is
identical and a defect is reproducible rather than anecdotal. All twelve run
both on the host (checked against the reference every step) and on the device
(`scene <letter>`).

| | Scenario | What a failure means |
|---|---|---|
| **A** | one sprite over static scenery | the control: no animated rectangle is touched, so a trail here is a previous-bounds defect and nothing else. Uses quarter-pixel steps, so the bounds change on one step in four |
| **B** | crossing the animated flowers | **the defect's scenario.** The vacated rectangle must hold the flowers' *current* frame |
| **C** | crossing animated water | the same, against the pool's 600 ms phase |
| **D** | spanning two elements at once | the composer must draw both. Placed across the middle-current / pool seam, where two rectangles are vertically adjacent |
| **E** | two sprites with overlapping bounds | draw order by layer, and transitive merging into one region written once |
| **F** | frame change, no movement | `prev == cur`, so exactly **one** region must be dirty |
| **G** | element changes beneath a stationary sprite | the sprite must survive a region it did not cause to be dirty — and must cost nothing itself |
| **H** | element, position and frame all change | the adversarial transition |
| **I** | appearance and disappearance | after the despawn the rectangle must hold the environment and nothing else |
| **J** | partially off-screen movement | clipping at both edges, no wrap, nothing written outside the panel |
| **K** | repeated pause, resume, reset | a paused object must contribute no rectangle; resuming must leave no residue |
| **L** | ten inhabitant-scale + two butterfly-scale | **an engineering stress test, not a production performance claim** |

### Scenario L on the host

```
27 rectangles before merging, 14 after, worst 31,696 dirty px (13.76% of the panel)
```

Twelve objects × 2 + three animated elements = 27, which is what the capacity
analysis predicted for this workload. **No figure here is a performance claim**:
it is a host-side count of rectangles and pixels, with no timing in it at all.

---

## 10. Serial interface

```
scene list                  the twelve scenarios and what each proves
scene <A..L>                select one; selects the paced mode too
scene off                   despawn everything, restore the scenery
scene fps <n>               requested rate, ENFORCED; 0 = unpaced
scene reset                 re-seed and zero the statistics
scene status                the readable report
scene report                compact, capturable, END marker
object | object <slot>      the pool, or one object in full
env brief                   now includes the shared-list line
```

`scene reset` is the comparison primitive: run, measure, reset, run again. It
re-seeds the scenario and zeroes **its** statistics without touching the
environment's own counters, the elements' clocks, their phases or the breeze
offsets — so a scenario cannot disturb a measurement the environment is
accumulating. Five workloads (`off`, and any four scenarios) are therefore
comparable in one session.

---

## 11. Scope: what was deliberately not done

| Not done | Why |
|---|---|
| A separate butterfly renderer | explicitly forbidden, and the assessment found it would duplicate the character renderer |
| Production butterfly artwork | not authorised |
| Autonomous wildlife behaviour | not authorised. Nothing here decides where a creature would go |
| Birds, falling leaves, aquatic life, character artwork, weather | out of scope |
| A second framebuffer | forbidden. 460,800 B, and the staging band exists precisely so it is not needed |
| A generalised rendering scheduler | no demonstrated workload requires one. The evidence available does not justify it, and the previous telemetry session said so explicitly |
| Changes to accepted artwork or timing | none. Every approved period, offset, sequence and resting hold is byte-identical |
| The final resolution-strategy selection | the owner's |
| M1-B | not started |

---

## 12. Decisions recorded

| Decision | Where |
|---|---|
| **One composer for environment and moving objects; never restore an animated region from its static background alone** | `engine/include/lumen/scene_compositor.h` |
| **Inhabitants, wildlife and particles are one mechanism with different behaviours** | `engine/include/lumen/moving_object.h` |
| **The visual pivot and the depth-sort reference are different numbers, held apart in the struct** | `moving_object.h`, `object <slot>` |
| **Draw order is layer, then depth row, then spawn id** — the id tiebreak stops equal-depth objects swapping between frames | `engine/src/moving_object.cpp` |
| **A full pool refuses a spawn and returns the index, not a bool** | `moving_object.h` |
| **A parked object contributes no dirty rectangle, and sub-pixel motion that crosses no boundary is not a change** | `MovingObject::needs_redraw` |
| **Dirty collection iterates every active slot, not the draw order** — a hidden object is the one that most needs erasing | `firmware/renderer/environment.cpp` |
| **`kMaxDirtyRegions` 64, derived from `kEnvElementCount + 2 × kMaxMovingObjects` and asserted** | `engine/include/lumen/dirty.h` |
| **Dirty-list overflow is non-corrupting and now detectable** | `EnvStats::dirty_overflows`, `dirty_not_disjoint` |
| **Merged area and per-element area are reported separately** | `EnvStats::last_merged_px` vs `last_dirty_px` |
| **The moving-object mode is genuinely paced; the environment mode is not** | `firmware/diagnostics/scene_objects.h` |
| **Occlusion is not implemented and sprites draw in front of all scenery** | §8, `SceneState::occlusion` |
| **Diagnostic sprites are synthetic engineering patterns, never candidates** | `firmware/diagnostics/diag_sprites.h` |

---

## 13. Limitations and outstanding items

| | |
|---|---|
| **Nothing in this build has run on hardware** | Host tests cannot establish the panel, the timing, the real rate, the beam-synchronised commit or stability |
| **The fourteen-element quantitative baseline is PARTIAL, not missing** | **Corrected 2026-12-04.** An earlier version of this section said no fourteen-element capture had been supplied. A partial one had: **18,709 µs worst update, 487,040 B runtime static, 37,248 B free heap, 0 heap used, 2,240 B stack (lower bound), 0 stall recoveries, breeze OK** — `M1A_E06A_TELEMETRY.md`. **Still not supplied at fourteen elements:** the worst dirty area, the forced/natural attribution, regions and bands, compose duration, R46's three write durations, the beam waits, the **DMA error count** (stall recoveries were reported; DMA errors were not, and one does not imply the other), the skipped-pose counts, and the session's elapsed interval. The **complete** twelve-element record (`M1A_E05_TELEMETRY.md`: 36,308 px worst dirty, 15,565 µs worst update, 873 µs worst fb write, 0 DMA errors, 2,240 B stack, 21,128 B free above the reserve) remains the reference **for the fields the fourteen-element capture lacks**, and those figures are **not** fourteen-element figures |
| **Runtime and linker-map memory accounting are different numbers on purpose** | 487,040 B runtime against 489,080 B from the map at `v0.2.6`: **exactly 2,040 B**, which is the SDK's 2,048 B `.heap` section the script counts and the firmware does not, less 8 B of inter-section padding the sum misses. The same 2,040 B appears between 37,248 B runtime free heap and the script's 35,208 B. **The script's figure is the conservative one and remains the budget.** Risk R26 |
| **The 2,624 B stack projection is arithmetic** | 2,240 B + 384 B. The 2,240 B base is now confirmed at **fourteen** elements as well as twelve, and is **unchanged** between them — but the projection itself must still be replaced by a `memory` reading from a build containing the raise |
| **R25 is addressed, not closed** | The paced mode measures and prints an application rate; no capture has been supplied |
| **The dirty-list capacity remains unexercised on hardware** | Proven on the host, including under overflow |
| **Blanking containment is not claimed** | And cannot be, from a duration comparison |
| **Occlusion** | Not implemented. §8 |
| **`ObjLayer::kWaterBelow`** | Declared, unused, needs a mask-restricted draw that does not exist |
| **Scenario L is a stress test** | Not a production performance claim |
| **The 30-minute soak** | Not run |

---

## 14. The accepted E06-A release stays available

`v0.2.6-m1a-e06a` and its artifacts are untouched. The fourteen-element
environment in this build is byte-identical in artwork, timing, phase offsets
and sequences; the only behavioural difference with no scenario selected is that
its regions are now gathered into one list before being committed, which for
fourteen disjoint rectangles is the same set of commits in the same order.

`scene off` returns the panel to exactly that configuration, so the two can be
compared within one session on one board.

---

## 15. Verification run

```
scripts/verify_deps.sh        PASS
scripts/run_tests.sh --asan   PASS  508 tests, 22,730,327 assertions, ASan+UBSan clean
scripts/build_firmware.sh     PASS  no warnings (-Werror, -Wswitch-enum)
scripts/check_memory.py       PASS  491,344 B static, 32,944 B free, margin met
scripts/check_hygiene.sh      PASS
scripts/check_tools.sh        PASS  importer self-test
```

**Next: `docs/milestones/M1A_E06B1_PHYSICAL_VALIDATION.md`.** This task stops at
that handoff.
