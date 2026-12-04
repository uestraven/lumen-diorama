# E05 — Art Agent Prompt: Vegetation Movement

**Candidate B only.** Full technical detail: `docs/art/M1A_E05_CONTRACT.md`.

---

## What is being asked for

**Vegetation that responds to a gentle breeze — and then stops.**

Nine animations already move the water and light the chimney. This is the last
planned environmental element, and it is the one that makes the *air* feel
present. The owner's requirement is not "moving leaves". It is:

> **Vegetation should respond to a gentle breeze rather than remain in
> perpetual motion.**

| Required | Avoid |
|---|---|
| **Authored resting frames** | Continuous swaying |
| **Gentle sway cycles** | Wind that reads as weather |
| **Quiet intervals** — genuine stillness | A loop the eye can count |
| **Natural return to rest** | A snap back to rest |
| Small amplitude — a frond tip, not a branch | Trunks or major branches moving |
| Independence between elements | Every plant moving in step |

**The environment must remain peaceful.** The test is whether the scene feels
*touched by air* rather than *busier*.

---

## Start with one element: the willow

**`[400, 60, 80, 100]` — 8,000 px. The pilot, and the only thing commissioned
until it is physically validated.**

| | |
|---|---|
| Why the willow | It is **the only vegetation in the scene whose moving part hangs clear of its own trunk.** The fronds read as a curtain; everything else interleaves with its own branches at pixel scale |
| What is in the rectangle | Fronds (33.6% foliage), the trunk's upper section, sky (8.1%), hillside, conifers and grass |
| What must never move | **The trunk, the branch junctions, the conifers behind, the hillside, the grass below** |
| Lateral room | 80 px of width against a ~28 px trunk. Say if the sway needs more — widening costs flash and dirty area in proportion, and **nothing collides with it in any direction** |
| Collisions | **NONE.** It is disjoint from all nine locked rectangles and more than 100 px from the nearest |

**See `assets/e05_prep/annotated_willow_4x.png`**, where the fronds, the trunk
and the rectangle boundary are all legible at 4×.

---

## The one technical fact that changes how you work

> **There is no "behind the foliage" layer. The background, behind a frond,
> contains the frond.**

The project's background is a single flat 480×480 image. So a transparent,
masked overlay — the format E02 and E03 use — **cannot move a leaf**: when a
frond sways out of a pixel, the restore writes the frond back. It can shimmer.
It cannot move.

**So E05 uses complete opaque RGB565 tiles, and the pixel a frond vacates is
yours to paint.**

| | |
|---|---|
| **You reconstruct what is behind each frond** | Sky, hillside, conifer, grass, trunk — you decide, you paint it, and once approved **that is the scene behind that foliage** |
| Where you may do it | **Only inside your permitted-change mask.** Outside it every pixel of every frame must be byte-identical to the approved background |
| Occlusion is free | Put the trunk in the tile, keep it outside the mask, and a frond passing behind it is occluded exactly — and the build *proves* the trunk never moves |
| No alpha, no blending, no formula | You control the final pixel |

---

## Frame 0 is the rest frame, and it must be exact

> **Frame 0 must be byte-identical to the approved background crop — the whole
> rectangle, inside the mask as well as outside it.**

This is simply a crop of `assets/m1a_review/assets/candidate_b/background.png`
at `[400,60,80,100]`, unmodified. It costs you nothing and it buys a great deal:

| | |
|---|---|
| The scene at rest **is** the approved art | pixel for pixel, not "very close" |
| Turning the element off is trivially exact | |
| The sway **cannot leave a residue** | its last step is a known image |
| **Rest costs nothing to display** | which is what makes "quiet intervals" real rather than decorative |

**It is checked at build time and it is not negotiable.**

---

## How rest and motion are expressed: the sequence

The renderer will gain one small mechanism for this milestone — **a sequence**:
a list of frame indices the element steps through, instead of simply
`0, 1, 2, …`. Repetition in the sequence costs **no flash at all**.

```
  frames     8 unique images   0 = rest, 1..7 = the sway
  sequence   [0,0,0,0,0,0, 1,2,3,4,5,6,7,6,5,4,3,2,1, 0,0,0,0,0]
  steps      24
  period_ms  250              -> a 6,000 ms cycle, 11/24 of it at rest
```

| | |
|---|---|
| **Rest is free** | six rest steps are **one** redraw, not six |
| **Repetition is free** | the same frame can appear anywhere, any number of times |
| So your budget is **unique images**, not cycle length | A 60-second cycle costs the same as a 6-second one if it reuses frames |

> **Do not inherit the palindrome from that example.** Going out and coming back
> through the same poses is cheap and **may read as mechanical** — real foliage
> does not retrace its path. Distinct return frames cost flash only, and flash
> is the cheapest thing in this project (10.28% used). **Make that choice
> deliberately.**

---

## Timing: 250 ms, and why

**Recommended: 250 ms per step.** It is a comfortable sway pace, and it avoids
a factor the rest of the scene shares.

Every one of the nine approved phase durations divides 2,400 ms, so the whole
scene currently repeats on a 4.8-second rhythm. With a sequence you have two
numbers to choose:

| Period × steps | Loop | Combined scene pattern |
|---|---|---|
| 200 × 24 | 4,800 ms | **4.8 s — no improvement** |
| 300 × 16 | 4,800 ms | **4.8 s — no improvement** |
| **250 × 24** | 6,000 ms | **24.0 s** |
| 280 × 24 | 6,720 ms | 33.6 s |
| **250 × 20** | 5,000 ms | **120.0 s** |

**Avoid any period dividing 2,400 ms**: 150, 200, 240, 300, 400, 600, 800, 1,200.

**But the artwork's pace comes first.** The same lever was offered for E04; you
chose 200 ms for the smoke's natural rise, the owner approved it, and the owner
then ruled that **approved timings are not changed to extend a mathematical
repetition period**. If the sway needs a different pace, say which — the
combined period gets recomputed before anything locks.

---

## Amplitude: the question the measurements cannot answer

A frond that moves **one pixel** at native 1× may read as breeze or as nothing.
Three pixels may read as breeze or as wobble. **Nobody knows until it is on the
panel**, and the owner will be asked exactly this.

| | |
|---|---|
| Our guess | 1–3 px at the frond tips, tapering to **0 at the branch** |
| What must be 0 | the trunk, the branch junctions, every pixel outside your mask |
| If you want to hedge | deliver **two amplitudes** as separate atlases for comparison, as the smoke variants were. Cheap, and it turns an argument into a side-by-side |

---

## How it will be checked

| | |
|---|---|
| **Frame 0 byte-identical to the background crop**, whole rectangle | A build failure, not a note |
| **Zero pixels outside your mask differ from the background**, any frame | A build failure |
| Atlas dimensions exactly `80 × (100 × frames)` | |
| Sequence valid — every index in range, **every frame used at least once** | An unused frame is dead flash |
| Repeated frames in the sequence | **Reported, never rejected.** Repetition is the mechanism |
| **Calm checks on a vegetation calibration** | Smoke changes 25.5% of its rectangle, the calmest water element 52.6%. **Vegetation will be lower than both, and zero at rest. That is correct** |
| Loop seam: last mapped frame → first | |

> **If the approved artwork fails a proposed threshold, the discrepancy is
> reported — the artwork is not changed and the check is not waived.** That rule
> was set for E04 and it stands.

---

## Deliver

| | |
|---|---|
| 1 | One PNG atlas, `80 × (100 × frames)`, one column, **frame 0 = the unmodified background crop** |
| 2 | One permitted-change mask, 80 × 100, white where pixels may change |
| 3 | A manifest entry with `origin`, `frames`, `sequence`, `period_ms`, `opaque: true`, `format: "rgb565"`, `class: "vegetation"` |
| 4 | Your rectangle, if it differs from `[400,60,80,100]`, with the reasoning |
| 5 | A checks file: dimensions, unique frames, your own frame-0 identity and stationary-pixel verification, distinct RGB565 colours |
| 6 | **A looping preview**, including the rest interval at real time. A still frame says nothing about whether this works |
| 7 | Your view on amplitude, and a second amplitude if you want the comparison |

## Four questions

| # | |
|---|---|
| **1** | **How many unique frames do you want?** 8 is enough for a sway; 12 or 16 buys an unpredictable return. Flash is cheap — the willow at 16 frames is 0.76% → 1.53% |
| **2** | **How long should the quiet interval be?** Half the cycle? Two-thirds? A gust every ten seconds? Repetition is free, so this is purely artistic |
| **3** | **Is 80 px of width enough** for the swing you want, or should the rectangle widen left? |
| **4** | **Does the return need its own frames**, or is retracing the outward poses acceptable at this amplitude? |

---

## Not in E05, and not yours to decide here

The great tree's whole canopy (24,700 px — 10.7% of the panel in one element,
against 13.22% for all nine today). Cabbages. Wall ivy and window boxes. The
hillside and the conifers. Wildlife. Characters. Any change to the nine approved
animations, whose **82 frames are locked byte-identically**.

**Three more vegetation elements are specified and not commissioned** — a
great-tree spray, the riverbank flowers and the blossom crown. They follow only
after the willow is physically validated. Note two findings that will matter
then:

| | |
|---|---|
| **The riverbank's tall white flower spires are cut in half** | Their tops, `y 370–389`, are inside the locked `e03_c_pool` rectangle and are proven stationary there. A swaying spire would break at `y = 390` |
| **The blossom crown and the willow fronds interpenetrate** | Willow fronds reach `x = 400`; blossom petals reach `x = 409` in the same rows. The two rectangles must abut at `x = 399 / 400`, and whichever is animated second gives up its overlapping fringe |

**Candidate B remains the owner's preliminary artistic preference, not the final
selection.**
