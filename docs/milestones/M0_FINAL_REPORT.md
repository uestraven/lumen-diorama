# M0 Final Report — Hardware Validation and Repository Initialization

**Status: M0 COMPLETE. Gate B PASSED. Closed on the owner's explicit
authorization, 2026-12-03.**

---

## 1. Executive summary

M0 set out to establish whether a 4-inch 480×480 parallel-RGB panel can be
driven from an RP2350 at its rated clock, with enough SRAM and enough
performance left over to run a living pixel-art diorama — and to prove it on
real hardware rather than on paper.

**It can.** The board drives the panel at 57.726 Hz from a single native
480×480 RGB565 framebuffer resident in SRAM, with 30 application updates per
second, zero DMA errors, zero scanout stall recoveries, zero heap use after
start-up, and 19,972 bytes of SRAM uncommitted above the 16 KiB safety reserve.
The owner has physically validated the final configuration, approved the
architecture, and authorized closure.

Getting there took one milestone and four physical validation rounds. The
display architecture had to be chosen from five candidates with no prior art for
the combination; two visual defects were found only on glass, not in testing;
and each was traced to a specific mechanism and corrected. Along the way three
defects were found in the project's own release machinery, and two numbers this
project had published turned out to be wrong and were corrected in place.

**What is not claimed.** The 30 FPS result is the diagnostic workload, not the
future ten-villager simulation. The shimmer correction works but its electrical
mechanism was never instrumentally established. No panel timing compliance was
demonstrated. RTC retention failed and is deferred, not passed. Every one of
these is carried into the risk register rather than closed.

---

## 2. Original milestone objectives

From the M0 brief, with disposition.

| # | Objective | Disposition |
|---|---|---|
| 1 | Initialize the repository and establish a reproducible toolchain | **Met.** Pinned Arm GNU 14.2.Rel1 and Pico SDK 2.3.1; byte-identical builds verified |
| 2 | Investigate the real hardware: board audit, non-touch compatibility, GPIO safety | **Met.** `HARDWARE_REFERENCE.md`, `GPIO_SAFETY_AUDIT.md`; 4 discrepancies and 10 open questions recorded |
| 3 | Investigate the display architecture across five candidates | **Met.** `DISPLAY_ARCHITECTURE.md`; Architecture B selected with fallbacks per failure mode |
| 4 | Budget the memory | **Met, and confirmed byte-exact against hardware** |
| 5 | Implement diagnostic firmware with display tests, performance, RTC, storage and a serial console | **Met.** D01–D07, V01–V07, 8 isolation workloads, 31 static patterns, 25-command console |
| 6 | Host-native tests | **Met.** 345 tests, 17,319,251 assertions, clean under ASan/UBSan/LSan |
| 7 | Physical validation package | **Met.** 18-test matrix plus four M0-F validation guides |
| 8 | Structured handoff, Gate A and Gate B reported separately | **Met** |

Constraints honoured throughout: C++ with the Pico SDK, Cortex-M33, **no
overclocking** (150 MHz rated), **no external PSRAM**, no additional electronics
required, charging circuitry untouched, no fabricated measurements, no remote
pushes without authorization.

---

## 3. Accepted hardware configuration

| Component | Specification | Basis |
|---|---|---|
| MCU | RP2350B, QFN-80, Cortex-M33 at **150 MHz rated** | datasheet + schematic |
| SRAM | 520 KiB — 512 KiB striped + 2 × 4 KiB scratch | datasheet |
| Flash | 16 MB W25Q128JVSIQ, external QSPI | schematic |
| Display | 4″ IPS 480×480, ST7701S, 16-bit parallel RGB | schematic + vendor driver |
| Panel data bus | 16 of the panel's 18 colour inputs wired; `LCD_R0` and `LCD_B0` unrouted | schematic |
| RTC | PCF85063A on I2C1 @ 0x51, backup input on `BAT1` (unfitted) | schematic |
| Scanout | 4 PIO state machines across pio1 + pio2, 1 DMA channel; pio0 left free | this project |
| Power | **Continuous USB-C** — the primary operating configuration | owner decision |

The published schematic is for the **touch** variant; no schematic exists for
the non-touch board. Pin assignments are inherited and were validated
functionally rather than electrically. That assumption is now supported by three
rounds of working hardware, which is evidence but not a schematic.

---

## 4. Engineering investigation timeline

| Stage | Artifact | Outcome |
|---|---|---|
| M0-A..E | — | Toolchain, hardware audit, display architecture, firmware, tests, validation package. Gate A **PASS** |
| Pre-validation review | — | Gate A conditionally approved; DMA error-recovery defect, a 32-bit divider overflow, a sub-millisecond tick bug and a fabricated display dimension all found and fixed before any hardware ran |
| **Round 1** | `v0.0.1-m0`, built `ac70ec3` | First power-on. Panel came up; D06 measured 18.62 FPS at 61.58 Hz with zero DMA errors. Owner reported the picture **"dim and flashy rather than stationary"** |
| **M0-F round 1** | `v0.0.2-m0f`, built `da9e254` | Seven controlled modes V01–V07. **V01 stable, V03 flickering on a byte-identical picture** — confirmed that writing a full frame during scanout was the cause of the flashing. Two defects left: V07 character blinking, and an unpredicted fine shimmer |
| **M0-F round 2** | `v0.0.3-m0f2`, built `81c7cfd` | Staged complete-region rendering implemented; 26-pattern static suite shipped. Owner returned the pattern sweep: all uniform grays clean, vertical worse than horizontal, 2- and 4-pixel stripes **severe** |
| **M0-F round 3** | `v0.0.4-m0f3`, built `747eae2` | Pattern sweep refuted panel inversion on mid-tones and weakened the undriven-input hypothesis; the fractional clock divider was left. 15 MHz integer divider implemented and selectable. **Owner: `pclk 15` eliminated the shimmering; staged path at 30 FPS flawless** |
| **Closure candidate** | `v0.0.5-m0-rc1`, built `6ecf1b3` | Production baseline selected at boot; final acceptance procedure |
| **Formal closure** | this report | Twelve owner acceptance items confirmed; **Gate B PASSED** |

---

## 5. Major defects and corrective implementations

### Defect A — character blinking in the multi-object scene · CORRECTED

| | |
|---|---|
| Symptom | In V07, each of three characters visibly blinked several times a second. V05 — the same localized update with one character — was stable |
| Mechanism | A localized update restored the **background** under each character, then animated the pond, then the smoke, and only then drew the characters. Between the first step and the last, the framebuffer held a frame with the characters missing — and the scanout DMA reads it continuously. Characters walk 5–10 logical px **per second**, so at 60 updates/s each was erased and redrawn in essentially the same place ~60 times a second |
| Why V07 and not V05 | With one character the gap is the next instruction; with three plus the environment it spans all of that work |
| Correction | A dirty region is composed **complete** — terrain, water, overlays, smoke and every intersecting character in depth order — into an 11,520-byte staging band, and the finished band is copied in. No intermediate state is exposed. Overlapping regions merge transitively so each pixel is written once |
| Evidence | Owner: "worked flawlessly" at 30 FPS, no objectionable blinking. Plus 345 host tests asserting atomicity after *every band copy* and equivalence against a full compose over hundreds of updates |
| Superseded approach | Retained and reachable: `visual path legacy` reproduces the defect on demand |

**Two corrections to this project's own analysis**, both forced by its own tests:
character 0's row never intersects the pond, and the characters take 12–19
seconds of animation time to reach it at all — so pond overlap could not be the
whole story, and the per-character erase gap had to be the dominant mechanism.

### Defect B — fine shimmering on detailed imagery · PRACTICALLY CORRECTED

| | |
|---|---|
| Symptom | Fine shimmer across detailed imagery; present on a **static** framebuffer; unaffected by backlight; absent on flat colour |
| Ruled out | The renderer (V01 writes once and never again), the backlight, palette scaling, and — by the pattern sweep — panel inversion on mid-tones. Weakened: coupling into the two undriven panel inputs, since severity was identical across patterns switching 5, 6, 11 and 16 data lines |
| Mechanism (inferred, not measured) | The divider 150/32 = 4.6875 is exactly representable but **not an integer**, so the hardware alternates between 4 and 5 system cycles per state-machine cycle. The PCLK low phase is one such cycle, and it is the window the panel's data has to settle in — so that window alternated by one system clock, in a pattern repeating every 8 pixels and drifting frame to frame |
| Correction | Divider 5: **15 MHz pixel clock, 57.726 Hz refresh**, every PCLK phase 5 system cycles. The only integer divider at 150 MHz keeping refresh above 50 Hz |
| Evidence | Owner: `pclk 15` **eliminated the visible shimmering**. Measured refresh 57.72 Hz against 57.726 Hz predicted |
| Superseded configuration | Retained: `pclk 16` reproduces the original timing |

**What this does not establish, and must not be represented as establishing:**

- **The electrical mechanism was not instrumentally established.** No
  oscilloscope, no logic analyser. Every setup-window figure is arithmetic over
  the PIO programs. The artefact disappearing where the arithmetic predicted is
  *consistent with* the explanation, not a proof of it.
- **No formal panel timing compliance was established.** The ST7701S data sheet
  is not available to this project, so no figure was ever checked against a
  manufacturer specification. 15 MHz is *below* the 16 MHz that demonstrably
  drove this panel; that is the whole of the safety argument.
- **Panel inversion interacting with the stripe period was never excluded** as a
  contributor. That the fix works does not retire it as an explanation.

### Corrections to published figures

| Published | Corrected to | Where |
|---|---|---|
| "Display 53.28 × 53.28 mm" | **Withdrawn** — the figure belongs to a different Waveshare product | R17 |
| "The state machine samples PCLK at a drifting phase, leaving roughly 11 ns of setup" | **Wrong mechanism, unfounded number.** The PCLK low *phase duration* alternates; the short window is ≈ 0 ns at the likely latency | `M0F_TIMING_INVESTIGATION.md` §3 |
| "Core 0 stack is 4 KiB" | **8,192 B** — core 1 is never started, so the stack spans both scratch banks | `MEMORY_BUDGET.md` |
| "Flash-persisted time as the default answer to a lost clock" | **Overruled by the owner**, correctly: a persisted timestamp is a lower bound, not a time | `POWER_AND_TIME.md` §3 |

---

## 6. Complete acceptance matrix

Evidence kinds, used strictly below:

| Kind | Meaning |
|---|---|
| **MEASURED** | A number the board produced and reported |
| **OWNER** | A physical observation by the owner |
| **AUTO** | Host-native automated verification |
| **INFERRED** | A conclusion drawn from the above, not itself observed |
| **DEFERRED** | Not performed, with a recorded reason |
| **UNVERIFIED** | A requirement no evidence supports |

### 6.1 Owner final acceptance — twelve items

All confirmed by the owner, 2026-12-03. **OWNER** evidence throughout.

| # | Item | Result |
|---|---|---|
| 1 | Correct closure-candidate firmware installed | **CONFIRMED** |
| 2 | Living landscape starts automatically on power-up | **CONFIRMED** |
| 3 | Static image stable | **CONFIRMED** |
| 4 | Multi-character animation stable at 30 FPS | **CONFIRMED** |
| 5 | Thirty-minute soak completed without issues | **CONFIRMED** |
| 6 | Runtime memory remains stable | **CONFIRMED** |
| 7 | RTC set/read-back works while powered | **CONFIRMED** |
| 8 | Three complete power cycles successful | **CONFIRMED** |
| 9 | Standalone operation from a USB phone charger | **CONFIRMED** |
| 10 | RTC retention failure accepted and deferred | **ACCEPTED, DEFERRED — not passed** |
| 11 | Owner approves hardware and rendering architecture | **APPROVED** |
| 12 | Owner authorizes formal M0 closure | **AUTHORIZED** |

**Limitation preserved:** the supplied serial-log excerpt covers only part of the
thirty-minute soak. The owner confirms the full soak completed; the telemetry in
§7 is from a 60.882-second window within the validation work, not from the whole
thirty minutes. No per-minute record of the soak exists.

### 6.2 The original 18-test matrix, reconciled

The matrix in `M0_PHYSICAL_VALIDATION.md` was exercised in round 1 and reported
as functionally successful, but **the completed per-test sheet was never
returned**. Rather than record eighteen unsupported passes, each test is mapped
to the evidence that does exist, and where a later test is strictly stronger the
relationship is stated.

| # | Test | Status | Evidence, and supersession |
|---|---|---|---|
| P01 | BOOTSEL and USB enumeration | **PASS** | OWNER, every round; four UF2 installations |
| P02 | UF2 installation and reboot | **PASS** | OWNER. **Superseded by** final acceptance Test 1, which is stronger: it requires the board to reach the production baseline unaided with no terminal attached |
| P03 | Solid-colour display test | **PASS** | OWNER round 1 (D01). **Superseded by** the round-2 static suite, stronger: five uniform fields plus per-channel probes, each held indefinitely and rated |
| P04 | Colour gradient and byte ordering | **PASS** | OWNER round 1 (D02) + round 2 `gradient`, `vred1`, `vgreen1`, `vblue1`. AUTO: `test_color.cpp` asserts the bit layout against the panel wiring |
| P05 | Orientation and pixel addressing | **PASS** | OWNER round 1 (D03). **Superseded by** round 2's 1-pixel checkerboards and stripes, which probe addressing at the finest possible pitch |
| P06 | 2× logical pixel scaling | **PASS** | OWNER round 1 (D04). AUTO: a full logical sweep asserts every one of 230,400 physical pixels is written exactly once |
| P07 | Animated motion and tearing inspection | **PASS** | OWNER rounds 1–3. **Superseded by** the V04/V05 and legacy/staged comparisons, which isolate tearing from blinking |
| P08 | Representative scene performance | **PASS** | MEASURED: 18.62 FPS on D06 at 99.97% CPU (round 1); 30.01 FPS staged (round 3). Both exceed the 10 FPS floor; see §7 for what 30 FPS does and does not represent |
| P09 | Runtime memory measurements | **PASS** | MEASURED, and **byte-exact against the linker map** — see §8 |
| P10 | RTC reading and setting | **PASS** | OWNER final acceptance §7A, with read-back verification in firmware |
| P11 | USB serial operation | **PASS** | OWNER, every round; all telemetry arrived this way |
| P12 | Operation without an attached serial terminal | **PASS** | OWNER final acceptance Tests 1 and 7 — including ten minutes on a phone charger with no computer present |
| P13 | Operation without a microSD card | **PASS** | OWNER, every round; no card was ever fitted |
| P14 | microSD read/write verification | **DEFERRED** | Optional. Firmware reports `DEFERRED`; an untested FAT32 writer would risk the owner's card for an optional diagnostic |
| P15 | Backlight adjustment | **PASS** | OWNER round 1 (D07) and round 2 (V02 manual steps). Backlight **polarity** was never explicitly reported; brightness increasing with the number is **INFERRED** from the absence of any report to the contrary across three rounds |
| P16 | RTC backup retention | **DEFERRED — FAILED, not passed** | OWNER tested; the clock does not survive a power cut because nothing is fitted on `BAT1`. Deferred with owner approval |
| P17 | Thirty-minute continuous operation | **PASS** | OWNER final acceptance Test 4. Log excerpt covers part of the window only |
| P18 | USB power-cycle recovery | **PASS** | OWNER final acceptance Test 5 — three complete cycles, each returning to the production baseline unaided |

**16 passed, 2 deferred, 0 failed-and-open, 0 unverified-and-mandatory.**

### 6.3 M0-F visual criteria

| Round | Criteria | Outcome |
|---|---|---|
| r1 | S1–S5 static, A1–A6 animated | S2 and A4 **NOT MET** at the time — the shimmer and V07 blinking. Both subsequently corrected and re-validated |
| r2 | C1–C3 characterisation | **ANSWERED** by the pattern sweep. C4 (a firmware change resolves it) answered in round 3; C5 (remaining hardware limitation) answered as "mechanism not instrumentally established" |
| r3 | T1–T7 preferred configuration | **MET** per owner round-3 and final acceptance |
| r3 | X1–X5 artificial stress patterns | X1 recorded; **X2–X5 DEFERRED** — see §6.4. Recorded separately from representative imagery, as required |

### 6.4 Experiments deferred — none passed

| Experiment | Disposition and justification |
|---|---|
| Asymmetric PCLK duty (would keep 61.6 Hz) | **DEFERRED, not required.** Would buy 3.85 Hz by editing the one file with no test coverage and a known-good vendor implementation. Arithmetic retained |
| `pads drive` / `slew` sweep | **DEFERRED, not required.** The hypothesis it discriminated was already weakened; the symptom is gone. Commands retained |
| `load` / `busprio` (DMA starvation) | **DEFERRED, not required.** Zero DMA errors across 3,514 frames, and a clock change resolved it. Retained because PIO cannot count underruns |
| Commensurability probes `vstripe3/5/6/8/16` | **DEFERRED, not required.** They would answer a mechanism question this report explicitly declines to claim |
| `pclk 12` dose-response | **NOT REQUIRED.** Only needed had 15 MHz helped insufficiently |
| Panel register changes (`0x21`, `0xC2`) | **SUSPENDED.** Needs the ST7701S data sheet. The two writes are identified for whoever has it |
| `fbhash` framebuffer checksum | **DEFERRED.** Never run. The claim that a static mode stops writing rests on source inspection and on the firmware returning early, not on measurement |
| Individual pattern ratings at 15 MHz | **NOT REQUIRED for closure.** Ordinary imagery is clean, which is the criterion that matters |

---

## 7. Physical performance measurements

All **MEASURED** by the board and reported by the owner.

### Production baseline, round 3 — 60.882-second window

| Quantity | Value |
|---|---|
| Application updates | 1,827 |
| Elapsed | 60,882 ms |
| **Application rate** | **30.01 FPS** |
| Panel frames | 3,514 |
| **Panel refresh** | **57.72 Hz** (computed 57.726 Hz — **0.02% error**) |
| Rendering path | staged |
| Mean total update | 12,534 µs |
| Worst total update | 30,009 µs |
| Mean vertical-blank wait | 3,630 µs |
| Mean off-screen composition | 2,748 µs |
| Dirty regions, last update | 3 |
| Staging bands, last update | 12 |
| Panel share updated | 2.00% |
| Beam waits | 600 |
| **DMA errors** | **0** |
| **Scanout stall recoveries** | **0** |

### Earlier workloads, retained

| Workload | Rate | Round |
|---|---|---|
| D06 representative scene | 18.62 FPS at 99.97% CPU, 53.919 ms worst render | 1 |
| V06 single-character localized | 60.00 FPS | M0-F r1 |
| Baseline refresh, 16 MHz | 61.58 Hz | 1, M0-F r1 |

### What these numbers do and do not mean

**The 30 FPS result is the diagnostic workload.** Three characters, an animated
pond, chimney smoke, 2.00% of the panel updated per frame, and artwork that
exists to make instability visible. **It must not be represented as verified
performance of the future ten-villager production simulation**, which will have
more entities, more animation, real artwork, weather, lighting transitions and a
simulation step. That remains **UNVERIFIED** and is carried as a risk.

**The breakdown does not close, and the missing fields were truncated.** Mean
total less mean wait and mean composition leaves 6,156 µs unattributed. **The
framebuffer-write time is not inferred here**: the residual is an upper bound on
it, since the total is timed around the whole update. Beam-wait time was counted
but not totalled — an instrumentation gap now fixed in the firmware for future
runs, though not in the accepted binary. With 600 beam waits over 1,827 updates
and 12 bands in the last update, that is the most likely home for most of it,
and it is consistent with the 30,009 µs worst case being 90% of a frame period.
**This is INFERRED, not measured.**

**The refresh-rate agreement confirms the timing model, not the shimmer
mechanism.** 57.72 against 57.726 Hz shows the arithmetic describes the
hardware. It says nothing about why the artefact went away.

---

## 8. Memory measurements

### Byte-exact reconciliation — the strongest single result in M0

| | Value | Source |
|---|---|---|
| `__end__ − 0x20000000` | **485,896 B** | linker map |
| `static memory below heap` | **485,896 B** | board's `memory` command |
| `__HeapLimit − __end__` | **38,392 B** | linker map |
| `heap region` free | **38,392 B** | board's `memory` command |
| Sum | 524,288 B | exactly 512 KiB |
| **Heap used** | **0 B** after a 60-second run | board |
| Core 0 stack reservation | 8,192 B — both scratch banks, core 1 unstarted | board + map |
| Core 0 stack high-water | ≥ 1,500 B (lower bound from paint) | board |

Not approximately — the same integers. The no-dynamic-allocation rule is
confirmed on hardware rather than by inspection, and an earlier 2,024-byte
apparent discrepancy was resolved as structural: the reserved `.heap` section
that the section-size total includes and `__end__` excludes, less inter-section
alignment.

### Static allocation, accepted build

| | Bytes |
|---|---|
| Framebuffer | 460,800 |
| Staging band | 11,520 |
| Bus-load generator scratch *(diagnostic only)* | 1,024 |
| Benchmark histogram *(diagnostic only)* | 1,048 |
| Everything else | 13,540 |
| **Total static** | **487,932** (93.06% of 512 KiB) |
| **Free** | **36,356** |
| Required reserve | 16,384 |
| **Uncommitted** | **19,972** |

Flash: 113,488 B — **0.68%** of 16 MB. Graphical assets are flash-resident and
cost no SRAM.

### Production headroom — limited, and carried as a risk

The M1 projection is ≈ 16,400 B against 19,972 B uncommitted: **≈ 3.5 KiB
spare**. Two levers exist before anything architectural: dropping diagnostic-only
allocations returns ≈ 2,072 B, and halving the staging band returns 5,760 B at
the cost of twice as many copies. **Neither was done speculatively.** The
framebuffer resolution is not on the table.

---

## 9. Automated verification results

| | |
|---|---|
| Host tests | **345 passing, 0 failing** |
| Assertions | **17,319,251** |
| Sanitizers | clean under AddressSanitizer, UndefinedBehaviorSanitizer, LeakSanitizer |
| Firmware warnings | **0**, with `-Werror` |
| Memory budget | enforced at build time; passes |
| Hygiene | clean |
| Reproducibility | byte-identical across two independent clean builds |

Test suites and what they protect:

| Suite | Protects |
|---|---|
| `test_raster`, `test_color`, `test_geometry` | Pixel arithmetic, the panel bit layout, clipping, 2× scaling exactness |
| `test_dirty` | Dirty-region merging, disjointness, transitive collapse, graceful overflow |
| `test_staged_update` | Band geometry, the blit, equivalence against a full compose, **atomicity after every band copy**, depth order, content presence |
| `test_still_patterns` | Pattern determinism, exact RGB565 values, stripe periods |
| `test_scanout_timing` | The timing arithmetic, with the baseline pinned against the firmware's own compile-time constants |
| `test_calendar`, `test_pcf85063` | Calendar validity, leap years, ISO 8601, RTC register packing, the oscillator-stop flag |
| `test_command`, `test_stats`, `test_checksum`, `test_storage`, `test_scene`, `test_diag_sequence`, `test_patterns` | Console parsing, histogram percentiles, CRC-32, the microSD safety policy, scene determinism, the sequencer |

**Every M0-F suite was mutation-tested** — the code it covers was broken
deliberately and the failure confirmed. Three mutations survived the first
attempt; each exposed a real gap, and each gap was fixed. One test had to be
deleted and rewritten because it passed with the logic it was supposed to be
testing removed.

**What none of it establishes:** anything about the panel. Every claim about how
the display looks in this report is **OWNER** evidence.

---

## 10. Owner acceptance record

| | |
|---|---|
| Date | 2026-12-03 |
| Firmware | `v0.0.5-m0-rc1`, built from `6ecf1b388cb8` |
| SHA-256 | `605913cb5873e3ddd201fcf446dc83e6c6ba3f00b69828a65e42911cd4299fca` |
| Procedure | `M0_FINAL_ACCEPTANCE.md` |
| Items confirmed | **12 of 12** — see §6.1 |
| Architecture | **APPROVED** — hardware and rendering |
| Closure | **AUTHORIZED** |
| RTC retention | **Failure accepted and deferred** |

Preceding physical rounds: round 1 (`v0.0.1-m0`), M0-F r1 (`v0.0.2-m0f`), r2
(`v0.0.3-m0f2`), r3 (`v0.0.4-m0f3`). Each returned observations recorded in its
own validation guide.

---

## 11. Deferred requirements and known limitations

All carried into `RISKS.md`. **None is closed by M0 closure.**

| # | Limitation | Risk |
|---|---|---|
| 1 | **Production memory headroom is limited** — ≈ 3.5 KiB over the reserve against the M1 projection | R20-series, `MEMORY_BUDGET.md` §8 |
| 2 | **Ten-character production performance is UNVERIFIED.** 30 FPS is the diagnostic workload | R5 |
| 3 | **The shimmer's electrical cause was not instrumentally established.** No oscilloscope or logic analyser was ever available | R19 |
| 4 | **No formal panel timing compliance.** The ST7701S data sheet is not available to this project | R19, R20 |
| 5 | **RTC retention is deferred** — tested, failed, accepted. A backup cell on `BAT1` is optional and must never be required | R21 |
| 6 | **Battery ADC pin discrepancy unresolved** — vendor BSP says GPIO41, schematic says `IMU_INT1` | R23, discrepancy D4 |
| 7 | **Battery integration requires specification verification** before any hardware is selected, and constraint 6 must be resolved first | R23 |
| 8 | **Incremental vs clean build reproducibility discrepancy** — mitigated by packaging from scratch; build-graph root cause not identified | R22 |
| 9 | **Heartbeat logging reports the diagnostic test, not the active visual mode.** `console_periodic` prints `test=` from the D01–D07 sequencer, which the production baseline suspends — so it shows a frozen test name while the landscape runs. The `panel_frames`, `dma_err` and `heap_free` fields in the same line are live and correct. Cosmetic, but the log is the evidence channel | **R24, new** |
| 10 | **The current diagnostic artwork is not approved production artwork.** It exists to make instability visible | `CLAUDE.md` §4 |
| 11 | No schematic exists for the non-touch board | R1 |
| 12 | Long-term stability beyond 30 minutes is unproven | R10 |
| 13 | microSD filesystem write deferred | R-series, P14 |
| 14 | No display or board dimensions are documented | R7, R17 |
| 15 | Backlight polarity never explicitly confirmed — inferred | P15 |

Limitation 9 was found during closure and is **not fixed in the accepted
binary**, deliberately: the accepted artifact is preserved byte-for-byte. It is
the first item of post-closure housekeeping.

---

## 12. Accepted firmware artifact

```
file          dist/lumen-m0.uf2
size          243,712 bytes
SHA-256       605913cb5873e3ddd201fcf446dc83e6c6ba3f00b69828a65e42911cd4299fca
build commit  6ecf1b388cb8f889627be673a0eabac92158e5bb
release       v0.0.5-m0-rc1, re-released unchanged as v0.1.0-m0
```

**The binary is preserved exactly.** It was not rebuilt for the final release:
rebuilding would embed a different commit string and produce a different, equally
valid, but **unaccepted** binary. The version change is a tag and a set of
documents, not a build.

### Build commit versus closure commit

Two different commits, deliberately, and the distinction matters when tracing a
diagnostic log:

| | Commit | What it is |
|---|---|---|
| **Firmware build commit** | `6ecf1b388cb8` | The source the accepted binary was compiled from, and the string the firmware reports over serial. The *only* commit an owner's log can be traced to |
| **Documentation closure commit** | the commit this report is added in | Carries this report and the closure documentation. Contains **no firmware change** |

The release tag points at the closure commit, so the artifact is several commits
older than its tag. `BUILD_METADATA.txt` records the build commit in place, and
the firmware embeds it, so neither depends on the tag.

Reproducibility: byte-identical across two independent clean builds. **Build
clean** — an incremental build may not reproduce this checksum (R22).

---

## 13. Architecture baseline — LOCKED

| Parameter | Value |
|---|---|
| MCU clock | **150 MHz, rated maximum. No overclocking** |
| Pixel clock | **15 MHz, PIO divider 5, integer** |
| Panel refresh | **≈ 57.726 Hz** |
| Display | **native 480 × 480 RGB565** |
| Framebuffer | **one, 460,800 bytes**, SRAM-resident |
| Rendering | **complete-region staged composition** |
| Staging buffer | **11,520 bytes** |
| Commits | **beam-aware** |
| Application target | **30 FPS, provisional** |
| Representative workload minimum | **10 FPS** |
| Representative workload desired | **≥ 20 FPS** |
| SRAM safety reserve | **16 KiB minimum** |
| Graphical assets | **flash-resident** |
| External PSRAM | **none** |
| Overclocking | **none** |
| Power | **continuous USB-C**; battery evaluated in M7 |
| Time | **UTC internally**; invalid clock ⇒ fallback daytime village, never a menu |

Selected automatically at boot. The superseded configurations remain as
diagnostics only: `visual off` (D01–D07), `visual path legacy`, `pclk 16`,
`pclk 12`, the isolation workloads and the 31 static patterns.

---

## 14. M1 entry criteria

| Criterion | Status |
|---|---|
| Gate B passed | **YES** |
| Owner approves the architecture | **YES** |
| Owner authorizes progression | **YES** |
| Architecture baseline locked | **YES — §13** |
| Known limitations recorded, none silently dropped | **YES — §11** |

**M1 is READY TO BEGIN. It has not been started.**

### Proposed M1 phases

| Phase | Scope |
|---|---|
| **M1-A** | Artistic resolution and composition study |
| **M1-B** | Production asset architecture |
| **M1-C** | Production rendering engine |
| **M1-D** | Artistic proof of concept and physical validation |

### Agent separation

| Agent | Responsible for |
|---|---|
| **Coding agent** | Engineering, asset integration, rendering, validation, performance |
| **Art agent** | Artistic exploration and graphical asset creation |

**All production art requires the owner's approval.** No production artwork was
generated during M0 or during closure, and the existing diagnostic artwork is
not a candidate for it.

### First post-closure housekeeping, before M1-C

1. Heartbeat logging should report the active visual mode (limitation 9 / R24).
2. Ten-character performance needs measuring before the production renderer is
   committed to a design (limitation 2).
3. The build-graph cause behind R22 is worth an hour.

---

**M0 is COMPLETE. Gate B is PASSED. Closed on the owner's explicit
authorization, 2026-12-03.**
