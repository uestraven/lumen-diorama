# LUMEN M0-F Round 3 — RGB Signal Timing Experiment

**Pre-release. Diagnostic firmware only — this is not a LUMEN product build.**

Target hardware: **Waveshare RP2350-LCD-4, non-touch variant.**

Your pattern sweep moved this a long way. It killed one theory outright,
weakened another, and pointed at something specific in our own pixel clock —
which this build lets you switch with one command.

---

## ⚠ Nothing is marked passed

All round-3 criteria (T1–T7, X1–X5) are **PENDING**, as are B1–B7 from round 2,
which have never been reported on. Only what you see on the glass can change
that.

| Gate | Status |
|---|---|
| **M0 Gate A** | **PASS** |
| **M0 Gate B** | **PENDING** |
| **M0-F** | **ROUND 3, awaiting physical validation** |
| **M0** | **OPEN** |
| **M1** | **NOT STARTED** |

---

## What your results established

| Your finding | What it settles |
|---|---|
| `gray25`, `gray50`, `gray75` all clean | The panel is **not** flickering on mid-tones. One theory dead. |
| Red, green, blue, red/green and black/white stripes **all moderate** | Severity does **not** depend on how many data lines change. Second theory weakened — it predicted exactly that dependence. |
| Vertical stripes worse than horizontal | The artefact needs data changing **along a row**, which is a pixel-clock property. |
| `vstripe2` and `vstripe4` **severe**, `vstripe1` only moderate | Unpredicted, and now the most informative clue in the set. |

### The leading explanation, and a correction

Our pixel clock comes from a divider of **4.6875**. That is exact as an average —
16 MHz with no drift — but it is not a whole number, and the hardware cannot
produce a fractional number of processor cycles. So it alternates: **11 of every
16 clock phases last 5 processor cycles and 5 of them last 4.**

The low phase is the window the panel's data has to settle in before it samples.
So that window alternates by one processor cycle — 6.7 ns — and at the most
likely latency **the short one is about zero**.

**Round 2 told you this differently and got it wrong.** It said the data state
machine sampled the clock at a drifting phase, and quoted "roughly 11 ns of
setup". Neither was right, and nothing checked the number. The corrected
arithmetic now lives in code with 15 tests on it, cross-checked against the
firmware's own constants. The correction is recorded in place in
`M0F_TIMING_INVESTIGATION.md` §3 rather than quietly swapped out, because the
old figure was quoted to you.

### And the thing that explains `vstripe2`

The long/short pattern repeats every **8 pixels**. A stripe pattern whose period
divides 8 puts every one of its edges at the same point in that pattern, so the
errors line up and move as a block — far more visible than the same number of
errors scattered about. 2-pixel stripes have a 4-pixel period; 4-pixel stripes
have an 8-pixel period. **Both divide 8.**

That is a prediction nothing panel-side makes, and five new patterns test it.

---

## The experiment

```
pclk 16     baseline: divider 4.6875, 16 MHz, 61.58 Hz, window alternates
pclk 15     divider 5, 15 MHz, 57.73 Hz, window constant   <- the experiment
pclk 12     divider 6, 12.5 MHz, 48.11 Hz, diagnostic only
```

One command. Nothing else changes — same picture, same colours, same backlight,
same panel initialisation, same rendering, same power. Switch back and forth as
often as you like.

An integer divider does **not** create margin out of nothing: it removes the
worse of the two windows, so every pixel gets what 11 in 16 got before.

| Configuration | Window | Setup at the most likely latency |
|---|---|---|
| 16 MHz, ÷4.6875 | 4 **or** 5 cycles | **0** or 6.7 ns, alternating |
| 15 MHz, ÷5 | 5 cycles always | 6.7 ns, constant |
| 12.5 MHz, ÷6 | 6 cycles always | 13.3 ns, constant |
| Waveshare, 240 MHz | 7 or 8 cycles | 12.5 or 16.7 ns |

Divider 5 is the **only** integer divider at 150 MHz that keeps the refresh rate
above 50 Hz. Each further step buys one cycle of margin and costs about 9.6 Hz.

**Expect one glitched frame at the instant you type `pclk 15`** — the clock
changes mid-line and the panel re-locks on the next frame. A single flicker then
is normal; anything that persists is not.

---

## Artifact

| | |
|---|---|
| File | `lumen-m0.uf2` |
| Size | 239,616 bytes |
| **SHA-256** | `cfefebe784e04bae22381f2d47ad034930d536c5ebc716b1a96894471b1b29ae` |

```powershell
Get-FileHash .\lumen-m0.uf2 -Algorithm SHA256 | Format-List
```

Must match exactly. Different from v0.0.3 — a different binary, as expected.

---

## Provenance

| | |
|---|---|
| Built from commit | `747eae2d16858b95c6b111bc1905b9a9b38916db` |
| Commit read back from the ELF | `747eae2d1685` ✓ |
| Working tree at build time | clean (excluding `dist/`) |

**Reproducible:** byte-identical across two clean builds from separate build
directories.

---

## Build

| | |
|---|---|
| Toolchain | Arm GNU 14.2.Rel1 (GCC 14.2.1, binutils 2.43.1) |
| SDK | Pico SDK 2.3.1 (`079c6f39`), TinyUSB `86ad6e56` |
| System clock | **150 MHz — rated maximum, NOT overclocked** |
| Flash | 111,552 B (0.66% of 16 MB) |
| SRAM | 487,920 B of 512 KiB (93.06%), **36,368 B free** |
| — framebuffer / staging band | 460,800 / 11,520 B |
| Uncommitted after the 16 KiB reserve | 19,984 B |
| Host tests | **345/345**, 17,319,251 assertions, clean under ASan + UBSan + LSan |
| Warnings | 0, with `-Werror` |

Unchanged: one framebuffer, the 11,520-byte staging band, 480×480 native, 150
MHz, the animation behaviour, no PSRAM. Static SRAM grew by 36 bytes.

---

## New commands

```
pclk 16 | 15 | 12 | status     pixel clock; `status` shows the derived timing
pat vstripe3 | vstripe5 | vstripe6     periods 6, 10, 12 px - do NOT divide 8
pat vstripe8 | vstripe16               periods 16, 32 px - exact multiples of 8
signal                         now shows the ACTIVE configuration, the clock
                               phase in processor cycles, whether it alternates,
                               and the calculated setup window
```

`display` and `visual status` now report the refresh rate, line period, blanking
window and bandwidth of the **active** configuration, so a report cannot quote
the baseline's numbers while the board runs the experiment.

---

## Assets

| File | What it is |
|---|---|
| `lumen-m0.uf2` | **The firmware to flash** |
| `M0F_VISUAL_VALIDATION_3.md` | **Start here.** The round-3 guide |
| `M0F_VISUAL_VALIDATION_2.md` | Round 2, with your pattern results recorded |
| `M0_PHYSICAL_VALIDATION.md` | The original 18-test functional matrix |
| `SHA256SUMS.txt`, `BUILD_METADATA.txt` | Checksums and provenance |

---

## What to do — about 45 minutes, in this order

**Part 1, 10 minutes.** Two things that have never actually been measured: both
`fbhash` values, and whether processor load (`load on`) or bus priority
(`busprio high`) changes anything. These are cheap and could make Part 2
unnecessary.

**Part 2, 15 minutes.** The eight stripe periods — does "divides 8" predict
severity? — then `pclk 16` against `pclk 15` on eight patterns in priority
order.

**Part 3, 15 minutes.** Representative imagery and the animation, recorded
**separately** from the stripe patterns. A residual artefact in a pathological
stripe pattern is not treated as equivalent to one in ordinary artwork, and the
fix for last round's character blinking has still never been looked at.

---

## Known limitations

- **Every setup figure here is arithmetic, not measurement.** Measuring the real
  data-to-clock relationship needs an oscilloscope or logic analyser on the
  panel's flex; this project has neither. The input synchroniser latency, the
  pad delay and the panel's required setup time are each unknown to within a
  cycle or two, which is why every figure is a range and why the conclusions are
  stated as differences between configurations rather than absolute margins.
- **The ST7701S data sheet is not available to this project.** The panel's
  pixel-clock limits and the bit fields of its inversion register cannot be
  checked against a specification. 15 MHz is *below* the 16 MHz that
  demonstrably drives this panel, which is the safe direction.
- **Panel inversion interacting with the stripe period remains plausible and
  untestable here.** It would need that data sheet. This is **not** a conclusion
  that the artefact is inherent to the panel, and not a claim that it is out of
  our hands.
- **`pclk 12` may flicker for its own reasons** — 48 Hz is below the flicker
  floor. Judge the stripe shimmer separately from any overall flicker.
- **Severity ratings are one observer's ordinal judgements.** "Severe" is not
  twice "moderate", and no photometric measurement was taken.
- **If 15 MHz makes no difference, that is a result, not a failure.** It would
  retire the setup-window theory and leave the panel's inversion configuration
  as the next candidate.
- **The next step if the margin matters but 15 MHz is not enough** is an
  asymmetric clock duty cycle — two cycles low, one high — which would roughly
  double the margin at 16 MHz and keep 61.6 Hz. It is costed in
  `M0F_TIMING_INVESTIGATION.md` §6 and deliberately not implemented, because it
  edits the one part of the system with no test coverage and a known-good vendor
  implementation. That needs evidence first.

See `docs/RISKS.md` — 20 risks, R19 and R20 revised this round.

---

## Reporting results

In priority order:

1. **§6** — `pclk 16` against `pclk 15`, all eight items
2. **§5** — the eight stripe periods, and whether "divides 8" predicts severity
3. **§8 and §9** — representative imagery and the animation, kept separate
4. **§2** — both `fbhash` values
5. **§3 and §4** — load, bus priority and pad drive, with the **direction** of
   any change
6. The PuTTY log
7. Your answer to the last question in §9: if the stripe patterns still
   shimmered but the diorama looked fine, would you accept it?
