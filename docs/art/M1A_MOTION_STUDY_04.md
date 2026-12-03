# Motion Study 04 — Approval Record and Runtime Reconciliation

**The owner has approved Motion Study 04's right-facing anatomical walking
animation as an anatomical motion reference.** This records the approved
parameters, checks their internal consistency, and works out what they mean for
the runtime — which is a different question from what they mean for the artwork.

**Documentation and specification only.** No firmware is modified, M1-B is not
begun, and no final artistic candidate is selected.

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

## 2. One observation about pace, and why it costs nothing

At 33.33 px/s a character **crosses the full 480-pixel panel in 14.4 seconds.**

For a desk ornament whose premise is a world the owner *observes*, that may read
as hurried — a village where everyone is walking somewhere briskly rather than
inhabiting the place. It is not an error: it is a correct human walking pace,
faithfully scaled, and a purposeful walk is exactly what a motion *reference*
should capture.

**The owner has already pre-empted the issue** by recording these as motion-study
parameters rather than universal runtime settings. The reconciliation below is
built so that is a free choice:

> **Distance-phased animation makes the runtime speed independent of the gait.**
> Run the Traveler at 33.33 px/s and the cycle takes 1.2 s. Run it at 10 px/s
> and the cycle takes 4 s — **and the feet still do not slide**, because the pose
> is selected by distance travelled, not by elapsed time.

So the runtime can be as unhurried as the owner wants without re-authoring
anything, and the approved anatomy is preserved at every speed. That is the
single strongest argument for §4's approach, and it falls straight out of the
owner's own separation of study parameters from runtime settings.

**For M3's roster this matters more than for one character:** a miller crossing
his yard, a traveller passing through and a gardener pottering should plainly
not share one speed, and with distance phasing they can share one 8-frame cycle.

---

## 3. The four things that must not be conflated

The owner asked for this distinction to be documented, and it is the heart of
the reconciliation. Four quantities, four owners, four update rules.

| # | Quantity | Owned by | Driven by | Changes per |
|---|---|---|---|---|
| **1** | **Simulation movement update** — world position | **Simulation** | Time | Update |
| **2** | **Animation phase progression** — which pose is shown | **Renderer** | **Distance travelled** | ~5 displayed px |
| **3** | **World-space character anchor** — `foot_anchor` | **Asset** | Nothing. **Fixed** | Never |
| **4** | **Anatomical foot-contact position** — where the planted foot is *within* a pose | **Artwork** | The pose | Frame |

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
| Feet | Perfect | Perfect |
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
| Feet | Non-sliding, because the pose shown matches the distance covered |
| Nonuniformity | Lives entirely in the `cᵢ`, which select poses. **It never touches position** |
| Any runtime speed | Works unchanged — §2 |
| Easing, stopping, turning | Works unchanged. A character decelerating simply advances phase more slowly |

> **The whole of the contact adjustment lives in a monotonic table of eight
> distances. Position never reads it.** That is what keeps world-space velocity
> smooth while the feet stay planted, and it is the reconciliation the owner
> asked for.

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

## 6. One question for the art agent

**Can eight anatomically distinct poses survive 16 × 24?**

Candidate A and C author at 16 × 24, where a standing figure's legs occupy
roughly the bottom third — about **8 rows**. Eight poses of gross limb position
in 8 rows is plausible. **Heel-to-toe articulation is a question**, because
ankle articulation at that scale is one or two pixels.

| | |
|---|---|
| Risk | Several of the eight poses are **pixel-identical** at A and C's resolution, making the atlas larger with no visible benefit |
| Severity | **Low.** Duplicate frames waste flash, which is irrelevant, and nothing breaks |
| Not a change | The owner specified eight frames for all three candidates, and that stands |
| **The question** | How many *distinguishable* poses are achievable at 16 × 24? If it is fewer than eight, say so — it is useful input to the candidate comparison, since it is precisely the kind of thing A's resolution trades away |

This is informative rather than blocking, and it may be one of the more telling
differences between the candidates: candidate B has the resolution to show a
heel lift, and A may not.

---

## 7. Scope

| | |
|---|---|
| Motion Study 04 | **APPROVED as an anatomical motion reference** |
| The approved parameters | **Motion-study parameters.** Not hardware measurements, not universal runtime settings |
| The finished Traveler animation | **NOT produced, NOT approved** |
| Contact-adjusted translation | The owner's **preference**. **Not an approved runtime implementation** |
| Distance phasing with nonuniform distances | **Evaluated and recommended** — §4. **Not implemented**, and an M1-C decision |
| The nine original character appearances | **All remain approved** |
| Candidate B | **Preliminary** preference |
| All three candidates | **Active** |
| Firmware | **Not modified** |
| M1-B, M1-C, M1-D | **NOT STARTED** |
| Final artistic candidate | **NOT SELECTED** |
