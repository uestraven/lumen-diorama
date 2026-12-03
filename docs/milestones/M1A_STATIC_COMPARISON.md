# M1-A Static Background Comparison — Windows 11 + PuTTY

**For the owner. This is a choice, not a test.** Three backgrounds for the same
watermill scene, on your panel, under identical conditions.

Allow about **25 minutes**, most of it looking rather than typing.

---

## Before you start — what this is and is not

| | |
|---|---|
| What is in the build | **Three static backgrounds**, all three at once, no reflash between them |
| What is **not** in it | Characters, water animation, smoke, occlusion masks — **none were supplied** |
| What you are judging | The artwork, and whether the rendering approach suits it |
| What you are **not** doing yet | Choosing finally. This is an intermediate gate; you may ask for revisions to any candidate |

**The artwork is preliminary.** The art agent has recorded that all three were
BOX-resampled from generated 1254×1254 source illustrations rather than authored
at their target resolutions, so the strict native-authorship requirement is
**not met**. They are accepted for this comparison only. If one is close but
wrong in a specific way, saying so is the point of this gate.

### One thing that is invisible in a picture

**Candidate A keeps a trick the others give up.** A is a 240×240 indexed image
with a 251-colour palette, so the day/night lighting M4 will add is nearly free —
rewrite the palette and the whole scene re-lights instantly.

B and C store full-colour pixels, so re-lighting means touching all 230,400 of
them: a sweep across the screen over a few frames rather than an instant change.
That still works, and might even look better. But it changes what the day/night
cycle will cost, and you cannot see it in a still image.

**Not a reason to pick A.** A thing to know while choosing.

---

## 0. Two kinds of command

| Label | Where you type it |
|---|---|
| **WINDOWS** | PowerShell or Command Prompt on your PC |
| **BOARD** | The PuTTY window connected to the board |

---

## 1. Verify and flash

**WINDOWS:**

```powershell
Get-FileHash .\lumen-m0.uf2 -Algorithm SHA256 | Format-List
```

Compare with the checksum in the release notes — it must match exactly.

1. Unplug the board.
2. Hold **BOOT**, plug in USB-C, release **BOOT**.
3. Drag the UF2 onto the `RP2350` / `RPI-RP2` drive.
4. The drive disappears and the board reboots. That is correct.

It comes up in the M0 production baseline — the living diagnostic landscape —
because that has not changed. The candidates are selected over serial.

**PuTTY:** Serial, your `COMn`, speed 115200. Before you start, set
**Session → Logging → All session output** to `C:\Users\<you>\lumen-m1a.log`.

**BOARD:**

```
cand status
```

You should see all three candidates listed with their formats and flash sizes,
and a note that the artwork is preliminary.

---

## 2. The three candidates

Each is composed once and then held — nothing redraws a stationary background,
and **nothing is drawn over the artwork**: no label, no border, no overlay. What
you see is the picture and only the picture.

**BOARD** — look at each for **at least 30 seconds**:

```
cand a
```

...look... then:

```
cand b
```

...look... then:

```
cand c
```

Then **go round again in a different order** — `c`, `a`, `b`. Whichever you see
first sets your expectations for the other two, and that effect is strong enough
to decide the result if you let it.

| | A — classic 16-bit | B — native detail | C — mixed |
|---|---|---|---|
| First reaction, one word | | | |
| Is the scene readable at a glance? | | | |
| Can you tell what everything is? | | | |
| Do the pixels look deliberate or accidental? | | | |
| Anything blurry or mushy? | | | |
| Anything too fine to make out? | | | |
| Which would you look at for a year? | | | |

---

## 3. Normal desk distance

Sit as you would with it on your desk — roughly **60 cm**, in your peripheral
vision as much as head-on.

| Question | A | B | C |
|---|---|---|---|
| Does the composition read as a place? | | | |
| Is the cottage clearly a cottage? | | | |
| Is the bridge clearly a bridge? | | | |
| Is the path clear enough to imagine someone walking it? | | | |
| Does the water read as water? | | | |
| Is there room above the chimney for smoke? | | | |
| Overall at this distance | | | |

> This is the distance that matters. A desk ornament is seen from here almost
> all of the time.

---

## 4. Close distance

Now about **25 cm**, deliberately closer than you would normally sit.

| Question | A | B | C |
|---|---|---|---|
| Does it hold up, or fall apart? | | | |
| Can you see individual pixels? Does that bother you? | | | |
| Does the detail reward looking closer? | | | |
| Overall at this distance | | | |

| Question | Your answer |
|---|---|
| Which candidate changes most between the two distances? | |
| Does any candidate only work at one distance? | |

---

## 5. Artefacts — look for these specifically

Technical faults, not artistic judgements. **Report any of these immediately**;
they are ours to fix, and you should not have to weigh them when choosing.

For each candidate in turn, look for:

| | A | B | C |
|---|---|---|---|
| **Shimmer** — fine crawling texture that will not sit still | | | |
| **Flickering** — the whole image or a band pulsing | | | |
| **Colour banding** — stepped bands in the sky or water | | | |
| **Texture noise** — busy areas looking gritty or dithered | | | |
| **Tearing** — a horizontal split | | | |
| **Wrong colours** — anything obviously off-hue | | | |
| **Missing or corrupted regions** | | | |

> Shimmer is the one worth most attention. M0 traced an earlier shimmer to the
> pixel clock and fixed it at 15 MHz, and these backgrounds are far more
> detailed than anything tested then — detail is exactly what provoked it. If it
> is back, the fallback is one command: `pclk 16` for comparison, then
> `pclk 15` to return.

### Confirm the image really is frozen

```
cand b
fbhash
```

wait **10 seconds**, then:

```
fbhash
```

| Record | Your result |
|---|---|
| First CRC-32 | |
| Second CRC-32 | |
| Says `UNCHANGED`? | |
| Did the image shimmer while you waited? | |

> Two identical values prove the firmware wrote the background once and has not
> touched it since. If it shimmers anyway, the cause is downstream of the
> framebuffer — not the artwork and not the renderer.

---

## 6. The ten-character benchmark

**Not** an artistic question, and it does **not** use the new artwork — it runs
the crude diagnostic sprites over the diagnostic scenery, so the number stays
comparable with M0's.

**BOARD:**

```
visual bench
fps 0
```

Let it run **60 seconds**, then:

```
visual bench status
```

Paste the whole block into your notes. The lines that matter:

| Check | Expected | Your result |
|---|---|---|
| `application rate` (unpaced ceiling) | | |
| `framebuffer write, worst` | a few hundred µs | |
| `worst write fits in blanking` | **yes** | |
| `dirty regions last update` | | |
| `dma errors` | **0** | |
| `stall recoveries` | **0** | |
| `heap used` | **0 bytes** | |
| `core0 stack high water` | well under 8,192 | |

Then at the provisional target:

```
fps 30
visual bench status
```

| Check | Your result |
|---|---|
| `application rate` | |
| Does it hold 30 FPS with ten characters? | |
| Anything visibly wrong with ten at once? | |

> This is the engineering floor the production renderer has to beat — **not** a
> measurement of the finished village, which will have real artwork, a
> simulation step, weather and lighting on top.

---

## 7. Memory and telemetry

```
memory
status
cand status
```

| Check | Expected | Your result |
|---|---|---|
| `heap used` | **0 bytes** | |
| `heap region` free | **38,384 bytes** | |
| `core0 stack high water` | well under 8,192 | |
| `showing` | the candidate you last selected | |
| `pclk` | 15 MHz, divider 5 | |
| candidate flash total | 979,224 bytes (5.84% of 16 MB) | |

> The artwork costs **zero SRAM** — all three backgrounds are read from flash in
> place. The three of them together take under 6% of flash.

---

## 8. Your verdict

| Question | Your answer |
|---|---|
| **Which candidate is closest to what you want?** | |
| What decided it? | |
| What would you change about it? | |
| Anything from the others worth taking? | |
| Is the composition itself right — cottage, stream, bridge, path, vegetation? | |
| Is the chimney clearance enough for smoke? | |
| Is the path wide enough for characters to walk believably? | |
| **Do you want revisions before characters are produced?** | |

Candidate A's chimney has about **19 logical rows** of clear sky above it
against a suggested 20 — worth a specific look while you are judging it.

### Revisions are expected, not a failure

This is an intermediate gate. Legitimate outcomes:

- "C, but the water needs more contrast."
- "A, and author it natively this time rather than resampling."
- "None of these — the composition is wrong."

**No resolution strategy is selected by this procedure.** Characters, water
animation and occlusion masks are not produced until you have settled the
background.

---

## 9. What to send back

1. **This file**, with the tables filled in
2. **Your verdict** from §8 — the most important part
3. Both `fbhash` values from §5
4. The `visual bench status` blocks from §6
5. The PuTTY log
6. **Photographs of all three**, same lighting, straight on, and ideally one at
   desk distance showing the panel in its setting

### Exact commands, all of them

```
cand status          all three candidates, formats and flash
cand a               candidate A, composed once and held
cand b               candidate B
cand c               candidate C
fbhash               CRC-32 of the framebuffer; run twice
visual bench         the ten-character benchmark
visual bench status  its full report
memory               runtime memory
status               what is showing, clock, path
visual off           back to the M0 diagnostic cycle
pclk 16 / pclk 15    the superseded / production pixel clock
```
