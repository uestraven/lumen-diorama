# Outstanding Validation Register — M1-A

**Every physical check that has been asked for and not evidenced, in one place.**

Maintained because M1-A has produced six firmware artifacts, each with its own
procedure, and a check can be satisfied by a later build, superseded by a design
change, or simply never performed. Those three are different and must not blur.

**Rule: evidence supplied, or not supplied. Nothing is marked passed because a
later review went well.**

> **CORRECTED 2026-12-04 by the owner.** An entry added here after E06-B.1
> implementation said the fourteen-element capture **was not supplied**. That
> was wrong: a **partial** fourteen-element capture had been supplied, and is
> archived as `M1A_E06A_TELEMETRY.md` — worst update **18,709 µs**, runtime
> static **487,040 B**, free heap **37,248 B**, heap used **0**, stack
> high-water **2,240 B** (lower bound), stall recoveries **0**, breeze
> coordination **OK**.
>
> **There are therefore two quantitative hardware records**, not one: a complete
> twelve-element session and a partial fourteen-element one. **Neither is
> complete quantitative acceptance of the current scene.**
>
> What remains outstanding at fourteen elements is now specific rather than
> wholesale: the **worst dirty area**, the **forced/natural attribution**,
> regions and bands, compose duration, R46's **three write durations**, the beam
> waits, the **DMA error count** (stall recoveries were reported as 0; DMA
> errors were not, and one does not imply the other), the **skipped-pose
> counts**, and the session's **elapsed interval** — without which none of the
> above could be converted into a rate even if supplied. One `env brief` prints
> all of it. It is the highest-value item in the E06-B.1 handoff
> (`M1A_E06B1_PHYSICAL_VALIDATION.md` §4.2).
>
> **The raw serial capture for that partial record was not received in this
> session** and has not been reconstructed.
>
> Three further items enter the register with E06-B.1, all **NOT SUPPLIED**:
>
> | | |
> |---|---|
> | **The first genuine application frame rate** | `VisualMode::kMovingObjects` paces itself and prints requested / achieved / drawn rates, missed deadlines and the worst update against the 33,333 us budget. **R25 is addressed in code and closable by one `scene report`.** No capture exists |
> | **The raised dirty-list capacity on hardware** | `kMaxDirtyRegions` 64 is proven on the host, including under deliberate overflow. **Unexercised on the board** |
> | **The stack high-water after the raise** | **2,624 B of 8,192 is ARITHMETIC** - 2,240 B measured plus 384 B. One `memory` replaces it with a measurement |
>
> Nothing about the moving-object path has run on hardware. Its pixel
> correctness is established by host comparison against a complete reference
> render, which says nothing about this panel, this timing or the
> beam-synchronised commit.

Last updated **2026-12-04**, after **E06-A physical acceptance**. Sixteen checks
passed, the canopy perceptibility concern is **closed**, and **R43 and R47 close
with it** — but **no quantitative figure was supplied**, so §2 is unchanged
except where noted. Previously updated after E06-A integration. Previously updated after
the owner's **partial** E05 review
(`M1A_E05_PARTIAL_ACCEPTANCE.md`): nine checks passed, **two unconfirmed**, and
the canopy's intensity rejected.

> **Then, on the same day, the owner supplied the first substantial
> quantitative telemetry session** — `M1A_E05_TELEMETRY.md`. **Most of §2 below
> is now closed**, risk R26 is closed outright, and the canopy's functional
> check is answered: its clock is correct and its artwork is too subtle.
>
> **What remains open is specific rather than wholesale**, and §2 now
> distinguishes supplied figures from the handful that are still missing.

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
| **E05 §4.2 canopy alone** | E05 | **FUNCTIONALLY ANSWERED by telemetry**: 795 frame changes, 0 skipped, against 797 predicted. **The clock is correct; the artwork is too subtle.** The *visual* check at native size remains unperformed |
| ~~**Every E06-A check**~~ | E06A | **ALL SIXTEEN PASSED** 2026-12-04, including the soak, the restoration checksum and the compact-report `END` marker - `M1A_E06A_ACCEPTANCE.md` |
| **Every E06-A quantitative figure** | E06A | **NOT SUPPLIED.** "The `END` marker was present" establishes that the report format works - R47's whole claim - and **nothing about what the report said.** No post-soak measurement may be cited |
| **R46's new measurements** | E06A | **NOT SUPPLIED.** Per-band and per-region framebuffer write, and the beam-wait split: implemented in `v0.2.6`, never read back |
| **Forced / natural redraw attribution** | E06A | **NOT SUPPLIED.** So the worst-case dirty area at **fourteen** elements remains **unattributed** |
| Frame-by-frame stepping of all 129 runtime poses | E06A | **NOT PERFORMED.** Asked for five times |
| ~~**E05 §4.11 thirty-minute soak**~~ | E05 | **SUPERSEDED.** A 30-minute soak completed on the **fourteen**-element build. The twelve-element soak was never confirmed and now never will be. Originally: Would have been the first soak covering the sequence mechanism, the resting holds and the twelve-element workload. **Long-run behaviour of the new mechanism is unproven** |
| **E05 §4.5 fixed-frame stepping** | E05 | **NOT PERFORMED** for any of the three elements |
| **E05 §4.6 rest costs nothing** | E05 | **CLOSED. 1,699 avoided redraws against 1,703 predicted** - 0.2%. The sequence mechanism confirmed on hardware |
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

## 2. Quantitative telemetry — mostly SUPPLIED, 2026-12-04

**`M1A_E05_TELEMETRY.md`. Firmware `v0.2.5-m1a-e05`, 733 s uptime, twelve
elements. The first substantial quantitative session this project has had.**

### Supplied

| Metric | Measured |
|---|---|
| **Panel refresh** | **57.7244 Hz** from 42,312 frames in 733 s, against 57.726 computed — **0.003% apart** |
| **Maximum dirty area** | **36,308 px** — exactly the compile-time worst case |
| **Worst composition** | **12,434 µs** |
| **Worst framebuffer write** | **873 µs**, against a 986 µs blanking interval |
| **Worst total update** | **15,565 µs** — 46.70% of the 30 FPS budget, 89.8% of one panel frame |
| Beam waits / worst | **4,065** / **1,874 µs** |
| **DMA errors** | **0** |
| **Stall recoveries** | **0** |
| **Heap used** | **0 B** on real hardware |
| Heap region / free | **37,512 B** / **37,512 B** |
| Static below heap | **486,776 B** |
| **Remaining SRAM above the 16 KiB reserve** | **21,128 B** |
| **Core 0 stack high-water** | **2,240 B of 8,192 — 27.3%.** E01 measured 2,020 on one element; twelve add **+220 B** |
| Combined environmental period | **951,720,000 ms**, as computed |
| **Vegetation frame changes** | willow **1,410**, canopy **795**, flowers **1,142** — all within 4% of prediction, and all three low by **the same** 4%, which locates the gap in when counting started rather than in the clocks |
| **Avoided redraws** | **1,699 against 1,703 predicted — 0.2%.** The sequence mechanism's central claim, confirmed on hardware: ≈3.30 million pixels of composition not performed |
| **Skipped poses, the three vegetation elements** | **0** |

### Still not supplied

| Metric | Status |
|---|---|
| **Application update rate** | **NOT SUPPLIED — but it IS measured and printed.** Verified in `visual.cpp`: `g_frames` increments once per update in the environment branch and `visual status` prints the derived rate. **So R25 is a capture problem.** Two cautions: environment mode is **unpaced**, so the figure is a free-running tick rate, and the number worth quoting is **`drawn / elapsed`** |
| `env updates` / `with a redraw` | **NOT SUPPLIED.** Without it the per-element counts are not rates and 4,065 beam waits is not a per-update figure |
| `two or more changed` / **`every element changed`** / **`most in one update`** | **NOT SUPPLIED, and all three are printed by `env status` - and now by `env brief` in ~25 lines.** A **forced / natural** split was added in `v0.2.6`, so the next capture can attribute a worst-case observation rather than merely record it. So the 36,308 px observation **cannot be attributed** to a natural twelve-way alignment rather than to `env on`, which forces all twelve to commit at once. **This is truncation, not a missing counter** |
| **Per-element changes and skipped poses, E01–E04** | **NOT SUPPLIED.** **Skipped 0 is established for the three vegetation elements only. Do not claim it for the other nine** |
| `regions, last` / `bands, last` | **NOT SUPPLIED** |
| Dirty-list overflow flag | **NOT SUPPLIED.** Twelve regions against a limit of 40 makes it very unlikely, but it is reported and was not read back |
| Heap base and limit addresses | **NOT SUPPLIED** — though **R26 is closed anyway**, from the linker map |
| Per-region framebuffer write duration | **NOW AVAILABLE** (R46 closed in `v0.2.6`): per-band and per-region maxima alongside the sum. Previously Only the per-update sum exists, which is why 873 µs < 986 µs is **not** proof of blanking containment. Fix proposed: `docs/architecture/INSTRUMENTATION_PROPOSAL.md` §3a |
| **Total beam-wait time** | **NOW PRINTED** by `env brief` (`beam n / tot / band / upd`), and the worst single band wait is now separated from the worst per-update total - the 1,874 us figure was the latter. Previously `EnvStats::beam_wait_us` is accumulated by the firmware and `env status` prints only the count and the worst, so the **mean** wait is unknown. **One `print_kv_u32` call** — proposal §3c |
| **Forced redraws distinguished from natural phase changes** | **NOW MEASURED** in `v0.2.6`. Previously `env on` forces all twelve to commit, producing the identical 36,308 px figure a natural alignment would. Proposal §3b |
| **Any post-soak figure** | **NOT SUPPLIED** |

### The three that mattered most, revisited

| | Then | Now |
|---|---|---|
| **Skipped poses** | Unmeasured, and the only invisible symptom of falling behind | **0 for the three vegetation elements.** Unknown for the nine others |
| **Worst framebuffer write** | Last measured at 668 µs on a build with *no* animation | **873 µs** on twelve elements. Inside the blanking interval by duration — **but §3d of the telemetry record explains why that is not containment** |
| **Stack high-water** | 2,020 B with one element; "should have grown a little" was not a measurement | **2,240 B measured.** It grew 220 B, bounded — and raising `kMaxDirtyRegions` to 64 now projects **2,624 B (32.0%)** from a measurement rather than from M0-F's 1,776 |

## 3. Carried-forward risks that this register tracks

| Risk | |
|---|---|
| **R25** | The application rate has **still** never been measured. 42,312 *panel* frames in 733 s is known; the *application* update count was not supplied, and the two are different numbers by design |
| ~~**R26**~~ | **CLOSED 2026-12-04.** The discrepancy was 2,040 B at twelve elements and is now explained exactly: the script counts the SDK's 2,048-byte `.heap` section as static while the firmware measures to `__end__`, which sits below it; and the firmware's address arithmetic includes 8 B of inter-section padding that summing section sizes misses. **+2,048 − 8 = 2,040.** Both figures are correct for what they measure, and the script's is the conservative one |
| **R10** | Long-run stability is unproven. Two successful 30-minute soaks exist on *earlier* builds; **the twelve-element build has run 733 s — 12.2 minutes — which is not a soak.** 0 DMA errors and 0 stall recoveries over 42,312 frames is the strongest single-session evidence so far and still not evidence of weeks |
| **R19** | The M0-F shimmer mechanism was never instrumentally established |
| **R39** | **CLOSED on the value, OPEN on the frequency.** 36,308 px was **observed on hardware** and cost 15,565 µs of a 33,333 µs budget with 0 errors. But `every element changed` was not supplied, and `env on` forces all twelve to commit at once - so whether a *natural* twelve-way alignment occurred is unknown |
| ~~**R43**~~ | **CLOSED 2026-12-04.** Judged twice: 195 px rejected, then 2,363 px across three regions accepted - including A3 at **527 px against a hillside backdrop**, which was below the 600 px target and read anyway. Originally: vegetation sway amplitude cannot be judged before hardware. **Materialised as predicted**: the delivery sits at about 2 px of tip displacement and the owner's first impression is "subtler side". Not closable by analysis |

---

## 4. What would close this register

| | |
|---|---|
| ~~One telemetry session~~ | **DONE 2026-12-04.** Closed most of §2 and all of R26 - `M1A_E05_TELEMETRY.md` |
| **One more `env status` + `visual status` capture** | Closes R25 and settles whether the 36,308 px observation was a natural alignment. **Every figure needed already exists and is printed** — the previous session lost them to truncation |
| **A compact `env brief` command** | The proposed fix for the truncation itself, with a terminating `END` marker so a partial capture is **detectable** rather than silent. `docs/architecture/INSTRUMENTATION_PROPOSAL.md` §2 |
| A frame-by-frame pass over all **106 runtime** poses | Closes the frame-stepping rows of §1. `e05a/b/c pause 0` is the cheapest strong check in the project: the resting frame is *proven* byte-identical to the background, so a visible difference from `cand b` means the proof and the panel disagree |
| A 200 ms / 280 ms side-by-side | Closes the E03 §4.6 row, or confirms the default needs no comparison |
| An `e01 slow` / `e01 fast` comparison | Closes the E01 §4.3 row |
| A multi-day soak | R10. M5's work, not M1-A's |

**None of these blocked E05 integration.** They do gate the proposed
complete-environment acceptance gate: entry condition 8 is exactly this
register's §2, and it is the only condition no coding session can satisfy.

**Step 1 of the E06 sequence was this register, and it is now mostly done.**
`docs/art/M1A_E06_SCOPE.md` §9 put the telemetry and the soak before any new
work. **The telemetry arrived; the soak did not.** What remains is a 30-minute
run and a handful of counters, and the E05 procedure already asks for both.

**None is urgent.** The nine-element environment is physically accepted and
visually sound; this register exists so that what is *known* stays
distinguishable from what is *believed*, and so a future claim about frame
timing or memory cannot cite a figure that was never taken.
