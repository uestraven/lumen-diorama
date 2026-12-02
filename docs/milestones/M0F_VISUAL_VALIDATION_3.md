# M0-F Visual Validation, Round 3 — Windows 11 + PuTTY

**For the owner. Your pattern sweep moved this a long way: it killed one theory,
weakened another, and pointed at the pixel clock. This round tests that
directly.**

What your results established:

| Finding | What it means |
|---|---|
| All three uniform grays clean | The panel is **not** flickering on mid-tones. One theory dead. |
| Severity identical for red, green, blue and white stripes | It does **not** depend on how many data lines change. Second theory weakened. |
| Vertical stripes worse than horizontal | It depends on data changing **along a row** — i.e. on the pixel clock. |
| 2- and 4-pixel stripes **worse** than 1-pixel | Unexpected, and now the most informative clue. See §5. |

The leading explanation: our pixel clock's low phase isn't a constant length. It
alternates between 4 and 5 processor cycles because of how the clock divider
works, so the time the panel's data has to settle alternates too — and
sometimes it is essentially zero. §6 tests that with a one-command change.

Allow about **45 minutes**. Three parts, in this order, because the early ones
are cheap and could make the later ones unnecessary.

---

## 0. Two kinds of command

| Label | Where you type it |
|---|---|
| **WINDOWS** | PowerShell or Command Prompt on your PC |
| **BOARD** | The PuTTY window connected to the board |

---

## 1. Flash and connect

**WINDOWS** — verify the download:

```powershell
Get-FileHash .\lumen-m0.uf2 -Algorithm SHA256 | Format-List
```

Compare with the checksum in the release notes. It must match exactly.

1. Unplug the board.
2. Hold **BOOT**, plug in USB-C, release **BOOT**.
3. Drag `lumen-m0.uf2` onto the `RP2350` / `RPI-RP2` drive.
4. The drive vanishes and the board reboots. That is correct.

**PuTTY**: Serial, your `COMn`, speed 115200 (ignored). Before you start:

- **Window → Lines of scrollback**: **20000**
- **Session → Logging** → **All session output** →
  `C:\Users\<you>\lumen-m0f-r3.log`

**BOARD:**

```
help
```

You should see `pclk` listed in the shimmer section.

---

# PART 1 — two things that have never been measured (10 minutes)

These are quick and they close gaps in the evidence, not just in the theory.

## 2. Prove the picture in memory is frozen

**BOARD:**

```
visual 1
bl 100
fbhash
```

Now **wait 10 seconds**, watching the screen shimmer. Then:

```
fbhash
```

| Record | Your result |
|---|---|
| First CRC-32 | |
| Second CRC-32 | |
| `framebuffer since last check` says | |
| Was the shimmer visible while you waited? | |

> Two identical values mean the image in memory did not change by one bit while
> you watched it move. That would rule out every line of drawing code in the
> project — we believe it, but we have never actually shown it, and your two
> numbers would.

## 3. Does processor and memory traffic change it?

One variable at a time. Start from a known state:

```
pat vstripe2
load off
busprio default
```

`vstripe2` because it is one of your two **severe** patterns — the most
sensitive detector we have. Look for 10 seconds, then:

```
load on
```

Look for 20 seconds.

| Setting | Shimmer 0–3 | Anything else change? |
|---|---|---|
| `load off` (baseline) | | |
| `load on` | | |

Then, with load still on:

```
busprio high
```

| Setting | Shimmer 0–3 | Notes |
|---|---|---|
| `load on` + `busprio high` | | |

And with load off again:

```
load off
```

| Setting | Shimmer 0–3 |
|---|---|
| `busprio high`, `load off` | |

Put it back:

```
busprio default
```

> If `load on` makes it worse, the display is being starved of pixel data and we
> can fix that properly. If it changes nothing, that whole theory is dead and we
> stop considering it.

## 4. Does edge speed change it, and which way?

Still on `pat vstripe2`. **One variable at a time**, and note that we do **not**
assume more drive is better — the direction of the change is the information.

```
pads drive 4
pads slew slow
```

That is the default. Look for 10 seconds. Then each of these in turn, 10 seconds
each:

```
pads drive 8
pads drive 12
pads slew fast
pads drive 2
```

| Setting | Shimmer 0–3 | Notes |
|---|---|---|
| `drive 4`, `slew slow` (default) | | |
| `drive 8`, `slew slow` | | |
| `drive 12`, `slew slow` | | |
| `drive 12`, `slew fast` | | |
| `drive 2`, `slew slow` | | |

| Question | Your answer |
|---|---|
| Which setting is best? | |
| Does **more** drive make it better, worse, or no different? | |

Restore the default before Part 2:

```
pads drive 4
pads slew slow
```

---

# PART 2 — the pixel-clock experiment (15 minutes)

## 5. Why this one

Your stripe results had a feature no theory predicted: **wider stripes were
worse**. 2-pixel and 4-pixel vertical stripes were severe; 1-pixel was only
moderate.

Our pixel clock's irregularity repeats on an **8-pixel** cycle. A stripe pattern
whose period divides 8 puts every one of its edges at the same point in that
cycle, so the errors line up and move as a block — which is far more visible
than the same number of errors scattered about. 2-pixel stripes have a 4-pixel
period and 4-pixel stripes an 8-pixel period. **Both divide 8.**

That gives a test. Periods that do **not** divide 8 should look milder, even
though the stripes are wider:

**BOARD** — rate each 0–3, about 10 seconds each:

```
pat vstripe1
pat vstripe2
pat vstripe3
pat vstripe4
pat vstripe5
pat vstripe6
pat vstripe8
pat vstripe16
```

| Pattern | Stripe period | Divides 8? | Shimmer 0–3 |
|---|---|---|---|
| `vstripe1` | 2 px | yes | |
| `vstripe2` | 4 px | yes | |
| `vstripe3` | 6 px | **no** | |
| `vstripe4` | 8 px | yes | |
| `vstripe5` | 10 px | **no** | |
| `vstripe6` | 12 px | **no** | |
| `vstripe8` | 16 px | yes | |
| `vstripe16` | 32 px | yes | |

| Question | Your answer |
|---|---|
| Do the "no" rows look **milder** than the "yes" rows? | |
| Or does severity just grow with stripe width? | |

> If the "no" rows are milder, the artefact is locked to our pixel clock and we
> know what to fix. If severity just tracks width, our leading theory is wrong
> and that is equally worth knowing.

## 6. Baseline against integer divider

**This is the headline experiment.** One command changes the pixel clock from
16 MHz to 15 MHz. Nothing else changes — same picture, same colours, same
backlight, same panel setup, same power, same rendering.

For each pattern below: set the pattern, look at it on `pclk 16`, switch to
`pclk 15`, look again, switch back. Rate both.

```
pclk 16
pat vstripe2
```

...look... then:

```
pclk 15
```

...look... then back to `pclk 16` to be sure. Repeat for each pattern in this
order — they are ordered by how informative they are:

| # | Command | `pclk 16` 0–3 | `pclk 15` 0–3 | Better / same / worse |
|---|---|---|---|---|
| 1 | `pat vstripe2` | | | |
| 2 | `pat vstripe4` | | | |
| 3 | `pat vstripe1` | | | |
| 4 | `pat hstripe1` | | | |
| 5 | `pat checker1` | | | |
| 6 | `pat gradient` | | | |
| 7 | `pat gray50` | | | |
| 8 | `visual 1` (the landscape) | | | |

> **Expect one glitched frame at the instant you type `pclk 15`.** The clock
> changes mid-line and the panel re-locks on the next frame. A single flicker at
> the moment of the switch is normal; anything persisting after that is not.

Then check nothing else broke:

```
pclk 15
visual status
```

| Check | Expected | Your result |
|---|---|---|
| `measured refresh` | about **57.7 Hz** | |
| `dma errors` | 0 | |
| `stall recoveries` | 0 | |

| Question | Your answer |
|---|---|
| Any new colour corruption at 15 MHz? | |
| Any pixels or whole columns displaced? | |
| Any new flickering, as opposed to the shimmer? | |
| Does 57.7 Hz itself look flickery to you? | |

## 7. The dose-response check — only if §6 helped a little but not enough

```
pclk 12
pat vstripe2
```

| Question | Your answer |
|---|---|
| Is 12.5 MHz better again than 15 MHz? | |
| Does the screen now flicker overall, as a whole? | |

> At 12.5 MHz the refresh rate drops to 48 Hz, which can flicker all by itself —
> so judge the *stripe shimmer* separately from any overall flicker. This setting
> is not a candidate; it tells us whether more margin keeps helping, which would
> justify a bigger change.

Then:

```
pclk 15
```

---

# PART 3 — representative imagery, and the animation (15 minutes)

**Artificial stripe patterns are deliberately pathological. The question that
decides the product is how ordinary artwork looks.** Please answer this part
separately from everything above.

## 8. The still landscape

```
pclk 16
visual 1
bl 100
```

Look for 30 seconds. Then:

```
pclk 15
```

Look for 30 seconds.

| Question | `pclk 16` | `pclk 15` |
|---|---|---|
| Shimmer in the landscape, 0–3 | | |
| Is it noticeable at a glance, or only when looking for it? | | |
| Would it bother you on your desk? | | |

## 9. The animation, which has never been tested

The character blinking you reported in round 2 was diagnosed and fixed, and
**that fix has not yet been looked at**. Both update methods are available:

```
visual 7
fps 20
visual path legacy
```

Look for 30 seconds — this is the old behaviour. Then:

```
visual path staged
```

Look for 30 seconds.

| Question | Your answer |
|---|---|
| On `legacy`, do the characters blink as before? | |
| On `staged`, do they stop? | |
| On `staged`, any seam, trail or region that stops updating? | |
| Is the stationary scenery completely still? | |

Then:

```
visual status
```

| Check | Expected | Your result |
|---|---|---|
| `application rate` | about 20 FPS | |
| `of which framebuffer write` | a few hundred µs | |
| `worst write fits in blanking` | **yes** | |
| `dma errors` / `stall recoveries` | 0 / 0 | |

And finally, with whichever pixel clock looked best:

```
pclk <your choice>
visual 7
fps 20
bl 80
```

| Question | Your answer |
|---|---|
| Is this a calm living diorama you would want on your desk? | |
| What bothers you most now? | |
| If the stripe patterns still shimmered but this looked fine, would you accept it? | |

---

## 10. Acceptance criteria

**Nothing is marked passed. Only you can mark it.** Artificial patterns are
recorded separately from representative imagery, and a residual artefact in a
pathological stripe pattern is **not** treated as equivalent to one in ordinary
artwork.

### The preferred scanout configuration must demonstrate

| # | Criterion | Status |
|---|---|---|
| T1 | No perceptible shimmering in ordinary static pixel-art imagery | **PENDING** |
| T2 | No new colour corruption | **PENDING** |
| T3 | No pixel displacement | **PENDING** |
| T4 | No objectionable flickering | **PENDING** |
| T5 | No new DMA errors or scanout stall recoveries | **PENDING** |
| T6 | Stable localized animation | **PENDING** |
| T7 | Sufficient rendering performance | **PENDING** |

### Recorded separately — artificial stress patterns

| # | Criterion | Status |
|---|---|---|
| X1 | Which patterns shimmer at the baseline | **recorded in round 2; extended this round** |
| X2 | Which patterns shimmer at 15 MHz | **PENDING** |
| X3 | Whether severity follows the 8-pixel commensurability prediction | **PENDING** |
| X4 | Whether load or bus priority changes anything | **PENDING** |
| X5 | Whether pad drive changes anything, and in which direction | **PENDING** |

### Carried over, still open

| # | Criterion | Status |
|---|---|---|
| B1–B7 | Defect A, the character blinking | **PENDING** — never reported on |
| C1–C5 | The shimmer characterisation | partly answered by round 2 |

---

## 11. Sending results back

In priority order:

1. **§6** — baseline against 15 MHz for all eight items. This is the experiment.
2. **§5** — the eight stripe periods, and whether "divides 8" predicts severity.
3. **§8 and §9** — representative imagery and the animation, kept separate from
   the stripe patterns.
4. **§2** — both `fbhash` values.
5. **§3 and §4** — load, bus priority, pad drive, with the **direction** of any
   change.
6. The PuTTY log.
7. Your answer to the last question in §9.

### If 15 MHz makes no difference

That is a useful result, not a failure. It would mean the setup-window theory is
wrong, and the next candidates are the panel's own inversion configuration —
which needs a data sheet we do not have — or something we have not thought of.
Either way we would stop guessing about the pixel clock.

### If something is worse

Say so immediately, especially new colour corruption or displaced pixels at
15 MHz. Those would mean the slower clock has broken something, and the baseline
is one command away: `pclk 16`.
