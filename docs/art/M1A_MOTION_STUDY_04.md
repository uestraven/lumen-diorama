# Motion Study 04 — Approval Record and Runtime Reconciliation

**The owner has approved Motion Study 04's right-facing anatomical walking
animation as an anatomical motion reference.** This records the approved
parameters, checks their internal consistency, and works out what they mean for
the runtime — which is a different question from what they mean for the artwork.

**Documentation and specification only.** No firmware is modified, M1-B is not
begun, and no final artistic candidate is selected.

> **Reviewed and approved by the owner, 2026-12-03.** The 36-frame contract is
> approved, and so is the **architectural separation of simulation movement,
> distance-driven animation phase, fixed sprite-local anchor and anatomical
> ground contact** (§3). Seven clarifications were issued and are incorporated
> throughout; the three that changed what this document claims are flagged where
> they land — **§4a** on skating, **§2** on slow movement, and **§6** on
> duplicate poses.

---

## 1. The approved baseline

| Parameter | Approved value |
|---|---|
| Walking frames | **8** |
| Baseline pose duration | **150 ms** |
| Complete cycle | **1,200 ms** |
| Cadence | **100 steps per minute** |
| Travel per cycle | **40 displayed pixels** |
| Average movement | **33.33 displayed pixels per second** |
| Articulation | **Heel-to-toe** |
| Limb coordination | **Alternating** |
| Translation treatment | **Contact-adjusted** — the owner's preference |

| Scope | |
|---|---|
| What these are | **Approved motion-study parameters** — an anatomical reference |
| What they are **not** | **Not measured hardware performance.** **Not universal runtime movement settings** |
| Motion Study 04 itself | **Approved as an anatomical motion reference** |
| The finished Traveler animation | **NOT produced and NOT approved** |
| The nine original character appearances | **All remain approved** |
| Candidate B | The owner's **preliminary** preference |
| All three candidates | **Remain active** |

### The parameters are internally consistent — checked, not assumed

Six of the nine values constrain each other, and all six agree:

| Derivation | Result | Approved value |
|---|---|---|
| 8 frames × 150 ms | 1,200 ms | **1,200 ms** ✓ |
| 2 steps per gait cycle ÷ 1.2 s | 50 cycles/min → **100 steps/min** | **100 steps/min** ✓ |
| 40 px ÷ 1.2 s | 33.333 px/s | **33.33 px/s** ✓ |
| 40 px ÷ 2 steps | 20 displayed px per step | — |
| 40 px ÷ 8 frames | 5.0 displayed px per frame | — |

Worth stating explicitly because a motion study whose cadence, cycle time and
travel disagree would produce a gait that cannot be implemented as specified,
and the disagreement would surface only once the feet were visibly sliding.
**These do not disagree.**

### A sanity check against real walking

| | |
|---|---|
| Character height, displayed | 48 px |
| Speed | 33.33 px/s |
| **In body-heights per second** | **0.69** |
| A real adult walking | roughly 0.8 |
| Cadence | 100 steps/min, against a human's typical 100–120 |

**The gait is anatomically plausible at the diorama's scale**, which is what an
anatomical reference ought to be. The study is doing its job.

---

## 2. Speed, cadence and why slow walking is the wrong lever

### A correction to this document

An earlier revision argued that distance phasing makes runtime speed *free*, and
illustrated it with 10 px/s. **That was wrong, and the owner corrected it.**

> **Cadence is determined by speed and stride together.** With the approved
> stride of 40 displayed pixels per cycle, cadence is *proportional* to speed:
>
> `steps per minute = 120 × speed ÷ 40`
>
> So **at 10 px/s the approved cycle produces 30 steps per minute.** That is not
> a walk. A human at 30 steps/min is shuffling or limping.

The error was conflating two independent properties. Distance phasing bounds the
**foot-to-ground relationship** at any speed (§4a). It does nothing whatever for
**cadence naturalness**, which is fixed by the ratio of speed to stride. Slowing
a character without shortening its stride does not produce a calm walk; it
produces an unnatural one.

**Shortening the stride means different artwork, not different timing.**

### What the approved stride implies

| Speed | Cycle | **Cadence** | Panel crossing | px/update at 30 FPS |
|---|---|---|---|---|
| **33.33 px/s** — approved study baseline | 1.20 s | **100 /min** | 14.4 s | 1.111 |
| **30 px/s** | 1.33 s | **90 /min** | 16.0 s | **1.000** |
| **25 px/s** — proposed production floor | 1.60 s | **75 /min** | 19.2 s | 0.833 |
| 23.3 px/s | 1.72 s | 70 /min | 20.6 s | 0.777 |
| 20 px/s | 2.00 s | 60 /min | 24.0 s | 0.667 |
| 15 px/s | 2.67 s | 45 /min | 32.0 s | 0.500 |
| 10 px/s | 4.00 s | **30 /min** | 48.0 s | 0.333 |

### The proposed production range is anatomically derived

**Owner's direction: retain 33.33 px/s as the approved study baseline, and
investigate approximately 25–33 px/s as an initial production walking range.**

That range is not arbitrary, which is worth noticing:

| | |
|---|---|
| **33.33 px/s → 100 steps/min** | A brisk, purposeful walk. Within the human 100–120 band |
| **25 px/s → 75 steps/min** | A relaxed stroll |
| **Below ~23 px/s → under 70 steps/min** | Where the approved stride stops producing a natural cadence |

**So 25 px/s is close to the floor at which a 40-pixel stride still reads as
walking.** The proposed range spans stroll to brisk and stops where it should.

**30 px/s is worth singling out** as a candidate within it: at 30 FPS it is
**exactly 1.000 displayed pixel per update**, so there is no sub-pixel
accumulation, the dirty rectangle is exactly 33 pixels wide every frame, and the
gait is 90 steps/min — a comfortable, unremarkable walking pace. A tidy default
to start the investigation from, not a recommendation ahead of seeing it.

### Peacefulness comes from behaviour, not from slow walking

**Owner's direction, and it is a better answer than the observation it
replaces:**

> **Peaceful environmental behaviour should primarily result from purposeful
> destinations, pauses, activities and resting rather than artificially slow
> walking.**

This supersedes an earlier observation in this document that 14.4 seconds to
cross the panel "may read as hurried". The framing was wrong. A character that
crosses the whole panel at a constant brisk pace does look hurried — but **it
should not be doing that at all.** It should walk purposefully to somewhere,
arrive, and stop.

| Peacefulness is | Peacefulness is not |
|---|---|
| **Duty cycle** — the fraction of time anyone is walking at all | A slow walk |
| Purposeful destinations, reached and left | Aimless drifting |
| Pauses, activities, resting, standing and looking | A reduced speed multiplier |
| Different characters doing different things | Everyone moving at one pace |

A miller who walks 60 pixels to his wheel, works for forty seconds, then walks
80 pixels to the bridge and leans on it is **calm** — and he walks briskly when
he walks, because people do. The calm is in the forty seconds, not in the
walking.

**Consequence for M3**, recorded here because it changes what the simulation is
for: the simulation's job is **destinations, activities and dwell times**, not a
speed dial. And the idle frame (row 0) is therefore the single most-seen frame in
the entire character set — which is why the contract insists it be a pose that
holds (`M1A_CHARACTER_CONTRACT.md` §3).

**For M3's roster:** a miller crossing his yard, a traveller passing through and
a gardener pottering plainly should not share one speed, and with distance
phasing they can share one eight-frame cycle across the proposed 25–33 px/s
range without re-authoring.

---

## 3. The four things that must not be conflated

**APPROVED by the owner, 2026-12-03** as the architectural separation. Four
quantities, four owners, four update rules.

| # | Quantity | Owned by | Driven by | Changes per |
|---|---|---|---|---|
| **1** | **Simulation movement** — world position | **Simulation** | Time | Update |
| **2** | **Distance-driven animation phase** — which pose is shown | **Renderer** | **Distance travelled** | ~5 displayed px |
| **3** | **Fixed sprite-local anchor** — `foot_anchor` | **Asset** | Nothing. **Fixed** | Never |
| **4** | **Anatomical ground contact** — where the planted foot is *within* a pose | **Artwork** | The pose | Frame |

The owner's names for 3 and 4 are adopted here in preference to this document's
earlier "world-space character anchor" and "foot-contact position", because they
are more precise about the thing that matters: the anchor is **sprite-local** — a
coordinate inside the frame — and it is *mapped* to a world position rather than
being one.

### Why 3 and 4 must never be confused

This is the one that would cause a real bug.

```
   ANCHOR (3)                          CONTACT (4)
   one point per character             one point per FRAME
   identical in all 36 frames          moves as the legs move
   used for: positioning,              used for: deriving the phase
     depth sorting, dirty rects          distance table - NOTHING ELSE
```

| | |
|---|---|
| **The anchor is fixed** | It is where the character *stands*. Depth sorting uses its y, and the dirty rectangle is computed from it. **If it moved between frames, the character's depth would change mid-stride and it would pass through scenery** — `M1A_CHARACTER_CONTRACT.md` §4 |
| **The contact position moves** | That is what a walk cycle *is*. In an 8-frame heel-to-toe cycle the planted foot is at a different place in the frame in every pose |
| **So contact positions must not be used for positioning** | They are input to §4's phase table and nothing else. A renderer that positioned a character by its per-frame contact point would make it jitter forwards and backwards by several pixels every frame |

**Consequence for the art agent:** keep the anchor identical in all 36 frames,
and supply the contact positions — if at all — as **separate metadata**, never by
shifting the figure within the frame to "bake in" the contact.

---

## 4. Distance-phased animation with nonuniform phase distances

**Evaluated, as the owner asked, against the requirement that it not introduce
abrupt world-space velocity changes.** It does not, provided it is built the way
below — and it would if built the obvious way, which is why this section exists.

### The problem contact-adjusted translation solves

In a real walk the planted foot does not move; the body travels over it. If the
body is translated **uniformly** across 8 poses whose contact geometry is
**nonuniform**, the planted foot slides along the ground — the skating artefact.
"Contact-adjusted" means reconciling the two.

### Two ways to reconcile them, and only one is acceptable

| | A — adjust **position** | B — adjust **phase** |
|---|---|---|
| Rule | Advance world position by the pose's own contact distance `dᵢ` each frame | Advance world position smoothly; select the pose whose contact distance matches the distance already travelled |
| Foot slip | **Bounded**, see §4a | **Bounded**, see §4a |
| **World velocity** | **Varies within the cycle, in steps** | **Smooth — whatever the simulation says** |
| Verdict | **Rejected** | **Recommended** |

**Approach A is the obvious implementation and it is the one the owner's
constraint rules out.** With nonuniform `dᵢ`, position advancing by `dᵢ` per
frame means world velocity changes in discrete steps eight times per cycle. The
feet would be flawless and the character would visibly surge and hesitate as it
walked — a worse artefact than the one being fixed, and one that compounds for
ten characters surging out of phase with each other.

**Approach B inverts the mapping.** Position stays a smooth function of time;
the *phase* becomes a nonuniform function of distance:

```
  simulation:   x(t)        smooth, the simulation's own speed and easing
  accumulate:   s += |dx|   monotonic distance travelled
  phase:        frame = f(s mod CYCLE_PX)

  f is a step function over 8 nonuniform intervals:

   s mod 40 :  0      c1    c2      c3   c4      c5    c6      c7     40
               |------|-----|-------|----|-------|-----|-------|------|
   frame    :     1      2      3      4     5      6     7       8
               <--stance, slower phase--> <------swing, faster------>
```

| Property | |
|---|---|
| World velocity | **Exactly the simulation's.** The phase table cannot affect it — it is read-only with respect to position |
| Foot slip | **Reduced and bounded**, not eliminated — §4a |
| Nonuniformity | Lives entirely in the `cᵢ`, which select poses. **It never touches position** |
| Any runtime speed | Foot slip stays bounded. **Cadence naturalness does not follow** — §2 |
| Easing, stopping, turning | Works unchanged. A character decelerating simply advances phase more slowly |

> **The whole of the contact adjustment lives in a monotonic table of eight
> distances. Position never reads it.** That is what keeps world-space velocity
> smooth while reducing foot slip, and it is the reconciliation the owner asked
> for.

### 4a. What distance phasing does and does not fix

**Owner's clarification, and a correction to this document:**

> **Distance-phased animation should reduce foot skating. Do not claim that it
> eliminates all visible skating without physical validation.**

Earlier revisions of this document said "perfect feet" and "the feet do not
slide". **Both overclaimed.** The mechanism that makes them wrong is worth
stating precisely, because it is inherent and it is quantifiable:

> **The pose set is discrete.** Eight poses over 40 displayed pixels means each
> pose is held across **5 displayed pixels of travel**. During those 5 pixels the
> body advances but the foot's position *within the sprite* does not — so a
> planted foot slides across the ground by up to one phase interval before the
> next pose takes over.

| | |
|---|---|
| **Residual slip per pose, approved eight-pose cycle** | up to **5 displayed px**, or **±2.5 px** if the pose is matched to the interval midpoint |
| Against a character | 32 displayed px wide, so slip is up to ~16% of its width |
| What distance phasing actually achieves | It **bounds** slip to one phase interval, and keeps that bound **independent of speed** |
| What time-based animation does instead | Slip is **unbounded** — any mismatch between cadence and speed accumulates without limit, which is the skating artefact proper |
| More poses | Smaller slip, proportionally. Eight is what is approved |

**So the honest claim is: distance phasing converts unbounded skating into
bounded, speed-independent slip of up to one phase interval.** Whether 5 pixels
of slip per pose is *visible* on the panel is **not established**, cannot be
established by host tests, and is a question for physical validation with the
finished artwork — exactly as every other visual question in this project has
been.

**It is also why `walk_phase_px` matters.** A uniform table slips most where the
real gait's contact distances are shortest, which is the stance phase — precisely
where a planted foot is most visible. A nonuniform table matched to the real
gait reduces slip where it would be most noticeable, without reducing the bound.

### Degenerate and edge cases, because they are where this breaks

| Case | Required behaviour |
|---|---|
| All `dᵢ` equal (5.0 displayed px) | Uniform distance phasing. **The sensible default** until contact data exists |
| A character standing still | `s` stops advancing → phase frozen. **But the idle frame must be shown, not a frozen walk pose** — a separate rule, not a phase-table property |
| A character reversing direction | `s` must accumulate `|dx|`, never signed displacement, or the cycle would run backwards |
| A character turning in place | No distance travelled → no phase advance. Correct |
| `Σdᵢ ≠ CYCLE_PX` | **A manifest error.** The importer must reject it, or phase and distance drift apart over time and the feet slide slowly |
| A `dᵢ ≤ 0` | **A manifest error.** The table must be strictly monotonic |

### Proposed manifest fields

```json
"walk_frame_ms":   150,
"walk_cycle_px":   40,
"walk_phase_px":   [5, 5, 5, 5, 5, 5, 5, 5]
```

| Field | Meaning |
|---|---|
| `walk_frame_ms` | The study's 150 ms baseline. **Advisory** — the fallback when distance phasing is unavailable, and the cadence for an animated-but-stationary character |
| `walk_cycle_px` | **40** — travel per complete cycle |
| `walk_phase_px` | Eight per-frame distances. **Must be positive and sum to `walk_cycle_px`** |

**One deliberate exception to the project's coordinate convention:** these are in
**displayed (physical) pixels**, where `foot_anchor` is in authored pixels. The
reason is that the gait is the *same gait* in all three candidates — 40 displayed
pixels per cycle is the approved figure for A, B and C alike — so a
displayed-pixel table lets the art agent copy the approved numbers once instead
of converting them to 20 authored pixels for A and C and 40 for B. One
conversion done once in the renderer beats the same conversion done three times
by hand. **The exception is flagged in the field's documentation**, because an
unflagged inconsistency in a coordinate convention is how off-by-two bugs are
born.

### Not an approved implementation

> **The contact-adjusted preview does not constitute an approved runtime
> implementation.** Approach B is a recommendation with its arithmetic shown, not
> a decision. Whether the runtime uses uniform or nonuniform phasing is an
> **M1-C** choice, to be made with the finished artwork on the panel — and the
> uniform table above is a complete, correct fallback that needs no contact data
> at all.

**Nothing here is implemented.** `walk_phase_px` and `walk_cycle_px` do not
exist in the importer, and neither does distance phasing in any renderer.

---

## 4b. Directional stride, and the ground/screen separation

**The art agent proposes two stride tables, and the owner asks for the
separation of simulated ground-space movement from projected screen-space
movement to be investigated.** The proposal is arithmetically sound; the
architectural conclusion it points to is the important part.

### The proposal, checked

| | Displayed px per cycle | Phase advances | Sum |
|---|---|---|---|
| **Left / right** | **40** | 5, 4, 6, 5, 5, 4, 6, 5 | **40** ✓ |
| **Toward / away** | **16** | 2, 1, 3, 2, 2, 1, 3, 2 | **16** ✓ |

Both tables sum to their declared cycle distance, which is the check that
matters most — a table that does not sum makes phase and distance drift apart
and the feet slide slowly (§4).

| Derived | |
|---|---|
| Axial projection factor | 16 ÷ 40 = **0.40**, as stated |
| Cycle time, all directions | **1.2 s** — the study baseline |
| Screen speed, left/right | 40 ÷ 1.2 = **33.33 px/s** |
| Screen speed, toward/away | 16 ÷ 1.2 = **13.33 px/s** |
| **Cadence, both** | **100 steps/min** — identical, because the cycle time is |

The toward/away table is the left/right table scaled by 0.40 and rounded:
exactly 2.0, 1.6, 2.4, 2.0 becomes 2, 1, 3, 2 — rounding 1.6 **down** and 2.4
**up** so the sum is preserved. Arbitrary but harmless, and §4b below removes the
need for it.

**The projection factor is an artistic approximation, not a measured
environmental property**, as the owner states, and **it is not adopted as a
universal production constant.** It is a starting value for physical evaluation.

### Why identical screen velocity across directions would be wrong

**Owner's direction: do not apply identical screen-space velocity to all
directions while expecting equivalent cadence.** The arithmetic shows how badly
that fails:

| If toward/away ran at… | With a 16-px stride | Cadence |
|---|---|---|
| 13.33 screen px/s — projected | correct | **100 steps/min** |
| **33.33 screen px/s** — the sideways figure | | **250 steps/min** |

250 steps/min is a sprint. A character walking into the scene at the same
*screen* speed as one walking across it would be running.

### The separation, and why phase should accumulate ground distance

```
   SIMULATION                     RENDERER                      PANEL
   ground space                   projection                    screen space

   walks at v_ground  ───────►  x_screen += dx                  33.33 px/s sideways
   accumulates s_ground         y_screen += dy x k    ───────►   13.33 px/s in depth
          │                          k ≈ 0.40
          └──► phase = f(s_ground)   ONE table, all directions
```

| | |
|---|---|
| **Simulation** | Works in **ground** units. One speed, one stride, one cadence, whatever direction the character faces |
| **Renderer** | Projects ground movement to screen, compressing the depth axis by `k` |
| **Animation phase** | Accumulates **ground** distance, so cadence is correct in every direction **by construction** |

**One phase table in ground units, plus a projection factor, replaces two tables
in screen units.** Three things fall out of that:

| | |
|---|---|
| **No rounding** | The 1.6 → 1 and 2.4 → 3 decisions disappear. Phase is compared in ground units, where the gait's own distances are exact |
| **Cadence consistency is structural** | It cannot drift between directions, because there is only one table |
| **Changing `k` does not touch the art** | If physical evaluation says 0.40 is wrong, one constant changes. With two screen-space tables, the toward/away table would have to be re-derived and re-delivered |

That last point is the practical argument: **the owner's instruction not to adopt
0.40 as a production constant is much easier to honour if `k` is a renderer
constant rather than baked into supplied data.**

**Proposed, not decided.** The art agent's two tables are a complete and
correct specification of the same thing; this is a recommendation about where the
factor lives. M1-C decides, with the panel.

### Diagonal transitions, hysteresis and phase continuity

The owner asks for these to be evaluated. Each has a specific failure mode.

**1. Direction hysteresis must compare GROUND deltas, not screen deltas.** This
is a bug waiting to be written:

| | |
|---|---|
| A ground-space 45° diagonal | delta `(1, 1)` |
| Projected to screen at k = 0.40 | delta `(1, 0.4)` |
| Dominant-axis test **on screen** | `|dx| = 1 > |dy| = 0.4` → **always picks left/right** |
| Dominant-axis test **on ground** | `|dx| = |dy|` → **a tie**, so hysteresis holds the current facing |

**A character walking diagonally away from the viewer would face sideways** if
the test ran on screen deltas. Depth compression biases every diagonal toward
horizontal. The facing test belongs in ground space, alongside the simulation.

**2. Phase continuity across a direction change.** Turning must not reset phase,
or the legs snap mid-stride. With a **ground-unit** phase accumulator this is
automatic — `s_ground` simply keeps accumulating and the new direction's column
is sampled at the same phase. With **screen-unit** tables it is not: 40 px and
16 px cycles mean the same fractional phase is a different absolute distance, so
turning requires an explicit rescale, and getting it wrong shows as a hitch
exactly when the character turns. **A third argument for ground units.**

**3. Projected stride consistency is an art requirement.** The toward/away poses
must *look* as though they step about 8 screen pixels apart, against 20 for
sideways — because that is what a 16-px cycle means. If the toward/away art shows
the same apparent stride as the sideways art, the character will read as sliding
in depth no matter what the phase table says. **The table cannot fix art that
disagrees with it.**

**4. Sub-pixel accumulation in depth.** At the low end of the production range,
depth movement is **0.33 screen px per update** at 30 FPS (10 screen px/s). World
position must be accumulated at sub-pixel precision and rounded only for display;
truncating per update would stall depth movement entirely. Cheap to get right,
and invisible until someone walks a character into the distance.

---

## 5. What 36 frames costs

Full reconciliation in `M1A_CHARACTER_CONTRACT.md`. The figures:

| | A | B | C |
|---|---|---|---|
| Authored frame | 16 × 24 | 32 × 48 | 16 × 24 |
| **Atlas** | **64 × 216** | **128 × 432** | **64 × 216** |
| **Flash per character** | **13,888 B** | **55,360 B** | **13,888 B** |
| Three characters | 41,664 B | 166,080 B | 41,664 B |
| **SRAM** | **0** | **0** | **0** |

| Flash | Bytes | Share of 16 MB |
|---|---|---|
| Now | 1,102,396 | 6.57% |
| **+ all nine 36-frame atlases** | **1,351,804** | **8.06%** |
| Ten characters at B's resolution (M3) | 553,600 | 3.30% |

**+110,592 B against the 20-frame contract. Flash remains irrelevant** — the
extra eight poses per direction cost 0.66% of it.

### Dirty regions and frame budget — effectively unchanged

33.33 px/s is **three to six times** the M0 diagnostic movers' 5–10 px/s, so this
is worth checking rather than waving through:

| | |
|---|---|
| Movement per update at 30 FPS | **1.11 displayed px** |
| Character rect, old ∪ new, with a contact shadow | 34 × 52 |
| Ten characters | 17,680 px — **7.7% of the panel**, against 7.2% before |
| Dirty **rectangle count** | **Unchanged.** Old and new rects overlap heavily at 1.11 px and merge |
| Pose changes | Every ~5 displayed px ≈ every 4.5 updates at 30 FPS — **inside an already-dirty rect**, so free |

**No change to the dirty-region machinery, the staging band or the frame
budget.** `kMaxDirtyRegions = 24` still accommodates ten characters, water and
smoke at 22.

One genuine improvement: at 33.33 px/s a character clears its own width in about
one second, so **residue bugs become obvious quickly**. The equivalence and
residue tests' deliberately long step sizes are more appropriate now, not less —
a renderer that fails to erase a previous position has nowhere to hide.

---

## 6. Repeated poses are permitted, and reported

**Owner's clarification, which settles what was an open question here:**

> **Allow intentionally repeated raster poses where lower-resolution artwork
> cannot express subtle intermediate motion. Report duplicates for artistic
> review rather than automatically treating them as defects.**

### Why this is the right call

Candidate A and C author at 16 × 24, where a standing figure's legs occupy
roughly the bottom third — about **8 rows**. Eight poses of gross limb position
fit in 8 rows. **Heel-to-toe articulation does not**: ankle articulation at that
scale is one or two pixels, and two adjacent poses of the approved cycle may
genuinely rasterise to identical pixels.

| | |
|---|---|
| Treating that as an error | **Wrong.** It would force the art agent to invent a difference that the resolution cannot carry, and an invented intermediate pose is worse art than an honest repeat |
| Treating it as silently fine | **Also wrong.** A duplicate can equally be an export mistake — a layer left hidden, a frame pasted twice |
| **Reporting it** | **Correct.** The tool states the fact; a human decides whether it is intentional |

Duplicate frames cost only flash, and flash is irrelevant at 0.66% for the four
extra poses. **Nothing breaks.** The eight-frame count stands for all three
candidates.

### Specified validator behaviour — an advisory note, never an error

| | |
|---|---|
| Method | Hash each of the 36 frames; group identical ones |
| Scope | **Within a direction column.** Identical poses across *different* directions are expected and must not be reported — an idle seen from the left and from the right may legitimately differ only by a few pixels, and a toward/away pair never coincides |
| Output | A **note**, not an error: *"ch02_traveler_walk: direction `left` rows 3 and 4 are pixel-identical; direction `right` rows 6, 7 and 8 are pixel-identical. Intentional at this resolution, or an export slip?"* |
| Exit status | **Unaffected.** The build proceeds |

**This belongs with the importer's other advisory notes** — loose water
rectangles, short chimney clearance, narrow routes, diagonal segments, anchors
above the lowest drawn row. All of them state a fact and leave the judgement to
a person. **Not implemented**; it is a fourth item for §7 change 1 of the
contract.

### What it tells the owner about the candidates

**Duplicate counts are evidence for the artistic comparison**, which is the
quietly useful part. If candidate B's Traveler has eight distinct poses and
candidate A's has five, that is a concrete measure of what A's resolution trades
away — not an aesthetic opinion but a count, available before anyone looks at
the panel.

---

## 6a. Left-facing and right-facing artwork are independently authored

**Owner's requirement:**

> **Preserve independently authored left-facing and right-facing artwork.**

This settles what the contract previously recorded as a recommendation.
Mirroring is now **excluded by requirement**, not merely unimplemented:

| | |
|---|---|
| Importer | **Can declare** mirroring — `directions: 3` + `mirror_left_from_right` |
| Renderer | **Cannot mirror.** Neither draw function implements a horizontal flip |
| **For these characters** | **Must not be used.** All four columns are independently authored |

Three reasons, now that all three apply at once:

1. **The owner requires it.** Independently authored left and right columns are preserved.
2. **Asymmetric accessories.** A mirrored column moves a satchel, a tool or a parting to the wrong side, which reads as a glitch rather than as a turn.
3. **Motion Study 04 is right-facing.** Column 2 is the reference. A flipped copy would make the left-facing walk a mirror of a specific authored gait rather than its own study — and a real walk is not bilaterally symmetric anyway.

The 3-direction mirrored path stays in the importer for some future asset that
genuinely wants it — a symmetrical prop, say — and **`draw_asset_frame()`'s
`mirror` parameter stays in the specification** so the capability is not lost.
Neither is used by the character set.

---

## 7. Scope

| | |
|---|---|
| Motion Study 04 | **APPROVED as an anatomical motion reference** |
| The approved parameters | **Motion-study parameters.** Not hardware measurements, not universal runtime settings |
| **Candidate B right-facing Traveler** | **APPROVED** by the owner, 2026-12-03 |
| **Candidate B Traveler, toward / left / away** | **DELIVERED** as a complete four-direction atlas; independently reported preliminary validation passed. **Artistic approval PENDING — not approved** |
| Physical Traveler pilot | **PLANNED** — `docs/milestones/M1A_TRAVELER_PILOT.md`. Implementation waits on approval of the complete directional artwork |
| Contact-adjusted translation | The owner's **preference**. **Not an approved runtime implementation** |
| Distance phasing with nonuniform distances | **Evaluated and recommended** — §4. **Not implemented**, and an M1-C decision |
| The nine original character appearances | **All remain approved** |
| The 36-frame contract | **APPROVED**, 2026-12-03 |
| The four-way architectural separation | **APPROVED**, 2026-12-03 — §3 |
| Production walking range | **25–33 px/s to be investigated** (sideways); 33.33 px/s retained as the approved study baseline |
| Directional stride tables | **Proposed and checked** — both sum correctly. §4b |
| Axial projection factor 0.40 | **An artistic approximation.** **NOT adopted as a production constant**; to be evaluated physically |
| Ground-space / screen-space separation | **Recommended** — one ground-unit phase table plus a renderer-side `k`. Proposed, not decided |
| Repeated raster poses | **Permitted**, reported for artistic review — §6 |
| Left and right artwork | **Independently authored.** Mirroring excluded — §6a |
| Candidate B | **Preliminary** preference |
| All three candidates | **Active** |
| Firmware | **Not modified** |
| M1-B, M1-C, M1-D | **NOT STARTED** |
| Final artistic candidate | **NOT SELECTED** |
