# E06-A Passing Breeze — Physical Acceptance Record

**The owner has completed physical validation of the fourteen-element Candidate B
environment and accepted Variation C artistically.**

| | |
|---|---|
| Artifact | `lumen-m0.uf2`, 3,993,600 B |
| SHA-256 | `3c2c6527529e78917d0f40e1b9b01c7692b7e9d17a1fd60f4557a072401316a1` |
| Built from | `0bf7da4c4cb975a45358d970208ef983cfa8d0c7` |
| Release | `v0.2.6-m1a-e06a` |
| Procedure | `docs/milestones/M1A_E06A_PHYSICAL_VALIDATION.md` |
| **Physical artistic acceptance** | **GIVEN — Variation C** |
| **Owner-reported background restoration** | **CHECKSUM MATCHES** |
| **Owner-reported 30-minute soak** | **COMPLETED SUCCESSFULLY** |
| **Owner-reported compact report** | **`END` MARKER PRESENT** |

---

## 1. The sixteen checks, all passed

| # | Check | Owner's result |
|---|---|---|
| 1 | **Main canopy movement (A1)** | **Clearly visible** |
| 2 | **Outer foliage movement (A2)** | **Clearly visible** |
| 3 | **Lower foliage movement (A3)** | **Clearly visible** |
| 4 | **Movement reads as one passing breeze** | **Confirmed** |
| 5 | **Overall canopy movement intensity** | **Appropriate** |
| 6 | Tree trunk and major branches | **Remain stationary** |
| 7 | Unnatural stretching or wobbling | **None** |
| 8 | Return to the resting position | **Natural** |
| 9 | Willow and flower animations | **Remain satisfactory** |
| 10 | Water and smoke animations | **Remain satisfactory** |
| 11 | **Recurring stutter** | **None** |
| 12 | Stationary scenery flicker | **None** |
| 13 | Shimmering or tearing | **None** |
| 14 | **Compact telemetry `END` marker** | **PRESENT** |
| 15 | **Background restoration checksum** | **MATCHES** |
| 16 | **Thirty-minute soak** | **Completed successfully** |

**Owner artistic assessment:** canopy intensity **appropriate**; overall
vitality **satisfied**.

---

## 2. The canopy perceptibility concern is CLOSED

This was the one open artistic defect in the project, and it is settled.

| | Moving footprint | Max displacement | Owner's verdict |
|---|---|---|---|
| E05-B canopy, **retired** | **195 px** | 1.95 px | **too subtle** |
| E05-C flowers | 404 px | 2.05 px | appropriate |
| E05-A willow | 875 px | 2.65 px | appropriate |
| **E06-A, three regions** | **2,363 px** | 2.6–2.9 px | **clearly visible, appropriate** |

> **Footprint was the discriminator, and the measured prediction held.** The E05
> review bracketed the visibility threshold between 195 px (failed) and 404 px
> (passed); the contract set a design target of **600 px per region** on that
> basis. A1 delivered 1,088, A2 748 and A3 527 — and **all three were reported
> clearly visible, including A3 at 527**, which was below target and had the
> least favourable backdrop.
>
> **A3 is the useful data point.** It was flagged twice before the artwork
> existed: below the 600 px target, and set against hazy hillside rather than
> open sky, so the same displacement should read less strongly. It reads anyway.
> **So 527 px against a poor backdrop is sufficient**, which narrows the
> threshold further than the E05 review could.

| | |
|---|---|
| **Risk R43** | **CLOSED.** "Vegetation sway amplitude cannot be judged before hardware" — it has now been judged twice, and the second iteration passed on the measure the first identified |
| The perceptibility criterion | **Validated as a design tool**, not merely as an explanation after the fact |

### Check 4 settles the passing breeze

The coordinated gust was the one thing in E06-A that could have failed for a
reason unrelated to footprint:

| | |
|---|---|
| **It reads as one breeze** | Three independently committed rectangles on one shared 6,000 ms cycle, offset 500 ms apart, read as a single gust crossing the tree |
| **Despite uneven departure spacing** | The offsets are exactly 500 ms apart but the visible departures are **700 ms then 300 ms**, because A1's sequence carries one extra leading rest step. **That asymmetry was not perceptible as a defect** |
| What that licenses | **Ordered phase offsets are a sufficient mechanism for coordinated motion.** No new mechanism is needed for a travelling effect — which bears directly on the E06-B flight-path question |

### Check 14 settles R47

| | |
|---|---|
| **The `END` marker was present** | The compact report was captured whole |
| **Risk R47** | **CLOSED, and now proven by a capture** rather than only implemented. The format survived a real session |

---

## 3. No quantitative telemetry is inferred

**The owner's sixteen results are visual observations, one checksum comparison,
one soak outcome and one structural confirmation that the compact report
completed.**

| Supplied | Not supplied |
|---|---|
| Sixteen observations | **Any numeric figure from the `env brief` block** |
| Background restoration **checksum matches** | Application tick and drawn rates |
| Soak **completed successfully** | Forced against natural draw counts |
| Compact report **`END` present** | `max_natural_dirty_px`, the figure the performance analysis wants |
| | **Per-band and per-region framebuffer-write durations** — R46's new measurements |
| | Beam-wait totals and the per-band worst |
| | DMA errors and stall recoveries at fourteen elements |
| | Per-element changes, skipped poses and avoided redraws |
| | Heap, stack high-water and the measured reserve |
| | **Any post-soak figure** |

> **"The `END` marker was present" is not the same as "the figures were
> supplied".** It establishes that the report format works — which is R47's
> whole claim — and nothing about what the report said. **No post-soak
> quantitative measurement may be cited from this review.**

**CORRECTED 2026-12-04 by the owner.** This paragraph read: *the E05 session
remains the project's only quantitative hardware record, and every
fourteen-element performance figure is still a calculation.* **That was wrong.**
A **partial** fourteen-element capture had been supplied and is archived as
`M1A_E06A_TELEMETRY.md`: worst update **18,709 µs**, runtime static
**487,040 B**, free heap **37,248 B**, heap used **0**, stack **2,240 B**
(lower bound), stall recoveries **0**, breeze coordination **OK**.

The accurate statement is that **two** quantitative hardware records exist — a
complete twelve-element session and a partial fourteen-element one — and that
the fourteen-element figures which remain calculations are the specific ones
that partial record does not contain: the worst dirty area, the forced/natural
attribution, regions and bands, compose duration, the three framebuffer-write
durations, the beam waits, the **DMA error count** (stall recoveries were
reported; DMA errors were not), the skipped poses, and the elapsed interval.

**Neither record amounts to complete quantitative acceptance**, which is what
the paragraph above was reaching for and overstated.

---

## 4. What this review closes, and what it carries forward

### Closed

| | |
|---|---|
| **E06-A, all sixteen checks** | Including the soak, the restoration checksum and the compact-report capture |
| **The canopy perceptibility concern** | §2 |
| **R43** — sway amplitude unjudgeable before hardware | Judged, twice |
| **R47** — serial reports too long to capture | `END` marker seen in a real session |
| E05 §4.2, the canopy's visual check | Superseded: that element is retired, and its replacement is accepted |
| E05 §4.11 soak, **as an outcome** | A 30-minute soak has now completed on the **fourteen**-element build |

### Carried forward, NOT marked passed

| | |
|---|---|
| **R25** — the application update rate | No paced workload measured. `env brief` separates `ticks` from `drawn` and labels both `UNPACED notfps` |
| **Every quantitative figure at fourteen elements** | §3 |
| **R46's new measurements** | Implemented and never read back |
| **Forced / natural redraw attribution** | Implemented and never read back, so the worst-case dirty area at fourteen elements is still unattributed |
| Frame-by-frame stepping of all 129 runtime poses | Asked for five times, never reported |
| E01 slow/fast comparison; E03 200/280 ms comparison | Never reported |
| Per-element skipped poses for E01–E04 | Never reported |
| **R10** — long-run stability beyond 30 minutes | Three soaks now, each a first filter |
| R19 — the M0-F shimmer mechanism | Never instrumentally established |

---

## 5. Decisions recorded

| | |
|---|---|
| **Variation C** | **PHYSICALLY ACCEPTED.** Artwork and timing locked |
| Variations A and B | **Excluded as standalone configurations**; metadata and previews preserved |
| The E05-B canopy | **RETIRED**, not linked, source preserved |
| **Coordinated canopy offsets** | **500 / 0 / 1,000 ms, preserved exactly** |
| Willow, flowers, water, smoke, background | **Byte-identical** |
| The combined pattern at 2.57 hours | **Accepted.** Timing was not changed to optimise it |
| A generalised rendering scheduler | **NOT introduced** |
| Additional fixed-scenery variations | **NOT to be commissioned without new owner authorisation** |

---

## 6. Status

| | |
|---|---|
| E01–E04 | **Accepted** 2026-12-03 / 04 |
| E05-A willow, E05-C flowers | **Accepted** |
| E05-B canopy | **Retired and superseded** |
| **E06-A Variation C** | **ACCEPTED** |
| **The fourteen-element fixed environment** | **ARTISTICALLY ACCEPTED ON HARDWARE** — `M1A_ENVIRONMENT_ACCEPTANCE.md` |
| Quantitative engineering requirements | **OUTSTANDING** — `M1A_OUTSTANDING_VALIDATION.md` |
| **E06-B butterflies** | **FEASIBILITY PREPARED, not commissioned** — `docs/art/M1A_E06B_CONTRACT.md` |
| Birds, aquatic life, falling leaves, weather, character production, candidates A and C, M1-B | **NOT STARTED** |
| **Candidate B** | **NOT the final resolution-strategy selection** |
