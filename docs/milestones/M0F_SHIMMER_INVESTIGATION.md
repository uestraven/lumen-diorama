# M0-F Defect B — Fine shimmering on detailed imagery

> **SUPERSEDED IN PART by `M0F_TIMING_INVESTIGATION.md`, which has the owner's
> pattern sweep.**
>
> Two things in this document are wrong and are corrected there:
>
> 1. **B1's mechanism.** This document says the data state machine "samples PCLK
>    at a phase that cycles over 16 pixels". It does not: PIO inputs are
>    synchronised on system-clock edges and PCLK transitions are aligned to them,
>    so the detection latency is constant. What actually varies is the PCLK LOW
>    PHASE DURATION - 4 or 5 system cycles, alternating, in an 8-pixel pattern -
>    because the divider is 4.6875 and the hardware cannot produce a fractional
>    number of cycles.
> 2. **The "roughly 11 ns of setup" figure.** Unfounded, and nothing checked it.
>    The corrected arithmetic gives two alternating windows differing by exactly
>    one system clock, the shorter of which is about **zero** at the most likely
>    latency. It now lives in `engine/include/lumen/scanout_timing.h` with tests.
>
> Also: **B3 (panel inversion on mid-tones) is refuted** - all three uniform
> grays are clean - and **B4 (coupling into the undriven inputs) is weakened** -
> severity does not vary with the number of switching data lines.
>
> The rest of this document, in particular what it rules out and why, stands.

**Status: NOT a rendering defect. Four candidate causes in the signal path, none
confirmed, each with a prediction the static pattern suite tests. No corrective
change has been made, because making one before knowing which mechanism applies
would be guessing.**

Investigated separately from the character blinking
(`M0F_BLINK_INVESTIGATION.md`). The two are not assumed to share a cause, and
the evidence says they do not: the blinking is produced by code that writes the
framebuffer, and this is present when no code writes to the framebuffer at all.

---

## 1. The evidence

From the owner's physical validation:

| Observation | Consequence |
|---|---|
| Present in V01 and V02 — static image, composed once | The framebuffer contents are not changing. Whatever moves is downstream of the framebuffer. |
| Resembles **fine shimmering across the whole image**, not moving bands or geometric distortion | Not a frame-rate or sync artefact; not a scaling artefact. |
| **Unaffected by backlight brightness** | Not backlight PWM modulation. |
| **Absent** from the solid white, red, green and blue screens | Content-dependent. Whatever the mechanism, it needs detail to show. |

That last line is the most informative thing in the report, and it is what the
pattern suite is built around.

---

## 2. What this rules out immediately

**The renderer.** In V01 the scene is composed once and `visual_tick` returns
immediately on every subsequent iteration; nothing writes to the framebuffer
again. That is now also checkable empirically rather than by reading the source:

```
fbhash          (wait a few seconds)        fbhash
```

Two identical CRC-32 values over the 460,800-byte framebuffer prove the
firmware is not touching it. If the image shimmers while that value is
constant, **no change to any drawing code can affect it.** The owner is asked to
record this before anything else in the shimmer section of the guide.

**The backlight.** Brightness is a PWM duty cycle at 5 kHz from an exact integer
divider. Changing the duty cycle does not change the shimmer, and a PWM artefact
would show on a flat field as readily as on detail — more readily, since there
would be nothing else to look at.

**Day/night palette scaling.** Not present in any V-mode or pattern. The
palettes are unlit and fixed.

**Scanout faults.** Zero DMA errors and zero stall recoveries. That means the
transfers completed. It is **not** evidence that the picture was correct, and is
not used as any here.

---

## 3. Why "detail shimmers, flat colour does not" is such a strong clue

On a uniform field, the 16 data lines carry the same value for every pixel of
every frame: they never transition. Three whole classes of fault become
invisible:

- A marginal data setup or hold time has nothing to sample wrongly, because the
  data is not changing when the clock arrives.
- A pixel-clock slip displaces a run of identical pixels, which looks like
  nothing at all.
- Crosstalk between adjacent data lines requires an edge to couple from.

On detailed content all three become visible. So the question is not "why does
detail shimmer" but "which of these is it", and they differ in *which kinds* of
detail they affect.

---

## 4. The candidates, with predictions

### B1 — Marginal RGB data setup time at the panel's inputs

The pixel data path, from `firmware/hal/rgb_scanout.pio`:

```
colour_out:
    pull block
    wait 0 pin 7       ; PCLK low
    out pins, 16       ; drive the new pixel
    wait 1 pin 7       ; PCLK high: the panel samples here
    jmp x--, colour_out
```

Data is driven just after PCLK falls and sampled when PCLK rises, half a pixel
clock later — 31.25 ns at 16 MHz. From that nominal 31.25 ns, subtract how long
the state machine takes to notice that PCLK went low: a PIO input passes through
a two-stage synchroniser, and the `out` is the next instruction, so roughly
three system clocks. **At 150 MHz that is about 20 ns, leaving on the order of
11 ns of setup.**

And it is not constant. The two state machines run on unrelated divisions of the
same system clock:

| State machine | Clock | Divider |
|---|---|---|
| `hsync` — generates PCLK | 32 MHz | 4.6875 |
| `rgb` — drives the data | 150 MHz | 1.0 |

150 / 32 = 4.6875 is not an integer, and a PIO fractional divider does not
produce a clean clock — it alternates between 4- and 5-cycle periods so the
*average* is right. 176/256 = 11/16, so the pattern repeats every 16 pixel
clocks: 11 long periods and 5 short ones, 75 system cycles in total.

The consequence is that the delay between the real PCLK edge and the `out pins`
that follows it **varies from pixel to pixel in a pattern with a 16-pixel
horizontal period**, by up to one system clock — 6.67 ns. And since a line is
508 pixel clocks and 508 mod 16 = 12, the pattern shifts by 12 phases per line,
so it forms a diagonal that moves from frame to frame.

A diagonal, moving, pixel-level pattern is a fair description of "fine
shimmering across the entire image".

**What is NOT known:** the ST7701S's required data setup time. This project does
not have the ST7701S data sheet (`docs/hardware/SOURCES.md` records where to
obtain it). Without it, 11 ns cannot be called marginal or adequate — only
thin enough to be worth testing. **This is an inference from our own code, not a
violation of a published specification.**

**Prediction.** An error requires the data lines to change between adjacent
pixels *of the same row*.

- 1-pixel **vertical** stripes: data toggles on every pixel clock → worst case.
- 1-pixel **horizontal** stripes: data constant along each row, changing only
  once per line → should be **clean**.
- Uniform fields: clean.

**The vstripe1 / hstripe1 comparison is the decisive measurement of this whole
investigation.** The two patterns have identical colours, identical contrast and
identical feature size, and differ only in orientation. If vertical shimmers and
horizontal does not, the cause is in the per-pixel data timing. If both shimmer
equally, it is not.

### B2 — Pixel-clock slips from DMA starvation

The scanout DMA feeds an 8-entry PIO FIFO. If it is ever late, the state machine
stalls on `pull block`, holds the previous pixel for an extra clock, and every
pixel after it on that line is displaced by one. **PIO has no TX-underrun status
bit**, so this cannot be counted — only reasoned about and tested.

The DMA currently runs at **default bus priority**, which means the processor can
win arbitration against it. Nothing in the firmware raised it.

**Prediction.** Content-dependent in the same way as B1 (invisible on flat
fields), but **orientation-independent**, and — the discriminator —
**load-dependent**. A timing marginality does not care what the processor is
doing; bus contention does.

**Experiments.** Hold `pat vstripe1`, then:

```
load on          generate flash and SRAM traffic competing with the DMA
busprio high     raise the scanout DMA above the processor
```

If `load on` makes it worse, or `busprio high` makes it better, this is the
mechanism. Both are documented RP2350 features and reversible.

### B3 — Panel inversion

The initialisation sequence sends `0x21` (Display Inversion On) and, in the
vendor command set, `0xC2` = `{0x31, 0x05}` — which on the ST7701S is the
inversion-selection register.

Inversion flicker is classically worst on **uniform mid-tones** and is
orientation-independent. The suite therefore includes four uniform intermediate
fields (25%, 50%, 75% gray and an intermediate colour) specifically to test it.

**Prediction.** If uniform mid-gray shimmers, inversion is implicated and the
pattern of which tones are affected says so. If the mid-grays are clean and only
fine detail shimmers, inversion is not the explanation.

**Not changed, deliberately.** Without the ST7701S data sheet the bit fields of
`0xC2` cannot be read, and the brief rules out speculative modification of panel
registers. If the grays shimmer, the next step is the data sheet or Waveshare —
not guessing at a register value. `0x21` and `0xC2` are recorded here so that
whoever has the data sheet knows exactly which two writes to look at.

### B4 — Coupling into the panel's two undriven colour inputs

The panel is configured for **18-bit RGB666** (`COLMOD` = `0x60`) but this board
routes only **16** of its 18 colour inputs: the schematic's `LCD_R0` and
`LCD_B0` nets do not appear on any GPIO. The firmware therefore drives 16 lines
and two of the panel's inputs are not driven by anything we control.

Whether they are tied off on the panel's own flex or left floating is **not
visible in the published schematic**, and no schematic exists for the non-touch
variant at all. If they float, they sit next to sixteen lines that switch at up
to 16 MHz, and capacitive coupling would drive them to follow whatever the
neighbouring lines do. The result would be the least significant bit of red and
blue flickering in a way that depends on the surrounding content: about 1.6% of
full scale, which is a fair description of a *fine* shimmer, and invisible on a
flat field because the neighbouring lines are not switching.

**Prediction, and it is the useful one:** this mechanism and B1 respond to drive
strength in **opposite directions**.

| Change | If B1 (setup marginality) | If B4 (coupling) |
|---|---|---|
| `pads drive 12` + `pads slew fast` | **better** — data settles sooner | **worse** — coupling scales with dV/dt |
| `pads drive 2` + `pads slew slow` | worse | better |

So the direction of the change identifies the mechanism, whichever it is. Pad
drive strength and slew rate are RP2350 pad settings on our own outputs; nothing
is written to the panel.

The suite also includes patterns that hold the spatial frequency constant while
changing **how many data lines toggle** per pixel: black/white stripes toggle
all 16, red/black 5, green/black 6, red/green 11, and mid-gray against one step
brighter only 3. If severity tracks the number of switching lines rather than
the spatial frequency, that points at coupling or supply bounce rather than at
sampling time.

---

## 5. Comparison with the manufacturer's implementation

The PIO programs and the initialisation sequence are Waveshare's, reproduced
deliberately and unchanged. One thing is different, and it is ours:

**Waveshare's examples run the system clock at 240 MHz. LUMEN runs at 150 MHz,
the rated maximum.**

That decision stands — overclocking is excluded by the project's constraints and
is not revisited here. But it has a consequence for exactly the quantity B1 is
about:

| | Waveshare, 240 MHz | LUMEN, 150 MHz |
|---|---|---|
| System clock period | 4.17 ns | 6.67 ns |
| PCLK-edge detection latency (≈3 cycles) | ≈12 ns | ≈20 ns |
| Resulting data setup before the sampling edge | ≈19 ns | ≈11 ns |
| Pixel-to-pixel variation in that figure | ±4.2 ns | ±6.7 ns |
| `clk_sys / hsync_sm_clk` | 7.5 | 4.6875 |

So the manufacturer's configuration has roughly **70% more data setup margin and
40% less variation in it** than ours, for the same panel and the same PIO
program. If B1 is the mechanism, that difference is a sufficient explanation for
why Waveshare's demo does not show the artefact and ours does — and it would
mean the rated-clock decision has a visible cost that has to be paid for in
another currency.

Those currencies, if B1 is confirmed:

1. Pad drive strength and slew rate — already available at run time, no
   structural change, test it first.
2. Restructure the data state machine so the data-to-clock phase is
   deterministic instead of being recovered by sampling PCLK. This is the real
   fix for a phase-drift problem and it does not need a faster clock. It is a
   change to the one part of the system with no test coverage and a known-good
   vendor implementation, so it needs the panel in front of us and a reason.
3. Reduce the pixel clock, widening every margin proportionally at the cost of
   refresh rate. 16 → 12 MHz would give about 46 Hz, which may introduce
   flicker of its own.

**None of these is implemented.** Option 1 is exposed as a diagnostic so the
owner can tell us whether it helps; 2 and 3 are recorded as candidates, and 3 is
noted here rather than built because a diagnostic that lowers the refresh rate
confounds the measurement it is meant to inform.

---

## 6. The static pattern suite

26 patterns, `pat list` to see them, `pat <name>` to hold one. Each is rendered
**once** in **physical** pixels — not logical: a "1-pixel checkerboard" drawn
through the 2x logical system would be a 2-pixel checkerboard on the glass and
would not ask the question. Fixed backlight, no palette animation, no
subsequent writes.

| Group | Patterns | Probes |
|---|---|---|
| Baseline uniform | `black` `white` `red` `green` `blue` | That a flat field is still, confirming the owner's report |
| Uniform mid-tone | `gray25` `gray50` `gray75` `teal` | B3 inversion |
| Chequerboards | `checker1` `checker1p` `checker2` `checker4` | Spatial-frequency dependence |
| Vertical stripes | `vstripe1` `vstripe2` `vstripe4` | B1 — data toggles along the row |
| Horizontal stripes | `hstripe1` `hstripe2` `hstripe4` | B1 — data constant along the row |
| Line count | `vred1` `vgreen1` `vblue1` `vredgreen1` `vlow1` | B4 — severity against number of switching lines |
| Realistic | `gradient` `texture` | Subjective judgement on representative content |

Every pattern's exact RGB565 values are printed when it is selected and listed
by `pat list`, so a result can be reproduced and quoted. The values are
host-tested against the pixels actually drawn — a pattern whose printed values
did not match its pixels would produce a confidently wrong conclusion.

### Reading the results

| If this shimmers | And this does not | Then |
|---|---|---|
| `vstripe1` | `hstripe1` | **B1.** Per-pixel data timing. Try `pads` next. |
| `vstripe1` and `hstripe1` equally | uniform fields | **B2 or B4.** Try `load on` and `busprio high`. |
| `gray50` | — | **B3.** Panel inversion. Needs the data sheet. |
| in proportion to switching lines | — | **B4.** Coupling or supply bounce. |
| everything, including `white` | nothing | Contradicts the earlier report; start again. |

### If no pattern shimmers

That is a real possible outcome and it is not a failure. It would mean the
artefact needs content more complex than any of these — in which case `texture`
and the V01 diorama are the stimuli, and the next question is which *feature* of
them matters.

---

## 7. What has been implemented

| | |
|---|---|
| `pat` | 26 static patterns, rendered once and held |
| `fbhash` | CRC-32 of the framebuffer, to prove the image is held, not redrawn |
| `signal` | Pad, bus and pixel-clock parameters, including the phase analysis above |
| `pads drive 2\|4\|8\|12` | Pad drive strength on the 16 data lines, PCLK, DE, HSYNC, VSYNC |
| `pads slew fast\|slow` | Pad slew rate on the same pins |
| `busprio high\|default` | Scanout DMA bus priority |
| `load on\|off` | Flash and SRAM traffic competing with the scanout DMA |

All default to the hardware's own defaults, recorded rather than changed, so the
existing M0 evidence remains comparable. Nothing writes to the panel.

### What has deliberately not been done

- **No panel register writes.** No voltage, charge-pump, gamma or inversion
  changes. The two inversion-related writes are identified for whoever has the
  data sheet.
- **No overclocking.** 150 MHz, rated.
- **No resolution change.** Native 480x480.
- **No PIO restructuring.** The programs remain bit-identical to the vendor's.
  Changing the one part of the system with no test coverage, on a hypothesis, on
  hardware we cannot observe, would be the wrong order of operations.
- **No claim that the artefact is inherent to the panel.** That conclusion needs
  evidence, not elimination, and the suite is how it would be obtained.

---

## 8. Honest limits

- **Every brightness and shimmer finding in this round is a subjective physical
  observation.** No photometer, no oscilloscope, no logic analyser. There is no
  way from here to measure a setup time or a luminance, and none is claimed.
- **The ST7701S data sheet is not available to this project**, so B1's 11 ns and
  B3's register fields cannot be checked against a specification.
- **No schematic exists for the non-touch board.** Whether `LCD_R0` and `LCD_B0`
  are floating or tied is unknown, and B4 depends on it.
- **Host tests say nothing about any of this.** They verify that the patterns are
  what they claim to be. Whether the glass shimmers is the owner's observation
  and nobody else's.
- **A confirmed cause is not promised.** The honest possible outcomes include
  "it is the panel", and if that is where the evidence points, it will be stated
  with the evidence rather than by elimination.
