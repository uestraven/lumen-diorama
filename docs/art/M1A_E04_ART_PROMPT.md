# E04 — Art Agent Prompt: Chimney Smoke

**Candidate B only.** Full technical detail: `docs/art/M1A_E04_CONTRACT.md`.

---

## What is being asked for

**Smoke from the cottage chimney. Subtle atmospheric motion that makes the mill
look inhabited.**

Eight animations already move the water. This is the first thing in Willowbrook
that says somebody *lives* there — and that, rather than "is there smoke", is
what the owner will judge.

| Required | Avoid |
|---|---|
| **Gentle** | Thick industrial smoke |
| **Relatively small** — the chimney cap is 32 px wide | Large distracting clouds |
| **Slowly rising** | Excessive brightness |
| **Subtly wind-influenced** — a consistent lean, not a gust | Hard disappearance |
| **Organic** — no repeating geometry | **Obvious repetitive loops** |
| **Gradually dissipating** | |
| **Intermittent or naturally varied** | |

**The environment must remain peaceful.** The test is whether the scene feels
*inhabited* rather than *busier*.

---

## The one thing that will make or break it

> **The chimney is CAPPED. There is no flue mouth.**

Measured from the approved artwork:

| | |
|---|---|
| **Cap / crown** | `[295, 48, 32, 12]` — a projecting stone slab, top edge at **y = 48** |
| **Vent slots** | `[299, 56, 25, 12]` — dark openings **beneath** the cap, with stone mullions between them |
| Existing smoke | **None.** The sky above is clear |
| Clear sky above the cap | **48 rows**, unobstructed |

**Smoke leaves through the side vents and rises around the cap.** Artwork
showing smoke appearing *above a solid cap with no visible source* will read as
wrong — it is the first thing the eye will reject.

**See `assets/e04_prep/annotated_chimney_5x.png`**, where the cap (yellow), the
vents (orange) and the proposed region (green) are all legible at 5×. The vent
slots are genuinely visible in the artwork; you are not inventing them.

**Do not invent a chimney or change the building.** The stack, cap and vents are
as painted.

---

## The region

**Recommended: `[280, 0, 64, 68]`** — 4,352 px.

| | |
|---|---|
| Why `y 0..67` | It is the smallest rectangle containing the clear sky, the **cap** *and* the **vents**, so smoke can be seen leaving the vents and passing behind the cap |
| Why `x = 280` | The tree foliage reaches only `x ≤ 275`, so this clears it by four pixels and **no tree occlusion is needed** |
| Composition | **87.3% clear sky**; the rest is the cap, the vents and a little stonework |
| Lateral drift | 64 px wide against a 32 px cap = **16 px of drift either side.** If you need more, say so — widening costs only flash |
| Collisions | **None.** Disjoint from all eight water animations, which are all at `y ≥ 188` |

Alternatives measured, if you prefer: `[280,0,64,56]` (cap but no vents, 93.8%
sky) or `[280,0,64,72]` (more stonework, 83.7% sky).

---

## Format: opaque RGB565 tiles

```
  Layout         ONE COLUMN, frames stacked downward
  Atlas          64 x 1088 for 16 frames of 64 x 68
  Storage        opaque RGB565 - each frame carries the sky, cap and vents
                 behind the smoke, exactly as E01-E03 do
  Stationary     every pixel outside your permitted-change mask must be
                 BYTE-IDENTICAL to the approved background: the cap, the vent
                 stonework, the clouds and the stack
  Mask           one permitted_change_mask, 64 x 68, white where pixels may change
  Loop           last frame -> first with NO visible jump
  Origin         [280, 0]
```

### You paint the dissipation. No alpha blending is involved.

**This is the important technical point and it works in your favour.** The
background behind the smoke is known and static — 87.3% clear sky, and the rest
stone that never moves. So **every intermediate opacity, every soft edge, every
wisp fading into blue is yours to paint directly**, pre-composited against a
background that will never change.

You are not handing an alpha value to a formula. You control the final pixel.

**Occlusion is free.** Put the cap in the tile, keep it outside the
permitted-change mask, and it is drawn byte-identically to the background — so
smoke passing behind the cap is occluded exactly, and the build *proves* the cap
never moves.

---

## Timing: 220 ms, and please keep it

**Recommended: 16 frames at 220 ms — a 3,520 ms loop.**

220 ms is chosen for a reason worth knowing. Every one of the eight existing
phase durations divides 2,400 ms, so the whole scene's motion currently repeats
on a **4.8-second** rhythm. 220 introduces a factor of 11 that no other loop
has, and the combined pattern stretches to **52.8 seconds** — elevenfold.

| Period | Loop | Combined scene pattern |
|---|---|---|
| 300 ms | 4,800 ms | **4.8 s — no improvement at all** |
| 200 ms | 3,200 ms | 9.6 s |
| 240 ms | 3,840 ms | 19.2 s |
| **220 ms** | **3,520 ms** | **52.8 s** |
| 260 ms × 12 fr | 3,120 ms | 62.4 s |

**Avoid any period dividing 2,400 ms**: 150, 200, 240, 300, 400, 600, 800, 1,200.

If the smoke needs a different pace, say which — the combined period can be
recomputed before anything locks.

---

## The known weakness, and what to do about it

**A tile atlas is a fixed loop.** Frame *n* always looks the same and always
follows frame *n−1*. You have been asked for smoke that is *"intermittent or
naturally varied"*, and 16 frames at 220 ms repeats every 3.5 seconds — which
the eye will learn.

**Independently animated puffs would genuinely vary, and would look better.**
They would also need four new renderer mechanisms — per-puff position state, a
dirty rectangle each, alpha for the fade, and an overlap order — in a renderer
that has none of them and is physically accepted as it stands. So they are the
*escalation*, not the starting point.

**Three ways to get variation inside a single atlas:**

| | |
|---|---|
| **1. Make the atlas long.** 24 frames is a 5.3 s loop, 32 frames is 7.0 s | **Flash is 10.07% used.** A 32-frame atlas takes it to 11.7%. **Buy loop length with flash — it is the cheapest thing in this project** |
| **2. 220 ms**, as above | Free |
| **3. Deliberate asymmetry.** Puffs of unequal size, spacing and brightness within one cycle, so the repeat is hard to hear even once found | This is the one that actually matters, and it is yours |

> **Point 3 is the request.** A loop whose eight puffs are identical repeats
> obviously at 3.5 s. A loop where one puff is larger, one thinner, one leans
> further and one almost fails to form repeats at 3.5 s and *reads* as
> intermittent. An "intermittent" cycle that includes a genuine gap — a second
> or so where almost nothing is emitted — is the strongest version of this.

---

## How it will be checked

| | |
|---|---|
| **Zero pixels outside your mask may differ from the background**, in any frame | A build failure, not a note |
| Atlas dimensions exactly `64 × (68 × frames)` | |
| All frames unique after RGB565 conversion | |
| Loop seam: last → first delta against the typical consecutive delta | |
| **Calm checks**, calibrated against **E03-C pool reflections** — the calmest approved element, amplitude 6.0 | Smoke should be calmer still on amplitude and luminance spread |

> **Smoke will legitimately have a *lower* changed fraction than any water
> element**, because it is a small moving thing on a large static sky. That is
> correct and the threshold accounts for it. Do not pad the smoke to fill the
> rectangle.

---

## Deliver

| | |
|---|---|
| 1 | One PNG atlas, 64 × (68 × frames), one column |
| 2 | One permitted-change mask, 64 × 68 |
| 3 | A manifest entry with `origin`, `frames`, `period_ms`, `opaque: true`, `format: "rgb565"` |
| 4 | Your rectangle, if it differs from `[280,0,64,68]`, with the reasoning |
| 5 | A checks file: dimensions, unique frames, distinct RGB565 colours, your own stationary-pixel verification |
| 6 | **A looping preview.** Smoke is the one element a still frame says nothing about |

## Four questions

| # | |
|---|---|
| **1** | **Does smoke visibly leave the vents?** The capped chimney is the detail most likely to go wrong, and `[280,0,64,68]` exists so you can show it |
| **2** | **How many frames do you want?** Flash is cheap and loop length is the main defence against obvious repetition. 16 is the minimum; 24 or 32 is affordable |
| **3** | **Can the cycle include a genuine gap** — a beat where almost nothing is emitted — so it reads as intermittent rather than continuous? |
| **4** | **Is 16 px of lateral drift either side enough** for the wind lean you want? |

---

## Not in E04

Vegetation. Wildlife. Characters. Eddies. Further water animation. Candidate A
or C smoke. Any change to the eight approved water animations, whose 74 frames
are **locked byte-identically**.

**Candidate B remains the owner's preliminary artistic preference, not the final
selection.**
