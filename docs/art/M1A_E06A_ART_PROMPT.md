# E06-A — Art Agent Prompt: Canopy Refinement

**Candidate B only.** Full technical detail:
`docs/art/M1A_E06A_CANOPY_REFINEMENT.md`.

---

## What happened, and what is being asked for

**The owner saw the twelve-element build on the panel. Your willow and your
flowers were approved at their delivered intensity. The canopy was not:**

> **Willow: appropriate. Flowers: appropriate. Canopy: too subtle. Overall
> vitality: more life needed.**

**This is not a bug report.** The telemetry confirms the canopy animation ran
correctly — **795 frame changes, zero skipped poses**, within 0.3% of
prediction. The clock, the sequence, the resting hold and the dirty-marking are
all right. **The artwork is too small a movement to see.**

| | |
|---|---|
| What is **locked** | **Your willow and flower artwork and timing.** The owner approved their intensity specifically. Do not touch them, and do not scale anything globally |
| What is **retained** | **The existing canopy artwork**, as the comparison baseline. It is not deleted |
| What is asked for | **A larger, more perceptible canopy movement**, and three variations to choose from |

---

## The one measurement that should drive every decision

The panel has bracketed the visibility threshold, which no analysis could:

| | Moving footprint | Max tip displacement | Verdict |
|---|---|---|---|
| **Willow** | **875 px** | 2.65 px | **Appropriate** |
| **Flowers** | **404 px** | 2.05 px | **Appropriate** |
| **Canopy** | **195 px** | **1.95 px** | **TOO SUBTLE** |

> **Footprint decided it, not displacement.** 1.95 px against 2.05 px is not a
> perceptible difference in how far a leaf travels. **195 px against 404 px is a
> factor of two in how much of the scene moves at all.**

| | |
|---|---|
| **Design target** | **≥ 600 moving pixels** — a 50% margin above the known-good 404 |
| Stretch target | ≈ **875**, matching the willow, which the owner called *appropriate* rather than merely visible |
| **What not to do** | Fix this by increasing displacement alone. A canopy moving 195 px by 5 px would probably read as a **twitch** |

### Why the current element was the wrong choice, stated plainly

It animates the leaf cluster with the **highest sky-border fraction on the whole
tree — 14.4%**, which was a sound instinct. It is also a **229-pixel cluster**,
and the smallest, cheapest, least band-efficient rectangle in the entire scene.
**A clean silhouette and a low cost are both necessary and neither is
sufficient.**

---

## The regions, measured for you

**See `assets/e06_prep/`.** `variation_a_4x.png` is the one to look at first:
the green box is the proposed region, the magenta box inside it is what you
animated, and the gap between them is the argument.

| | | Rect | Area | Foliage | Sky | Sky-adjacent | Bark | px/band |
|---|---|---|---|---|---|---|---|---|
| **A1** | main hanging fringe | **`[126,26,92,48]`** | 4,416 | 1,196 | **46.5%** | **616** | 67 | **883** |
| **A2** | outer tip, over the roof ridge | **`[218,0,60,32]`** | 1,920 | 610 | 26.7% | 226 | **1** | 640 |
| **A3** | lower sprays | **`[86,74,54,58]`** | 3,132 | 699 | 50.9% | 450 | 15 | 626 |
| | *what you animated* | *`[159,35,40,33]`* | *1,320* | *465* | *43.0%* | *360* | *1* | *330* |

**All three are clear of every locked rectangle.** A1 contains the current
element and would replace it.

| Region | What you need to know about it |
|---|---|
| **A1** | **The major branch runs along its upper edge — 67 bark pixels.** That is the attachment: displacement must taper to **zero** there. 46.5% sky means the leaves have somewhere to move *into*, and a vacated pixel exposes **sky**, which you paint directly |
| **A2** | **One bark pixel** — nothing inside has to stay rigid, so it is the freest region. It is the **farthest point from the trunk**, where real wind amplitude is greatest. Its lower rows contain **approved roof tiles** that must stay byte-identical |
| **A3** | **Its backdrop is mostly hazy distant hill, not sky.** The same pixel distance reads *less* strongly here, and reconstruction is hardest. It buys the least per pixel — proposed only because a breeze that moves half a tree looks odd |

### What must not move

**The trunk (`x 0–60`, full height) and the major branches (sweeping to
`x ≈ 250` at `y ≈ 30–100`).** They are in the protected set outside your mask,
and the build proves it.

### The silhouette

**Leaves may move into sky — that is the point.** But the canopy's outline must
not read as the tree *growing*. A leaf moving right should leave sky behind it
rather than extend the canopy's extent. The build will **report** the outermost
changed pixel per row against the background's outermost foliage pixel, so a
canopy that grows is a visible finding rather than a surprise.

---

## Three variations, please

**Exploration directions, not fixed specifications. Displacement and timing are
yours to determine from the artwork.**

### Variation A — Moderate

| | |
|---|---|
| Shape | **A1 alone**, one region |
| Movement | The main hanging leaf curtain as one coherent mass, a gentle sway |
| Target | **≥ 600 moving px** |
| **Why this is the one we expect to ship** | One region, one new staging band, the most band-efficient candidate, and it replaces exactly what was rejected |

### Variation B — Expressive

| | |
|---|---|
| Shape | **A1 + A2**, two regions |
| Movement | The main curtain **plus the outer tip over the roof ridge** — more noticeable, and in the place where wind would actually be strongest |
| Timing | Two cycles; independent or related, your choice |

### Variation C — Passing breeze

| | |
|---|---|
| Shape | **A1 + A2 + A3**, three regions |
| Movement | **A gust that travels along the branch and settles** — A3 nearest the trunk first, then A1, then A2 at the tip |
| **How** | **`phase_offset_ms`, which already exists** and which you already used at 0 / 440 / 880 ms across the E05 elements. Order the offsets by distance from the trunk |
| **The requirement** | **All three must share one cycle length.** Three regions on unrelated rhythms read as three patches twitching, not as one gust |
| If you want the long combined pattern kept | Use **6,180 ms** as the shared cycle — see the note below |

---

## Shape matters more than size: prefer one region, never columns

A region is written to the panel **band by band** — 12 rows at a time — and each
band may have to wait for the scanout beam. **The band, not the pixel, is the
unit of cost.** Measured over the owner's session: **162,556 band commits,
4,065 beam waits — 2.50% of bands blocked, the worst for 1,874 µs.**

| | Pixels | Bands | |
|---|---|---|---|
| A1 as **one** region | 4,416 | **5** | |
| A1 as **three side-by-side columns** | 4,320 | **15** | **3× the cost for the same pixels** |
| A1 as **three stacked rows** | 4,416 | **7** | 1.4× |

> **Never split a leaf mass into side-by-side columns** — each column spans the
> same rows and pays for all of them. If you want several regions, **separate
> them vertically**, which A1, A2 and A3 already are.

**`px/band` is the metric**: A1 at 883 is nearly three times as efficient as the
element it replaces at 330, which was the worst in the scene.

---

## Timing, and one number worth knowing

The mechanism is unchanged and you already know it: opaque RGB565 tiles,
deduplicated by the importer from the pixels, a phase-to-frame sequence, an
**explicit-duration resting hold**, and a resting frame that must be
byte-identical to the approved background.

**Your resting holds were measured and they work.** 1,699 avoided redraws
against 1,703 predicted — the rest mechanism costs nothing on real hardware,
confirmed.

### The 11-day combined pattern rests on your canopy cycle

| | |
|---|---|
| The twelve-element combined pattern today | **951,720,000 ms — 11.02 days** |
| The other eleven elements alone | **9,240,000 ms — 2.57 hours** |
| **Why** | Your canopy's **6,180 ms** cycle factors as `2² × 3 × 5 × 103`, and **103 is unique in the scene** |

| Canopy cycle | Combined pattern |
|---|---|
| **6,180 ms (today)** | **11.02 days** |
| 5,940 ms | 0.96 days |
| 6,600 ms | 0.11 days — 2.6 hours |

> **That 11-day figure was an accident of an arbitrary cycle length, not a
> designed property, and losing it is not a defect** — 2.6 hours is already far
> beyond anything an observer could learn. **Choose the cycle the artwork
> needs.** If you would like the long pattern for free, keep a cycle with a
> large prime factor; nothing requires one.

---

## How it will be checked

| | |
|---|---|
| **Frame 0 and the final logical phase byte-identical to the approved background**, whole rectangle | A build failure, not a note |
| **Zero pixels outside your mask differ from the background**, any frame | A build failure |
| **Moving footprint ≥ 600 px** | The number this exists to raise. Reported against the current 195 |
| **Silhouette extent** | Reported per row. A canopy that grows is a finding |
| **px/band per region** | Reported. Below ≈ 500 should be justified or reshaped |
| Atlas dimensions exactly `w × (h × frames)`; sequence valid; cycle ends at rest | |
| Calm checks on the **vegetation** calibration | Vegetation is legitimately calmer than water or smoke, and **zero at rest** |
| Every E01–E05 approved frame byte-identical | Your willow and flowers included |

> **If the approved artwork fails a proposed threshold, the discrepancy is
> reported — the artwork is not changed and the check is not waived.** The rule
> from E04 onward, unchanged.

---

## Deliver

| | |
|---|---|
| 1 | **Three variations**, each as its own atlas or atlases: one PNG per region, `w × (h × frames)`, one column, **frame 0 = the unmodified background crop** |
| 2 | One permitted-change mask per region, white where pixels may change |
| 3 | A manifest entry per region with `origin`, `frames`, `period_ms`, `rest_hold_ms`, `phase_offset_ms`, `opaque: true`, `format: "rgb565"`, `deduplicate: true`, `element_class: "vegetation"` |
| 4 | Your rectangles, if they differ from `[126,26,92,48]`, `[218,0,60,32]`, `[86,74,54,58]`, with the reasoning |
| 5 | A checks file: dimensions, unique frames, **your own moving-footprint count per region**, frame-0 identity, stationary-pixel verification, and the silhouette extent |
| 6 | **A looping preview per variation**, at native size and enlarged, including the rest interval at real time |
| 7 | Your view on displacement, and the cycle you chose with the reason |

## Four questions

| # | |
|---|---|
| **1** | **What moving footprint did you reach?** Target ≥ 600 px; the known-good reference is 404 (flowers) and 875 (willow) |
| **2** | **Is A1's rectangle big enough, or does the leaf curtain want more room?** Widening costs flash and dirty area in proportion — and **height costs bands, width does not** |
| **3** | **For Variation C, what shared cycle do you want?** 6,180 ms keeps the 11-day combined pattern; anything else is fine and we will recompute |
| **4** | **Does displacement need to exceed ~2.65 px**, or does a larger footprint at the willow's proven amplitude do it? Our reading of the measurements says the second, and you are better placed to judge |

---

## Not in E06-A

**The willow and the flowers** — locked, approved, untouched. The Candidate B
background and all E01–E04 artwork and timings. A **global** increase in
vegetation movement. Butterflies, birds, falling leaves, aquatic life. Weather.
Characters. Any replacement for the existing canopy artwork, which is **kept as
the comparison baseline** — both variants ship, selectable at run time, so the
owner can A/B on the panel rather than guess.

**Candidate B remains the owner's preliminary artistic preference, not the final
selection.** Candidates A and C are retained.
