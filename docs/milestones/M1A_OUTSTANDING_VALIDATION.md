# Outstanding Validation Register — M1-A

**Every physical check that has been asked for and not evidenced, in one place.**

Maintained because M1-A has produced four firmware artifacts, each with its own
procedure, and a check can be satisfied by a later build, superseded by a design
change, or simply never performed. Those three are different and must not blur.

**Rule: evidence supplied, or not supplied. Nothing is marked passed because a
later review went well.**

---

## 1. Reconciliation against the E03 review

The owner's E03 review supplied ten observations. Several reproduce checks that
were outstanding from E01 and E02 — but **only where the E03 build actually
exercises the same thing.**

| Outstanding check | From | Reconciled by the E03 review? |
|---|---|---|
| E01 §4.2 continuous rotation at moderate | E01 | **YES** — check 4, "previously approved animations remain satisfactory", with E01 running |
| E01 §4.4 stationary scenery flicker | E01 | **YES** — check 6, "no stationary scenery flicker", with all eight running |
| E01 §4.5 wobble, tearing, shimmering, stuttering | E01 | **YES** — checks 5 and 7 |
| E01 §4.8 background restoration hash | E01 | **YES** — check 9, "background restoration checksum matches" |
| E01 §4.10 soak | E01 | **YES** — check 10, 30-minute soak completed |
| E02 §4.1–4.5 element behaviour | E02 | **YES** — checks 1–4 |
| E02 §4.9 restoration hash | E02 | **YES** — check 9 |
| E02 §4.11 soak + restoration | E02 | **YES** — checks 9 and 10 |
| **E01 §4.1 sixteen stationary phases, stepped individually** | E01 | **NO.** Frame-by-frame stepping was not reported. Check 4 covers the wheel *running*, not each pose held |
| **E01 §4.3 slow / fast speed comparison** | E01 | **NO.** Not reported, and the default was retained without a comparison being described |
| **E01 §4.6 axle and stonework, two frames alternated** | E01 | **PARTLY.** Check 6 covers flicker while running; the alternation test is more sensitive and was not reported |
| **E02 §4.7 "waterfall and river unchanged"** | E02 | **SUPERSEDED.** The water now animates deliberately. The check cannot mean what it did |
| **E03 §4.6 200 ms versus 280 ms comparison** | E03 | **NO.** The default was retained on the owner's decision; no side-by-side result was reported |
| **E03 §4.8 fixed-phase stepping of all 74 frames** | E03 | **NO.** Not reported |

> **Checks 5 to 7 of the E03 review are doing heavy lifting**, and it is worth
> being precise about what they can carry. "No stationary scenery flicker" with
> all eight elements running is strong evidence — stronger than the same check
> on one element. It is **not** evidence that each of 74 frames is individually
> correct, because a single wrong pixel in one pose of one element is
> perceptible when two adjacent frames are alternated and easy to miss at
> 6.7 frames a second.

---

## 2. Quantitative telemetry — not supplied

**No measured hardware figure exists for the eight-element workload.**

| Metric | Asked for in | Status |
|---|---|---|
| Application update rate | E01, E02, E03 | **NOT SUPPLIED.** Truncated from the M1-A log (risk R25) and never since reported |
| Per-element phase changes | E02, E03 | **NOT SUPPLIED** |
| **Skipped phases** | E02, E03 | **NOT SUPPLIED** |
| Simultaneous changes, `most in one update` | E03 | **NOT SUPPLIED** |
| Measured worst dirty area | E03 | **NOT SUPPLIED** |
| Composition duration | E02, E03 | **NOT SUPPLIED** |
| **Worst framebuffer-write duration** | E01, E02, E03 | **NOT SUPPLIED** since M1-A's 668 µs on the static build |
| Total update duration | E03 | **NOT SUPPLIED** |
| Beam-wait durations | E03 | **NOT SUPPLIED** |
| **DMA errors** | all | **NOT SUPPLIED since E01**, where it was 0 on the single-element build |
| **Stall recoveries** | all | Likewise |
| Heap base and limit | E02, E03 | **NOT SUPPLIED.** Printed by the firmware since E02; never reported back (risk R26) |
| Heap utilisation | all | **NOT SUPPLIED since E01** (38,248 B free) |
| **Stack high-water lower bound** | all | **NOT SUPPLIED since E01** (2,020 B on the single-element build) |
| Remaining SRAM reserve, measured | E03 | **NOT SUPPLIED** |

### The three that matter most

| | Why it matters |
|---|---|
| **Skipped phases** | The only symptom of the renderer falling behind that an observer cannot see. The average rate stays right while poses are dropped |
| **Worst framebuffer-write duration** | The figure the whole staged architecture exists to keep inside 986 µs. Last measured at 668 µs on a build with *no* animation |
| **Stack high-water** | Measured at 2,020 B with one element. Eight elements add no recursion, so it should be unchanged — but "should be" is not a measurement |

**All of them are recoverable in one short session** with the firmware already
accepted: `env on`, wait three minutes, then `env status`, `visual status`,
`memory`. No new build is needed.

---

## 3. Carried-forward risks that this register tracks

| Risk | |
|---|---|
| **R25** | The ten-character application rate has never been measured. Still true, and now the eight-element rate is also unmeasured |
| **R26** | Two unexplained heap discrepancies, 116 B and 8 B. The firmware now prints heap base and limit; the addresses have not been reported back |
| **R10** | Long-run stability beyond 30 minutes is unproven. One successful 30-minute soak is a first filter, not evidence of weeks |
| **R19** | The M0-F shimmer mechanism was never instrumentally established |
| **R39** | The worst-case dirty area. **Partly closed**: the owner looked for the 2.4-second artefact and did not see it. The *quantitative* side is still unmeasured |

---

## 4. What would close this register

| | |
|---|---|
| One telemetry session | Closes every row of §2 |
| A frame-by-frame pass over all 74 poses | Closes the three "NO" rows of §1 that concern individual frames |
| A 200 ms / 280 ms side-by-side | Closes the E03 §4.6 row, or confirms the default needs no comparison |
| A multi-day soak | R10. M5's work, not M1-A's |

**None of these blocks E04 preparation**, which is documentation only.

**None is urgent.** The system is physically accepted and visually sound; this
register exists so that what is *known* stays distinguishable from what is
*believed*, and so a future claim about frame timing or memory cannot cite a
figure that was never taken.
