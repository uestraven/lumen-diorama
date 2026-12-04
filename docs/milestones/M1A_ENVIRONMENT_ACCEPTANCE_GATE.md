# Proposed Gate — Complete Candidate B Environmental Acceptance

**PROPOSED, not in force. The owner's to approve, amend or reject.**

**Updated 2026-12-04**, after **E06-A physical acceptance.** The fourteen-element
fixed environment is **artistically accepted**, which settles the visual half of
this gate. **The quantitative half is untouched.**

Nine environmental animations are physically accepted and **three more are
integrated and awaiting physical validation**. E05 was the final planned
environmental animation milestone for Candidate B, so the twelve-element build
in the owner's hands is the one this gate was written for.

**This gate concerns the environment only. It is not the artistic selection, and
passing it does not choose Candidate B.**

---

## 1. Why a gate, and why now

M1-A has accepted five artifacts one element at a time, each with its own
procedure. That worked: every element was cheap to reject and nothing large was
built on an unvalidated assumption. But it has left two things unresolved that a
per-element procedure structurally cannot close:

| | |
|---|---|
| **No quantitative telemetry exists for any animated workload** | Fourteen metrics have been asked for across four procedures and supplied by none. `M1A_OUTSTANDING_VALIDATION.md` §2 |
| **Nothing has been judged as a finished scene** | Each review asked "is this element good and did it break anything". None asked "is this a thing you would want on your desk for a year" |

A gate is how both get asked once, deliberately, with the whole environment
running.

---

## 2. Proposed entry conditions

The gate is not attempted until all of these hold.

| # | Condition | Status today |
|---|---|---|
| 1 | E01, E02-A, E02-B, E03-A1/A2/A3, E03-B, E03-C, E04 physically accepted | **MET** — 2026-12-03 and 2026-12-04, re-confirmed by the E05 review |
| 1b | **E06-A Variation C integrated and physically accepted** | **MET** — all sixteen checks passed 2026-12-04 |
| 2 | E05 artwork approved by the owner and integrated | **MET** — approved for integration 2026-12-04, integrated in `v0.2.5-m1a-e05` |
| 3 | Every approved production frame byte-identical to its approved delivery | **MET** — **123** source frames (82 earlier, byte-identical, plus 41 new) |
| 4 | All rectangle pairs disjoint, asserted at compile time | **MET** — **66 pairs**, twelve elements |
| 5 | Frame-0 rest identity proven for every vegetation element | **MET** — 3/3, and the final logical phase too, over the whole rectangle |
| 6 | Host tests, sanitizers, zero firmware warnings, importer self-test, hygiene | **MET** on every build |
| 7 | 16 KiB SRAM reserve preserved, measured in the build report | **MET** — 35,472 B free |
| 8 | **One telemetry session completed on hardware** | **SUBSTANTIALLY MET 2026-12-04** — `M1A_E05_TELEMETRY.md`. Every metric in §3 below has a measured value except the application rate and four simultaneity counters |
| 9 | **E05 physically validated** | **PARTLY MET.** Nine checks passed; the **canopy's functional check and the 30-minute soak are UNCONFIRMED** — `M1A_E05_PARTIAL_ACCEPTANCE.md` |
| 10 | **Movement intensity artistically accepted** | **MET.** Willow, flowers and the E06-A canopy all **appropriate**; overall vitality **satisfied**. The canopy perceptibility concern is **closed** |
| 11 | **A soak covering the sequence mechanism** | **MET.** A 30-minute soak completed on the **fourteen**-element build, which covers the sequences, the resting holds and the coordinated offsets |

> **Conditions 1b, 10 and 11 are now met, and the gate's remaining obstacle is
> entirely quantitative.** Every visual and artistic condition has been
> satisfied on hardware; what is left is the measurement.
>
> **Condition 8 slipped six times and is now substantially met.** It took three
> commands and twelve minutes on the board, and it closed risk R26 outright,
> confirmed the sequence mechanism to within 0.2%, and settled whether the
> canopy was broken or merely too subtle. **The remaining gap is the
> application rate (R25) and four simultaneity counters** — one more
> `env status` block.
>
> **Condition 10 is why this gate is not simply "E05 passed".** A clean
> telemetry block and a stable soak would say nothing about whether the
> vegetation moves enough — and the owner's review proved the point by passing
> nine functional checks while rejecting one element's intensity.
>
> **It also showed that intensity is per-element, not global.** Two of three
> were approved. A gate that asked "is the vegetation right?" as one question
> would have had no way to record that, and the owner explicitly does not want
> a global increase.

---

## 3. Proposed gate requirements — quantitative

**All of these come from one session:** `env on`, `env defaults`, `env reset`,
wait three minutes, then `env status`, `visual status`, `memory`.

| Metric | Requirement | **Measured 2026-12-04** | Why that threshold |
|---|---|---|---|
| **Skipped poses, every element** | **0** | **0 for the three vegetation elements; NOT SUPPLIED for E01–E04** | The one symptom of the renderer falling behind that no observer can see. Non-zero is a finding, not a tolerance. Counts displayed poses, not logical phases |
| **Avoided redraws, each vegetation element** | **non-zero** | **1,699 total, against 1,703 predicted — 0.2%** | The only direct evidence that resting costs nothing on hardware. **Settled** |
| **Worst framebuffer write** | **inside 986 µs** | **873 µs** | Inside by duration — but it is a **sum across up to twelve beam-synchronised commits**, so it is **not** proof of containment. The telemetry record §3d explains why |
| **`worst write fits in blanking`** | **yes** | reported as yes | See above: the comparison is weaker than it looks |
| **DMA errors** | **0** | **0** over 42,312 frames | |
| **Stall recoveries** | **0** | **0** | |
| Worst dirty area | **matches the compile-time constant** | **36,308 px — exactly the constant** | If it exceeded `worst_dirty_px()`, merging or overflow would be widening regions and every other figure would be suspect |
| `most in one update` | up to **12** | **NOT SUPPLIED** (printed; truncated) | Without it, the 36,308 px observation cannot be attributed to a natural alignment rather than to `env on`, which forces all twelve to commit. **A `forced` / `natural` split is proposed** — `INSTRUMENTATION_PROPOSAL.md` §3b |
| `env updates` / `with a redraw` | reported | **NOT SUPPLIED** | Without it the per-element counts are not rates |
| Dirty-list overflow flag | **never set** | **NOT SUPPLIED** | Twelve regions against 40 makes it very unlikely, but it is reported |
| `combined pattern` | the computed LCM | **951,720,000 ms, as computed** | |
| **Application update rate** | **reported** — no threshold | **NOT SUPPLIED**, though it **is** measured and printed | A capture problem, not a measurement gap. Two cautions: environment mode is **unpaced**, so the figure is a free-running tick rate; and the number worth quoting is **`drawn / elapsed`**. **R25 remains open** |
| Panel refresh | reported | **57.7244 Hz** against 57.726 computed — 0.003% | Third independent confirmation of the timing arithmetic |
| Worst total update | reported | **15,565 µs** — 46.70% of the 30 FPS budget, **89.8% of one panel frame** | Both denominators matter; neither establishes the application frame rate |
| Heap used | **0 bytes** | **0** | No dynamic allocation after init |
| **Heap base and limit** | reported | **NOT SUPPLIED** | **R26 is closed anyway**, from the linker map — the 2,040 B discrepancy is `.heap` counted as static minus 8 B of inter-section padding |
| Core 0 stack high water | **under 8,192 B** | **2,240 B — 27.3%** | +220 B over E01's single-element 2,020. Raising `kMaxDirtyRegions` to 64 projects 2,624 B (32.0%) from a measurement |
| Remaining SRAM reserve | **≥ 16,384 B** | **21,128 B above the reserve** | |

**And after a 30-minute soak, the same block again**, with: all elements still
animating, DMA errors and stall recoveries still 0, skipped phases still 0, heap
still 0, stack high water unchanged, and per-element change counts within 1% of
the arithmetic prediction.

> **Reporting a figure and passing a threshold are different outcomes**, and the
> table above distinguishes them deliberately. Four metrics have thresholds
> because a failure means something specific is wrong. The rest are reported
> because this project does not invent requirements to manufacture a pass.

---

## 4. Proposed gate requirements — visual

With everything running, at native size, at desk distance and from across the
room.

| # | | |
|---|---|---|
| 1 | **Would you be happy glancing at this for a year?** | **The gate's real question.** Everything else is a precondition for being allowed to ask it |
| 1b | **Does each animated element move enough?** | **Per element, not globally.** The E05 review approved the willow and the flowers and rejected the canopy, so this must be asked element by element. `docs/art/M1A_E06_SCOPE.md` |
| 2 | Does the scene feel **alive, inhabited and touched by air** — rather than busy? | The three things the environment set out to do: water, smoke, vegetation |
| 3 | Is there somewhere for the eye to **rest**? | |
| 4 | Does any single element **compete** for attention? | |
| 5 | Is any loop **countable** after five minutes of watching? | |
| 6 | Any stationary scenery change anywhere? | Build-proven for all frames; this checks the read |
| 7 | Flicker, shimmer, tearing? | |
| 8 | **Any recurring stutter at the combined period?** | The nine accepted elements still align every **2.40 s**; all twelve align about once an hour. A stutter you could set a watch by would be the surprise |
| 9 | Background restores exactly — `fbhash` against static Candidate B, before and after the soak | |
| 10 | 30-minute soak completed | |

### One check that has never been done and should be

| | |
|---|---|
| **Frame-by-frame stepping of every production pose** | `e01 pause 0..15`, `e02a pause 0..7`, … for every element, now **106 runtime frames**. **A single wrong pixel in one pose is obvious when two adjacent frames are alternated and nearly invisible at five to eight frames a second.** It has been asked for four times and never reported, and it is the only check that validates each frame individually rather than the ensemble |
| **`e05a/b/c pause 0` against `cand b`** | The cheapest strong check in the project: the resting frame is *proven* byte-identical to the approved background, so if `pause 0` looks different from the still scene, the build-time proof and the panel disagree |

---

## 5. What passing would and would not mean

| Passing establishes | Passing does **not** establish |
|---|---|
| The Candidate B environment is **artistically accepted as a complete scene** | That Candidate B is **the chosen candidate** — the owner's decision, and candidates A and C are preserved and unanimated |
| The animated workload's timing and memory behaviour are **measured**, not projected | That the **ten-character** workload fits. No character animation exists in any build (R25) |
| Nine or thirteen elements run for 30 minutes without error counters moving | **Long-run stability.** One or two 30-minute soaks are a first filter, not evidence of weeks (R10) |
| The environment is ready to be **built on** | That M1-B, M1-C or M1-D may begin — those need the owner's word |

**Explicitly outside this gate:** the artistic candidate selection; character
animation production; ambient wildlife; time of day, weather and seasons;
candidates A and C; M1-B asset architecture; the enclosure.

---

## 6. Proposed sequencing

| | |
|---|---|
| **1. The outstanding telemetry block and the soak** | `M1A_E05_PHYSICAL_VALIDATION.md` §4.10 and §4.11. Satisfies conditions 8 and 11, and closes the canopy's functional check at the same time. **No new build needed** |
| ~~2~~ | ~~E06-A, A1 alone~~ | **SUPERSEDED.** The owner approved **Variation C** - all three regions - and excluded A and B as standalone configurations. Integrated in `v0.2.6` |
| **3. Measure again** | 15.76% → **19.30%**, and `env brief` makes the capture survivable. **The first measurement-against-measurement comparison this project would have** |
| **4. This gate, run once**, on the accepted element set | |
| 5. E06-B…E, if the owner approves the scope | **After** this gate, not before — they need a shared commit loop that does not exist, `docs/architecture/MOVING_OBJECTS.md` §1 |

> **Step 1 no longer needs a separate session.** Earlier revisions of this gate
> proposed a telemetry run on the nine-element build before E05 existed; E05 now
> exists, its procedure asks for the same block, and doing it once on the
> twelve-element build is strictly more informative. **Nothing is lost by the
> earlier session not having happened** — but nothing is gained by delaying this
> one either, and it remains the only condition no coding session can satisfy.

---

## 7. Status

| | |
|---|---|
| This gate | **PROPOSED.** Not in force, not met, not a requirement until the owner says so |
| The nine-element environment | **PHYSICALLY ACCEPTED** |
| **E05 vegetation** | **INTEGRATED AND PACKAGED**, `v0.2.5-m1a-e05`; physical validation **PENDING** |
| **Movement intensity, every element** | **ACCEPTED.** Overall vitality **satisfied** |
| The E05-B canopy | **RETIRED and superseded by E06-A** |
| **E06-A** | **PHYSICALLY ACCEPTED**, all sixteen checks |
| **Fixed-scenery artistic production** | **CONCLUDED** — `M1A_ENVIRONMENT_ACCEPTANCE.md` |
| **What remains for this gate** | **The quantitative block alone.** One `env brief` capture on the accepted build, now that the format is proven |
| E06-B butterflies | **EXPLORATORY, not authorised** |
| Quantitative telemetry | **NOT SUPPLIED** — `M1A_OUTSTANDING_VALIDATION.md` |
| The artistic selection | **THE OWNER'S, and not part of this gate** |
| M1-B, M1-C, M1-D | **NOT STARTED** |
