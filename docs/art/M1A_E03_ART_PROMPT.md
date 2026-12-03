# E03 — Art Agent Prompt: Calm River Motion

**Candidate B only. Narrowed by owner decision, 2026-12-03.**

Full technical detail: `docs/art/M1A_E03_CONTRACT.md`. This page is the brief.

---

## What is being asked for

**Calm river motion.** The Willowbrook stream flowing past the mill, under the
stone bridge, and away downstream — water that drifts and carries, with a
direction the eye can read.

| | Element | Status |
|---|---|---|
| **E03-A** | **Directional currents** — the river's flow, in two reaches | **COMMISSIONED** |
| **E03-B** | **Bridge channel movement** — water under the stone arch | **COMMISSIONED** |
| **E03-C** | **Pool reflections** | **OPTIONAL TEST ONLY** — see §5 |
| ~~eddies~~ | | **NOT REQUIRED. Do not produce them** |

---

## The one thing to get right

> **Directional currents should read clearly but remain subtle.**

Those pull against each other, and holding both is the whole job. A viewer
glancing at the diorama should feel the river moving without being drawn to it;
a viewer who stops and looks should be able to say which way it flows.

**This is calm river motion, not turbulence.** The turbulence is already done
and approved: E02-A is the foam at the waterwheel's foot, and it is the most
agitated water Willowbrook will ever have. E03 is the river *away* from the
wheel.

**Preserve the peaceful atmosphere of Willowbrook.** If a change makes the scene
more interesting but less peaceful, it is wrong.

### Three things that must not happen

| | Why it is forbidden |
|---|---|
| **Whole-river flashing** | A frame where much of a region brightens or darkens together. It reads as a flicker, not as water, and it is the defect this project has spent two milestone rounds chasing |
| **Random sparkle** | Uncorrelated bright pixels. It looks like noise, and on a 480×480 panel watched for a year it is actively unpleasant |
| **Excessive brightness variation** between frames | The same failure as flashing, at lower amplitude |

> These three are **measured at build time**, not judged by eye — mean luminance
> per frame, the share of the mask that changes between consecutive frames, and
> the mean amplitude of those changes. The distinction being enforced is:
>
> ```
>   calm drift        MANY pixels change, each by a LITTLE   <- wanted
>   sparkle           FEW pixels change, each by a LOT
>   whole-river flash MOST pixels change, all the same way
> ```
>
> Thresholds are calibrated against the approved E02-A tailrace, so "calmer than
> the tailrace" is the standard.

**Do not animate stationary scenery.** Rock, bank, reed, stone and plant stay
exactly as painted — proven at build time against a permitted-change mask you
supply.

---

## What must not change

| | |
|---|---|
| The approved Candidate B background | **Authoritative. Not one pixel.** |
| **E01's sixteen waterwheel frames** | **LOCKED byte-identically** |
| **E02-A's eight tailrace frames** | **LOCKED byte-identically** |
| **E02-B's ten wake frames** | **LOCKED byte-identically** |

Both previous deliveries were verified byte-identical against our committed
copies, and E03's will be too.

---

## The regions

**Measured from the approved artwork**, and verified disjoint from the three
locked rectangles and from each other. **See
`assets/e03_prep/annotated_e03_regions_480.png`** — red is locked, cyan is
yours, dashed magenta is the option.

| Region | Suggested rectangle | Area | Water | Fill | Phase |
|---|---|---|---|---|---|
| **E03-A1** upper reach | `[20, 150, 58, 185]` | 10,730 px | 4,456 | 41.5% | 280 ms |
| **E03-A2** middle reach | `[140, 336, 110, 56]` | 6,160 px | 1,899 | 30.8% | 280 ms |
| **E03-B** bridge channel | `[289, 384, 95, 40]` | 3,800 px | 1,637 | 43.1% | 240 ms |
| **E03-C** pool *(optional)* | `[300, 424, 180, 56]` | 10,080 px | 5,604 | 55.6% | 400 ms |

**All four are suggestions you should improve on.** They come from a colour
heuristic that also matches moss, blue-grey stone and — inside E03-A1 — **the
big tree's trunk and foliage**, which is why that one is only 41.5% water.

### The most useful thing you can do

**Split E03-A1 into two tighter rectangles following the stream's diagonal.**
It is the loosest region in the set, its rectangle contains a large amount of
tree, and tightening it reduces both the compose cost and the flicker risk. Two
rectangles cost no more flash than one loose one covering the same water.

### The constraint on any rectangle you declare

**It must not overlap E01 `[78,188,82,81]`, E02-A `[86,269,61,51]`, E02-B
`[104,320,85,16]`, or any other E03 region.** This is checked at build time and
an overlap is a build failure.

> It is tighter than it looks. The first four rectangles proposed for E03 all
> overlapped something — E03-A1 clipped E01's left edge, a wider version
> overlapped E02-A too, the middle reach cut 656 pixels out of E02-B, and the
> pool overlapped two of its own siblings. **Three animations already occupy the
> most interesting water, and what remains threads between them.** E03-A1 stops
> at x=77 because E01 begins at 78.

---

## Format

```
  Layout         ONE COLUMN, frames stacked downward. Width = frame_width exactly
  Frames         4 per region. Four is right for calm drift: more frames at a
                 shorter period is how water starts to look agitated
  Storage        opaque RGB565 tiles - each frame carries the scene behind it as
                 well as the water, exactly as E01 and E02 do
  Stationary     every pixel outside your permitted-change mask must be
                 BYTE-IDENTICAL to the approved background
  Mask           one permitted_change_mask per region, frame-sized, white where
                 pixels may change
  Loop           last frame -> first with no visible jump
  Origin         [x, y] where the tile sits on the approved background
  Do not         animate stationary scenery, overlap a locked rectangle,
                 modify the background, or produce eddies
```

### Why opaque tiles rather than masked overlays

Each tile replaces its rectangle completely, so there is no restore step and no
previous state can leak. The cost is that the stationary pixels inside the tile
are approved background pixels, which must match exactly — and the background
holds thousands of colours, so the tiles are raw RGB565 rather than indexed.
This is the same arrangement E01 and E02 use and it is proven at build time.

---

## Timing, and one number worth knowing

| Region | Frames | Phase | Loop |
|---|---|---|---|
| E03-A1, E03-A2 | 4 | **280 ms** | 1,120 ms |
| E03-B | 4 | **240 ms** | 960 ms |
| E03-C *(optional)* | 4 | **400 ms** | 1,600 ms |

**280 ms is chosen for a specific reason and is worth keeping.** The existing
loops are 2,400, 960 and 1,600 ms, whose least common multiple is 4.8 seconds —
so today the whole scene's motion repeats on a rhythm the eye can learn. A
1,120 ms loop introduces a factor of 7 that none of the others has, and the
combined pattern stretches to **33.6 seconds**.

It costs nothing, and it is the cheapest defence there is against visible
repetition. **Avoid any period that divides 2,400, 960 or 1,600.**

If a different phase duration suits the water better, say so — but say what it
is, so the combined period can be recomputed before the artwork is locked.

---

## 5. The pool reflections option — separate, and separable

**E03-C is not commissioned.** It is a test for the owner to look at and
accept or reject.

| | |
|---|---|
| Deliver it | **Separately** from the three locked regions |
| Name it | `e03_pool_test`, not `e03_pool` |
| Manifest | A **separate entry set, marked optional** |
| It must be droppable | Rejecting it must require **no change** to the locked three |
| Firmware | It will sit behind its own command, **off by default** |

**Why it is being treated this way, in case it helps the art:** the pool is
10,080 pixels — 4.4% of the panel in one region — and it raises the worst-case
redraw from 13.8% to 18.2%. Every other E03 number is comfortable; this is the
only one that moves a budget. If you adopt it, **two smaller rectangles with
different phase durations** would halve its worst-case contribution for the same
flash.

Reflections are also the subtlest thing on this list. A reflection that moves
too much stops being a reflection.

---

## Deliver

| | |
|---|---|
| 1 | Three locked regions: one PNG atlas and one permitted-change mask each |
| 2 | A manifest entry set for the three, with `origin`, `frames`, `period_ms`, `opaque: true`, `format: "rgb565"` |
| 3 | **Separately**: the optional pool test, if you produce it |
| 4 | Your actual rectangles, if they differ from the suggestions — with the reasoning |
| 5 | A checks file: dimensions, unique frames, distinct RGB565 colours, and your own stationary-pixel verification |
| 6 | Previews. A looping animation is worth more than stills here |

## Four questions

| # | |
|---|---|
| **1** | **Can E03-A1 be split into two tighter rectangles?** It is 41.5% water and contains a lot of tree |
| **2** | **Is the bridge channel's motion continuous with the reaches either side?** The water passes under the arch — it should not look like a separate animation starting and stopping at the stonework |
| **3** | **Is four frames enough for a readable direction?** If a current needs six to read as flowing rather than pulsing, say so; it changes the atlas height and the combined period |
| **4** | **The pool: worth testing, or not worth the owner's time?** You have seen the artwork more closely than anyone |

---

## Not in E03

Eddies. Chimney smoke. Vegetation. Wildlife. Characters. Candidate A or C
environmental animation. The headrace above the waterwheel, which the owner has
excluded.

**Candidate B remains the owner's preliminary artistic preference, not the final
selection.**
