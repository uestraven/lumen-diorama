# E05 Twelve-Element Environment — Quantitative Hardware Baseline

**The first substantial quantitative telemetry session in this project.**
Supplied by the owner 2026-12-04 from firmware `v0.2.5-m1a-e05`.

| | |
|---|---|
| Artifact | `lumen-m0.uf2`, 3,657,216 B |
| SHA-256 | `4df7d3f9159d109a7891ac2fce1760a8c86b5af905553c9bdc69615327758d85` |
| Built from | `7faa972caa6d043c7e81cc8df87e5a25f1d0bfa3` |
| Uptime at capture | **733 s** |
| **Status** | **REFERENCE BASELINE** for E06 and moving-object comparison |

**This closes most of an outstanding-validation register that has been open since
E01**, and it closes risk **R26** outright. §7 lists what is still missing.

---

## 1. Provenance, and what is NOT in this record

| | |
|---|---|
| **What was supplied** | The owner's **normalised list** of measurements, reproduced verbatim in §2 |
| **What was NOT supplied to this repository** | The **raw serial capture**. No PuTTY log, no `env status` / `visual status` / `memory` block as printed |
| Consequence | §2 is the primary record. **It is a transcription, not a capture**, and the field names below are this document's, not necessarily the firmware's exact labels |
| Where a raw capture belongs | `docs/milestones/evidence/` — which is deliberately git-ignored for large owner evidence, so a log placed there will not be committed but will be findable |

**No value in this document is reconstructed, inferred or filled in.** Every
figure in §2 is as the owner reported it; every figure elsewhere is either
derived arithmetically from those (and shown as such) or marked unavailable.

---

## 2. The measurements, as supplied

```
  Uptime                                733 s
  Panel frames                          42,312
  Derived average panel refresh         ~57.72 Hz
  Active environmental elements         12
  Maximum dirty area                    36,308 px
  Total avoided vegetation redraws      1,699

  Last composition                      1,538 us
  Worst composition                    12,434 us
  Last framebuffer write                  114 us
  Worst framebuffer write                 873 us
  Last total update                     1,917 us
  Worst total update                   15,565 us
  Blanking interval                       986 us
  Beam waits                            4,065
  Worst beam wait                       1,874 us

  DMA errors                                0
  Stall recoveries                          0

  Static allocation below heap        486,776 B
  Heap region                          37,512 B
  Heap used                                 0 B
  Heap free                            37,512 B
  Core 0 stack capacity                 8,192 B
  Core 0 stack high-water lower bound   2,240 B

  Combined nominal environmental period  951,720,000 ms

  Vegetation frame changes
    willow    1,410   skipped 0
    canopy      795   skipped 0
    flowers   1,142   skipped 0
  All three displaying resting frame 0 at the snapshot
```

---

## 3. What the numbers establish

### 3a. The refresh rate, confirmed a third time

| | |
|---|---|
| 42,312 frames ÷ 733 s | **57.7244 Hz** |
| Computed from the timing arithmetic | **57.726 Hz** |
| **Difference** | **0.0016 Hz — 0.003%** |

**The scanout timing arithmetic describes this hardware**, now confirmed on a
twelve-element animated workload as well as on the static and nine-element
builds. The frame period is **17,324 µs**, which matters for §3c.

### 3b. The predicted worst case was reached

**36,308 px is exactly the compile-time constant** — the sum of all twelve
rectangles. It is only reachable when **all twelve elements commit in one
update**, so the renderer demonstrably did that, and the figures that go with it
are the interesting part:

| | |
|---|---|
| Pixels written in that update | **72,616 B** |
| Worst framebuffer write | **873 µs** → **83.2 MB/s** of framebuffer write |
| Worst composition | **12,434 µs** |
| Worst total update | **15,565 µs** |

> **What this does NOT establish: that a natural twelve-way phase alignment
> occurred.** `env_enable_all()` calls `force_redraw()` on every element, so the
> first `env_tick()` after `env on` commits all twelve regardless of their
> phases — and that produces the identical figure. Simulation puts a *natural*
> twelve-way alignment at about once an hour, so in 733 s one would expect 0.2
> of them.
>
> **The statistics cannot distinguish the two causes**, because
> `every element changed` and `most in one update` were not supplied. The
> *value* is confirmed either way; its *frequency* is not.

**Either way the useful result stands: the renderer committed 36,308 px in one
update, and nothing broke.**

### 3c. Update duration — two denominators, both worth stating

| | |
|---|---|
| Worst total update | **15,565 µs** |
| Against the provisional **30 FPS application budget** (33,333 µs) | **46.70%**, leaving **17,768 µs** |
| Against **one panel frame period** (17,324 µs) | **89.8%** |

Both are true and they say different things. The 30 FPS figure is the owner's
headroom calculation and it is correct. The frame-period figure is worth knowing
because a single update occupying nine-tenths of a panel frame is close to a
boundary — **though not a dangerous one**: the scanout DMA is re-armed from the
vblank interrupt independently of the render loop, so a long update costs
application frame rate, never panel stability.

| | |
|---|---|
| **What neither figure establishes** | **The actual application frame rate.** The `application rate` line was not supplied, so R25 remains open |
| And | **Nothing about ten characters.** 46.7% of the budget for twelve environmental elements is not evidence that an additional 17,680 px of character sprites fits |

> **A correction to how the 46.7% should be read, from checking the source.**
> **Environment mode is not frame-paced.** `visual_tick()`'s
> `VisualMode::kEnvironment` branch returns *before* the `g_requested_fps`
> deadline check, so the render loop runs as fast as it can and `env_tick()`
> does almost nothing on the vast majority of iterations.
>
> So the 33,333 µs budget is the **production target**, not a limit this mode
> enforces, and 46.70% is a planning ratio rather than a measured utilisation.
> **The defensible statement is narrower:** a worst-case update occupies
> **15,565 µs during which no other update occurs**, and the panel continues
> scanning out throughout, because the framebuffer DMA is re-armed from the
> vblank interrupt independently of the render loop.
>
> It also means the rate worth quoting, when it is finally captured, is
> **`drawn / elapsed` rather than `ticks / elapsed`** — `env status` already
> separates `env updates` from `with a redraw`.
> `docs/architecture/INSTRUMENTATION_PROPOSAL.md` §4.

### 3d. The framebuffer write, and why the comparison is not containment

**873 µs is less than the 986 µs blanking interval**, and the owner is right
that duration alone does not prove containment. The reason is worth stating
precisely, because it is not obvious:

| | |
|---|---|
| What `fb write, worst` measures | The **sum** of the framebuffer-write time across **every commit in one update** — up to twelve separate regions |
| How those commits are spaced | Each is **independently beam-synchronised**: it waits for a safe window, writes, and the next one waits again. **Beam waits: 4,065, worst 1,874 µs** |
| So the 873 µs is | **distributed across up to twelve windows**, not contiguous |
| Therefore | Comparing it against **one** 986 µs blanking interval compares two different things. The sum fitting inside one interval is neither necessary nor sufficient |
| **What would be sufficient** | A **per-region** write duration, each shown inside its own window — which the current statistic does not separate |
| **What could never be measured here** | Direct detection of writing during active scanout. **The panel has no tearing-effect output**; the only vsync signal is the DMA completion interrupt |

**So containment remains supported by the architecture and by the absence of
visible tearing, not by this number.** The owner's caution is adopted verbatim.

### 3e. Zero errors

| | |
|---|---|
| **DMA errors** | **0** |
| **Stall recoveries** | **0** |
| Over | 42,312 panel frames, 733 s, twelve animated elements |

**The first non-zero-sample error figure since E01**, which measured 0 on a
single-element build. This is 0 on twelve.

---

## 4. Memory — and R26 is explained

### The discrepancy, closed

The firmware and `scripts/check_memory.py` disagree about static SRAM by
**2,040 B**, and this is the latest form of a discrepancy risk **R26** has
carried unexplained since E01 (previously 116 B and 8 B). **The telemetry
supplies the missing half, and the linker map supplies the rest.**

| | |
|---|---|
| Script, "total static" | **488,816 B** — the sum of section sizes placed in the main 512 KiB region |
| Firmware, "static below heap" | **486,776 B** — `__end__ − 0x20000000`, measured from the linker symbol at run time |
| **Difference** | **2,040 B** |

From the map:

| Section | Size |
|---|---|
| `.bss` | 477,880 |
| `.data` | 8,616 |
| **`.heap`** | **2,048** |
| `.ram_vector_table` | 272 |
| **Sum** | **488,816** |

And `__end__` = `__bss_end__` = `0x20076D78`, which is **exactly where `.heap`
begins**.

> **`+2,048 − 8 = 2,040`.**
>
> The script counts the SDK's **2,048-byte `.heap` section as static**, because
> it is a section in the RAM region. The firmware measures to `__end__`, which
> is **below** `.heap`, so it does not. That is the 2,048.
>
> In the other direction, the firmware's address arithmetic includes **8 bytes
> of inter-section alignment padding** that summing section sizes misses. That
> is the recurring 8 B seen at E01.

| | |
|---|---|
| **Is either wrong?** | **No. They answer different questions** — "how much is reserved" and "how much lies below the heap" |
| Which is conservative | **The script's**, by 2,040 B. So the safety-margin check errs on the safe side, which is the right direction for a budget gate |
| **R26** | **CLOSED.** The mechanism is identified, the arithmetic is exact, and both figures are correct for what they measure |

### The budget, measured

| | Bytes |
|---|---|
| Static below heap | **486,776** |
| Heap region | **37,512** |
| Sum | **524,288 — exactly 512 KiB** |
| **Heap used** | **0** |
| **Free above the 16 KiB reserve** | **21,128** |
| Core 0 stack capacity | 8,192 |
| **Core 0 stack high-water** | **2,240 — 27.3%** |

| | |
|---|---|
| **Heap used is 0 on real hardware** | The no-dynamic-allocation rule, confirmed at twelve elements |
| **Stack growth, measured** | E01 measured 2,020 B on a single-element build. Twelve elements add **+220 B** |
| What that licenses | Raising `kMaxDirtyRegions` from 40 to 64 costs **+384 B of stack** (risk R38, reopened for the E06 workload). Projected: **2,624 B of 8,192 — 32.0%.** That projection now rests on a measurement rather than on the 1,776 B figure from M0-F |

---

## 5. The vegetation mechanism, confirmed on hardware

### The rates are exact, and the 4% gap is not a timing error

| | Observed | Predicted over 733 s | Ratio |
|---|---|---|---|
| **Willow** — 10 redraws per 5,000 ms | **1,410** | 1,466 | **0.962** |
| **Canopy** — 7 per 6,180 ms | **795** | 830 | **0.958** |
| **Flowers** — 10 per 6,160 ms | **1,142** | 1,190 | **0.960** |

> **All three are low by the same 4%, across three different cycle lengths.**
> A timing error would scale with the period and would not land on the same
> ratio three times. A **shorter counted interval** explains it exactly: at the
> observed rates the counters cover **≈704 s of the 733 s uptime**, consistent
> with the environment being enabled about 29 seconds after boot.
>
> **So the clocks are correct and the discrepancy is in when counting started.**
> That is also why these counts must not be read as a rate without
> `env updates`, which was not supplied.

### Avoided redraws: the sequence mechanism's claim, settled

| | |
|---|---|
| Predicted per cycle | willow **4**, canopy **7**, flowers **3** |
| Predicted over 733 s | 1,774 |
| Predicted over the implied 704 s | **1,703** |
| **Observed** | **1,699** |
| **Agreement** | **within 0.2%** |

**This is the measurement the whole E05 mechanism rested on.** Until now the
claim that a logical phase transition resolving to the frame already displayed
writes nothing was supported only by arithmetic and host tests. **1,699 avoided
redraws on hardware, against 1,703 predicted, is that claim confirmed.**

| | |
|---|---|
| What was avoided | **1,699 full-rectangle recompositions** that the obvious implementation would have performed for no visible change |
| In pixels | **≈ 3.30 million** pixels of composition and framebuffer write, not done — 563 willow × 3,139 px, 797 canopy × 1,320, 343 flowers × 1,400 |
| Skipped poses | **0 for all three vegetation elements** |

### The canopy clock is working

| | |
|---|---|
| Canopy frame changes | **795**, with **0 skipped** |
| Expected | 830 over the full uptime, 797 over the implied 704 s |
| **Conclusion** | **The canopy animation is running correctly.** Its clock, its sequence, its resting hold and its dirty-marking all behave as designed |

> **So the owner's inability to see it is an artistic finding, not a scheduling
> failure.** That was the open question in `M1A_E05_PARTIAL_ACCEPTANCE.md` §2 —
> "too subtle to judge" versus "not working" — and the telemetry settles it in
> favour of the first. **The canopy moves 195 px and that is too few.**
> `docs/art/M1A_E06A_CANOPY_REFINEMENT.md` stands, and it is now supported by
> evidence rather than inference.

### All three at rest in the snapshot is unremarkable

| | Fraction of its cycle displaying frame 0 |
|---|---|
| Willow | 68.0% |
| Canopy | 78.6% |
| Flowers | 71.4% |
| **All three simultaneously** | **38.2%** |

A snapshot catching all three at rest happens about two times in five. **It is
not evidence of anything being stuck**, and with 795–1,410 frame changes each it
could not be.

---

## 6. Architecture decision

> **The evidence does not justify a generalised environmental rendering
> scheduler. The existing staged renderer and the vegetation phase-to-frame
> mechanism are retained unchanged.**

| | |
|---|---|
| Why | The worst case was reached, cost 15,565 µs of a 33,333 µs budget, produced **0 DMA errors and 0 stall recoveries**, and the owner saw no stutter. **A scheduler exists to refuse or defer work that does not fit. This workload fits** |
| What that is, precisely | **Evidence that one is not needed**, rather than an absence of evidence that one is. The same distinction recorded at E03 and E04, now with numbers behind it |
| What would change it | A measured framebuffer write that exceeded its window, non-zero skipped poses, or a worst-case update that approached the panel frame period rather than reaching 89.8% of it with a 30 FPS target |
| **No firmware change is required by this review** | |

---

## 7. What is still unavailable

**Identified explicitly, and not reconstructed.**

| Metric | Status |
|---|---|
| **Application update rate** | **NOT SUPPLIED — but it IS measured and printed.** Checked in the source: `visual.cpp` increments `g_frames` once per update in the environment branch and `visual status` prints the derived rate. **R25 is a capture problem, not a measurement gap** — and the figure to quote is `drawn / elapsed`, since the mode is unpaced |
| `env updates` / `with a redraw` | **NOT SUPPLIED.** Without it the per-element counts cannot be turned into a rate, nor the 4,065 beam waits into a per-update figure |
| `two or more changed` / **`every element changed`** / **`most in one update`** | **NOT SUPPLIED.** This is why §3b cannot attribute the 36,308 px observation to a natural alignment rather than to `env on` |
| **Per-element changes and skipped poses for E01–E04** | **NOT SUPPLIED.** Skipped **0** is established for the **three vegetation elements only** |
| `regions, last` / `bands, last` | **NOT SUPPLIED** |
| **Dirty-list overflow flag** | **NOT SUPPLIED.** Twelve regions against a limit of 40 makes overflow very unlikely, but it is reported and was not read back |
| **Heap base and limit addresses** | **NOT SUPPLIED.** R26 is nonetheless closed — §4 explains the discrepancy without them |
| Per-region framebuffer write duration | **NOT AVAILABLE from the firmware.** Only the per-update sum exists — §3d |
| **30-minute soak** | **UNCONFIRMED.** 733 s is 12.2 minutes. **This is not a soak result and must not be cited as one** |
| Post-soak repeat of any figure | **NOT SUPPLIED** |

> **Do not claim zero skipped poses for E01–E04.** Their counters were not
> reported. The three vegetation elements are at 0; the nine others are
> **unknown**.

---

## 8. Status

| | |
|---|---|
| **The quantitative telemetry-session requirement** | **SUBSTANTIALLY MET.** Entry condition 8 of the environment gate is satisfied for every metric in §2 |
| **Risk R26** | **CLOSED** — §4 |
| Risk R25, the application rate | **STILL OPEN** — not supplied |
| Risk R39, worst-case dirty area | **CLOSED on the value, OPEN on the frequency** — §3b |
| Risk R10, long-run stability | **STILL OPEN.** 733 s is not a soak |
| **The 30-minute soak** | **NOT COMPLETE, NOT CLAIMED** |
| **Final artistic acceptance** | **NOT DECLARED.** The canopy is still rejected |
| **This session** | **THE REFERENCE BASELINE** for E06 and moving-object comparison |
| A generalised environmental scheduler | **NOT introduced.** §6 |
| Willow and flower artwork | **PRESERVED and locked** |
| Canopy refinement | **OPEN** — `docs/art/M1A_E06A_CANOPY_REFINEMENT.md` |
| Additional environmental effects | **NOT implemented, and not without owner authorisation** |

**Related:** `M1A_E05_PARTIAL_ACCEPTANCE.md` (the owner's visual review),
`M1A_OUTSTANDING_VALIDATION.md` (the register this closes most of),
`M1A_ENVIRONMENT_ACCEPTANCE_GATE.md` (condition 8),
`docs/architecture/MOVING_OBJECTS.md` (which now has a measured baseline),
`docs/art/M1A_E06_SCOPE.md` (feasibility, now anchored to measurement).
