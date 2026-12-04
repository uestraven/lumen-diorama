# M1-A E06-A — Passing Breeze: Integration and Verification Record

**Owner authorisation 2026-12-04.** Variation C approved; **A and B excluded as
standalone configurations.** A1 and A2 remain approved **components** of C —
their exclusion as standalone configurations is not an exclusion of their
artwork, and **no standalone A or B production configuration is provided.**

| | |
|---|---|
| Integrated | **Variation C only** |
| Replaces | **E05-B canopy**, whose 195-pixel moving footprint the owner found too subtle |
| Active elements | **fourteen** |
| Physical validation | **PENDING** — `docs/milestones/M1A_E06A_PHYSICAL_VALIDATION.md` |

---

## 1. What was delivered

`assets/LUMEN_E06A_B_review.zip` (251,001,936 B), extracted and committed under
`assets/e06a_canopy/`. **The archive itself is not committed** — 230 MB of its
251 MB is full-scene previews, and it exceeds the limit that blocked a push at
E05. It is kept beside the repository at
`../art-archives/LUMEN_E06A_B_review.zip`, SHA-256 `36c776696682bef6b32efb97b8db9bdbd40a1c269f3da356f7eed859e66e657d`; `assets/e06a_canopy/PACKAGE_SHA256SUMS.txt`
carries all 391 per-file checksums so the committed assets stay verifiable
without it.

| | Rect | Area | Bands | px/band | Source → runtime | Moving | Mask | Payload | Offset |
|---|---|---|---|---|---|---|---|---|---|
| **A1 main** | `[126,26,92,48]` | 4,416 | **5** | **883** | 16 → **9** | **1,088** | 2,530 | 79,488 B | **500 ms** |
| **A2 tip** | `[218,0,60,32]` | 1,920 | 3 | 640 | 16 → **10** | **748** | 1,299 | 38,400 B | **0 ms** |
| **A3 lower** | `[86,74,54,58]` | 3,132 | 5 | 626 | 16 → **10** | **527** | 1,073 | 62,640 B | **1,000 ms** |
| | | **9,468** | **13** | | **48 → 29** | **2,363** | | **180,528 B** | |

All three: phase **200 ms**, gust **3,200 ms**, resting hold **2,800 ms**, cycle
**6,000 ms**.

### Every specification in the brief verified against the delivery

**Reproduced with the project importer, not taken on report.**

| | |
|---|---|
| Delivery checksums | **391 / 391** |
| Background and all twelve live atlases | **byte-identical** to the repository copies |
| Atlas-to-frame equivalence | **48 / 48**, zero pixel mismatches |
| **Frame 0 == approved background crop**, whole rectangle | **3 / 3 exact** |
| **Final source frame == approved background crop** | **3 / 3 exact** |
| **Stationary-pixel violations outside the mask** | **0** across all 48 frames |
| Unique RGB565 frames | **9 / 10 / 10**, as stated |
| **Derived sequences match the delivery's** | **3 / 3** |
| Every runtime frame reachable; cycle ends at rest | **3 / 3** |
| Moving footprints | **1,088 / 748 / 527** |
| Permitted masks | **2,530 / 1,299 / 1,073 px** |
| Dedup payloads | **79,488 / 38,400 / 62,640 B** |
| Rectangles, areas, offsets, cycle arithmetic | **all as specified** |
| **91 active rectangle pairs disjoint** | **confirmed**, asserted at compile time |

The art agent additionally reports 84/84 engineering-reference checksums,
123/123 historical source frames preserved, 48/48 editable-layer
reconstructions and 320/320 (checks.json says 720) lossless preview
reconstructions. **Those are recorded as reported**, not reproduced: the layered
originals and the multi-hundred-megabyte previews are review material.

---

## 2. The visibility problem, and whether it is fixed

| | Moving footprint | Verdict |
|---|---|---|
| **E05-B canopy, retired** | **195 px** | **too subtle** — the owner, on the panel |
| E05-C flowers | 404 px | **appropriate** |
| E05-A willow | 875 px | **appropriate** |
| **E06-A A3 lower** | **527 px** | clears the passing reference |
| **E06-A A2 tip** | **748 px** | |
| **E06-A A1 main** | **1,088 px** | above the willow |
| **E06-A total** | **2,363 px** | **12× the retired element** |

**Every region clears the 404 px that passed, and the design target was 600.**
A3 at 527 is the one below target — it is also the region whose backdrop is
hazy hill rather than sky, so the same displacement reads less strongly there,
and that was flagged in the contract before the artwork existed.

**Whether it is actually visible is still the owner's to judge.** This is the
measured case for expecting it to be, not evidence that it is.

### The silhouette does not grow — verified, after correcting my own metric

Leaves move **into** sky, which is the point; the canopy's outline must not read
as the tree growing. Measured **per frame against the resting frame's own
foliage extent**:

| | Max left extension | Max right extension | Summed leaf-run width |
|---|---|---|---|
| A1 | 0 px | **4 px** | **+1.1%** |
| A2 | 0 px | **3 px** | **+1.9%** |
| A3 | **8 px** | 2 px | **+2.0%** |

**A leaf leaning, not a canopy growing.**

> **A correction worth recording.** My first measurement counted *changed pixels
> beyond the resting leaf extent of each row* and found 63 rows with overshoots
> up to 21 px. That metric is wrong: a leaf **arriving** in a previously-sky
> pixel is exactly the intended behaviour, so it counts the feature as a defect.
> The per-frame foliage-extent comparison above is the right measurement, and it
> passes. **The art agent's own per-row JSON reports the same raw quantity my
> first metric did**, which is informational rather than a finding.

---

## 3. The coordinated breeze

### The convention, confirmed in the engine

> *Confirm the actual phase-offset convention in the engine reproduces this
> order.*

`phase_at()` computes `(elapsed + offset_ms) % cycle`. **The offset is added
before the modulo, so a LARGER offset puts an element FURTHER ALONG its cycle —
and therefore makes it LEAD.**

| | Offset | Role |
|---|---|---|
| **A3 lower** | **1,000 ms** | **leads** |
| **A1 main** | **500 ms** | 500 ms after A3 |
| **A2 tip** | **0 ms** | 500 ms after A1 |

**That is the approved order: A3 → A1 → A2, outward from the trunk.** The art
agent's `timing_and_placement.json` states the same convention, and the engine
matches it. Asserted at compile time and in host tests
(`phase_at(lower, t) == phase_at(main, t + 500)` for every t).

### One nuance, reported rather than smoothed over

**The offsets are exactly 500 ms apart. The visible *departure* spacing is
700 ms then 300 ms.**

| | First moving phase | Departure within the cycle | Relative to A3 |
|---|---|---|---|
| **A3** | phase 2 | 5,400 ms | **0 ms** |
| **A1** | **phase 3** | 100 ms | **+700 ms** |
| **A2** | phase 2 | 400 ms | **+1,000 ms** |

**A1's authored sequence carries three leading rest steps where A2's and A3's
carry two**, so A1 begins moving one 200 ms step later than its offset alone
implies. The **order** is exactly as approved; the **spacing** is the artwork's,
and the brief asked for the order to be confirmed.

> My first host test asserted 500 / 500 and failed. The test now asserts the
> order and the real spacing, so the figure cannot quietly drift.

### Nothing can accidentally destroy it

**The coordination is structural, not maintained.** The phase is derived from
absolute elapsed time plus a fixed offset, so **no operation stores a start
instant that could drift**:

| | |
|---|---|
| Compile-time | `breeze_shares_one_cycle()` pins equal period, step count and resting hold; a second assert pins the 500 ms offset ladder |
| Run-time | `env_breeze_coordinated()`, reported by `env brief` as `breeze ok` / `breeze BROKEN` |
| Host tests | The relationship is checked after **pause, resume, hold a fixed frame, reconfigure** (`env defaults`) and statistics reset |
| `env reset` | Zeroes `EnvStats` and **nothing else** — it does not touch clocks, phases, enabled state or offsets |

**Delivered timing is preserved exactly**, and it was not changed to optimise
the combined repetition period — §6.

---

## 4. The retired canopy

| | |
|---|---|
| **Removed from the active configuration** | `e05_canopy` is out of the manifest and **not linked into the firmware at all** |
| Why removal rather than a selector | **A1's rectangle `[126,26,92,48]` CONTAINS the retired `[159,35,40,33]`** — all 1,320 of its pixels. Two elements may not own a pixel, so they could never both be active, and the owner's brief prefers exclusion from the compiled firmware |
| How that is enforced | A `constexpr` scan of the entry table fails the build if **anything** sits at `[159,35,40,33]` |
| Source assets | **Preserved** — `assets/e05_vegetation/` keeps the atlas, mask and 14 source frames, annotated as retired |
| **Unselected variation metadata** | **Preserved** — `assets/e06a_canopy/historical/` holds **all four delivered manifests** (baseline, A, B, C) and the A and B preview loops |
| Historical release | `v0.2.5-m1a-e05` is unchanged and still carries the retired element |

---

## 5. Preserved byte-identically

| | |
|---|---|
| The eight water animations | **unchanged** |
| Chimney smoke | **unchanged** |
| **E05 willow and flowers** | **unchanged** — the owner approved their intensity specifically |
| The Candidate B background | **unchanged** |
| All 82 E01–E04 frames, plus willow 14 and flowers 13 | **109 approved source frames preserved** |

---

## 6. Timing: the combined pattern falls, deliberately

| | |
|---|---|
| Twelve elements, before | **951,720,000 ms — 11.02 days** |
| **Fourteen elements, now** | **9,240,000 ms — 2.57 hours** |

**Why:** the retired canopy's 6,180 ms cycle factored as `2² × 3 × 5 × 103`, and
that **103 was unique in the scene** — it alone multiplied the other eleven
elements' own 9,240,000 ms period by 103. The three new cycles are 6,000 ms,
which **divides** 9,240,000, so they add nothing.

> **This is the loss of a number nobody engineered, not a regression.** It was
> flagged as fragile in the contract before the artwork was commissioned, and
> the owner directed that **timing must not be changed to optimise the
> mathematical repetition period.** 2.57 hours is already far beyond anything an
> observer could learn, and the alternative would have been to ask the art agent
> to pick a cycle for arithmetic rather than for the artwork.

---

## 7. Resource outcome

**Measured from the linked image.**

| | Before (twelve) | **After (fourteen)** | Δ |
|---|---|---|---|
| Flash used | 1,819,532 B (10.85%) | **1,987,644 B (11.85%)** | +168,112 B |
| Animation payload, unpadded | 696,438 B | **861,126 B** | +164,688 B |
| …in the blob | 696,440 B | **861,128 B** | **2 B** of alignment, on the willow |
| Static SRAM | 488,816 B | **489,080 B** | **+264 B**, measured |
| Free (heap + margin) | 35,472 B | **35,208 B** | −264 B |
| 16 KiB reserve | preserved | **preserved** | |
| **Resident artwork SRAM** | **0** | **0** | |
| Worst unmerged dirty | 36,308 px (15.76%) | **44,456 px (19.30%)** | +8,148 px |
| Active source frames | 123 | **157** | |
| Active runtime frames | 106 | **129** | |
| Rectangles / pairs asserted | 12 / 66 | **14 / 91** | |
| Combined pattern | 951,720,000 ms | **9,240,000 ms** | §6 |

**Every projected figure in the brief is confirmed exactly**, including the
861,126 B unpadded payload, 157 source and 129 runtime frames, 44,456 px and
19.30%. The blob's 861,128 B differs by **two bytes of 4-byte alignment padding**
on `e05_willow` (9 frames of 3,139 px is 56,502 B, which is 2 mod 4) — the same
two bytes recorded at E05, and not a discrepancy in the artwork.

### Synchronisation cost, which area alone does not show

| | |
|---|---|
| Retired canopy | 1,320 px over **4 bands** — **330 px/band, the worst in the scene** |
| **A1 + A2 + A3** | 9,468 px over **13 bands** — 883 / 640 / 626 px/band |
| Net band change | **+9 band-commits** for this element |
| Why that matters | **Each band may wait for the scanout beam.** At twelve elements, 2.50% of band commits blocked, worst 1,874 µs. More bands means more opportunities to block, not just more pixels |
| Why these three and not columns | They are separated **vertically** — bands 0–2, 2–6 and 6–10. Three side-by-side columns of the same area would cost **15** bands |

**That cost is now measurable**, because R46's per-band and per-region write
maxima exist — §8.

### Calculated, not measured

| | Flash read at 30 FPS | SRAM traffic (6 B/px) |
|---|---|---|
| Fourteen elements, worst | **2.67 MB/s** | 8.00 MB/s, plus the 26.6 MB/s scanout |
| *the figure `M1A_PLAN.md` §5 costed* | *3.46 MB/s* | |

**Linear extrapolation is not a performance bound.** At the measured twelve-element
cost of 0.429 µs of total update per dirty pixel, 44,456 px scales to ≈19.1 ms —
**57% of the 33,333 µs target** — and that is the **optimistic** figure, because
composition and synchronisation are both per band and this change adds nine
bands. **The real number comes from the hardware.**

---

## 8. Instrumentation delivered

**All three approved items, plus the redraw accounting. None of it alters
rendering behaviour or approved animation timing.**

### R47 — `env brief`

| | |
|---|---|
| Size | **~25 lines**, against ~150 for `env status` and ~210 for the three report commands |
| Format | Abbreviated keys, **two elements per line**, no prose, no rules, fixed field order so a partial capture reads positionally |
| **The terminating `END` marker** | **Truncation becomes detectable rather than silent** — the single most valuable line in it |
| `env status` | **Unchanged.** Two audiences, two formats |
| Covers | Every mandatory acceptance metric, without 200 lines of capture |

### R46 — three write durations, not one

| | |
|---|---|
| `max_band_commit_us` | **worst SINGLE band write** — the figure that *can* be compared against the window it used |
| `max_region_commit_us` | **worst SINGLE region**, all its bands |
| `max_commit_us` | the per-update **sum**, retained |
| **And a correction** | `max_beam_wait_us` previously held the per-update **total**, not the worst single wait. Both are now kept: `beam band` (worst single band) and `beam upd` (worst per-update total). **The 1,874 µs reported at twelve elements was the second** |
| `env brief` prints | `bandfits yes SUMISNOTCONTAINMENT` — the comparison and its caveat on the same line, so the line cannot be quoted without it |

**Blanking containment is not claimed from the aggregate.** It rests on the
architecture and on no tearing being reported across five owner reviews.

### R25 — three rates, none of them FPS

| | |
|---|---|
| `ticks` | `env_tick()` calls — **UNPACED.** `visual_tick()` returns before the frame pacer in environment mode |
| `drawn` | updates where at least one element drew — **the figure that describes the workload** |
| `tickrate` / `panelrate` | both reported, both labelled `UNPACED notfps` |
| **Status** | **R25 REMAINS OUTSTANDING.** A paced application or benchmark FPS has not been measured, and an unpaced environment tick rate is not one |

### Redraw accounting

`PhaseTracker::advance_reason()` now reports **why** a draw happened, and
`EnvStats` counts:

| | |
|---|---|
| `forced_draws` / `natural_draws` | a command (enable, resume, hold, `force_redraw`) against the clock crossing a phase boundary |
| `forced_updates` | updates containing any forced draw |
| `natural_all_change` | updates where **every** element changed **naturally** |
| `max_natural_simultaneous` | and `max_simultaneous` for any cause |
| **`max_forced_dirty_px` / `max_natural_dirty_px`** | **the second is the figure the performance analysis wants** |
| `avoided` | phase moved, displayed frame did not — per element too |
| Per-element skipped poses | readable per element in both reports |

> **Why this mattered:** `env on` calls `force_redraw()` on every element, so one
> update draws all fourteen and produces **exactly** the dirty-area figure a
> natural all-element alignment would. The single observation of the predicted
> worst case at twelve elements **could not be attributed** for want of this
> distinction. It can now.

**Counter semantics and reset behaviour are documented on the `EnvStats`
struct**: every counter is cumulative since `env reset`, which zeroes the struct
and touches nothing else — so resetting statistics cannot disturb the breeze.

---

## 9. Status

| | |
|---|---|
| E06-A Variation C | **INTEGRATED AND PACKAGED** — `v0.2.6-m1a-e06a`, pre-release |
| Physical validation | **PENDING** — `docs/milestones/M1A_E06A_PHYSICAL_VALIDATION.md` |
| Variations A and B | **Excluded as standalone configurations.** Metadata and previews preserved |
| The E05-B canopy | **RETIRED**, not linked, source preserved |
| Willow, flowers, water, smoke | **Byte-identical** |
| R47 | **CLOSED** by `env brief`, pending a capture that proves it |
| R46 | **CLOSED** by per-band and per-region maxima |
| **R25** | **STILL OUTSTANDING** — no paced workload measured |
| Outstanding E05 checks | **Carried forward**, not marked passed — `M1A_OUTSTANDING_VALIDATION.md` |
| **The 30-minute soak** | **STILL UNCONFIRMED** |
| Butterflies, birds, falling leaves, aquatic life, weather, characters, candidates A and C, M1-B | **NOT STARTED** |
| **Candidate B** | **the preliminary artistic preference, not the final resolution-strategy selection** |
