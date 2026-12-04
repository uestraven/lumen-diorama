# E04 Continuous Chimney Smoke — Physical Acceptance Record

**The owner has completed the physical review of all nine environmental
animations on the RP2350 and accepted the continuous chimney smoke
artistically.**

| | |
|---|---|
| Artifact | `lumen-m0.uf2`, **3,466,240 B** |
| SHA-256 | `17705c1083e5d95eb13e288fdb6b4f91e68da07cf387a4cecfbb77b5a57163f6` |
| Built from | `c070c2e98bc37763ea5e0cfcd3db894e4fcf6302` |
| Release tag | `v0.2.4-m1a-e04` |
| Procedure | `docs/milestones/M1A_E04_PHYSICAL_VALIDATION.md` |
| **Physical artistic acceptance** | **GIVEN** |
| **Owner-reported background restoration** | **CHECKSUM MATCHES** |
| **Owner-reported 30-minute soak** | **COMPLETED SUCCESSFULLY** |

---

## 1. The twelve owner-reported checks, all passed

| # | Check | Owner's result |
|---|---|---|
| 1 | **Visibility at native resolution** | **Sufficiently visible** |
| 2 | **Emergence from the chimney vents** | **Natural** |
| 3 | Upward movement | **Appears natural** |
| 4 | Dissipation | **Convincing** |
| 5 | Animation loop transition | **Not distracting** |
| 6 | Smoke against the overall environment | **Complements it** |
| 7 | All eight water animations | **Remain satisfactory** |
| 8 | **Recurring stutter every 2.4 seconds** | **NOT OBSERVED** |
| 9 | Stationary scenery flicker | **None** |
| 10 | Shimmering or tearing | **None** |
| 11 | **Background restoration checksum** | **MATCHES** |
| 12 | **Thirty-minute soak** | **Completed successfully** |

**Nine independently timed environmental animations run on real hardware, the
mill reads as inhabited, the approved scenery is untouched and the background
restores exactly.** That is what this milestone existed to establish.

### Three of those checks settled open questions

| | |
|---|---|
| **Check 1 settles the 525-pixel question** | The smoke changes **525 px — 0.23% of the panel**. Whether that reads as atmosphere or as nothing was the one thing no measurement could decide. **It reads.** The background-matched encoding, which converts the faintest edges to the same RGB565 value as the sky, did not make the plume too faint to register |
| **Check 2 settles the capped chimney** | The chimney is **capped**: there is no flue mouth, and the contract called artwork showing smoke appearing above a solid cap "the first thing the eye will reject". The owner reports emergence from the vents is natural, so the emission point at `[326, 60]` is right |
| **Check 8 settles the nine-element alignment** | §2 below |

### The 2.4-second alignment at nine elements

The build was handed over with one specific prediction, and check 8 is its
answer:

> E04's 200 ms phase divides 2,400 ms like every other approved duration, so all
> **nine** elements cross a phase boundary together about every 2.4 seconds,
> redrawing **30,449 px — 13.22% of the panel** — in a single update. E04 added
> 0.90 points to a worst case the owner had already looked for at eight
> elements and not seen.

| | |
|---|---|
| The alignment | **Still happens.** It is arithmetic, and no review changes it |
| **Whether it is perceptible at nine elements** | **The owner looked for it specifically and did not see it** |

**So the alignment is real and its consequence is still not visible**, now at
13.22% rather than 12.32%. The arithmetic stands; the artefact does not appear.

**No scheduling work is justified**, and none is introduced. That remains an
evidenced conclusion at nine elements, not an absence of evidence.

---

## 2. What is observation and what is telemetry

**The owner's twelve checks are visual observations, one checksum comparison and
one soak outcome. Quantitative telemetry has not been supplied.**

| Supplied | Not supplied |
|---|---|
| Twelve visual and functional observations | **Application update rate** |
| Background restoration **checksum matches** | Per-element phase change counts |
| Soak **completed successfully** | **Skipped-phase counts** |
| | Simultaneous-change counts, `most in one update` |
| | Measured worst dirty area |
| | Composition, framebuffer-write and total update durations |
| | Beam-wait durations |
| | **DMA error and stall-recovery counts** |
| | **Heap base and limit** — printed by this firmware, never reported back (R26) |
| | **Stack high-water lower bound** |
| | Remaining SRAM reserve, as measured on the board |

> **"The soak completed successfully" and "there were no DMA errors" are
> different claims, and only the first was made.** The soak's *outcome* is
> accepted; its *numbers* are not recorded. Nothing in this project may cite a
> post-E04 DMA-error count, skipped-phase count, framebuffer-write duration,
> stack high-water figure or application rate. They remain **unavailable**.

**Nothing in this record infers a quantitative figure from a visual result.** In
particular, "no recurring stutter" is not a measurement of the worst
framebuffer-write duration, and "soak completed" is not a measurement of
stability margin.

---

## 3. What this review does and does not close

Applying the register's rule — *evidence supplied, or not supplied; nothing is
marked passed because a later review went well* — the nine-element build
exercises some outstanding checks and not others.

| Outstanding check | Closed by this review? |
|---|---|
| E04 §4.1 smoke independently, three minutes | **YES** — checks 1–6 |
| E04 §4.3 rise rate and gradual dissipation | **YES** — checks 3 and 4 |
| E04 §4.5 seamless loop | **YES** — check 5 |
| E04 §4.6 all nine together | **YES** — checks 6 and 7 |
| E04 §4.7 stationary scenery preservation | **YES** — check 9, and build-proven at import |
| E04 §4.8 flicker, shimmer, tearing, 2.4 s stutter | **YES** — checks 8–10 |
| E04 §4.11 exact background restoration | **YES** — check 11 |
| E04 §4.10 soak, *outcome* | **YES** — check 12 |
| E01 §4.6 axle and stonework, two frames alternated | **PARTLY.** Check 9 covers flicker with nine elements running; the alternation test is more sensitive and was not reported |
| **E04 §4.2 cap occlusion, frame-stepped** | **NO.** "Emergence is natural" is an observation of the running animation. Whether the cap occludes smoke passing *behind* it was not separately reported — though every frame is build-proven byte-identical to the background outside the mask, so the cap's **geometry** is not in question, only its read |
| **E04 §4.4 visibility from across the room** | **PARTLY.** "Sufficiently visible at native resolution" is reported; the across-the-room distance was not called out separately |
| **E04 §4.9 / §4.10 telemetry blocks** | **NO.** §2 |
| **E01 §4.1 sixteen phases stepped individually** | **NO** |
| **E01 §4.3 slow / fast speed comparison** | **NO** |
| **E03 §4.6 200 ms versus 280 ms comparison** | **NO** |
| **E03 §4.8 fixed-phase stepping of every frame** | **NO.** Now 82 frames, not 74 |

---

## 4. Decisions recorded

| | |
|---|---|
| **Continuous smoke retained at 200 ms per phase** | Owner's decision. Eight frames, a 1,600 ms loop |
| **The combined environmental pattern stays at 4,800 ms** | 1,600 divides 4,800. The contract's 220 ms recommendation, which would have stretched it to 52.8 s, was **declined** — approved timings are not changed merely to extend a mathematical repetition period |
| **All 82 approved production animation frames** | **Preserved byte-identically** |
| The **intermittent smoke variant** | **NOT integrated.** Artwork, review evidence and the 57-frame phase bank preserved in `assets/e04_smoke/` |
| Runtime alpha blending, particle engine, dynamic sprites, extra framebuffers, palette quantisation, resident artwork SRAM | **None introduced** |
| Time-of-day smoke scheduling | **NOT implemented.** Direction recorded in `docs/architecture/M4_SMOKE_ACTIVATION.md` |
| RTC dependency in the smoke path | **None, and none permitted** |
| A generalised rendering scheduler | **NOT introduced.** No measured evidence of need |

---

## 5. Status

| | |
|---|---|
| E01 waterwheel | **Accepted** 2026-12-03 |
| E02-A tailrace, E02-B wake | **Accepted** as part of the E03 review |
| E03, all five elements | **Accepted** 2026-12-03 |
| **E04 continuous chimney smoke** | **ACCEPTED 2026-12-04** |
| **The complete nine-element environment** | **PHYSICALLY ACCEPTED** |
| Quantitative telemetry, every milestone | **NOT SUPPLIED** — `M1A_OUTSTANDING_VALIDATION.md` |
| **E05 vegetation movement** | **Technical preparation AUTHORISED** — `docs/art/M1A_E05_CONTRACT.md` |
| Ambient wildlife, further character animation, candidates A and C production, M1-B | **NOT STARTED** |
| All three artistic candidates | **PRESERVED** |
| Candidate B | **Preliminary** preference, **not** the final selection |

**E05 is the final planned environmental animation milestone for Candidate B.**
The proposed gate for the complete environment is
`docs/milestones/M1A_ENVIRONMENT_ACCEPTANCE_GATE.md`.
