# Proposed Gate — Complete Candidate B Environmental Acceptance

**PROPOSED, not in force. The owner's to approve, amend or reject.**

**Updated 2026-12-04**, after E05 vegetation was integrated and packaged.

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
| 1 | E01, E02-A, E02-B, E03-A1/A2/A3, E03-B, E03-C, E04 physically accepted | **MET** — 2026-12-03 and 2026-12-04 |
| 2 | E05 artwork approved by the owner and integrated | **MET** — approved for integration 2026-12-04, integrated in `v0.2.5-m1a-e05` |
| 3 | Every approved production frame byte-identical to its approved delivery | **MET** — **123** source frames (82 earlier, byte-identical, plus 41 new) |
| 4 | All rectangle pairs disjoint, asserted at compile time | **MET** — **66 pairs**, twelve elements |
| 5 | Frame-0 rest identity proven for every vegetation element | **MET** — 3/3, and the final logical phase too, over the whole rectangle |
| 6 | Host tests, sanitizers, zero firmware warnings, importer self-test, hygiene | **MET** on every build |
| 7 | 16 KiB SRAM reserve preserved, measured in the build report | **MET** — 35,472 B free |
| 8 | **One telemetry session completed on hardware** | **NOT MET.** §3 |
| 9 | **E05 physically validated** | **NOT MET** — `M1A_E05_PHYSICAL_VALIDATION.md` |
| 10 | **Movement intensity artistically accepted** | **NOT MET.** The owner's own assessment is that E05 is "on the subtler side"; recorded as an open refinement direction, `docs/art/M1A_ENVIRONMENTAL_VITALITY.md` |

> **Condition 8 is the one that has slipped six times**, and it is the only
> condition that cannot be satisfied by a coding session. It needs three
> commands and three minutes on the board.
>
> **Condition 10 is new, and it is the reason this gate is not simply "E05
> passed".** A clean telemetry block and a stable 30-minute soak would say
> nothing about whether the vegetation moves enough. The two must be answered
> separately, and the E05 procedure asks them that way.

---

## 3. Proposed gate requirements — quantitative

**All of these come from one session:** `env on`, `env defaults`, `env reset`,
wait three minutes, then `env status`, `visual status`, `memory`.

| Metric | Proposed requirement | Why that threshold |
|---|---|---|
| **Skipped phases, every element** | **0** | A skipped pose is the one symptom of the renderer falling behind that no observer can see. Non-zero is a finding, not a tolerance. **Counts displayed poses, not logical phases** — and the first advance after an element is switched on no longer charges the clock's distance as skips, a defect fixed in `v0.2.5` |
| **Avoided redraws, each vegetation element** | **non-zero** | The only direct evidence that resting costs nothing on real hardware. Zero would mean the sequence mechanism is not doing what the arithmetic says |
| **Worst framebuffer write** | **inside 986 µs** | The blanking interval. This is the number the staged architecture exists to protect; last measured at 668 µs on a build with no animation |
| **`worst write fits in blanking`** | **yes** | |
| **DMA errors** | **0** | |
| **Stall recoveries** | **0** | |
| Worst dirty area | **matches the compile-time constant** | If the measured figure exceeds `worst_dirty_px()`, dirty-region merging or overflow is widening regions and every other measurement is suspect |
| `most in one update` | up to **12** | Confirms the alignment arithmetic on hardware. All twelve coinciding is **rare** — simulated once per hour — so a three-minute window may legitimately never see it |
| `combined pattern` | **951,720,000 ms** | Computed from the twelve loops, not written down |
| Application update rate | **reported** — no threshold | The provisional 30 FPS target is a target. R25 |
| Heap used | **0 bytes** | No dynamic allocation after init |
| **Heap base and limit** | **reported** | Closes R26's two unexplained discrepancies, 116 B and 8 B |
| Core 0 stack high water | **under 8,192 B**, and reported | `kMaxDirtyRegions` 40 lives on the stack |
| Remaining SRAM reserve | **≥ 16,384 B**, measured | |
| Combined pattern | matches the computed LCM | |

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
| 1b | **Does the vegetation move enough?** | A separate question from 1, and the one the owner has already flagged. `docs/art/M1A_ENVIRONMENTAL_VITALITY.md` |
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
| **1. E05 physical validation, with the telemetry block** | `M1A_E05_PHYSICAL_VALIDATION.md` §4.10. **This single session satisfies both condition 8 and condition 9** — the procedure was written so the telemetry the register has waited for comes free with the vegetation review |
| 2. The owner's answer on **movement intensity** | §5b of that procedure. Condition 10 |
| 3. If intensity is accepted: **this gate, run once** | On the twelve-element build |
| 4. If not: a stronger-sway iteration, then back to step 1 | `M1A_ENVIRONMENTAL_VITALITY.md` §3a. The two cheapest interventions need **no renderer change at all** |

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
| **E05 movement intensity** | **OPEN.** The owner's own assessment, recorded as a refinement direction |
| Quantitative telemetry | **NOT SUPPLIED** — `M1A_OUTSTANDING_VALIDATION.md` |
| The artistic selection | **THE OWNER'S, and not part of this gate** |
| M1-B, M1-C, M1-D | **NOT STARTED** |
