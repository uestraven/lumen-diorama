# M1-A Artistic Comparison — Windows 11 + PuTTY

**For the owner. This is a choice, not a test.**

Three artistic approaches to the same scene, on your panel, under identical
conditions. You pick the one you want to look at on your desk for years.

> **This procedure cannot be run yet.** It needs three authored artwork sets
> from the art agent, which do not exist. It is written now so you know exactly
> what will be asked of you, and so the artwork can be authored against a known
> comparison.

Allow about **40 minutes**, most of it looking rather than typing. There is no
right answer and no pass mark.

---

## What you are choosing between

| | Candidate A — classic 16-bit | Candidate B — native detail | Candidate C — mixed |
|---|---|---|---|
| Background authored at | 240 × 240 | 480 × 480 | 480 × 480 |
| On the panel | every pixel becomes a crisp 2 × 2 block | one authored pixel = one panel pixel | detailed scenery, chunky characters |
| Characters | 16 × 24, scaled 2× | 32 × 48 native | 16 × 24, scaled 2× |
| Feel | SNES-era JRPG | a painted miniature | the two combined |

All three show the **same scene**: cottage, stream, stone footbridge,
vegetation, winding path, three wandering inhabitants, smoke from the chimney,
animated water. Same camera, same time of day, same character proportions. Only
the resolution and composition strategy differ.

### One thing worth knowing before you look

**Candidate A keeps a trick the others give up.** With a 240×240 indexed
background, the day/night lighting that M4 will add is nearly free — it rewrites
a 256-entry palette and the whole scene re-lights instantly.

Candidates B and C store the background as full-colour pixels, so re-lighting
means touching all 230,400 of them. That still works — it becomes a sweep across
the screen over a few frames rather than an instant change — and it might even
look *better*. But it is a real difference in what the day/night cycle will cost
and how it will look, and it is invisible in a still picture.

**It is not a reason to pick A.** It is a thing to know while you are choosing.
`M1A_PLAN.md` §4 has the detail.

---

## 0. Two kinds of command

| Label | Where you type it |
|---|---|
| **WINDOWS** | PowerShell or Command Prompt on your PC |
| **BOARD** | The PuTTY window connected to the board |

---

## 1. Flash and connect

**WINDOWS:**

```powershell
Get-FileHash .\lumen-m1a.uf2 -Algorithm SHA256 | Format-List
```

Match it against the release notes. Then hold **BOOT**, plug in USB-C, release
**BOOT**, and drag the UF2 onto the `RP2350` drive.

**PuTTY**: Serial, your `COMn`, 115200. Set **Session → Logging → All session
output** to `C:\Users\<you>\lumen-m1a.log` before you start — it is how your
notes come back with the numbers attached.

**BOARD:**

```
status
```

Confirm: pixel clock **15 MHz**, path **staged**. All three candidates are in
this one build, so nothing is reflashed between them.

---

## 2. First impressions — static, no animation

Look at each for **at least 30 seconds**. Resist judging quickly; the one that
looks best in two seconds is not always the one you want to live with.

**BOARD:**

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

Then go round again in a different order — `c`, `a`, `b` — because whichever you
see first sets your expectations for the other two.

| | A | B | C |
|---|---|---|---|
| First reaction, one word | | | |
| Is the scene readable at a glance? | | | |
| Can you tell what everything is? | | | |
| Do the pixels feel deliberate or accidental? | | | |
| Does anything look blurry or mushy? | | | |
| Does anything look too fine to see? | | | |
| Colour banding in the sky or water? | | | |
| Which would you look at for a year? | | | |

### Look from two distances

| Question | A | B | C |
|---|---|---|---|
| At arm's length (~60 cm) | | | |
| Close up (~25 cm) | | | |
| Which holds up better far away? | | | |

> A desk ornament is mostly seen from arm's length, in peripheral vision. The one
> that wins close up is not automatically the one to pick.

---

## 3. With the characters walking

**BOARD:**

```
cand a anim
fps 30
```

Watch for a minute. Then `cand b anim`, then `cand c anim`.

| | A | B | C |
|---|---|---|---|
| Do the characters read clearly as people? | | | |
| Is the walk convincing? | | | |
| Do they sit *in* the scene or *on* it? | | | |
| Do they pass behind things correctly? | | | |
| In C, do the chunky characters look deliberate against the fine background? | | | |
| Any flicker, blinking or disappearing? | | | |
| Water: pleasant, or distracting? | | | |
| Smoke: pleasant, or distracting? | | | |
| Is the stationary scenery completely still? | | | |

> The last three are the M0 achievements, and they must hold in all three
> candidates. If any candidate flickers, blinks or loses a character, say so
> immediately — that is an engineering fault, not an artistic one, and it is
> ours to fix before you choose.

### Candidate C specifically

C is the ambitious one. The question is narrow:

| Question | Your answer |
|---|---|
| Do the two resolutions look like one style, or like two mistakes? | |
| Would you notice if nobody had told you? | |

---

## 4. The numbers, for each candidate

Taken after each candidate has been running animated for a minute.

**BOARD:**

```
cand a anim
fps 30
```

wait 60 seconds, then:

```
visual status
```

Repeat for `b` and `c`. Record:

| | A | B | C |
|---|---|---|---|
| `application rate` | | | |
| `of which compose` | | | |
| `of which framebuffer write` | | | |
| `framebuffer write, worst` | | | |
| `worst write fits in blanking` | | | |
| `dirty regions last update` | | | |
| `pixels written last` | | | |
| `dma errors` | | | |
| `stall recoveries` | | | |

**You do not need to interpret these.** They tell us whether a candidate is
technically viable; among the viable ones, **your artistic preference decides.**
If your favourite is the slowest, say so — making it faster is our problem, and
a slower candidate that you want to look at beats a faster one you do not.

---

## 5. The ten-character benchmark

Not an artistic question. It tells us how much performance headroom exists
before the real simulation has ten inhabitants in it.

**BOARD:**

```
visual bench
fps 0
```

Let it run 60 seconds, then:

```
visual bench status
```

Paste the whole block into your notes.

| Check | Your result |
|---|---|
| `application rate` (unpaced ceiling) | |
| `framebuffer write, worst` | |
| `worst write fits in blanking` | |
| `dma errors` / `stall recoveries` | |
| `core0 stack high water` | |
| `heap used` | |

Then at the target rate:

```
fps 30
visual bench status
```

| Check | Your result |
|---|---|
| `application rate` | |
| Does it hold 30 FPS with ten characters? | |
| Any visible problem with ten at once? | |

> This uses the crude diagnostic sprites deliberately, not the new artwork, so
> the number is comparable with M0's. It is the floor the production renderer has
> to beat — **not** a measurement of the finished village.

---

## 6. Your choice

| Question | Your answer |
|---|---|
| **Which candidate do you want?** | |
| What decided it? | |
| Anything you want changed about the one you picked? | |
| Anything from the others worth stealing? | |
| Would you rather see a fourth attempt than pick one of these? | |

That last question is real. Three candidates is a sample, not a referendum, and
"none of these, try again" is a legitimate answer — the composition and the
pipeline survive; only the artwork is re-authored.

### If your favourite has a technical problem

Say which you prefer anyway. The order of operations is: you choose on artistic
grounds among the candidates that are technically viable, then we make the
chosen one fast. Choosing a candidate because it benchmarked well would be
choosing with the wrong criterion.

---

## 7. What to send back

1. **This file**, with the tables filled in — §2, §3, §4, §6
2. **Your choice**, and what decided it
3. The PuTTY log, which carries all the `visual status` blocks
4. **Photographs of all three**, same lighting, straight on. Your phone is fine
5. Anything that struck you as odd, even if no question asked about it

### If something is broken rather than ugly

Flicker, blinking, characters vanishing, tearing, corrupted colours, a region
that stops updating — those are engineering faults. Report them separately from
the artistic judgement, and we fix them before you are asked to choose.

The fallbacks are all one command: `visual off` for the M0 diagnostic cycle,
`pclk 16` for the old timing, `visual path legacy` for the old renderer.
