# E01 Waterwheel — Physical Acceptance Record

**The owner has physically tested the approved Candidate B waterwheel on the
RP2350 and accepted it artistically.**

> **Owner visual assessment: "it looks very good."**

| | |
|---|---|
| Artifact | `lumen-m0.uf2`, 2,657,792 B |
| SHA-256 | `a6ff58f6f1374e59a2a86fd71cd4cffb8f352acbd3c54450afb3b7d4bc783133` |
| Built from | `3ded31b0f0835ab7c5c90b2fa2ab6985b869c604` |
| Hardware | Waveshare RP2350-LCD-4, non-touch, USB-C |
| Procedure | `docs/milestones/M1A_E01_PHYSICAL_VALIDATION.md` |
| **Physical artistic acceptance** | **GIVEN** |

---

## 1. What the supplied evidence establishes

| Item | Reported | Status |
|---|---|---|
| **Artistic appearance on the panel** | "it looks very good" | **ACCEPTED** |
| Rotation at the approved moderate speed | **3.125 RPM** | **CONFIRMED** — matches the approved configuration |
| Animation phases | **16** | **CONFIRMED** |
| Loop duration | **2,400 ms** | **CONFIRMED** |
| **DMA errors** | **0** | **PASS** |
| **Stall recoveries** | **0** | **PASS** |
| Free heap | **38,248 B** | **PASS** |
| Core-0 stack high-water, **lower bound** | **2,020 B** of 8,192 | **PASS** |
| SRAM safety target | 16,384 B | **PRESERVED** |

**The wheel turns on real hardware at the approved rate, with no DMA errors, no
stall recoveries, no heap use and the reserve intact.** That is the result this
pilot existed to produce.

### Two predictions the measurements confirm

| | Predicted | Measured | |
|---|---|---|---|
| Core-0 stack high-water after `kMaxDirtyRegions` 24 → 40 | ≈ **2,032 B** | **2,020 B** (lower bound) | Consistent. The +256 B landed on the stack as expected, and the figure is a **lower bound**, so the true high-water is ≥ 2,020 |
| Free heap | ≈ 38,248 B | **38,248 B** | The previous build reported 38,268 B; E01 added 28 B of static state, and the heap region shrank by 20 B |

**The 8-byte difference between E01's 28 B of new static state and the 20 B the
heap region lost is not explained**, and is recorded rather than smoothed over.
It is almost certainly alignment or section padding, but "almost certainly" is
not a measurement. Risk R26 already tracks a 116-byte discrepancy of the same
kind, which is why the heap report should print its base and limit alongside the
free figure.

---

## 2. What is NOT established

**No physical check is recorded as passed unless its evidence was supplied.**
The procedure has ten parts; two were explicitly reported as pending and the
rest were not reported either way.

| Procedure | Check | Status |
|---|---|---|
| §4.1 | Visual inspection of all sixteen stationary phases | **NO EVIDENCE SUPPLIED** |
| §4.2 | Continuous rotation at moderate | **COVERED** by the artistic acceptance and the 3.125 RPM telemetry |
| §4.3 | Slow and fast comparison | **NO EVIDENCE SUPPLIED** |
| §4.4 | **Stationary scenery flicker** | **NO EVIDENCE SUPPLIED** |
| §4.5 | Wobble, tearing, shimmering, stuttering | **NO EVIDENCE SUPPLIED** |
| §4.6 | Axle and foreground stonework stationary | **NO EVIDENCE SUPPLIED** |
| §4.7 | Waterfall and river unchanged | **NO EVIDENCE SUPPLIED** |
| §4.8 | **Background restoration hash verification** | **PENDING** — owner states so explicitly |
| §4.9 | Performance telemetry | **PARTIAL.** DMA errors, stall recoveries, heap and stack supplied. **Application rate, update timing, framebuffer-write time, regions, bands and beam waits were not** |
| §4.10 | **Formal soak acceptance** | **PENDING** — owner states so explicitly |

### The three that matter most, and why

| | |
|---|---|
| **Background restoration hash** (§4.8) | The strongest available evidence that E01 leaves nothing behind: `cand b` and `wheel off` should produce **identical** framebuffer CRC-32 values. Until that pair is supplied, "disabling restores the approved artwork" rests on a host test and a code reading, not on the panel |
| **Soak** (§4.10) | *Stability over weeks* is the project's standard and 30 minutes is a first filter, not evidence of it (risk R10). At 150 ms a phase, 30 minutes is **12,000 phase changes** — a figure worth checking against `wheel status`, because one well below it means updates were missed |
| **Worst exposed framebuffer write** (§4.9) | The number the staged architecture exists to keep inside the 986 µs blanking interval. The E01 baseline is unmeasured; M1-A's static baseline was 668 µs |

**"It looks very good" is an artistic acceptance, and it is recorded as exactly
that.** It is not a substitute for the flicker inspection in §4.4 — a four-pixel
static mismatch in stonework is the kind of thing that survives a favourable
first impression, which is why §4.4 asks for the boundaries to be looked at
deliberately, and why §4.6 asks for two frames half a turn apart to be
alternated.

---

## 3. Status

| | |
|---|---|
| E01 artwork | **APPROVED** — owner, 2026-12-03 |
| E01 firmware implementation | **COMPLETE** |
| **E01 physical artistic acceptance** | **GIVEN** |
| E01 rotation, DMA and memory telemetry | **PASS** |
| E01 background-restoration hash verification | **PENDING** |
| E01 formal soak acceptance | **PENDING** |
| E01 full visual inspection record | **NOT SUPPLIED** |
| **E02 technical preparation** | **AUTHORISED and in progress** — `docs/art/M1A_E02_CONTRACT.md` |
| E03, further character production, M1-B | **NOT STARTED** |
| All three artistic candidates | **ACTIVE** |
| Final artistic selection | **NOT MADE** |

**E01 is accepted artistically and remains open on two named physical checks.**
Both can be completed in one short session with the same firmware; neither
blocks E02 preparation, which is documentation and analysis only.
