# CH02 Traveler — Integration Record and Deterministic Pilot

| | |
|---|---|
| Status | **Implemented. Host-validated. NOT validated on hardware** |
| Branch | `ch02-traveler-pilot` |
| Artwork | **36 frames, artistically approved and locked.** `M1A_CH02_ARTWORK_PROVENANCE.md` |
| Scope | **ONE production Traveler.** No villager simulation, no schedule, no task, no interaction |
| Blocked on | **The E06-B.1 shared-renderer physical validation, which remains open.** §1 |

---

## 1. The prerequisite that is not satisfied

**The E06-B.1 shared moving-object foundation has passed host validation and has
never run on hardware.** This pilot is built on it: the same pool, the same
`compose_region()`, the same dirty list, the same staged beam-aware commit.

So two things are true at once, and the brief is explicit about both:

- the Traveler work can proceed, and has, on a branch;
- **production Traveler acceptance must not supersede the outstanding
  shared-renderer validation**, and nothing here infers hardware acceptance from
  host regression results.

`docs/milestones/M1A_E06B1_PHYSICAL_VALIDATION.md` is still the open handoff.
The synthetic diagnostics it relies on — `scene list`, `scene A`..`scene L` —
are **retained and unchanged**; the Traveler is an additional mode, not a
replacement.

---

## 2. Importer reconciliation — the contract was stale, the code was not

The brief says the archived character engineering contract predates the revised
36-frame format, and asks the importer be inspected and made to support it.

**It already supported it.** `tools/asset_import.py` was not changed at all:

| Requirement | Importer |
|---|---|
| 32 × 48 native sprite | `frame_width` / `frame_height`, validated |
| 128 × 432 atlas | asserted as `frame_width × directions` by `frame_height × frames` |
| Four directional columns | `directions in (1, 3, 4)`, directions **across** |
| Nine rows per direction | `frames`, running **down** |
| One idle + eight walking | the importer counts rows; which row is idle is the renderer's business |
| Direction order down, left, right, up | `DIRECTIONS = ("down", "left", "right", "up")`, and `direction_order` must equal it |
| Rendering anchor [16, 46] | `foot_anchor`, bounds-checked, with a warning if it sits above the lowest drawn row |

The anchor warning does **not** fire: row 0 is the idle frame and its lowest
drawn row is exactly 46.

### What was stale, and is now corrected

| | |
|---|---|
| `M1A_CHARACTER_CONTRACT.md` | describes **20** frames and a "anchor on the lowest drawn row" rule that the later owner-approved fixed-anchor requirement supersedes. Superseded in part — see the banner added to it |
| The delivery's own note | *"Importer compatibility is not certified."* **It is now certified**: 36 of 36 frames reconstruct exactly from the built blob |

### What was NOT already supported, and had to be added

**The compositor could not draw a directions-across sheet at all.**
`compose_region()` drew `Rect{0, frame * frame_h, frame_w, frame_h}` — column
zero, always — so a character facing left would have rendered facing down.
`draw_asset_frame()` already took a source rectangle; only the caller was fixed
to column 0.

Fixed by one field: `MovingObject::col`, with `MovingObjectPool::set_cell(slot,
col, row)`. The compositor now draws
`Rect{col * frame_w, frame * frame_h, frame_w, frame_h}`. CLAUDE.md's standing
warning that *"a four-direction sprite sheet cannot be drawn by either"* is
closed by this.

### Asset integration

| | |
|---|---|
| Atlas | `assets/ch02_traveler/ch02_traveler_walk.png`, the delivered bytes |
| Manifest | one `sprite_sheet` entry **appended** to `assets/manifest_candidate_b.json` |
| Entry count | 15 → **16**, with both `static_assert`s updated |
| Payload | **55,296 B**, 1 B/px indexed-8, 31-entry palette |
| Flash total | 1,321,936 → **1,377,232 B (8.21%)** |
| **All 15 pre-existing assets** | **byte-identical in metadata AND payload**, verified against the live generated blob. §7 |

---

## 3. Locomotion — `engine/include/lumen/character_walk.h`

Platform-independent, host-tested, no SDK headers. It turns *this character is
moving in the world* into *this atlas column and row at this sub-pixel
position*. **It is not behaviour**: nothing in it chooses where to go.

| Requirement | How |
|---|---|
| Idle | row 0, shown whenever the character is not walking |
| Walking | rows 1–8, selected by the gait phase |
| Independent position | 8.8 fixed-point ground coordinates |
| Four orientations | `Facing`, whose values **are** the atlas columns |
| Stable rendering anchor | the pivot, [16, 46], identical in every frame |
| **Separate depth reference** | `depth_row`, carried apart from the pivot. For a ground character the two coincide — both are the feet — and they are still separate fields, because for a flyer they differ and conflating them is the defect the importer's `foot_anchor` warning is about |
| Direction-change hysteresis | ground distance in a new direction must exceed a threshold before the sprite turns |
| Sub-pixel accumulation | 8.8, with the integration remainder carried |
| **Distance-driven walking phase** | one row per `stride / 8` of **ground covered**, never per unit of time |
| Natural start and stop | a stop settles to idle after `settle_ms`, and the gait phase is **retained** so resuming continues the cycle |
| Independent of display refresh | `advance(dt_us)` takes the measured interval |

### Why the phase is distance-driven, asserted rather than asserted

Two characters walking for the same **duration** at different speeds end in
different poses; two covering the same **distance** in different times end in
the **same** pose. Both directions are tested. A time-driven cycle would put the
first pair in the same pose and skate.

It also means a character that stops mid-stride **freezes mid-stride** rather
than pedalling, and that turning a corner keeps the cadence: the per-direction
strides differ (14 / 40 / 40 / 12) precisely so that one 1,200 ms cycle is one
gait cycle in every direction, with the **speed** differing instead.

### A representability limit, recorded rather than rounded away

40 px per 1,200 ms is 33.333… px/s, and 8.8 fixed point cannot hold it:
`40 × 256 × 1000 / 1200 = 8533.33` truncates to **8533**. So one "reference
cycle" covers **10,239 of 10,240** units and the gait finishes **one row short**.

| | |
|---|---|
| Shortfall | 1 part in 10,240 — **0.0098%** |
| In practice | **0.35 s of cadence drift per hour** of continuous walking |
| Visible? | No: it is 1/256 px per cycle at 5 px per row |
| Fixable by rounding? | No — 8534 overshoots instead. A wider velocity type would fix it and is not worth 0.0098% on a diorama |

Pinned by `the_reference_speed_is_not_exactly_representable`, so it cannot later
be mistaken for a phase bug.

---

## 4. Foot placement and sliding — measured from the artwork

**`tools/ch02_survey.py`.** The brief asks that foot placement and perceived
sliding be validated, and warns against assuming zero sliding is achievable with
discrete native-resolution frames. It is not achievable, and the artwork is much
better than the naive bound.

### The naive bound

A planted foot is drawn at a fixed pixel for one frame's dwell while the body
translates, so slide ≤ `stride / 8`:

| | down | left | right | up |
|---|---|---|---|---|
| Worst case, if the foot were static in the sprite | 1.75 px | **5.00 px** | **5.00 px** | 1.50 px |

### What the artwork actually does

The artist authored the planted foot **sweeping backward through the frame**
during stance, which is what cancels most of the slide. Measured by separating
the feet with connected components and tracking the weight-bearing one:

| | left | right |
|---|---|---|
| Stance frames | rows 1–5 (5 frames, 4 intervals) | rows 1–5 |
| Planted foot leading edge | 11 → 14 → 18 → 24 → 27 | 27 → 23 → 19 → 13 → 8 |
| Backward sweep per frame | leading 4.00, trailing 4.75, **centre 4.375 px** | leading 4.75, trailing 4.00, **centre 4.375 px** |
| **Implied stride** | **32–38 px/cycle, centre 35** | **32–38, centre 35** |
| Projected stride | 40 | 40 |
| **Residual slide at the projection** | **0.625 px/frame** | **0.625 px/frame** |

**So the projected 40 px/cycle is about 14% faster than the artwork implies, and
the residual forward slide is 0.625 px per frame — eight times better than the
5 px the naive bound gives.** Setting the stride to 35 would take it to roughly
zero, which `trav stride right 35` does without touching a pixel.

### Down and up are NOT measurable this way

For vertical travel the axis of motion is `y`, while the only thing the sprite
can show is the feet moving in `x` — the vertical displacement is dominated by
the **lift**, not by travel. So the vertical implied strides are reported as
**not derivable from the artwork**.

> **A mistake worth recording.** The first version of this analysis tracked
> "the leftmost pixel on the bottom row", which jumps between the two feet, and
> applied one sign convention to all four directions. It reported implied
> strides of **−64 px/cycle for `down`** and **−35 for left and right**. Three
> separate errors — no foot separation, a facing-dependent sign treated as
> fixed, and a direction whose travel axis is invisible in the measurement. The
> numbers above come from the corrected method.

---

## 5. Navigation — and what cannot be claimed

**`tools/ch02_survey.py`, `tools/ch02_diagrams.py`,
`assets/ch02_prep/`.**

### The ground-contact anchor, not the sprite rectangle

The brief is explicit, and the difference is large: the sprite is 32 × 48 =
1,536 px and the ground-contact footprint is **one pixel**. Every navigation
figure here is about where the **anchor** may stand.

Route B is the clearest demonstration: the anchor walks 71 px of garden ground
while the drawn rectangle is over a flower bed and a pool the whole way.

### Colour cannot decide walkability, and that is a finding

A conservative classifier gives **31,172 path px (13.5%)**, water 15.8%,
vegetation 17.4%, structure 23.9%, and **29.4% "other"**. Sampling the "other"
class shows what it is: the bright sunlit path tone, `(253, 208, 158)` and
neighbours.

**Admitting that tone would also admit thatched roofs**, which are the same warm
family. Measured, colour alone cannot separate a sunlit path from a roof in this
artwork, so:

- the **negatives are reliable** — water, vegetation and dark structure are
  confidently *not* walkable, and a route is checked against them;
- the **positive** judgement that a given pixel is a path rests on the artwork
  and the owner's eye, not on a threshold.

The committed `walkable_mask.pbm` is therefore a conservative **subset** of
truly walkable ground. The largest connected walkable region is 2,821 px
(x 208–375, y 334–396 — the village path); the longest straight runs are 33 px
horizontal and 31 px vertical, and the largest all-walkable rectangle is only
25 × 4. **The surface is narrow and winding**, which is why the pilot uses short
verified segments rather than long sweeps.

### The two routes

| | Route A | Route B |
|---|---|---|
| Origin | **the art agent's illustrative route**, independently assessed | chosen here |
| Segments | 4, one per direction, diagonal with a dominant facing | 2, straight, horizontal |
| Anchor positions | 110 | 142 |
| **Hard exclusions under the anchor** | **NONE** | **NONE** |
| Sprite positions off-panel | 0 | 0 |
| Animated rectangles the **sprite** overlaps | **none** | **`e05_flowers` 142/142, `e03_c_pool` 116/142** |
| Purpose | walking, idling and turning in all four directions | **the animated-background restore test** |

**Route A cannot reveal a frozen water or foliage patch**, because its sprite
never overlaps an animated element. That is why Route B exists: the flowers cycle
every 6,160 ms and the pool every 4,800 ms, so a stale patch would persist long
enough to be unmistakable.

### Assessing the art agent's route, as required

Its segment distances and timings are exactly the brief's projections — 14 / 40 /
40 / 12 px per 1,200 ms — so **the projections came from this route**. Assessed:

- no anchor position on water, vegetation or dark structure;
- no sprite position leaving the panel;
- no overlap with any of the fourteen animated rectangles;
- segments are **diagonal**, which exercises the dominant-axis facing choice and
  the hysteresis rather than only straight-line travel.

Adopted as the pilot's Route A. **It is not an authoritative navigation map**,
and nothing beyond these two routes is claimed walkable.

---

## 6. The pilot — `firmware/diagnostics/traveler.{h,cpp}`

Paced, deterministic, repeatable.

| | |
|---|---|
| Fourteen accepted environmental animations | unchanged, on their own clocks |
| One production Traveler | one pool slot, `ObjLayer::kCharacter` |
| A validated route | a fixed `Segment` table; no run-time choice |
| All four directions | Route A |
| Direction changes | at every segment boundary |
| Stops and idle periods | a dwell on arrival; the walk settles to idle through the same path a real stop takes |
| Repeatable start and reset | `trav reset` re-seeds and zeroes the statistics |
| Smooth world-space movement | 8.8 position, remainder carried, velocity scaled so a diagonal segment keeps the cadence |

**No autonomous behaviour.** No schedule, no task, no interaction, no
destination chosen at run time.

### Composition

Nothing new. `env_tick()` gathers every changed element rectangle and the
character's previous and current bounds into **one** dirty list, and each merged
region is composed complete by the shared `compose_region()` and written once —
background, then every intersecting element **at its current frame**, then the
character.

Foreground layers are **not** applied, because none exist. §8.

---

## 7. Preservation of the accepted environment

| | |
|---|---|
| All 15 pre-existing asset records | **metadata and payload byte-identical**, checked against the live generated blob |
| Blob growth | 1,321,936 → 1,377,232 B, **+55,296 exactly** — the Traveler and nothing else |
| Environmental timings | untouched: every period, offset, sequence and resting hold unchanged |
| Birds, butterflies, extra vegetation, aquatic life, particles | **none added.** Wildlife production remains deferred |

---

## 8. Foreground occlusion

**Still not implemented**, and the pilot works around it rather than solving it.
The engineering contract for the artwork is
`docs/art/M1A_CH02_OCCLUSION_CONTRACT.md`.

| | |
|---|---|
| Importer | **supports** `occlusion_mask`: 1 bit per pixel, packed little-endian, `y * width + x`, a set bit meaning *foreground occludes here*, 28,800 B for 480 × 480 |
| Renderer | **no path.** `SceneState::occlusion` is a named hook that is always null; `compose_region()` step 4 is a comment |
| Candidate B | **supplies no mask** |
| Consequence | **the Traveler draws in front of all scenery**, including tree trunks, fences and the bridge parapet |
| The pilot | both routes avoid occluders by design, and Route A additionally avoids every animated rectangle |

**Unrestricted scene navigation is not claimed and must not be**, until an
occlusion mask and a collision mechanism exist and have been validated.

---

## 9. Resources

| | E06-B.1 | CH02 pilot | Δ |
|---|---|---|---|
| Static SRAM | 491,344 B | **493,376 B** | **+2,032 B** |
| Free (heap + margin) | 32,944 B | **30,912 B** | |
| 16 KiB reserve | preserved | **preserved**, 14,528 B spare | |
| **Resident artwork SRAM** | 0 | **0** | flash-resident |
| Flash, assets | 1,321,936 B | **1,377,232 B (8.21%)** | +55,296 |
| Dirty rectangles, 14 elements + 1 character | — | **16 of 64** | |
| Moving-object pool | 16 slots | **1 used** | |
| Heap allocations per frame | 0 | **0** | |
| Frame-critical microSD reads | 0 | **0** | |

Preserved unchanged: the single native 480 × 480 RGB565 framebuffer, the 15 MHz
pixel clock, the staged beam-aware commits, flash-resident artwork, the bounded
pool.

---

## 10. Host validation

`scripts/run_tests.sh --asan`: **534 tests, 534 passed, 22,732,131
assertions**, clean under AddressSanitizer and UndefinedBehaviorSanitizer.

| §12 requirement | Where |
|---|---|
| Character atlas import | `M1A_CH02_ARTWORK_PROVENANCE.md` §3 — 36 of 36 frames reconstructed exactly from the built blob |
| All 36 frame selections | `all_36_character_cells_render_and_are_distinguishable`, and `every_one_of_the_36_frames_is_selectable_and_distinct` |
| Correct directional mapping | `a_directions_across_sheet_selects_the_right_COLUMN`, plus the pixel-level atlas verification |
| Idle and walk transitions | `stopping_mid_stride_freezes_the_gait_and_resuming_continues_it`, `a_stationary_character_shows_idle_and_never_advances` |
| Distance-driven animation | `the_phase_is_driven_by_DISTANCE_not_by_time`, `one_cycle_of_walking_covers_exactly_one_stride` |
| Direction-change hysteresis | `direction_hysteresis_suppresses_a_flicker_and_allows_a_real_turn`, `hysteresis_compares_ground_distance_not_elapsed_time`, `an_exactly_diagonal_path_does_not_oscillate` |
| Sub-pixel motion | `subpixel_motion_accumulates_and_does_not_truncate_away`, `movement_is_independent_of_the_update_rate` |
| Navigation constraints | `tools/ch02_diagrams.py` recomputes both routes' verification on every run |
| Moving-character composition | `a_walking_character_crossing_animated_elements_leaves_nothing` — reference-compared after **every** step |
| Animated-background restoration | the same test, plus the negative control that reproduces the old broken restore |
| Exact removal restoration | the same test ends with `f == before`; also `a_character_turning_through_all_four_facings_leaves_no_residue` |
| Preservation of accepted assets | §7, checked against the live generated blob |
| Conservative memory budget | `scripts/check_memory.py`, and `the_character_workload_fits_the_region_budget` |

---

## 11. Limitations

| | |
|---|---|
| **Nothing has run on hardware** | and the foundation beneath it has not either |
| Foot sliding is **not zero** | 0.625 px/frame at the projected stride, and the vertical figures are not measurable from the artwork |
| The stride projections are **not approved speeds** | the artwork implies 32–38 px/cycle horizontally against the projected 40 |
| Occlusion | unimplemented; the Traveler draws in front of everything |
| Navigation | two verified routes only. **No general walkability map**, and colour cannot produce one |
| The 8.8 velocity | cannot represent 33.333 px/s; 0.0098% cadence shortfall |
| Vertical cadence | down and up have only 2 stance frames each, so their gait is sparser than the horizontal 5 |
| One character | the pool holds 16; a second has never been run |

---

## 12. Decisions recorded

| Decision | Where |
|---|---|
| **The compositor selects an atlas COLUMN as well as a row** — without it a directions-across sheet renders every character facing down | `MovingObject::col`, `scene_compositor.cpp` |
| **The walking phase is driven by ground distance, never by time** | `CharacterWalk::accumulate_phase` |
| **Per-direction strides differ so the CADENCE does not** | `WalkConfig::stride_px` |
| **A stop freezes the gait and retains the phase; resuming continues it** | `CharacterWalk::advance` |
| **Hysteresis compares ground distance, not elapsed time** | `CharacterWalk::update_facing`, risk R37 |
| **The reference speed is not exactly representable in 8.8 px/s; the 0.0098% shortfall is recorded, not rounded** | `tests/test_character_walk.cpp` |
| **Foot slide is bounded by stride/8 and reduced ~8× by the artwork's authored backward sweep; the artwork implies 32–38 px/cycle** | `tools/ch02_survey.py` §4 |
| **A single horizon or a colour threshold cannot decide walkability here** — the negatives are reliable, the positives are not | §5 |
| **The ground footprint is the ANCHOR, never the sprite rectangle** | §5, Route B |
| **Route A cannot exercise the animated restore, so Route B exists** | `traveler.cpp` |
| **The importer needed no change; only the archived contract was stale** | §2 |

---

**Next:** `docs/milestones/M1A_CH02_PHYSICAL_VALIDATION.md`. This work stops at
that handoff.
