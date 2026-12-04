# Fixed-Scenery Environment — Artistic Acceptance Record

**The fourteen-element Candidate B environment is artistically accepted on
physical hardware, 2026-12-04.**

> **This is an ARTISTIC acceptance. It is not an engineering sign-off, and it is
> not a candidate selection.** §4 states what remains open, and §5 states what
> this record does not mean.

| | |
|---|---|
| Accepted on | `v0.2.6-m1a-e06a`, SHA-256 `3c2c6527529e78917d0f40e1b9b01c7692b7e9d17a1fd60f4557a072401316a1` |
| Owner's assessment | Canopy intensity **appropriate**; **overall vitality satisfied** |
| **Fixed-scenery artistic production** | **CONCLUDED.** No further variations without new authorisation |

---

## 1. What is accepted

| | Element | Rect | Runtime frames | Period | Cycle | Accepted |
|---|---|---|---|---|---|---|
| E01 | waterwheel | `[78,188,82,81]` | 16 | 150 ms | 2,400 ms | 2026-12-03 |
| E02-A | tailrace | `[86,269,61,51]` | 8 | 120 ms | 960 ms | 2026-12-03 |
| E02-B | downstream wake | `[104,320,85,16]` | 10 | 160 ms | 1,600 ms | 2026-12-03 |
| E03-A1 | approach current | `[45,302,41,28]` | 8 | 200 ms | 1,600 ms | 2026-12-03 |
| E03-A2 | middle current | `[64,338,114,28]` | 8 | 200 ms | 1,600 ms | 2026-12-03 |
| E03-A3 | lower outflow | `[348,437,131,42]` | 8 | 200 ms | 1,600 ms | 2026-12-03 |
| E03-B | bridge channel | `[291,380,100,55]` | 8 | 300 ms | 2,400 ms | 2026-12-03 |
| E03-C | pool reflections | `[83,368,88,22]` | 8 | 600 ms | 4,800 ms | 2026-12-03 |
| E04 | chimney smoke | `[318,15,42,49]` | 8 | 200 ms | 1,600 ms | 2026-12-04 |
| E05-A | willow fronds | `[405,83,43,73]` | 9 | 200 ms | 5,000 ms | 2026-12-04 |
| E05-C | flowers | `[144,432,40,35]` | 9 | 220 ms | 6,160 ms | 2026-12-04 |
| **E06-A1** | **main foliage** | `[126,26,92,48]` | 9 | 200 ms | 6,000 ms | **2026-12-04** |
| **E06-A2** | **outer foliage** | `[218,0,60,32]` | 10 | 200 ms | 6,000 ms | **2026-12-04** |
| **E06-A3** | **lower foliage** | `[86,74,54,58]` | 10 | 200 ms | 6,000 ms | **2026-12-04** |

| | |
|---|---|
| **Active source frames** | **157** |
| **Active runtime frames** | **129** |
| **Animation payload** | **861,128 B** in the blob; **861,126 B** unpadded |
| **Worst unmerged dirty area** | **44,456 px — 19.30%** of the panel |
| **Rectangle pairs, all disjoint** | **91**, asserted at compile time |
| Combined phase pattern | **9,240,000 ms — 2.57 hours** |
| Flash | **11.85%** of 16 MB |
| **Resident artwork SRAM** | **0** — everything read from flash in place |

### Preserved, and to remain so

| | |
|---|---|
| **The original approved background** | `assets/m1a_review/assets/candidate_b/background.png`, SHA-256 `3ec4cc3ad187f227c6a9bcf515cfe7995ee6155c92bc05b91fcc6c577f9709c1` |
| **All 157 active source frames** | |
| **All 129 runtime frames** | |
| **Approved animation timings** | Every `period_ms` and `rest_hold_ms` above |
| **Coordinated canopy offsets** | **500 / 0 / 1,000 ms** — A3 leads A1 by 500 ms, A1 leads A2 by 500 ms |
| **All historical source assets** | The retired E05-B canopy; all four E06-A delivered manifests (baseline, A, B, C); the non-integrated intermittent smoke variant and its 57-frame bank; every art-agent delivery's per-file checksums |

---

## 2. How it was reached

Six commissions, each physically validated before the next began.

| | Owner's verdict | What it established |
|---|---|---|
| **E01** waterwheel | *"it looks very good"* | Opaque RGB565 tiles work; a mask-restricted overlay is unnecessary where the background behind is fixed |
| **E02** millrace and wake | satisfactory | Independent clocks; three disjoint rectangles |
| **E03** complete water system | ten checks passed | Eight elements; **the 2.4-second alignment is real and not visible** |
| **E04** chimney smoke | twelve checks passed | **525 changed pixels — 0.23% of the panel — read as atmosphere.** Offline compositing of binary alpha is exact |
| **E05** vegetation | nine passed, two unconfirmed, **canopy rejected** | Rest costs nothing (**1,699 avoided redraws against 1,703 predicted**). And **footprint, not displacement, is what makes vegetation read** |
| **E06-A** passing breeze | **sixteen checks passed** | **2,363 moving px reads clearly**, a travelling gust works from ordered offsets alone, and **527 px against a poor backdrop is still enough** |

### The three findings worth carrying forward

| | |
|---|---|
| **Footprint beats displacement** | 195 px at 1.95 px failed; 404 px at 2.05 px passed. The design target of 600 px per region was derived from that, and every E06-A region cleared it or came close and still read |
| **Rest must cost nothing, and it does** | Expressing a resting hold as repeated atlas frames would have redrawn 2.50–4.01× as often for no visible change — and the canopy's 3,100 ms hold at a 220 ms phase was not expressible that way at all |
| **Coordinated motion needs only ordered offsets** | Three independently committed rectangles on one cycle read as **one gust**. No new mechanism, and directly relevant to any future travelling effect |

---

## 3. Artistic acceptance, stated precisely

| | |
|---|---|
| **Accepted** | The fourteen elements above, as artwork and as motion, on the panel, at native resolution, by the owner |
| **Accepted** | That the scene reads as alive, inhabited and touched by air, and remains peaceful |
| **Accepted** | That nothing in the approved stationary scenery visibly changes |
| **Concluded** | **Fixed-scenery artistic production.** Further variations need new owner authorisation |

---

## 4. Quantitative engineering requirements — STILL OUTSTANDING

**Artistic acceptance is not an engineering sign-off, and this section is why
the two are recorded separately.**

| | |
|---|---|
| **Quantitative hardware records — TWO** | `M1A_E05_TELEMETRY.md` — **twelve** elements, 733 s, **complete**. And `M1A_E06A_TELEMETRY.md` — **fourteen** elements, **partial**, supplied as an owner correction 2026-12-04 |
| **Fourteen-element measurements** | **PARTIAL, corrected 2026-12-04.** This row previously read **NONE**, which was wrong. Supplied: worst update **18,709 µs**, runtime static **487,040 B**, free heap **37,248 B**, heap used **0**, stack **2,240 B** (lower bound), stall recoveries **0**, breeze **OK**. **Still from the build rather than the board:** the worst dirty area, regions, bands, compose duration, the three write durations, the beam waits, the **DMA error count**, the skipped poses and the session's elapsed interval |
| **R25**, the application update rate | **OPEN.** No paced workload measured; `env brief` reports `ticks` and `drawn` separately and labels both `UNPACED notfps` |
| **R46's new measurements** | Per-band and per-region framebuffer write, and the beam-wait split: **implemented, never read back** |
| **Forced / natural redraw attribution** | **Implemented, never read back.** So the worst-case dirty area at fourteen elements remains **unattributed** — `env on` alone produces the same figure a natural alignment would |
| Per-element changes, skipped poses, avoided redraws at fourteen | **Not supplied** |
| Frame-by-frame stepping of all 129 runtime poses | **Asked for five times, never reported** |
| E01 slow/fast and E03 200/280 ms comparisons | **Never reported** |
| **R10**, long-run stability | **OPEN.** Three successful 30-minute soaks; none is evidence of weeks |
| **R19**, the M0-F shimmer mechanism | **OPEN.** Never instrumentally established |
| **R38**, dirty-region capacity | **REOPENED** for the moving-object workload: 58 rectangles before merging against a limit of 40 |
| **R45**, the shared commit loop | **OPEN.** Required before the first moving object — `docs/architecture/MOVING_OBJECTS.md` |

> **One `env brief` capture would close most of this**, and the format is now
> proven to survive a session. `M1A_OUTSTANDING_VALIDATION.md` is the register.

---

## 5. What this record does NOT mean

| | |
|---|---|
| **It is not a candidate selection** | **Candidate B remains the owner's preliminary artistic preference, not the final resolution-strategy winner.** Candidates A and C are retained and unanimated |
| It is not an engineering acceptance | §4 |
| It does not close M1-A | The outstanding register does that |
| It does not authorise further scenery work | Fixed-scenery production is **concluded**, not open |
| It says nothing about wildlife | E06-B is a feasibility assessment, not an approved scope |
| It says nothing about inhabitants | No character animation exists in any build |

---

## 6. Status

| | |
|---|---|
| **Fourteen-element fixed environment** | **ARTISTICALLY ACCEPTED ON HARDWARE** |
| Fixed-scenery artistic production | **CONCLUDED** |
| Quantitative engineering requirements | **OUTSTANDING** — §4 |
| **E06-B butterflies** | **FEASIBILITY PREPARED, NOT COMMISSIONED** |
| Birds, aquatic life, falling leaves, weather | **NOT STARTED** |
| Character animation production | **PAUSED**, not cancelled |
| Candidates A and C | **RETAINED, unanimated** |
| M1-B, M1-C, M1-D | **NOT STARTED** |
| **Candidate B** | **NOT the final selection** |
