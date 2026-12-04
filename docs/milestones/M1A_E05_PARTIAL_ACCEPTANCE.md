# E05 Vegetation — Partial Physical Acceptance Record

**The owner has reviewed the twelve-element build on the RP2350. Nine checks
passed, two are unconfirmed, and one element's artistic intensity is rejected.**

> **This is NOT complete E05 physical acceptance, and must not be cited as
> such.** Two checks have no result, and the canopy's movement is explicitly
> judged too subtle.

| | |
|---|---|
| Artifact | `lumen-m0.uf2`, 3,657,216 B |
| SHA-256 | `4df7d3f9159d109a7891ac2fce1760a8c86b5af905553c9bdc69615327758d85` |
| Built from | `7faa972caa6d043c7e81cc8df87e5a25f1d0bfa3` |
| Procedure | `docs/milestones/M1A_E05_PHYSICAL_VALIDATION.md` |
| **Functional acceptance** | **PARTIAL** — nine of eleven checks |
| **Artistic acceptance** | **PARTIAL** — willow and flowers yes, **canopy no** |

---

## 1. The nine checks that passed

| # | Check | Owner's result |
|---|---|---|
| 1 | **Willow animation** | **Visible and functions correctly** |
| 2 | **Flower animation** | **Visible and functions correctly** |
| 3 | **Return to the resting position** | **Natural** |
| 4 | Leaf stretching or wobbling | **None** |
| 5 | Stationary scenery flicker | **None** |
| 6 | All nine previously approved animations | **Remain satisfactory** |
| 7 | **Recurring stutter** | **None** |
| 8 | Shimmering or tearing | **None** |
| 9 | **Background restoration checksum** | **MATCHES** |

### What checks 3, 7 and 9 settle

| | |
|---|---|
| **Check 3 confirms the rest mechanism works on hardware** | The sequence, the resting hold and the rest-frame identity proof together produce a natural return to rest on the panel, not just in arithmetic |
| **Check 7 answers the twelve-element alignment question** | The nine accepted elements still cross a phase boundary together every 2.40 s, 1,500 times an hour, and all twelve align about once an hour. **No stutter was observed at either.** The worst case is now 36,308 px, 15.76% of the panel |
| **Check 9 confirms the resting-frame proof against the panel** | Frame 0 is proven byte-identical to the approved background at build time; the checksum match is that proof holding on real hardware, through the renderer, after the elements ran |

**Check 6 also means the latent skip-counting fix changed nothing visible**, which
is what it should have done: it corrected a counter, not a timing.

---

## 2. The two unconfirmed checks

| Check | Status |
|---|---|
| **Canopy animation visible and functioning** | **FUNCTION CONFIRMED by telemetry; visibility NOT CONFIRMED** |
| **Thirty-minute soak** | **UNCONFIRMED** |

**Updated 2026-12-04.** The owner subsequently supplied quantitative telemetry
(`M1A_E05_TELEMETRY.md`), which answers half of the canopy row:

| | |
|---|---|
| **Canopy frame changes** | **795, with 0 skipped**, against 797 predicted over the implied counted interval |
| **So the canopy animation is running correctly** | Its clock, its sequence, its resting hold and its dirty-marking all behave as designed |
| **What is still unconfirmed** | That it is **visible at native size** — which the owner's artistic verdict says it is not |
| **The conclusion** | **The canopy is too subtle, not broken.** That was the open question below, and it is settled in favour of an artistic finding |

**The soak remains UNCONFIRMED.** The telemetry session ran **733 s — 12.2
minutes.** That is not a soak and must not be cited as one.

| | |
|---|---|
| **Why the canopy check is unconfirmed rather than failed** | The owner reports its *intensity* is too subtle (§3). Whether it is nevertheless *functioning* — correct frames, correct cycle, correct rest — was not separately confirmed, and "too subtle to judge" and "not working" are different findings. The canopy's moving footprint is **195 px, 0.085% of the panel**, which is small enough that the two are genuinely hard to distinguish by eye |
| **What is known about the canopy** | Every build-time property holds: 14 → 6 frames, zero stationary-pixel violations, resting frame proven against the background, 6,180 ms cycle. **And now a run-time one: 795 frame changes, 0 skipped.** The data and the clock are both correct |
| **Why the soak matters** | It is the third 30-minute soak this project would have, and the only one that would cover the sequence mechanism, the resting holds and the twelve-element workload. **Long-run behaviour of the new mechanism is therefore unproven** |

---

## 3. Artistic intensity — per element, as reported

| Element | Moving footprint | Max tip displacement | **Owner's assessment** |
|---|---|---|---|
| **E05-A willow fronds** | 875 px | 2.65 px | **Appropriate** |
| **E05-B canopy foliage** | **195 px** | **1.95 px** | **TOO SUBTLE** |
| **E05-C flowers** | 404 px | 2.05 px | **Appropriate** |
| **Overall vitality** | 1,474 px — 0.64% of the panel | | **More life needed** |

### What this settles, and it is worth stating precisely

**Risk R43 said the uncertain band was 1 px invisible to 3–4 px wobbly, and that
only the panel could decide. It has now decided, per element:**

| | |
|---|---|
| **2.65 px over 875 px reads correctly** | The willow is approved at its delivered intensity |
| **2.05 px over 404 px reads correctly** | The flowers likewise |
| **1.95 px over 195 px does not** | The canopy is the smallest footprint in the scene and it is below the threshold |

So the threshold is **not** a single displacement figure — the canopy's 1.95 px
is within 0.1 px of the flowers' 2.05 px, and one works while the other does
not. **Footprint matters more than displacement**: 195 px against 404 is the
difference, and 404 px is itself only 0.18% of the panel. That is the measured
finding, and it is what the canopy refinement proposal is built on.

### What is NOT implied

| | |
|---|---|
| A global increase in vegetation movement | **NOT approved, and explicitly not wanted.** The owner approved the willow and flower intensity specifically |
| Re-authoring the willow or the flowers | **NOT authorised.** Their artwork and timing are locked |
| That "more life needed" means stronger sway everywhere | It is recorded as a direction with five possible forms, only one of which is amplitude — `docs/art/M1A_E06_SCOPE.md` |

---

## 4. No quantitative telemetry

**At the time of the review, the owner's results were visual observations and
one checksum comparison.** Quantitative telemetry arrived separately the same
day — `M1A_E05_TELEMETRY.md` — and closed most of the right-hand column below.
**The soak still has no result at all.**

| Supplied | Not supplied |
|---|---|
| Nine visual and functional observations | **Application update rate** |
| Background restoration **checksum matches** | Per-element phase changes |
| Per-element intensity assessments | **Skipped phases** |
| | **Avoided redraws** — the only direct evidence that resting costs nothing on hardware |
| | Logical phase against displayed frame while resting |
| | Simultaneous changes, `most in one update` |
| | Measured worst dirty area |
| | Composition, framebuffer-write and total update durations |
| | Beam-wait durations |
| | **DMA errors and stall recoveries** |
| | **Heap base and limit** (R26) |
| | **Stack high-water** |
| | Remaining SRAM reserve, measured |
| | **Any soak result** |

> **The avoided-redraw counts were the loss that mattered most here, and they
> were supplied.** 1,699 against 1,703 predicted — 0.2%. The claim that a
> resting element writes nothing is now confirmed on hardware, not just in
> arithmetic. **What remains missing is the application rate (R25) and four
> simultaneity counters** — `M1A_E05_TELEMETRY.md` §7.

---

## 5. What this review does and does not close

| Outstanding check | Closed? |
|---|---|
| E05 §4.1 willow alone | **YES** |
| E05 §4.3 flowers alone | **YES** |
| E05 §4.4 all three together, independence | **PARTLY.** "All nine previously approved remain satisfactory" plus willow and flowers confirmed; whether the three read as *independent* was not separately reported |
| E05 §4.7 all twelve together, stutter | **YES** — checks 6 and 7 |
| E05 §4.8 stationary scenery | **YES** — check 5 |
| E05 §4.9 flicker, shimmer, tearing | **YES** — checks 5 and 8 |
| E05 §4.12 background restoration | **YES** — check 9 |
| **E05 §4.2 canopy alone** | **NO — UNCONFIRMED** |
| **E05 §4.5 fixed-frame stepping** | **NO.** Not reported for any element |
| **E05 §4.6 rest costs nothing** | **NO.** The avoided-redraw measurement was not supplied |
| **E05 §4.10 telemetry block** | **NO** |
| **E05 §4.11 soak** | **NO — UNCONFIRMED** |
| E01–E04 frame-stepping and speed comparisons | **NO**, as before |

---

## 6. Decisions recorded

| | |
|---|---|
| **Willow artwork and timing** | **LOCKED.** 14 → 9 frames, 200 ms, 2,200 ms hold, 5,000 ms cycle. Approved intensity |
| **Flower artwork and timing** | **LOCKED.** 13 → 9 frames, 220 ms, 3,300 ms hold, 6,160 ms cycle. Approved intensity |
| **Canopy artwork** | **RETAINED as the baseline for comparison.** Not deleted, not altered |
| All E01–E04 production assets | **Preserved byte-identically** — 82 frames |
| A global vegetation intensity increase | **NOT approved** |
| Replacement canopy artwork | **NOT generated** |
| **Complete E05 physical acceptance** | **NOT DECLARED** |
| Candidate B's environment | **NOT artistically final** |

---

## 7. Status

| | |
|---|---|
| E01 waterwheel, E02-A/B, E03 ×5, E04 smoke | **Accepted** 2026-12-03 / 2026-12-04 |
| **E05-A willow** | **ACCEPTED**, functionally and artistically |
| **E05-C flowers** | **ACCEPTED**, functionally and artistically |
| **E05-B canopy** | **Functionally CONFIRMED by telemetry (795 changes, 0 skipped); artistically REJECTED as too subtle.** Visibility at native size still unconfirmed |
| **E05 as a milestone** | **PARTIALLY ACCEPTED** |
| 30-minute soak on the twelve-element build | **UNCONFIRMED.** 733 s is not a soak |
| **Quantitative telemetry** | **SUBSTANTIALLY SUPPLIED** — `M1A_E05_TELEMETRY.md`. Risk R26 **closed**; R25 still open |
| **E06-A canopy refinement** | **PREPARED, not commissioned** — `docs/art/M1A_E06A_CANOPY_REFINEMENT.md` |
| **E06-B…E** wildlife, leaves, aquatic life | **EXPLORATORY, awaiting scope approval** — `docs/art/M1A_E06_SCOPE.md` |
| All three artistic candidates | **PRESERVED** |
| Candidate B | **Preliminary** preference, **not** the final selection |
