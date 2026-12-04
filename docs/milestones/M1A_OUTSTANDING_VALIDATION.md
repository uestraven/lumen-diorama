# Outstanding Validation Register — M1-A

**Every physical check that has been asked for and not evidenced, in one place.**

Maintained because M1-A has produced six firmware artifacts, each with its own
procedure, and a check can be satisfied by a later build, superseded by a design
change, or simply never performed. Those three are different and must not blur.

**Rule: evidence supplied, or not supplied. Nothing is marked passed because a
later review went well.**

Last updated **2026-12-04**, after the owner's **partial** E05 review
(`M1A_E05_PARTIAL_ACCEPTANCE.md`): nine checks passed, **two unconfirmed**, and
the canopy's intensity rejected.

> **Two rows moved from "not performed" to "UNCONFIRMED", which is a third
> state and not a softer word for either.** The canopy's functional check and
> the 30-minute soak have **no result**. Nothing in this project may cite one,
> and "the canopy is too subtle" is not a finding about whether it works.

> **One new row, and it is the important one.** The E05 build adds **avoided
> redraws** to the metrics worth capturing: it is the only direct evidence that
> resting vegetation costs nothing on real hardware, and the arithmetic says it
> should be non-zero within seconds of switching an element on.

---

## 1. Reconciliation against the owner's reviews

Two owner reviews have supplied observations: the E03 review (ten checks, eight
elements) and the **E04 review (twelve checks, nine elements)**. Each reproduces
outstanding checks from earlier milestones — but **only where the build under
review actually exercises the same thing.**

### Closed

| Outstanding check | From | Closed by |
|---|---|---|
| E01 §4.2 continuous rotation at moderate | E01 | E03 check 4, with E01 running |
| E01 §4.4 stationary scenery flicker | E01 | E03 check 6; **re-confirmed** at nine elements by E04 check 9 |
| E01 §4.5 wobble, tearing, shimmering, stuttering | E01 | E03 checks 5 and 7; **re-confirmed** by E04 checks 8–10 |
| E01 §4.8 background restoration hash | E01 | E03 check 9; **re-confirmed** by E04 check 11 |
| E01 §4.10 soak | E01 | E03 check 10; **re-confirmed** by E04 check 12 |
| E02 §4.1–4.5 element behaviour | E02 | E03 checks 1–4; **re-confirmed** by E04 check 7 |
| E02 §4.9 restoration hash | E02 | E03 check 9; E04 check 11 |
| E02 §4.11 soak + restoration | E02 | E03 checks 9 and 10; E04 checks 11 and 12 |
| E04 §4.1 smoke independently | E04 | E04 checks 1–6 |
| E04 §4.3 rise rate and gradual dissipation | E04 | E04 checks 3 and 4 |
| E04 §4.5 seamless loop | E04 | E04 check 5 |
| E04 §4.6 all nine together | E04 | E04 checks 6 and 7 |
| E04 §4.7 stationary scenery preservation | E04 | E04 check 9, plus the build-time mask proof |
| E04 §4.8 flicker, shimmer, tearing, 2.4 s stutter | E04 | E04 checks 8–10 |
| E04 §4.11 exact background restoration | E04 | E04 check 11 |
| E04 §4.10 soak **outcome** | E04 | E04 check 12. **Its numbers are not closed** — §2 |

### Not closed

| Outstanding check | From | Status |
|---|---|---|
| **E01 §4.1 sixteen stationary phases, stepped individually** | E01 | **NO.** Frame-by-frame stepping has never been reported |
| **E01 §4.3 slow / fast speed comparison** | E01 | **NO.** The default was retained without a comparison being described |
| **E01 §4.6 axle and stonework, two frames alternated** | E01 | **PARTLY.** Flicker while running is now confirmed twice, at eight and nine elements. The alternation test is more sensitive and was not reported |
| **E02 §4.7 "waterfall and river unchanged"** | E02 | **SUPERSEDED.** The water now animates deliberately. The check cannot mean what it did |
| **E03 §4.6 200 ms versus 280 ms comparison** | E03 | **NO.** The default was retained on the owner's decision; no side-by-side result was reported |
| **E03 §4.8 fixed-phase stepping of every frame** | E03 | **NO.** 74 frames then; **82** now |
| **E04 §4.2 cap occlusion, frame-stepped** | E04 | **NO.** "Emergence from the vents is natural" observes the running animation. Whether the cap occludes smoke passing *behind* it was not separately reported. The cap's **geometry** is build-proven byte-identical in all 82 frames, so only its visual read is open |
| **E04 §4.4 visibility from across the room** | E04 | **PARTLY.** "Sufficiently visible at native resolution" is reported; the across-the-room distance was not called out |
| **E05 §4.2 canopy alone** | E05 | **UNCONFIRMED.** Not a pass and not a failure. Its *intensity* was rejected; whether it *functions* was not separately reported, and at 195 moving px the two are hard to tell apart by eye |
| **E05 §4.11 thirty-minute soak** | E05 | **UNCONFIRMED.** Would have been the first soak covering the sequence mechanism, the resting holds and the twelve-element workload. **Long-run behaviour of the new mechanism is unproven** |
| **E05 §4.5 fixed-frame stepping** | E05 | **NOT PERFORMED** for any of the three elements |
| **E05 §4.6 rest costs nothing** | E05 | **NOT PERFORMED.** The avoided-redraw counts were not supplied - see §2 |
| **E05 §4.4 three elements reading as independent** | E05 | **PARTLY.** Willow and flowers confirmed working and all nine earlier elements satisfactory; whether the three read as *independent* was not reported |
| **E05 movement intensity** | E05 | **ANSWERED, per element.** Willow **appropriate**, flowers **appropriate**, canopy **TOO SUBTLE**, overall **more life needed**. Not a pass/fail check - `M1A_E05_PARTIAL_ACCEPTANCE.md` §3 |

> **The flicker and restoration checks are doing heavy lifting**, and it is worth
> being precise about what they can carry. "No stationary scenery flicker" with
> nine elements running is strong evidence — stronger than the same check on one
> element, and now reported twice on different builds. It is **not** evidence
> that each of 82 frames is individually correct, because a single wrong pixel in
> one pose of one element is perceptible when two adjacent frames are alternated
> and easy to miss at five to eight frames a second.

---

## 2. Quantitative telemetry — not supplied

**No measured hardware figure exists for the eight-element or the nine-element
workload.** Two successful physical reviews have not changed this.

| Metric | Asked for in | Status |
|---|---|---|
| Application update rate | E01, E02, E03, E04 | **NOT SUPPLIED.** Truncated from the M1-A log (risk R25) and never since reported |
| Per-element phase changes | E02, E03, E04 | **NOT SUPPLIED** |
| **Skipped phases** | E02, E03, E04 | **NOT SUPPLIED** |
| Simultaneous changes, `most in one update` | E03, E04 | **NOT SUPPLIED** |
| Measured worst dirty area | E03, E04 | **NOT SUPPLIED** |
| Composition duration | E02, E03, E04 | **NOT SUPPLIED** |
| **Worst framebuffer-write duration** | E01, E02, E03, E04 | **NOT SUPPLIED** since M1-A's 668 µs on the static build |
| Total update duration | E03, E04 | **NOT SUPPLIED** |
| Beam-wait durations | E03, E04 | **NOT SUPPLIED** |
| **DMA errors** | all | **NOT SUPPLIED since E01**, where it was 0 on the single-element build |
| **Stall recoveries** | all | Likewise |
| Heap base and limit | E02, E03, E04 | **NOT SUPPLIED.** Printed by the firmware since E02; never reported back (risk R26) |
| Heap utilisation | all | **NOT SUPPLIED since E01** (38,248 B free) |
| **Stack high-water lower bound** | all | **NOT SUPPLIED since E01** (2,020 B on the single-element build) |
| Remaining SRAM reserve, measured | E03, E04, E05 | **NOT SUPPLIED** |
| **Avoided redraws per vegetation element** | **E05** | **NOT SUPPLIED.** The only direct evidence that resting costs nothing on hardware; expected ~144 / 204 / 88 in three minutes. **The whole sequence mechanism rests on a claim still supported only by arithmetic and host tests** |
| **Logical phase against displayed frame, while resting** | **E05** | **NOT SUPPLIED.** New. Confirms the phase advances while the frame does not |

### The three that matter most

| | Why it matters |
|---|---|
| **Skipped phases** | The only symptom of the renderer falling behind that an observer cannot see. The average rate stays right while poses are dropped. With nine elements and a regular 13.22% redraw, this is where strain appears first |
| **Worst framebuffer-write duration** | The figure the whole staged architecture exists to keep inside 986 µs. Last measured at 668 µs on a build with *no* animation |
| **Stack high-water** | Measured at 2,020 B with one element. Twelve elements add no recursion, and `kMaxDirtyRegions` was raised to 40 on the stack — so it should have grown a little and bounded. "Should have" is not a measurement |

**All of them are recoverable in one short session**: `env on`, wait three
minutes, then `env status`, `visual status`, `memory`.

**The E05 procedure asks for exactly that block** (§4.10), so the telemetry the
register has waited for since E01 now comes free with the vegetation review.
Doing it on the twelve-element build is strictly more informative than doing it
on the nine, and nothing is lost by the earlier session not having happened.

---

## 3. Carried-forward risks that this register tracks

| Risk | |
|---|---|
| **R25** | The ten-character application rate has never been measured. Still true, and the nine-element rate is also unmeasured |
| **R26** | Two unexplained heap discrepancies, 116 B and 8 B. The firmware prints heap base and limit; the addresses have not been reported back |
| **R10** | Long-run stability beyond 30 minutes is unproven. **Two** successful 30-minute soaks are two first filters, not evidence of weeks |
| **R19** | The M0-F shimmer mechanism was never instrumentally established |
| **R39** | The worst-case dirty area. **Partly closed twice**: the owner looked for the alignment artefact at eight elements and at nine, and did not see it. The *quantitative* side is still unmeasured. At twelve elements the worst case is **36,308 px (15.76%)** and is reached about **once an hour** rather than every 2.4 s |
| **R43** | Vegetation sway amplitude cannot be judged before hardware. **Materialised as predicted**: the delivery sits at about 2 px of tip displacement and the owner's first impression is "subtler side". Not closable by analysis |

---

## 4. What would close this register

| | |
|---|---|
| One telemetry session | Closes every row of §2 |
| A frame-by-frame pass over all **106 runtime** poses | Closes the frame-stepping rows of §1. `e05a/b/c pause 0` is the cheapest strong check in the project: the resting frame is *proven* byte-identical to the background, so a visible difference from `cand b` means the proof and the panel disagree |
| A 200 ms / 280 ms side-by-side | Closes the E03 §4.6 row, or confirms the default needs no comparison |
| An `e01 slow` / `e01 fast` comparison | Closes the E01 §4.3 row |
| A multi-day soak | R10. M5's work, not M1-A's |

**None of these blocked E05 integration.** They do gate the proposed
complete-environment acceptance gate: entry condition 8 is exactly this
register's §2, and it is the only condition no coding session can satisfy.

**Step 1 of the E06 sequence is this register.** `docs/art/M1A_E06_SCOPE.md` §9
puts the outstanding telemetry and soak *before* any new work, because measuring
before adding is the point of having asked five times.

**None is urgent.** The nine-element environment is physically accepted and
visually sound; this register exists so that what is *known* stays
distinguishable from what is *believed*, and so a future claim about frame
timing or memory cannot cite a figure that was never taken.
