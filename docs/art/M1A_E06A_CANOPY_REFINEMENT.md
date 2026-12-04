# E06-A — Canopy Refinement: Proposal and Candidate Regions

**Prepared 2026-12-04 after the owner's E05 review found the canopy too subtle.**

**Specification and analysis only. No artwork is generated, no replacement
artwork is produced, and nothing is implemented.** The existing canopy animation
is retained unchanged as the baseline.

| | |
|---|---|
| What the owner said | **Canopy: too subtle.** Willow and flowers: appropriate |
| What is locked | **The willow and the flowers**, artwork and timing. A global increase is not wanted |
| What is retained | **The existing canopy animation**, as the comparison baseline |
| What this document is | A targeted proposal for the canopy **alone** |

---

## 1. Why the canopy failed and the flowers did not

The owner's per-element verdict is more informative than a single judgement,
because two of the three elements sit within 0.1 px of each other in
displacement and only one works.

| | Moving footprint | Max tip displacement | Verdict |
|---|---|---|---|
| E05-A willow | 875 px | 2.65 px | **Appropriate** |
| E05-C flowers | 404 px | 2.05 px | **Appropriate** |
| **E05-B canopy** | **195 px** | **1.95 px** | **TOO SUBTLE** |

> **Footprint, not displacement, is what failed.** 1.95 px against 2.05 px is
> not a perceptible difference in how far a leaf travels. 195 px against 404 is
> a factor of two in how much of the scene moves at all — and 404 px is itself
> only 0.18% of the panel.

**So the refinement is primarily about area, and only secondarily about
amplitude.** That is the opposite of the obvious reading of "too subtle", and it
is what the candidate regions below are sized for.

### The measured ceiling

| | |
|---|---|
| Foliage on the panel | **30,597 px** |
| **Foliage within 3 px of visible sky** — the legible moving edge | **4,218 px** |
| What the current canopy element reaches | **360 px of that**, 8.5% |
| What it actually moves | **195 px**, 4.6% |

**The canopy's silhouette against sky is where movement reads**, because that is
where a leaf displacing by two pixels changes a pixel from green to blue rather
than from one green to a slightly different green. 4,218 px is the budget
nature provided; the current element uses a twentieth of it.

---

## 2. Annotated diagrams

In `assets/e06_prep/`. **Diagnostic annotations, not artwork.** No approved
pixel is modified.

| File | What it shows |
|---|---|
| `annotated_e06a_regions_480.png` | The full background: the three candidate rectangles in **green**, the **current** canopy element in **magenta**, the twelve locked rectangles in **red**, and every sky-adjacent foliage pixel on the panel tinted **cyan** — so the legible moving edge is visible as a shape rather than a number |
| `annotated_canopy_3x.png` | `[70,0]`–`[290,150]` at 3×. The candidates, the branch they hang from, and the current element inside A1 |
| `annotated_canopy_outer_4x.png` | `[200,0]`–`[290,60]` at 4×. The outer tip, where the branch ends over the roof ridge |

**What the enlarged view shows that the numbers do not:** the current element is
an isolated spray surrounded by a much larger leaf curtain that was left still,
and the major branch runs along the top edge of candidate A1 — which is the
attachment point the movement must taper to.

---

## 3. The great tree's structure, measured

| | |
|---|---|
| **Trunk** | `x 0–60`, full height. **Static, and must remain so** |
| **Major branches** | Sweeping right from the trunk at `y ≈ 30–100`, reaching `x ≈ 250`. **Static** |
| **Leaf masses** | Hanging below and beyond the branches |
| Largest connected foliage components | `[37,13,79,43]` 905 px · `[195,0,52,48]` 601 px · `[100,0,66,30]` 592 px · `[0,0,33,55]` 569 px |
| The component the current element animates | **`[173,37,22,28]`, 229 px** — the 14th largest on the tree |

**The current element animates the one cluster with the cleanest sky
silhouette**, which was the right instinct and the wrong size: that cluster has
the highest sky-border fraction of any on the tree (14.4%) but only 229 px of
foliage in it.

### Silhouette density, by 10×10 block

Sky-adjacent foliage, `x 90–270`, `y 0–130`. The three bands the candidates
follow are visible as three clusters of high numbers:

```
        90 100 110 120 130 140 150 160 170 180 190 200 210 220 230 240 250 260
   0     0   0   0   0   0   0   0   0   0   0   0   0   0   0   0   0   0  11
  10     0   0   0   1   0   0   0   0   0   0   0   0   0   5  25  22  27  45   <- band 2
  20     0   0   0   3   0   0   0   0   0   4   3   0   0   3  36   6  34   0
  30     0   0   6   1   0   0   0   0   6  39  31  23   0   0   9   8   0   0
  40     0   0   0   6  32  27  34  27  29  35   9  38  34  35  26   0   0   0   <- band 1
  50     0   0  15  23   2  13  14  34  55  56  27   0   0   0   0   0   0   0
  60     0   0   9   6   2   0   0   2   7  26   0   0   0   0   0   0   0   0
  70     1   0   4  25  10   0   0   0   0   0   0   0   0   0   0   0   0   0
  80    33  24  31  44   0   0   0   0   0   0   0   0   0   0   0   0   0   0   <- band 3
  90    11  37   0   0   0   0   0   0   0   0   0   0   0   0   0   0   0   0
 100     0   1  28  38  16   0   0   0   0   0   0   0   0   0   0   0   0   0
 110     0   8  18  20   5   0   0   0   0   0   0   0   0   0   0   0   0   0
 120     7   8   8  26   2   0   0   0   0   0   0   0   0   0   0   0   0   0
```

---

## 4. Candidate regions

**Three rectangles, following the three silhouette bands. All disjoint from each
other and from every locked rectangle.**

| | Element | Rect | Area | Foliage | Sky | **Silhouette** | Bark |
|---|---|---|---|---|---|---|---|
| **A1** | main hanging fringe | **`[126,26,92,48]`** | **4,416** | 1,196 | 2,055 | **616** | 67 |
| **A2** | outer tip, over the roof ridge | **`[218,0,60,32]`** | **1,920** | 610 | 512 | **226** | 1 |
| **A3** | lower sprays | **`[86,74,54,58]`** | **3,132** | 699 | 1,594 | **450** | 15 |
| | **All three** | | **9,468 — 4.11% of the panel** | | | **1,292 of 4,218 (31%)** | |
| | *current E05-B, for comparison* | `[159,35,40,33]` | *1,320* | *465* | *568* | *360* | *1* |

### A1 — the main hanging fringe. **The one that matters.**

| | |
|---|---|
| What it is | The leaf curtain hanging below the major branch, between the trunk and the outer tip. **It contains the current element entirely** |
| Why it is the priority | **616 silhouette pixels against the current element's 360**, in a contiguous mass rather than one isolated spray. It is the shape the eye reads as "the edge of the tree" |
| The branch | **67 bark pixels along its upper edge** — the attachment point. Displacement must taper to **zero** there |
| 46.5% sky | Leaves have somewhere to move *into*, which is what makes displacement visible |
| Relationship to the current element | **A1 supersedes it.** §6 explains how both can ship |

### A2 — the outer tip

| | |
|---|---|
| What it is | The last leaf mass at the branch's end, hanging over the cottage roof ridge against open sky |
| Why it is attractive | **The farthest point from the trunk**, so it is where real wind amplitude would be greatest — and the only candidate with essentially **no bark in it** (1 px), so nothing inside it has to stay rigid |
| Caution | It sits directly above the roof. The roofline is approved scenery and **must not change**; the rectangle's lower rows contain sky and roof tiles that stay byte-identical |

### A3 — the lower sprays

| | |
|---|---|
| What it is | Leaves hanging below the branch on the trunk side, against the distant hillside |
| **The honest caveat** | Its backdrop is **mostly hazy distant hills, not sky.** The 450 silhouette figure counts the sky that is visible there, but much of what a leaf would move across is blue-green hill at a similar tone. **Displacement will read less strongly here than in A1 or A2 for the same pixel distance** |
| Verdict | **Lowest priority of the three.** Worth proposing because it is the only candidate on the trunk side, and a breeze that moves only the right half of a tree looks odd — but it buys the least per pixel |

### Disjointness

| | |
|---|---|
| A1, A2, A3 pairwise | **disjoint** |
| Against all twelve locked rectangles | **disjoint** — A2 and A3 have no overlap with anything; A1 overlaps **only** the current canopy element, which it replaces |
| Rectangles after refinement | **14** (12 − 1 + 3) |
| Pairs to assert | **91** |

---

## 5. Coordinated movement, and not animating the tree as one object

The owner's constraint is explicit: **do not animate the entire tree as one
rigid object.** Three separate elements satisfy it structurally, and the timing
is what makes them read as one breeze rather than three twitches.

| | |
|---|---|
| **The mechanism already exists** | `phase_offset_ms`, used by E05 at 0 / 440 / 880 ms |
| **A travelling gust** | Offsets ordered by distance from the trunk — A3 first, then A1, then A2 — make the gust appear to move outward along the branch. A real gust crossing a tree does exactly that |
| The tension, stated | A legible travelling breeze wants the three to share a cycle length. E05's three elements deliberately do **not** share one (5,000 / 6,180 / 6,160 ms), which is what stretches the combined pattern to 11.0 days. **Three canopy elements on one shared cycle with ordered offsets would shorten the combined pattern** |
| How much | If all three canopy elements share a 6,000 ms cycle, the twelve-element pattern recomputes; the exact figure depends on the final set and should be computed before anything locks, not estimated here |
| **Recommendation** | **Share a cycle across the three canopy elements, with ordered offsets.** A tree whose three parts move on unrelated rhythms does not look like one tree in wind, and that is the defect the owner is asking to fix |

### Preserving the silhouette

| | |
|---|---|
| What must not happen | The tree's outline changing shape in a way that reads as the tree *growing* or *shrinking* |
| How it is bounded | Every frame is compared against the approved background inside a permitted-change mask, so the artist declares exactly which pixels may change. **A mask that stops a few pixels inside the outermost leaves preserves the silhouette by construction** |
| The trade | A mask that preserves the outline exactly also prevents leaves moving *into* sky, which is where movement reads most. **This is an artistic judgement, and it is the central one in this refinement** |
| Our recommendation | Let the outer leaves move into sky — that is the point — but keep the *extent* of the silhouette roughly constant: a leaf that moves right should leave sky behind it, not extend the canopy |

### Background reconstruction

Same contract as E05, and easier here than anywhere so far:

| | |
|---|---|
| A1 | 46.5% sky. A leaf vacating a pixel exposes **sky**, which the artist paints directly |
| A2 | 26.7% sky plus roof tiles. Sky above, approved roof below — both known and static |
| A3 | 50.9% "sky" by the classifier, much of it **hazy hill**. The hardest of the three |
| Proven at build time | Frame 0 and the final logical phase must be **byte-identical to the approved background over the whole rectangle**, as for all E05 vegetation |

---

## 6. How both the baseline and the refinement can ship

**A1 contains the current element, so they cannot both be enabled: two elements
may not own a pixel.** But the owner asked for the existing canopy to be
retained for comparison, and there is a precedent for exactly this.

| | |
|---|---|
| The precedent | `env currents 200 | 280` — the approved default and a diagnostic alternative, selectable at run time, both in flash, one active at a time |
| **The proposal** | **`canopy baseline | refined`** — the delivered 40×33 element and the refined set as mutually exclusive variants of the same slot |
| What it costs | Flash for both atlases, which is cheap, and one selector. **No overlap problem**, because only one variant is ever enabled |
| **What it buys** | The amplitude question gets settled **by A/B on the panel in one session**, instead of by argument. That is how the smoke variants were meant to be compared, and it is the cheapest way to avoid a second round of "still too subtle" |

**This is the recommended shape of the deliverable**, and it is why the proposal
does not simply replace the element.

---

## 7. Resource projections

**Baseline: the measured twelve-element E05 firmware. All E06-A figures are
calculated, not measured.**

| Option | Net dirty change | Worst unmerged | Share | Flash change | Flash total |
|---|---|---|---|---|---|
| Today, twelve elements | — | **36,308 px** | **15.76%** | — | **10.85%** |
| **A1 only** | **+3,096** | **39,404 px** | **17.10%** | +72,480 B | **11.28%** |
| A1 + A2 | +5,016 | 41,324 px | 17.94% | +110,880 B | 11.51% |
| A1 + A2 + A3 | +8,148 | 44,456 px | 19.30% | +173,520 B | 11.88% |

Flash assumes **10 runtime frames** per element after deduplication, and nets
off the existing canopy's 15,840 B. Keeping the baseline variant in flash as
well adds its 15,840 B back.

| | |
|---|---|
| **Resident SRAM for artwork** | **0** — read from flash in place |
| Renderer state per element | ≈ 24 B |
| Two more elements (A2, A3) | ≈ **48 B** of static SRAM |
| 16 KiB reserve | **PRESERVED** — 35,472 B free today |
| Flash read, worst, A1+A2+A3 | **2.67 MB/s** at 30 FPS, against the 3.46 MB/s costed point |
| SRAM traffic, worst | 8.00 MB/s, plus the 26.6 MB/s scanout |
| Dirty regions | **14**, against `kMaxDirtyRegions` 40 |

**Flash is not a constraint and SRAM is not a constraint.** The constraint worth
watching is the worst-case dirty area: 19.30% for the full set, against a 15.76%
figure the owner has just confirmed produces no visible stutter. **That is a
3.5-point step, and it should be measured rather than assumed.**

---

## 8. Recommendation

| | |
|---|---|
| **Commission A1 alone first** | 4,416 px, +0.43% flash, **616 silhouette pixels against the current 360**. It is the mass the eye reads as the tree's edge, and it supersedes the element the owner rejected |
| **Deliver it as a selectable variant** | `canopy baseline | refined`, so the A/B happens on the panel |
| Then measure | Worst case rises 15.76% → 17.10%. The first time one measurement would be compared against another |
| **A2 second** | Cheap, 1,920 px, and the farthest point from the trunk — the most physically plausible place for larger amplitude |
| **A3 last, or not at all** | Its backdrop is hill rather than sky, so it buys the least per pixel |
| **Amplitude** | Larger than 1.95 px, and the art agent should deliver **two amplitudes** of A1 for comparison. The willow's approved 2.65 px over 875 px is the known-good reference point |

> **The one thing to avoid:** fixing "too subtle" by increasing displacement
> alone. The measured evidence says footprint is what failed — the flowers work
> at 2.05 px — so a canopy that moves 1,196 foliage pixels by 2.5 px should
> read correctly, and one that moves 195 pixels by 5 px would probably read as
> a twitch.

---

## 9. Acceptance criteria

### Automated, before any build is handed over

| | |
|---|---|
| **Frame 0 and the final logical phase byte-identical to the approved background**, whole rectangle | As for all E05 vegetation |
| **Zero pixels outside the permitted-change mask differ from the background**, every frame | The trunk, the branches, the roofline and the hillside are in the protected set |
| **The tree silhouette's extent** | Reported: the outermost changed pixel per row, against the background's outermost foliage pixel. A canopy that grows is a finding |
| Rectangles disjoint from all others | `constexpr` all-pairs assertion, now 91 pairs |
| Sequence valid, every runtime frame reachable | |
| **Moving footprint reported, and compared against the current 195 px** | The number this refinement exists to raise |
| Calm checks on the vegetation calibration | |
| Host tests, sanitizers, memory reserve, importer self-test, hygiene | As for every build |

### Physical, the owner's judgement

| | |
|---|---|
| **Is the canopy now visible without looking for it?** | **The primary question**, and the one the current element failed |
| Side by side with the baseline variant, is the refinement better? | §6 |
| **Does the tree read as moving in one breeze**, rather than three independent patches? | §5 |
| Do the trunk and the major branches stay completely still? | |
| **Is the silhouette preserved** — does the tree still have the same outline? | |
| Does the exposed sky behind moving leaves look right? | |
| Is the amplitude right, too much, or still too little? | |
| Any rectangle edge visible at `[126,26]`, `[218,0]` or `[86,74]`? | |
| No stutter at the recomputed combined period | |
| Background restores exactly | |
| 30-minute soak | **Still outstanding from E05** |

---

## 10. Scope

| | |
|---|---|
| This proposal | **PREPARED. Not commissioned, not approved, not implemented** |
| Replacement canopy artwork | **NOT GENERATED** |
| The existing canopy animation | **RETAINED unchanged as the baseline** |
| Willow and flower artwork and timing | **LOCKED** |
| E01–E04 production assets | **Preserved byte-identically** |
| A global vegetation intensity increase | **NOT proposed** |
| Animating the tree as one rigid object | **EXCLUDED** |
| Run-time deformation, procedural geometry, alpha blending | **EXCLUDED** |
| E06-B…E wildlife, leaves, aquatic life | **Separate** — `docs/art/M1A_E06_SCOPE.md` |
| M1-B, further character production, candidate selection | **NOT STARTED** |
