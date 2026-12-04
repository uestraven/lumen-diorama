# CH02-P2 — Character Distance Perspective: Architecture Report

| | |
|---|---|
| Status | **Implemented. Host-validated. NOT validated on hardware** |
| Branch | `ch02-traveler-pilot` |
| Trigger | Owner physical feedback: the fixed character size is inconsistent with Willowbrook's perspective |
| **Not** | complete Traveler physical acceptance, which remains outstanding |
| Default | **perspective is OFF**, so the shipped behaviour is the build the owner is already running |

---

## 1. The one measured calibration point

**The cottage door.** It is 28 px wide and 54 px tall from the arch crown to its
threshold, and that threshold — where a character standing at the door would put
its feet — is at **y = 243**.

| | |
|---|---|
| Door height | **54 px** |
| A cottage door | ~1.9 m |
| **Scale at y = 243** | **28.4 px/m** |
| The project's character scale, derived independently from a 48 px sprite at 1.7 m | **28.2 px/m** |
| **Agreement** | **within 1%** |

So `unity_y = 243` is **measured**: a character standing at the cottage door is
drawn at exactly its authored 32 × 48.

That is a real result. Two quantities derived by completely different routes —
one from a door in the painting, one from a human height assumed two milestones
ago — landing within 1% of each other is the best evidence available that the
authored sprite size is right for this scene.

`assets/ch02_prep/annotated_depth_calibration_480.png` marks the door, its
threshold, the curve and the routes.

---

## 2. What is NOT measured, and three attempts that failed

**The gradient.** Calibrating a perspective curve needs two human-scale
references at different depths. This artwork offers one.

| Attempt | Why it failed |
|---|---|
| **Door and window detection across the scene** | A dark-opening detector finds exactly two candidates, 5 and 6 px wide, at y 200 and 213. At 28 px/m those would be 0.2 m features — they are decorative details, not openings. **The one real door was found by rendering a crop and looking at it**, after the owner said there was one |
| **The river's apparent width** | A river of roughly constant real width appears wider nearer the viewer. Measured per row, it is **not monotonic**: 20 px at y=150, 4 px at y=200, 26 px at y=260, 14 px at y=470. The meander, the bridge and the foliage dominate completely, and the far-to-near ratio comes out **0.70 — the wrong direction** |
| **The garden fence** | Consistent with the door at ~26 px/m *if* it is 0.5 m tall. That is an assumption, not a measurement, and a 1.1 m fence would give 12 px/m instead |

Two further negatives, from the earlier surveys: the E06-C sky work established
that a per-column horizon is the wrong model for this background, and the CH02
work established that colour cannot separate a sunlit path from thatch.

**Conclusion, and it matters for the design:** the background has **no
measurable perspective gradient**. The waterwheel is consistent with the same
~28 px/m at y ≈ 228 as the door at y = 243, which says the painting's perspective
is *weak* rather than absent.

That supports the owner's instinct precisely: *"slightly larger… slightly
smaller"*. A modest ±12.5% range is right, and a larger one would fight the
artwork rather than complement it.

**So: the anchor is measured, the slope is proposed.** Every parameter is
adjustable at run time, and §5's range is carried as a *provisional calibration
target*, which is what the brief calls it.

---

## 3. The curve, and why it is two segments

```
     dest height
        54 |                                        ,-- near_y = 436
           |                              ,---''''
        48 |- - - - - - - -*''''  <-- unity_y = 243, MEASURED
           |          ,-''
        42 |_,--''                 far_y = 193
           +-------------------------------------------
            193        243                        436   ground y
```

A **single** line from 42 px at y=193 to 54 px at y=436 would put the character
at **44 px at the door** — because y=243 is only 50 rows into a 243-row span.
The one figure in the whole calibration that is measured would be the one the
curve missed by 4 px.

So the curve is hinged at the measured point: `far..unity` maps to `min..48`,
`unity..near` maps to `48..max`. Both ends still reach their limits, and the
door is exact. `the_scale_range_and_its_limits_are_honoured` and
`a_single_line_would_have_MISSED_the_measured_anchor` pin both halves.

### The resulting scale table

| Depth | Height | Width | % of authored |
|---|---|---|---|
| y = 193 (far limit) | **42** | 28 | 88% |
| y = 209 — far showcase | 44 | 29 | 92% |
| **y = 243 — the cottage door** | **48** | **32** | **100%** |
| y = 348 — middle showcase | 51 | 34 | 106% |
| y = 436+ (near limit) | **54** | **36** | **113%** |

Which is the owner's proposed 87.5%–112.5% and the 28 × 42 to 36 × 54 range,
within the rounding that whole destination pixels force.

---

## 4. One-pixel increments, not discrete tiers

§8 asks the question directly. Measured:

| | One-pixel heights | Five tiers |
|---|---|---|
| Distinct sizes across the walkable span | **13** | 5 |
| Ground rows per size change | **20** | 60 |
| Size jump at a change | **1 px** | 3 px |
| Flash cost (Approach A) | **0** | 0 |

**One-pixel increments win on every axis and cost nothing**, because with
runtime sampling the destination size is a parameter rather than an asset. Three
pixels of sudden change every 60 rows is exactly what "conspicuous size jumps"
means; one pixel every 20 rows is not.

Asserted: `one_pixel_increments_beat_five_tiers_and_the_figures_say_why`, which
also checks that **no step is ever larger than one pixel** across the whole span.

---

## 5. Scaling method: Approach A, and the figure that decides it

| | **A — runtime sampling** | B — pre-scaled flash variants |
|---|---|---|
| Native-resolution quality | identical — nearest neighbour from the approved atlas | identical, same sampling done offline |
| Flash, one character, 5 tiers | **55,296 B** (the atlas alone) | 278,640 B |
| Flash, one character, 13 increments | **55,296 B** | 723,168 B |
| **Flash, ten inhabitants, 13 increments** | **552,960 B — 3.3%** | **7,231,680 B — 43.1%** |
| SRAM | **0** — sampled straight into the staging band | 0 |
| Composition cost | one divide per destination pixel | one copy per pixel |
| Compositor compatibility | needs a destination rectangle — one function | needs variant selection and 13× the asset table |
| Maintainability | one atlas; the scale is a parameter | 13 variants to keep in step with any artwork change |

**Approach A, decided by the ten-inhabitant projection.** Pre-scaled variants
are affordable for *one* character and consume **43% of flash** for the
population the project is heading towards — and that is before birds,
butterflies or any environment variants. A choice that works once and fails at
scale is not an architecture.

Approach A also keeps the artwork rule intact without effort: there is exactly
one copy of the approved atlas, so "do not permanently resize, redraw or modify
the approved source artwork" is satisfied by construction rather than by
discipline.

`draw_asset_frame_scaled()` is **nearest neighbour only**. Bilinear filtering
and partial alpha are both forbidden for character artwork, and for a concrete
reason beyond the rule: the sprite is indexed with a magenta transparency key,
so a blended edge pixel would either invent a colour outside the palette or
blend the key itself into the character's outline.
`scaled_output_contains_only_source_colours` checks that every drawn pixel is a
colour the artist chose.

---

## 6. Anchor preservation

The sprite is scaled **around its approved anchor [16, 46]**. The scaled anchor
offset is computed with one rounding convention, shared by the bounds
calculation and the draw:

```
dest_w = round(dest_h * 32 / 48)
anchor' = round(anchor * dest / src)
top-left = (anchor_screen - anchor')
```

| Forbidden | Checked by |
|---|---|
| Vertical jumping | `the_anchor_does_not_move_when_the_scale_changes` — every height 42..54, anchor screen position identical |
| Floating / sinking | the same test: the ground-contact pixel **is** the object's position at every size |
| Horizontal drift | the same test, on x |
| Movement from scaling alone | `scaling_alone_never_moves_the_character` — every height twice, in both directions, bounds bit-identical and the position untouched |
| Inconsistent rounding | one convention, in `perspective.h`, used by both the pool and the compositor |

**The three references stay distinct**, as they must: the **rendering anchor**
[16, 46] places and scales the sprite; the **ground-contact footprint** is that
one pixel, and is what navigation uses; the **depth-sorting reference** is
`depth_row`, compared after the layer byte. For a ground character the first and
third coincide and are still separate fields —
`two_characters_at_different_scales_compose_correctly` proves size does **not**
reorder them.

---

## 7. Stable transitions

| | |
|---|---|
| Quantisation | whole destination pixels. 13 heights, ~20 ground rows each |
| Hysteresis | **2 ground rows** before the displayed height changes |
| Lag | **≤ 1 px** everywhere, measured across the whole span in both directions |
| Oscillation | a character jittering one row across a boundary 20 times produces **zero** height changes |

Hysteresis is measured in **ground rows**, not in heights or in time: the
question is not "is the ideal height different" — it will be, repeatedly, for a
character standing on a boundary — but "has the character moved far enough to
justify a different size".

2 rows against ~20 per step is about 10% of a step, which is why
`hysteresis_does_not_lag_behind_a_walking_character` can assert ≤1 px of lag:
the brief forbids significant temporal lag, and a larger margin would buy
stability with visible delay.

The engine also moves **one height at a time**, never jumping several in an
update — so a long update cannot produce a visible pop. A teleport is the
caller's business to follow with `reset()`, which `trav_select()` does.

---

## 8. Perspective-aware locomotion — applied once, to two things

The subtle requirement, and the one most easily got wrong. `set_perspective_scale()`
multiplies **both**:

- the **screen velocity** — a character further away covers fewer screen pixels
  per second for the same walk;
- the **stride the gait phase is measured against** — so the phase advances per
  unit of **world** distance, not screen distance.

They cancel in the cadence:

```
screen_speed / (stride x scale)  ==  reference_speed / stride
```

A character walking away therefore **slows down on screen and keeps the same
number of steps per second**, which is what perspective looks like. Scaling only
the velocity would make distant characters mince; scaling only the stride would
make them glide.

`the_perspective_scale_is_applied_ONCE_so_the_cadence_holds` asserts exactly
that: at 50% scale the screen distance halves and the gait advances **identically** —
same phase, same advance count, same skipped-pose count.

| | |
|---|---|
| Directional stride relationships | **preserved.** `reference_speed()` is a property of the stride and cycle, not of the scale, so the 14 / 40 / 40 / 12 ratios stay readable and independently calibratable |
| Perspective disabled | **bit-identical** to the CH02 pilot. At exactly 1.0 the unscaled code paths are taken verbatim, and `a_unity_scale_is_bit_identical_to_no_perspective` compares position, distance, phase, advances, skips, turns and facing after a four-segment route |
| The 35 px sideways stride | **still a calibration candidate**, not a replacement for the 40 px default. `trav stride right 35` tries it |

---

## 9. Compositor integration

One new function and one new field; everything else is the existing shared path.

| | |
|---|---|
| `MovingObject::dest_w/dest_h` | 0,0 means the authored size and takes the unscaled draw |
| `MovingObjectPool::set_dest_size()` | recomputes the bounds around the pivot; marks a redraw **only when the displayed size changes** |
| `compose_region()` | uses `draw_asset_frame_scaled()` when a destination size differs from the authored one |

| §10 requirement | Checked by |
|---|---|
| Correct old and new dirty rectangles | `a_scale_change_alone_is_restored_exactly` — every height 48→54→42, reference-compared each step |
| Restoration when the size changes | the same, ending `f == before` |
| Restoration when it moves **and** resizes | `moving_and_resizing_in_the_same_update_restores_exactly`, over animated elements |
| Clipping at screen and band boundaries | `a_scaled_sprite_clips_at_the_surface_and_at_a_band` — each 12-row band's slice must equal the full draw's corresponding rows |
| Binary transparency | `binary_transparency_survives_every_scale`, all 13 heights |
| Overlapping character composition | `two_characters_at_different_scales_compose_correctly` |
| Animated-background restoration | the move-and-resize test, and the end-to-end sweep |
| Scale change alone triggers a redraw | `an_unchanged_displayed_size_marks_nothing_dirty` checks both directions |
| Unchanged scale and pose trigger nothing | the same test — 30 identical updates, zero redraws |
| Full-scene reference comparison retained | **every** test above compares against a complete repaint after every step |

`the_perspective_sweep_is_reference_exact_end_to_end` walks the full depth span
with the engine driving the height and three elements animating, reference-compared
**240 times**, ending with exact restoration.

A deliberate refusal: a **partially off-atlas source** is rejected rather than
guessed. The unscaled path can draw the overlap of a clipped source because the
mapping is 1:1; scaled, "which part of the destination does the missing source
occupy?" has no honest answer.

---

## 10. Resources

| | CH02 pilot | CH02-P2 | Δ |
|---|---|---|---|
| Static SRAM | 493,376 B | **493,724 B** | **+348 B** |
| Free (heap + margin) | 30,912 B | **30,564 B** | |
| 16 KiB reserve | preserved | **preserved**, 14,180 B spare | |
| Flash, assets | 1,377,232 B | **1,377,232 B** | **0 — no new artwork** |
| Resident artwork SRAM | 0 | **0** | |
| Per-frame heap | 0 | **0** | |

### Dirty area, host-measured

| | px | vs authored |
|---|---|---|
| Authored 32 × 48 | 1,536 | — |
| Smallest, 28 × 42 | 1,176 | **−23%** |
| Largest, 36 × 54 | 1,944 | **+27%** |
| Ten characters at the largest size, two rectangles each | 38,880 | **16.9% of the panel** before merging |

**The region and band counts are unchanged by scaling** — a sprite is still one
rectangle at each of two positions, just a different size — so the dirty-list
budget is untouched: 14 elements plus one character is still 16 of 64.

**Composition time, synchronisation cost and maximum update duration are NOT
measured.** They are per-pixel costs on a path that is 27% larger at worst, and
the brief says to use actual measurements rather than assume linear scaling — so
they are listed as outstanding and the handoff captures them. Nothing here
claims a timing figure.

---

## 11. Depth sorting

Unchanged: layer byte first, then `cur.y + depth_row`, then spawn id.
**Perspective scale does not enter it.** A larger sprite is not nearer; its
anchor's depth is what decides, which is why
`two_characters_at_different_scales_compose_correctly` swaps the two sizes and
checks the order does **not** change.

Compatible with future occlusion by construction: the occlusion step specified
in `M1A_CH02_OCCLUSION_CONTRACT.md` restores scenery **over** whatever the
sprites left, and is indifferent to how large they were.

---

## 12. Diagnostics

```
trav C                      the DEPTH SWEEP: far to near and back, 261 rows
trav S                      four standing depths, for direct comparison
trav persp on | off         character depth perspective
trav persp status           scale, range, depth points, hysteresis
trav persp range <lo> <hi>  destination heights in px; 42 54 default
trav persp depth <f> <n> <u>  far, near and UNITY ground rows; 193 436 243
trav persp hyst <rows>      ground rows before the size changes; 2 default
trav persp fixed <h>        hold one size; 0 = follow the depth mapping
trav persp defaults         off, 42..54, unity 243
trav status | trav report   both now carry the perspective block
```

The existing `trav A`, `trav B`, `trav fps`, `trav cycle`, `trav stride`,
`trav hyst`, `trav reset` and the whole `scene A`..`scene L` synthetic suite are
**retained unchanged**.

**`trav persp fixed <h>`** is the side-by-side comparison the brief asks for:
hold the character at one size and walk the identical route, then switch to
`trav persp on` and walk it again.

---

## 13. Routes

| | Depth span | Anchors | Hard exclusions | Heights traversed |
|---|---|---|---|---|
| A — four directions | y 281–309 | 110 | **none** | 1–2 |
| B — the restore test | y 434 | 142 | **none** | 1 |
| **C — the depth sweep** | **y 210–470, 261 rows** | **392** | **none** | **11 of 13** |
| S — the showcase | four points | 4 | **none** | 4 (44/48/51/54) |

**Route C was not hand-drawn.** It is a breadth-first search over anchor
positions that are clean at **all three** extreme sprite sizes, simplified by
line-of-sight until no waypoint could be removed without the bypass crossing
something. All 16 waypoints are load-bearing: the route threads a narrow
corridor from the cottage, past the mill, across the village and into the
foreground.

Its sprite overlaps `e05_flowers` for 14 positions near the end, which is
welcome — it exercises the animated restore **at a non-unity scale**.

### A navigation limit found while building it

A far-to-near route that keeps the sprite clear of **every** animated rectangle
**does not exist**: the bridge is the only river crossing, and crossing it puts
the sprite over `e03_b_bridge`. And a route that treats all dark structure as
unwalkable cannot cross at all, because the stone bridge deck *is* dark
structure.

So Route C's verification standard is the one established for A and B: **no
anchor on water, vegetation or dark structure**, nothing off-panel at any size.
The positive judgement that the ground is walkable remains the owner's — colour
cannot make it, as the CH02 record establishes.

---

## 14. Limitations

| | |
|---|---|
| **Nothing has run on hardware** | nor has the shared renderer beneath it |
| **The gradient is not measured** | one calibration point exists; §2 |
| Composition time at larger sizes | **not measured**, and not assumed linear |
| The perspective is **global, not location-specific** | §4 allows future per-location calibration; the depth points are adjustable, which is the hook, and nothing more was built |
| Foreground occlusion | still unimplemented. The Traveler draws in front of everything |
| One character | the pool holds 16; two at different scales are host-tested, never run |
| Foot sliding under perspective | the slide scales with the sprite, so a distant character slides *less* in screen pixels — **unverified on the panel** |
| Vertical strides | still not measurable from the artwork |

---

## 15. Decisions recorded

| Decision | Where |
|---|---|
| **The cottage door is the one measured calibration point: 54 px / 1.9 m = 28.4 px/m at y = 243, agreeing with the character's 28.2 px/m within 1%** | `perspective.h`, §1 |
| **The anchor is measured; the gradient is proposed** — three attempts at a second reference failed | §2 |
| **The curve is hinged at the measured depth**, because a single line would have missed it by 4 px | `Perspective::ideal_height` |
| **Destination height in whole pixels, not a scale factor** — quantise first, so the quantisation is the thing controlled and tested | `perspective.h` |
| **One-pixel increments beat five tiers on every axis and cost nothing** | §4 |
| **Approach A, decided by the ten-inhabitant projection: 3.3% of flash against 43.1%** | §5 |
| **Nearest neighbour only** — a blended edge would invent a colour or blend the magenta key | `draw_asset_frame_scaled()` |
| **Scaled around the pivot with ONE rounding convention**, shared by the bounds and the draw | `perspective.h`, `recompute_bounds()` |
| **The perspective scale is applied ONCE, to both the screen velocity and the stride, so the cadence is invariant** | `CharacterWalk::set_perspective_scale` |
| **At exactly 1.0 the unscaled paths are taken verbatim**, so disabled is bit-identical | `character_walk.cpp`, `set_dest_size(0,0)` |
| **Perspective scale never enters depth sorting** — a larger sprite is not a nearer one | §11 |
| **A partially off-atlas source is refused, not guessed** | `draw_asset_frame_scaled()` |
| **Route C is search-derived, not hand-drawn**, and every waypoint is load-bearing | §13 |
| **A far-to-near route cannot avoid the bridge's animated rectangle** — the bridge is the only crossing | §13 |

---

**Next:** `docs/milestones/M1A_CH02_PERSPECTIVE_VALIDATION.md`. This work stops
at that handoff.
