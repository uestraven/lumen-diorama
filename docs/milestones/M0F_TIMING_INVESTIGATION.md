# M0-F Round 3 — RGB signal timing and the residual shimmer

> **OUTCOME: the owner validated `pclk 15` and reported that it ELIMINATED the
> visible shimmering.** The 15 MHz integer-divider configuration is now the
> production baseline and is selected at boot.
>
> The measured refresh rate was **57.72 Hz** against **57.726 Hz** predicted,
> which confirms the arithmetic in this document describes the hardware.
>
> **It does not confirm the mechanism.** No oscilloscope was used; the artefact
> disappearing where the arithmetic said it would is consistent with the
> explanation, not a proof of it. Panel inversion interacting with the stripe
> period was never excluded. No panel timing compliance is claimed - the
> ST7701S data sheet is not available to this project.
>
> The commensurability probes, the pad-drive sweep, the load experiment and the
> asymmetric-duty redesign of §6 are **deferred as not required**, with reasons
> in `M0_CLOSURE_CANDIDATE.md` §5. None is marked passed.

**Status: one hypothesis refuted, one weakened, one promoted to leading, one
still untested. A reversible timing experiment is implemented, and the owner has
since validated it as a practical correction.**

This continues `M0F_SHIMMER_INVESTIGATION.md` (defect B) with the owner's
pattern sweep in hand. Defect A — the character blinking — is unaffected by
anything here and its fix is untouched.

---

## 1. The evidence

From the owner, on firmware commit `81c7cfdb92e9`:

| Pattern | Severity | Period (px) | Divides 8? |
|---|---|---|---|
| `gray25` | **none** | — | — |
| `gray50` | **none** | — | — |
| `gray75` | **none** | — | — |
| `checker1` | moderate | 2 | yes |
| `checker1p` | moderate | 2 | yes |
| `checker2` | moderate | 4 | yes |
| `vstripe1` | moderate | 2 | yes |
| `hstripe1` | **slight** | 2 (vertical) | — |
| `vstripe2` | **severe** | 4 | yes |
| `vstripe4` | **severe** | 8 | yes |
| `vred1` | moderate | 2 | yes |
| `vgreen1` | moderate | 2 | yes |
| `vblue1` | moderate | 2 | yes |
| `vredgreen1` | moderate | 2 | yes |
| `gradient` | moderate | — | — |
| V01 landscape | **slight** | mixed | — |

Carried over: backlight brightness has no effect; solid white, red, green and
blue are clean; the artefact is visible directly, not only through a camera.

**Not supplied, and therefore not assumed anywhere in this document:**
framebuffer checksum (`fbhash`) readings, and any result for the staged V07
animation. Both remain outstanding.

---

## 2. Hypothesis ranking

Ordered by how well each survives the evidence. The round-2 labels are kept so
the movement is visible.

### H5 — panel inversion flicker on mid-tones · **REFUTED**

Inversion flicker is classically worst on uniform mid-tones. All three uniform
grays are clean. This was round 2's candidate B3 and it is now dead in that
form.

### H4 — coupling into the panel's two undriven inputs · **WEAKENED**

Round 2 predicted severity would track the *number of data lines switching* per
pixel. The sweep covers 5, 6, 11 and 16 switching lines at identical spatial
frequency:

| Pattern | Lines switching | Severity |
|---|---|---|
| `vred1` | 5 | moderate |
| `vblue1` | 5 | moderate |
| `vgreen1` | 6 | moderate |
| `vredgreen1` | 11 | moderate |
| `vstripe1` | 16 | moderate |

**No dependence on line count whatsoever.** A coupling or supply-bounce
mechanism should scale with simultaneous switching, and it does not. Not
excluded — `LCD_R0` and `LCD_B0` really are unrouted — but demoted from a
leading candidate to a residual one.

### H3 — panel inversion interacting with the stripe period · **PLAUSIBLE, untestable here**

Inversion artefacts are not only a mid-tone phenomenon. A vertical stripe
pattern whose period is commensurate with the panel's column-inversion pattern
produces a systematic charge imbalance that a uniform field does not, and the
classic signature is: flat fields clean, vertical stripes worst, horizontal
stripes weakly affected, severity depending on stripe period. **That matches
this sweep closely.**

It cannot be tested from here. Doing so means changing `0x21` or the inversion
selection in `0xC2`, which needs the ST7701S data sheet this project does not
have, and the brief excludes speculative panel-register changes. The two writes
are identified in `M0F_SHIMMER_INVESTIGATION.md` §4 for whoever has it.

**This is explicitly not a conclusion that the artefact is inherent to the
panel, and not a claim that it is outside LUMEN's responsibility.** It is an
untested alternative that the round-3 experiment partly discriminates: if
changing *our* pixel clock materially changes the artefact, H3 is not the
dominant cause.

### H2 — DMA starvation displacing pixels · **OPEN, UNTESTED**

A late DMA makes the data state machine stall on `pull`, holding the previous
pixel for an extra clock and displacing every pixel after it on that line. On a
flat field that is invisible; on a wide stripe it shifts an edge, which is very
visible. **That fits the wide-stripe severity as well as H1 does.**

The experiments for it were built in round 2 and **have not been run**: `load
on` to create contention, `busprio high` to give the DMA priority. They are
cheap, they take two minutes, and they are first in the round-3 guide for that
reason. PIO has no underrun status bit, so this can only be tested by
perturbation, never counted.

### H1 — the pixel clock's low phase alternates, compressing data setup · **LEADING**

Promoted, and corrected. The mechanism is not what round 2 said it was.

---

## 3. Correction to round 2

Round 2 stated, in three documents, that the data state machine "samples PCLK at
a phase that cycles over 16 pixels", leaving "roughly 11 ns of setup".

**The first half was wrong and the second was unfounded.** A PIO input change is
synchronised on system-clock edges, and PCLK transitions are themselves aligned
to system-clock edges, so the detection latency is constant — there is no
sampling-phase drift. The number was never checked by anything.

What actually varies is the **duration of the PCLK low phase**:

- The pixel clock comes from a state machine whose active loop is two
  instructions: one drives PCLK low, one drives it high. Each instruction is one
  state-machine cycle, so each PCLK phase is exactly one state-machine cycle.
- The divider is 150 MHz / 32 MHz = **4.6875**. That is exactly representable in
  the PIO's 16.8 format, so the *average* rate is exactly 16 MHz with no drift —
  which is what round 2's "the divider is EXACT" comment was about, and it is
  true.
- But 4.6875 is **not an integer**, and the hardware cannot produce a fractional
  number of system cycles. It alternates: `176/256 = 11/16` of state-machine
  cycles take 5 system cycles and 5 of every 16 take 4.

So the window the data has to settle in before the panel samples is **4 or 5
system cycles, alternating, in a pattern that repeats every 16 state-machine
cycles — 8 pixels.**

The arithmetic now lives in `engine/include/lumen/scanout_timing.h` with tests
in `tests/test_scanout_timing.cpp`, including one that pins the baseline against
the firmware's own compile-time constants. An unchecked number in a document is
how the first error survived two rounds.

---

## 4. The setup window, calculated

Setup time = PCLK low duration − (time from the real falling edge to data valid
on the pads). That latency is the GPIO input synchroniser, the cycle the `wait`
resolves in, the cycle `out pins` executes in, and the pad delay. **It is not
known to better than a cycle or two, and it is not measurable here**, so every
figure is given across latencies of 3 to 5 system cycles.

At 150 MHz one system cycle is 6.67 ns.

| Configuration | PCLK low | Setup, latency 3 | 4 | 5 |
|---|---|---|---|---|
| **Baseline** 16 MHz, ÷4.6875 | 4 **or** 5 cycles | 6.7 / 13.3 ns | **0** / 6.7 ns | **−6.7** / 0 ns |
| **Experiment** 15 MHz, ÷5 | 5 cycles, always | 13.3 ns | 6.7 ns | 0 ns |
| Diagnostic 12.5 MHz, ÷6 | 6 cycles, always | 20.0 ns | 13.3 ns | 6.7 ns |
| Waveshare 16 MHz, ÷7.5 at 240 MHz | 7 **or** 8 cycles | 16.7 / 20.8 ns | 12.5 / 16.7 ns | 8.3 / 12.5 ns |

Three conclusions hold for **every** latency in the range, which is what makes
them worth acting on:

1. The baseline has **two** setup windows differing by exactly one system clock.
   The experiment has **one**.
2. The experiment's single window equals the baseline's **better** one. An
   integer divider does not create margin; it removes the worse of two.
3. Waveshare's configuration is wider than either of ours, in both of its
   phases. Their system clock is faster, and the latency that eats into setup is
   counted in system clocks — so the same PIO program has more margin there.
   **That is not an argument for overclocking**, which stays excluded. It is why
   a lower pixel clock at the rated frequency is the remedy available to us.

Hold time is the PCLK high phase *plus* the same latency, so it is always
comfortable. This is a setup-side problem or nothing.

### Does H1 explain the severity ordering?

Partly, and the part it does not explain is worth stating plainly.

**What it explains well.** Errors can only occur where the data changes between
adjacent pixels of a row. Uniform fields never change → clean ✓. Horizontal
stripes change once per line → slight ✓. Gradients change at carry boundaries,
where several bits flip at once, so a mis-sample is a large error rather than one
LSB → moderate ✓. The pattern drifts frame to frame because a frame is 519,689
state-machine cycles and 519,689 mod 16 = 9, so every frame starts the long/short
pattern at a different point → temporal shimmer rather than a fixed artefact ✓.

**What needs an extra step.** `vstripe2` and `vstripe4` are *severe* while
`vstripe1` is only *moderate*, and a naive "more transitions, more errors" model
predicts the opposite. Two effects plausibly account for it, and this document
does not claim to distinguish them:

- **Coherence.** The long/short pattern repeats every 8 pixels. A stripe period
  that divides 8 puts every one of its edges at the *same* point in that
  pattern, on every line — so either all of those edges are mis-sampled or none
  are, and the error moves as a coherent block as the frame phase drifts.
  `vstripe4` has period 8, exactly the pattern length. `vstripe1` has period 2,
  so its errors are dense but spatially uniform.
- **Perceptibility.** One wrong pixel at the edge of a 4-pixel stripe modulates
  that stripe's apparent width by 25%. The same wrong pixel in a 1-pixel stripe
  field is a single inverted pixel of 0.19 mm among many. Severity as reported is
  a perceptual judgement, not an error rate, and it should not be read as one.

**This gives H1 a prediction nothing panel-side makes**: severity should depend
on whether the stripe period divides **8 pixels**, not on stripe width
monotonically. Five new patterns test exactly that — see §6.

---

## 5. Integer-divider feasibility

Every item the brief asked to verify before implementing.

### PIO instruction sequences — verified from the source

`firmware/hal/rgb_scanout.pio`, active region of `lumen_hsync`:

```
active:
    nop side 0b01          ; PCLK low  - 1 SM cycle
    jmp x--, active side 0b11   ; PCLK high - 1 SM cycle
```

Two state-machine cycles per pixel, confirming SM clock = 2 × pixel clock. Each
porch loop is `set x, T` then a `jmp x--` loop running T+1 times. Five
single-cycle instructions sit between the loops, so a line is
`2 × 508 + 5 = 1021` state-machine cycles — already accounted for in
`display_timing.h` and now asserted against the engine's arithmetic.

### Precise timing

| Quantity | Baseline | ÷5 experiment | Change |
|---|---|---|---|
| Divider | 4 + 176/256 | 5 + 0/256 | integer |
| SM clock | 32.000 MHz | 30.000 MHz | −6.25% |
| Pixel clock | 16.000 MHz | 15.000 MHz | −6.25% |
| Line period | 31,906 ns | 34,033 ns | +6.67% |
| Frame period | 16.240 ms | 17.323 ms | +6.67% |
| **Refresh** | **61.575 Hz** | **57.726 Hz** | −3.85 Hz |
| Vertical blanking | 925 µs | **986 µs** | +6.6% |
| Scanout bandwidth | 28.3 MB/s | 26.6 MB/s | −6.25% |
| FIFO slack, 8 entries | 500 ns | 533 ns | +6.6% |

All asserted in `tests/test_scanout_timing.cpp`.

### ST7701S and panel limits — **UNVERIFIED, and this is a real gap**

The ST7701S data sheet is not available to this project
(`docs/hardware/SOURCES.md` records where to obtain it). So:

- The panel's **maximum** RGB pixel clock is unknown. Irrelevant here: 15 MHz is
  *below* the 16 MHz that demonstrably drives this panel, and a lower pixel
  clock is the safe direction for a parallel RGB interface.
- The panel's **minimum** refresh rate is unknown. 57.7 Hz is close to the
  baseline's 61.6 Hz and well above the ~50 Hz region where flicker becomes a
  problem in its own right. The ÷6 diagnostic at 48.1 Hz is *below* that, which
  is why it is labelled a diagnostic and not a candidate.
- The panel's required **data setup time** is unknown. This is the quantity the
  whole hypothesis is about, and not having it is why H1 cannot be confirmed by
  calculation — only by whether the change helps.

### Setup and hold — §4 above. Input synchroniser latency — accounted for as a range, never as a single number.

### State-machine phase relationships

Only the `hsync` state machine's divider changes. The other three run at divider
1.0 and are edge followers:

| SM | Follows | Effect of a slower PCLK |
|---|---|---|
| `vsync` | counts IRQ 2 from `hsync` | none; it counts lines, not time |
| `rgb_de` | waits on VSYNC, HSYNC, PCLK pins | none; it counts edges, and resynchronises to VSYNC every frame |
| `rgb` | waits on DE and PCLK | **more** slack: 10 system cycles per pixel instead of 9.4, for a 5-instruction loop |

So the phase relationships are not merely preserved, they improve. And because
`rgb_de` re-locks to VSYNC at the top of every frame, a mid-frame divider change
cannot desynchronise DE permanently — one malformed frame, then correct.

### HSYNC, VSYNC, DE timing

Unchanged in **cycles** — the porch counts are the same integers. Every interval
scales by +6.67% in time. Since the interface is driven in DE mode, where the
controller takes the active window from DE rather than from its own porch
registers, the existing discrepancy D3 in `HARDWARE_REFERENCE.md` is unaffected.

### Blanking recalculated

29 blanking lines × 34,033 ns = **986 µs**, up from 925 µs. The staged-update
commit path reads this figure from the active configuration at run time, so the
"does the worst write fit in blanking" check stays honest after a switch.

### DMA transfer pacing and restart

- Pacing is by DREQ from the PIO TX FIFO, so the DMA slows with the pixel clock
  automatically. No change needed.
- `TRANS_COUNT` is 230,400 transfers regardless of rate, and it reloads
  automatically on each trigger (RP2350 datasheet 12.6.2).
- The re-arm happens in the vertical blanking interrupt, which is now 61 µs
  longer. Strictly more slack.
- Error-flag recovery (§12.6.7.2) is rate-independent.

### Conclusion

**÷5 is feasible, reversible, and the only integer divider at 150 MHz that keeps
the refresh rate above 50 Hz.** Each further step buys one system clock of setup
and costs about 9.6 Hz:

| Divider | Pixel clock | Refresh | Setup at latency 4 |
|---|---|---|---|
| 4.6875 | 16.0 MHz | 61.58 Hz | 0 / 6.7 ns alternating |
| **5** | **15.0 MHz** | **57.73 Hz** | **6.7 ns constant** |
| 6 | 12.5 MHz | 48.11 Hz | 13.3 ns constant |
| 7 | 10.7 MHz | 41.23 Hz | 20.0 ns constant |

### An alternative that was considered and rejected

**128 MHz system clock with divider 4.** Exactly integer, and it keeps 16 MHz
and 61.6 Hz — which sounds strictly better until the arithmetic is done. The
latency that eats into setup is counted in system clocks, so slowing the system
clock lengthens it: the setup window comes out *narrower* than ÷5 at 150 MHz,
and the CPU loses 15% of its throughput. Asserted in
`timing.an_integer_divider_at_a_slower_system_clock_is_worse_not_better`.

---

## 6. If ÷5 is not enough

Two further steps, in order of preference. Neither is implemented; both are
costed here so the decision is evidence-driven rather than exploratory.

### Asymmetric PCLK duty — the preferred follow-up

Setup depends only on the **low** phase. Nothing requires the two phases to be
equal. Recasting the active loop to three instructions per pixel — two holding
PCLK low, one holding it high — gives:

| | Value |
|---|---|
| State-machine clock needed | 3 × 16 MHz = 48 MHz |
| Divider at 150 MHz | 3.125 = 3 + 32/256, exactly representable |
| PCLK low | 2 SM cycles = 6 or 7 system cycles |
| **Setup at latency 4** | **13.3 ns worst case, 20 ns best** |
| Pixel clock | **16 MHz, unchanged** |
| Refresh | ~61.7 Hz, essentially unchanged |

So it roughly doubles the margin relative to ÷5 **and** keeps the refresh rate.
The cost is that it modifies `rgb_scanout.pio` — the one part of the system with
no test coverage, inherited bit-for-bit from a vendor implementation known to
work on this panel. The porch loops have to be recast in three-cycle units too,
and the line period recomputed.

That is a change worth making on evidence and not on a hypothesis, which is
precisely why ÷5 — one divider value, no PIO edit — goes first.

### A lower pixel clock than 15 MHz

`pclk 12` exists as a dose-response diagnostic. If 12.5 MHz clears the artefact
and 15 MHz does not, setup margin is the mechanism and we know roughly how much
is needed, which would justify the PIO change above. Its 48.1 Hz refresh may
flicker for unrelated reasons, and the guide says so.

---

## 7. What was implemented

| | |
|---|---|
| `pclk 16 \| 15 \| 12` | Switches the pixel clock by changing one PIO divider. Reversible, no reinitialisation, no panel writes. |
| `signal` | Now reports the **active** configuration, the PCLK low phase in system cycles, whether it alternates, the 8-pixel pattern, and the calculated setup window across latencies 3–5 — labelled as arithmetic, not measurement. |
| `display`, `visual status` | Refresh rate, line period, blanking window and bandwidth now come from the active configuration, so a report cannot quote the baseline while the board runs the experiment. |
| 5 new patterns | `vstripe3`, `vstripe5`, `vstripe6` (periods 6, 10, 12 — do **not** divide 8) and `vstripe8`, `vstripe16` (periods 16, 32 — exact multiples of 8). |
| `engine/.../scanout_timing.h` | The arithmetic, with 15 tests, cross-checked against the firmware's compile-time constants. |

The beam-aware staged commit and the vblank timeout now use the live line and
frame periods. At 15 MHz a line is 34.0 µs rather than 31.9; a budget computed
from the baseline would have expired while the beam was still inside the band.

### The commensurability experiment

| Pattern | Period | Divides 8? | H1 predicts | H3 (inversion) predicts |
|---|---|---|---|---|
| `vstripe1` | 2 px | yes | dense, moderate | depends on inversion period |
| `vstripe2` | 4 px | yes | coherent, severe | " |
| `vstripe3` | 6 px | **no** | **less coherent → milder** | no reason to differ from 2 or 4 |
| `vstripe4` | 8 px | yes | maximally coherent, severe | " |
| `vstripe5` | 10 px | **no** | **milder** | " |
| `vstripe6` | 12 px | **no** | **milder** | " |
| `vstripe8` | 16 px | yes | severe | " |
| `vstripe16` | 32 px | yes | severe | " |

**If severity follows the "divides 8" column, the artefact is locked to our
pixel clock and H1 is confirmed.** If it follows stripe width smoothly, or
tracks something else entirely, H1 is wrong and H3 or H2 moves up. Every period
divides 480 exactly, so no probe has a truncated stripe at the right edge to
confound the judgement.

This costs five patterns and ten minutes of the owner's time, and it is the
cheapest decisive experiment available.

---

## 8. Preserved

| | |
|---|---|
| Staged dirty-region composition | unchanged |
| Staging buffer | 11,520 B, unchanged |
| Framebuffer | one, native RGB565, 460,800 B |
| Resolution | 480 × 480 native |
| System clock | 150 MHz, rated |
| Animation behaviour | unchanged |
| SRAM reserve | 19,984 B uncommitted after the 16 KiB minimum |
| Artwork | untouched; no detail reduced to hide anything |
| Panel registers | not written |
| External PSRAM | none |

Static SRAM grew by 36 bytes — one `ScanoutTiming` for the active
configuration. Flash grew by 5,244 bytes.

---

## 9. Electrical measurement limitations

Stated plainly, because several figures above look like measurements and none of
them is:

- **Every setup and hold figure in this document is arithmetic** over the PIO
  programs and the system clock. Nothing was measured.
- **Measuring the real data-to-clock relationship needs an oscilloscope or logic
  analyser** on the panel's data bus and PCLK. This project has neither, and the
  signals are on a board-to-panel flex that is not accessible without
  disassembly.
- **The input synchroniser latency, the pad output delay and the panel's
  required setup time are all unknown** to within a cycle or two. That is why
  every figure is a range and why the conclusions are stated as differences
  between configurations rather than as absolute margins.
- **The ST7701S data sheet is not available**, so the panel's pixel-clock and
  setup limits cannot be checked against a specification.
- **Severity ratings are subjective judgements** by one observer, on one panel,
  in one lighting condition. They are ordinal, not metric: "severe" is not twice
  "moderate".
- **No photometric measurement** of brightness or contrast was taken.

---

## 10. Outstanding

- `fbhash` has never been run. Until it is, "the framebuffer is not being
  written during a static pattern" rests on reading the source rather than on
  evidence. It is the first item in the round-3 guide.
- `load`, `busprio`, `pads drive` and `pads slew` have never been run. H2 is
  untested and cheap to test.
- The staged V07 animation has never been reported on. Defect A's fix is
  therefore unvalidated.
- Whether ÷5 changes anything.
- Whether severity follows the commensurability prediction.
