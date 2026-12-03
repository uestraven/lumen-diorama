# E03 Complete Water System — Physical Acceptance Record

**The owner has completed the physical review of all eight environmental
animations on the RP2350 and accepted the complete water system artistically.**

| | |
|---|---|
| Artifact | `lumen-m0.uf2`, 3,394,560 B |
| SHA-256 | `baf6f3dee06dc2e62096b6fda3f4b833eeb0b08397f2ec2d58994e528d479d4d` |
| Built from | `a3d52ddaca5fc45606cb0e2b3f469cfcbaa28394` |
| Procedure | `docs/milestones/M1A_E03_PHYSICAL_VALIDATION.md` |
| **Physical artistic acceptance** | **GIVEN** |

---

## 1. The ten owner-reported checks, all passed

| # | Check | Owner's result |
|---|---|---|
| 1 | Directional currents | **Appear natural** |
| 2 | Bridge channel | **Looks convincing** |
| 3 | Pool reflections | **Complement the scene** |
| 4 | Previously approved animations (E01, E02-A, E02-B) | **Remain satisfactory** |
| 5 | **Recurring stutter every 2.4 seconds** | **NOT OBSERVED** |
| 6 | Stationary scenery flicker | **None** |
| 7 | Shimmering or tearing | **None** |
| 8 | Overall environment | **Feels peaceful** |
| 9 | **Background restoration checksum** | **MATCHES** |
| 10 | **Thirty-minute soak** | **Completed successfully** |

**Eight independently timed environmental animations run on real hardware,
look natural and peaceful, leave the approved scenery untouched, and restore the
background exactly.** That is what this milestone existed to establish.

### The 2.4-second prediction, and what the result means

The build was handed over with a specific prediction, and it is the most
interesting thing the owner's review settled:

> Every approved phase duration divides 2,400 ms, so all eight elements cross a
> phase boundary together about every 2.4 seconds, redrawing 28,391 px — 12.32%
> of the panel — in a single update. Measured 27 times in 67.2 s of simulation.

| | |
|---|---|
| The alignment | **Still happens.** It is arithmetic, and the owner's review does not change it |
| **Whether it is perceptible** | **The owner looked for it specifically and did not see it** |

**So the alignment is real and its consequence is not visible.** That is the
distinction worth preserving: the arithmetic stands, the artefact does not
appear, and the architecture absorbed a regular 12.32% redraw without producing
anything the owner could see.

**It also means no scheduling work is justified.** Per the owner's decision, no
generalised environmental scheduling budget is introduced — there is now
evidence that one is not needed, rather than merely an absence of evidence that
one is.

---

## 2. What is observation and what is telemetry

**The owner's ten checks are visual observations and a checksum comparison.
Quantitative post-soak telemetry has not been supplied.**

| Supplied | Not supplied |
|---|---|
| Ten visual and functional observations | **Application update rate** |
| Background restoration **checksum matches** | Per-element phase change counts |
| Soak **completed successfully** | **Skipped-phase counts** |
| | Simultaneous-change counts, `most in one update` |
| | Measured worst dirty area |
| | Composition, framebuffer-write and total update durations |
| | Beam-wait durations |
| | **DMA error and stall-recovery counts** |
| | Heap base, limit and utilisation |
| | **Stack high-water lower bound** |
| | Remaining SRAM reserve, as measured on the board |

> **"Soak completed successfully" and "no DMA errors" are different claims**, and
> only the first was made. The soak's *outcome* is accepted; its *numbers* are
> not recorded, so nothing in this project may cite a post-E03 DMA-error count,
> stack high-water figure or application rate. Those remain **unavailable**.

**Two of the unsupplied figures matter more than the rest:**

| | Why |
|---|---|
| **Skipped phases** | The one symptom of the renderer falling behind that an observer cannot see — the average rate stays correct while poses are dropped. With eight elements and a regular 12.32% redraw, this is where strain would appear first |
| **Worst framebuffer-write duration** | The number the staged architecture exists to keep inside the 986 µs blanking interval. Still unmeasured for the eight-element workload |

Both are recoverable in one short session with the same firmware: `env status`,
`visual status` and `memory` after a few minutes of running.

---

## 3. Decisions recorded

| | |
|---|---|
| **Default timings retained**, including the 200 ms directional current phase | Owner's decision |
| The **280 ms diagnostic alternative** | **Retained** as a diagnostic, not promoted |
| A generalised environmental scheduling budget | **NOT introduced.** No evidence of need |
| **All 74 approved environmental frames** | **Preserved byte-identically** |
| Pool reflections | **Production**, enabled by `env on` |

---

## 4. Status

| | |
|---|---|
| E01 waterwheel | **Accepted** 2026-12-03 |
| E02-A, E02-B | **Accepted** as part of this review (check 4) |
| **E03, all five elements** | **ACCEPTED** |
| **The complete eight-element water system** | **PHYSICALLY ACCEPTED** |
| Post-soak quantitative telemetry | **NOT SUPPLIED** — `M1A_OUTSTANDING_VALIDATION.md` |
| **E04 chimney smoke** | **Technical preparation AUTHORISED** — `docs/art/M1A_E04_CONTRACT.md` |
| E05 vegetation, wildlife, further character animation, M1-B | **NOT STARTED** |
| All three artistic candidates | **PRESERVED** |
| Candidate B | **Preliminary** preference, **not** the final selection |
