# E06-A — Canopy Refinement: Artistic and Technical Contract

**Preparation authorised 2026-12-04, after the owner's E05 review found the
canopy too subtle and the telemetry confirmed it was working.**

**Specification and analysis only. No artwork is generated, no replacement
artwork is produced, no firmware is altered.** The existing canopy animation is
retained unchanged as the comparison baseline.

| | |
|---|---|
| What the owner reported | **Canopy: too subtle.** Willow: appropriate. Flowers: appropriate. Overall vitality: insufficient |
| What the telemetry reported | **Canopy: 795 frame changes, 0 skipped**, against 797 predicted |
| **Therefore** | **An artistic refinement, not a renderer defect.** The clock, the sequence, the resting hold and the dirty-marking are all correct |
| What is locked | **Willow and flower artwork and timing**; the Candidate B background; all E01–E04 production artwork and timings |
| What is retained | **The existing canopy artwork**, as the comparison baseline |
| What is excluded | A **global** increase in vegetation movement |

---

## 1. Why the canopy failed — measured, not assumed

The per-element verdict is more useful than a single judgement, because two
elements sit within 0.1 px of each other in displacement and only one works.

| | Moving footprint | Max tip displacement | px per band | Verdict |
|---|---|---|---|---|
| E05-A willow | **875 px** | 2.65 px | 448 | **Appropriate** |
| E05-C flowers | **404 px** | 2.05 px | 467 | **Appropriate** |
| **E05-B canopy** | **195 px** | **1.95 px** | **330** | **TOO SUBTLE** |

> **Footprint decided it, not displacement.** 1.95 px against 2.05 px is not a
> perceptible difference in how far a leaf travels. **195 px against 404 is a
> factor of two in how much of the scene moves at all** — and 404 px is itself
> only 0.18% of the panel.

### The perceptibility criterion this gives us

**The panel has now bracketed the threshold**, which no analysis could do:

| | |
|---|---|
| **195 moving px — fails** | measured |
| **404 moving px — passes** | measured |
| **Therefore the threshold lies between them** | and is the first empirical figure this project has for "visible vegetation" |
| **Design target for E06-A** | **≥ 600 moving pixels**, a 50% margin above the known-good 404 |
| Stretch target | ≈ 875, matching the willow, which the owner called appropriate rather than merely visible |

**This is the criterion §4 of the brief asks for.** It replaces "pick a cluster
with a clean silhouette" — which is how the 195 px element was chosen, and which
optimised for the wrong thing.

### The mistake to avoid, named

> *Avoid the previous mistake of selecting vegetation solely because it is
> inexpensive to animate.*

The current element is the **cheapest** vegetation rectangle in the scene and
the **least band-efficient** (§6). It was chosen because its leaf cluster has
the highest sky-border fraction on the whole tree — **14.4%, the best in the
tree** — which was a sound instinct applied to a 229-pixel cluster. **Cheapness
and a clean silhouette are both necessary and neither is sufficient.**

---

## 2. Annotated diagrams

In `assets/e06_prep/`. **Diagnostic annotations, not artwork.** No approved
pixel is modified and no replacement artwork is generated.

| File | Scale | What it shows |
|---|---|---|
| `annotated_e06a_regions_480.png` | **native** | All three candidates, the current element in **magenta**, the twelve locked rectangles in **red**, and **every sky-adjacent foliage pixel on the panel** tinted cyan — the legible moving edge as a shape rather than a number |
| `variation_a_480.png` / `variation_a_4x.png` | **native** / **4×** | Variation A: A1 alone. The 4× view is the one that makes the case — the current magenta element is a small spray inside a much larger leaf curtain that was left still |
| `variation_b_480.png` / `variation_b_3x.png` | **native** / **3×** | Variation B: A1 + A2 |
| `variation_c_480.png` / `variation_c_3x.png` | **native** / **3×** | Variation C: A1 + A2 + A3 |
| `band_cost_3x.png` | **3×** | The same three regions with **staging-band boundaries** drawn in blue — the cost §6 is about |
| `annotated_canopy_3x.png`, `annotated_canopy_outer_4x.png` | 3× / 4× | The branch structure and the outer tip |

---

## 3. The tree, surveyed

| | |
|---|---|
| **Trunk** | `x 0–60`, full height. **Static, and must remain so** |
| **Major branches** | Sweeping right from the trunk at `y ≈ 30–100`, reaching `x ≈ 250`. **Static** |
| **Foliage on the panel** | 30,597 px |
| **Foliage within 3 px of visible sky** — the legible moving edge | **4,218 px** |
| What the current element reaches | **360 px of it**; it moves **195** |
| Largest connected foliage components | `[37,13,79,43]` 905 px · `[195,0,52,48]` 601 · `[100,0,66,30]` 592 · `[0,0,33,55]` 569 |
| The component the current element animates | **`[173,37,22,28]`, 229 px** — 14th largest, highest sky-border fraction |

### Silhouette density, by 10×10 block

Sky-adjacent foliage, `x 90–270`, `y 0–130`. The three bands the candidates
follow are the three clusters of high numbers:

```
        90 100 110 120 130 140 150 160 170 180 190 200 210 220 230 240 250 260
   0     0   0   0   0   0   0   0   0   0   0   0   0   0   0   0   0   0  11
  10     0   0   0   1   0   0   0   0   0   0   0   0   0   5  25  22  27  45   <- A2
  20     0   0   0   3   0   0   0   0   0   4   3   0   0   3  36   6  34   0
  30     0   0   6   1   0   0   0   0   6  39  31  23   0   0   9   8   0   0
  40     0   0   0   6  32  27  34  27  29  35   9  38  34  35  26   0   0   0   <- A1
  50     0   0  15  23   2  13  14  34  55  56  27   0   0   0   0   0   0   0
  60     0   0   9   6   2   0   0   2   7  26   0   0   0   0   0   0   0   0
  70     1   0   4  25  10   0   0   0   0   0   0   0   0   0   0   0   0   0
  80    33  24  31  44   0   0   0   0   0   0   0   0   0   0   0   0   0   0   <- A3
  90    11  37   0   0   0   0   0   0   0   0   0   0   0   0   0   0   0   0
 100     0   1  28  38  16   0   0   0   0   0   0   0   0   0   0   0   0   0
 110     0   8  18  20   5   0   0   0   0   0   0   0   0   0   0   0   0   0
 120     7   8   8  26   2   0   0   0   0   0   0   0   0   0   0   0   0   0
```

### The three candidate regions

| | | Rect | Area | Foliage | Sky | Silhouette | Bark | Bands | px/band |
|---|---|---|---|---|---|---|---|---|---|
| **A1** | main hanging fringe | `[126,26,92,48]` | **4,416** | 1,196 | 2,055 (46.5%) | **616** | 67 | **5** | **883** |
| **A2** | outer tip, over the roof ridge | `[218,0,60,32]` | **1,920** | 610 | 512 (26.7%) | 1 | **3** | 640 |
| **A3** | lower sprays | `[86,74,54,58]` | **3,132** | 699 | 1,594 (50.9%) | 15 | **5** | 626 |
| | *current E05-B* | `[159,35,40,33]` | *1,320* | *465* | *568* | *360* | *1* | *4* | *330* |

**All three are disjoint from each other and from every locked rectangle.** A1
overlaps **only** the current canopy element, which it supersedes — §8 explains
how both can ship.

| Region | Attachment, displacement space, and reconstruction |
|---|---|
| **A1** | **The branch runs along its upper edge — 67 bark pixels.** That is the attachment point, and displacement must taper to **zero** there. 46.5% sky gives the leaves somewhere to move *into*, which is what makes displacement visible; a vacated pixel exposes **sky**, which the artist paints directly |
| **A2** | **1 bark pixel** — nothing inside it must stay rigid, so it is the freest of the three. It is also the **farthest point from the trunk**, where real wind amplitude would be greatest. Its lower rows contain **approved roof tiles**, which must stay byte-identical |
| **A3** | 15 bark px. **Its backdrop is mostly hazy distant hill, not sky** — the 50.9% "sky" figure counts what the classifier sees, and much of what a leaf would move across is blue-green hill at a similar tone. **The same pixel distance reads less strongly here**, so A3 buys the least per pixel. Reconstruction is also hardest here |

---

## 4. The three artistic variations

**Exploration directions, not approved production assets.** Displacement and
timing are the art agent's to determine from the actual artwork.

### Variation A — Moderate

| | |
|---|---|
| **Shape** | **One region: A1 `[126,26,92,48]`**, 4,416 px, 5 bands |
| What moves | The main hanging leaf curtain, as one coherent mass, with a gentle sway |
| Target moving footprint | **≥ 600 px**, against the current 195 and the known-good 404 |
| Timing | One cycle, the art agent's choice. The existing gust-plus-hold shape applies |
| **Why this is the recommended starting point** | It needs **no new mechanism**, replaces exactly the element the owner rejected, adds **one** band-commit over the current element, and is the **most band-efficient** candidate at 883 px/band |
| Cost | worst dirty **15.76% → 17.10%**, flash **→ 11.28%** |

### Variation B — Expressive

| | |
|---|---|
| **Shape** | **Two regions: A1 + A2**, 6,336 px, 8 bands |
| What moves | The main curtain, plus the outer tip over the roof ridge — **more noticeable movement in the place where wind would actually be strongest** |
| Why these two and not three | A2 is the freest region (1 bark px) and the most physically plausible place for larger amplitude. **A3 is held back** because its hill backdrop weakens the read |
| Timing | Two cycles. Independent, or related — §5 |
| Cost | worst dirty **→ 17.94%**, flash **→ 11.51%**, **+4 band-commits** over the current element |

### Variation C — Passing breeze

| | |
|---|---|
| **Shape** | **Three regions: A1 + A2 + A3**, 9,468 px, 13 bands |
| What moves | A gust that **progresses along the branch and settles** — A3 nearest the trunk first, then A1, then A2 at the tip |
| **How** | **`phase_offset_ms`, which already exists** and is already in use at 0 / 440 / 880 ms across the E05 elements. Offsets ordered by distance from the trunk make the gust appear to travel outward |
| **The requirement that makes it work** | **The three must share one cycle length.** Three regions on unrelated rhythms do not read as one gust; they read as three patches twitching |
| **The cost of that requirement** | §5b. It is a timing consequence, not a performance one |
| Cost | worst dirty **→ 19.30%**, flash **→ 11.88%**, **+9 band-commits** over the current element |
| Honest note | **The most expensive variation and the one whose extra region buys the least**, because A3's backdrop is hill. It is proposed because a breeze that moves only the right half of a tree looks odd, and that is an artistic argument rather than a measured one |

### What all three must preserve

| | |
|---|---|
| Trunk and major branches | **Completely still** |
| **The tree's silhouette extent** | Leaves may move **into** sky — that is the point — but the canopy's outline must not read as growing or shrinking. A leaf moving right should leave sky behind it |
| Every pixel outside the permitted-change mask | **Byte-identical to the approved background** |
| **Frame 0 and the final logical phase** | **Byte-identical to the approved background over the whole rectangle** — the E05 vegetation contract, unchanged |

---

## 5. Timing

### 5a. The mechanism is unchanged

| | |
|---|---|
| Opaque RGB565 tiles | **Reused** |
| Phase-to-frame sequence | **Reused** |
| Deterministic RGB565 deduplication, derived from the pixels | **Reused** |
| **Explicit-duration resting holds** | **Reused.** The canopy's current 3,100 ms hold is 14.09 phases of 220 ms, and that is why holds are durations |
| Zero redraws while resting | **Reused** — and now **measured**: 1,699 avoided redraws against 1,703 predicted |
| Independent elapsed-time clocks | **Reused** |
| Stationary-pixel protection | **Reused** |
| Run-time foliage deformation | **EXCLUDED** |

### 5b. One number is holding up the 11-day combined pattern, and it is fragile

The twelve-element combined pattern is **951,720,000 ms — 11.02 days**. It is
worth knowing where that comes from before the canopy's cycle changes:

| | |
|---|---|
| The other eleven elements alone | **9,240,000 ms — 2.57 hours** |
| **The canopy's 6,180 ms cycle** | `6,180 = 2² × 3 × 5 × 103`. **The factor of 103 is unique in the scene**, and multiplying 2.57 hours by 103 is what gives 11.02 days |

| Canopy cycle | Combined pattern |
|---|---|
| **6,180 ms (today)** | **11.02 days** |
| 5,940 ms | 0.96 days |
| 6,600 ms | **0.11 days — 2.6 hours** |

> **The 11-day figure is a byproduct of an arbitrary cycle length, not a designed
> property.** A refinement that changes the canopy's cycle will very probably
> lose it, and **that is not a defect** — 2.6 hours is already far beyond
> anything an observer could learn. It is recorded so nobody later reports a
> regression in a number that was never engineered.
>
> **The art agent should choose the cycle the artwork needs.** If a long
> combined pattern is wanted for free, a cycle with a large prime factor
> provides it; nothing requires one.

**For Variation C**, keeping the shared cycle at **6,180 ms** preserves the
11.02-day pattern, because the factor stays in the set. That is the cheapest way
to have both the travelling gust and the long pattern.

---

## 6. One larger region, or several smaller ones?

**This is the question §6 of the brief asks, and the telemetry answers it.**

### Synchronisation is paid per BAND, not per region

`commit_physical_region()` writes a region **band by band** — 12 physical rows
at a time — and **each band may wait for the scanout beam to leave its window**.
From the measured session:

| | |
|---|---|
| Element commits over the counted ≈704 s | ≈ **35,907** |
| **Band commits** over the same interval | ≈ **162,556** — a mean of **4.53 bands per element commit** |
| **Beam waits reported** | **4,065** |
| **So the fraction of band commits that actually blocked** | **≈ 2.50%** |
| **Worst single beam wait** | **1,874 µs** — longer than a whole 986 µs blanking interval |

**A band is the unit of synchronisation. Pixels are not.** So the right cost
metric for a region is **pixels per band**, and the current canopy element is
the worst in the entire scene:

| | px/band |
|---|---|
| E03-A3 outflow | **1,376** |
| E03-A2 middle | 1,064 |
| E03-B bridge | 917 |
| **A1 (proposed)** | **883** |
| E01 waterwheel | 830 |
| E02-B wake | 680 |
| A2 (proposed) | 640 |
| A3 (proposed) | 626 |
| E05-C flowers | 467 |
| E05-A willow | 448 |
| E04 smoke | 412 |
| E03-A1 approach | 383 |
| **E05-B canopy (current)** | **330 — least efficient in the scene** |

### And the consequence for splitting

**Bands are horizontal strips, so how a region is split matters more than how
much is split.**

| | Pixels | Bands | |
|---|---|---|---|
| A1 as **one** region | 4,416 | **5** | |
| A1 as **three side-by-side columns** | 4,320 | **15** | **3.0× the bands for the same pixels** |
| A1 as **three stacked rows** | 4,416 | **7** | 1.4× — only the partial bands at each seam |

> **Horizontal splitting triples the synchronisation cost; vertical stacking is
> nearly free.** Three columns each span the same five rows of bands, so each
> pays all five.

### The recommendation that follows

| | |
|---|---|
| **Prefer one larger region** where the artwork allows it | A1 at 883 px/band is nearly three times as efficient as the element it replaces |
| **Never split a cluster into side-by-side columns** | It is the single most expensive shape available |
| Where several regions are genuinely wanted — Variation C | **Separate them vertically**, which A1/A2/A3 already are: bands 2–6, 0–2 and 6–10 |
| **Total dirty area is not the whole cost** | Variation C adds 8,148 px over the current element **and 9 band-commits**. The pixels are 22% of the panel's worth; the bands are a 3.25× increase in synchronisation opportunities for this element |
| What is not claimed | **A µs figure per band.** `EnvStats::beam_wait_us` is accumulated by the firmware and **never printed by `env status`** (§9), so the *mean* wait is unknown — only the count and the worst |

---

## 7. Resource projections

**Baseline: the measured twelve-element session, `M1A_E05_TELEMETRY.md`.**

| Measured baseline | |
|---|---|
| Maximum observed dirty area | **36,308 px (15.76%)** |
| Worst composition | **12,434 µs** |
| Worst total update | **15,565 µs** — 46.70% of the 30 FPS budget |
| Worst framebuffer write | **873 µs** (a sum across commits — R46) |
| Flash utilisation | **10.85%** |
| Conservative SRAM above the reserve | **19,088 B** (build-time accounting, retained per §1 of the brief) |

### Per variation

| | Regions | Area | Bands | Net dirty | **Worst dirty** | Flash | Env regions |
|---|---|---|---|---|---|---|---|
| Today (current canopy) | 1 | 1,320 | 4 | — | **36,308 (15.76%)** | 10.85% | 12 |
| **A — Moderate** | **1** | 4,416 | **5** | **+3,096** | **39,404 (17.10%)** | **11.28%** | **12** |
| **B — Expressive** | **2** | 6,336 | **8** | **+5,016** | **41,324 (17.94%)** | **11.51%** | **13** |
| **C — Passing breeze** | **3** | 9,468 | **13** | **+8,148** | **44,456 (19.30%)** | **11.88%** | **14** |

Flash assumes **10 runtime frames** per region after deduplication and nets off
the current canopy's 15,840 B. Retaining the baseline variant in flash for
comparison (§8) adds its 15,840 B back.

| | |
|---|---|
| **Resident artwork SRAM** | **0** — read from flash in place, as every element is |
| Renderer state per extra element | ≈ **24 B** static |
| Variation C's two extra elements | ≈ **48 B** of the 19,088 B conservative budget — **0.25%** |
| 16 KiB reserve | **PRESERVED** in all three |
| Dirty-region list | 12–14 regions against `kMaxDirtyRegions` **40** |

### Forced redraws are not naturally coincident phase changes

**This distinction matters for interpreting every figure above**, and it is why
the 36,308 px observation is weaker evidence than it looks:

| | |
|---|---|
| **A forced full-element redraw** | `env_enable()` calls `force_redraw()`, so `env on` makes **all twelve elements commit in the next tick** regardless of their phases. That alone produces **36,308 px** |
| **A naturally coincident phase change** | Twelve independent clocks crossing a boundary in the same update. Simulation puts it at **about once an hour** — so in a 733 s session one would expect **0.2** of them |
| **What the statistics cannot tell us** | Which one happened. `every element changed` and `most in one update` are **printed by the firmware but were truncated from the capture** |
| **What is nonetheless established** | The renderer **did** commit 36,308 px in one update, at 15,565 µs and zero errors. **The worst case is affordable** — only its natural frequency is unknown |
| **Why it matters here** | Each variation's "worst dirty" figure above is a **forced-redraw** figure. The *natural* worst case for Variation C is rarer still, because three canopy regions sharing one cycle change together but need the other nine to coincide as well |

### Linear extrapolation is not a bound

> *Do not treat linear rendering-area extrapolation as a guaranteed performance
> bound.*

**Adopted.** The measured cost is **0.429 µs of total update per dirty pixel**
and **0.024 µs of framebuffer write per dirty pixel**, and scaling those gives:

| | Linear projection of total update | Share of the 33,333 µs budget |
|---|---|---|
| A | ≈ **16.9 ms** | 50.7% |
| B | ≈ **17.7 ms** | 53.2% |
| C | ≈ **19.1 ms** | 57.2% |

**These are the optimistic bound, not estimates.** Cost is not linear in area
because:

| | |
|---|---|
| **Synchronisation is per band** | Variation C adds 9 band-commits, each a fresh opportunity to block for up to 1,874 µs |
| Composition dominated the worst update | 12,434 µs of the 15,565 µs, and composition is per band as well |
| More regions means more fixed per-region overhead | Not just more pixels in one region |

**The only way to know is to measure at each step**, which is why §10 recommends
one variation at a time.

### Capacity reserved for what comes later

| | Worst dirty | + ten inhabitants (17,680 px) + twelve wildlife objects (2,544 px) |
|---|---|---|
| **A** | 39,404 (17.10%) | **59,628 px — 25.88%** |
| **B** | 41,324 (17.94%) | **61,548 px — 26.71%** |
| **C** | 44,456 (19.30%) | **64,680 px — 28.07%** |
| *the figure `M1A_PLAN.md` §5 costed* | | *57,600 px — 25%* |

> **All three variations leave the eventual full workload above the 25% costed
> point**, by 0.9, 1.7 and 3.1 points respectively. That figure is a planning
> reference rather than a limit, and the all-opaque-tile format decision already
> put the measured flash rate well below its bandwidth equivalent — but
> **Variation C spends a third of the remaining margin on the canopy's least
> valuable region**, and that is the trade to be aware of.
>
> **Also note that `kMaxDirtyRegions` already needs raising** for the
> moving-object workload (R38, reopened): 14 environmental regions plus ten
> inhabitants and twelve wildlife objects is **58 rectangles before merging**
> against a limit of 40. Variation C's two extra regions make that marginally
> worse, and the fix is independent of this contract.

---

## 8. How the baseline and the refinement both ship

**A1 contains the current element, so they cannot both be enabled** — two
elements may not own a pixel. But the owner requires the existing canopy to be
retained for comparison, and there is a precedent.

| | |
|---|---|
| The precedent | **`env currents 200 | 280`** — the approved default and a diagnostic alternative, selectable at run time, both in flash, one active at a time |
| **The proposal** | **`canopy baseline | refined`** — the delivered 40 × 33 element and the refined region(s) as **mutually exclusive variants of one element slot** |
| Cost | Flash for both atlases, which is cheap, and one selector. **No overlap problem**, because only one variant is ever enabled |
| **What it buys** | **The visibility question gets settled by A/B on the panel in one session**, rather than by a second round of "still too subtle" |

**This is the recommended shape of the deliverable**, and it is why the contract
does not simply replace the element.

---

## 9. Instrumentation this refinement would benefit from

**Specified separately and not implemented:**
`docs/architecture/INSTRUMENTATION_PROPOSAL.md`.

The two items that bear directly on E06-A:

| | |
|---|---|
| **Per-region framebuffer-write duration** (R46) | The current figure is a **sum across every commit in an update**, so it cannot show whether a *larger* region's single write is comfortably inside its window. **That is exactly the question Variation A raises** by making one region 3.3× bigger |
| **Total beam-wait time in `env status`** | `EnvStats::beam_wait_us` is accumulated by the firmware and **never printed**. Without it the *mean* wait is unknown, so §6's per-band cost model has a count and a worst case but no average |

---

## 10. Acceptance criteria

### Automated, before any build is handed over

| | |
|---|---|
| **Frame 0 and the final logical phase byte-identical to the approved background**, whole rectangle | The E05 vegetation contract, unchanged |
| **Zero pixels outside the permitted-change mask differ from the background**, every frame | Trunk, branches, roofline, hillside and clouds are in the protected set |
| **Moving footprint reported, and ≥ 600 px** | §1. The number this refinement exists to raise, with the threshold derived from measurement |
| **Silhouette extent reported** — outermost changed pixel per row against the background's outermost foliage pixel | **A canopy that grows or shrinks is a finding** |
| **px/band reported per region** | §6. A region below ≈ 500 px/band should be justified or reshaped |
| Rectangles disjoint from all others | `constexpr` all-pairs assertion — **66 pairs for A** (12 regions, unchanged count), **78 for B** (13), **91 for C** (14) |
| Sequence valid, every runtime frame reachable, cycle ends at rest | |
| Deterministic RGB565 deduplication; source, runtime and sequence counts reported separately | |
| Combined pattern recomputed and reported | §5b. **Not** required to stay at 11.02 days |
| Calm checks on the vegetation calibration | |
| All E01–E05 approved frames byte-identical | Willow and flowers included |
| Host tests, sanitizers, memory reserve, importer self-test, hygiene | As for every build |

### Physical, the owner's judgement

| | |
|---|---|
| **Is the canopy now visible without looking for it?** | **The primary question**, and the one the current element failed |
| **Side by side with the baseline variant, is the refinement better?** | §8 — the comparison the selector exists for |
| Is the amplitude right, too much, or still too little? | |
| **Does the tree read as moving in one breeze** rather than as separate patches? | Decisive for Variation C, relevant to B |
| For C: **does the gust appear to travel** along the branch? | |
| Do the trunk and the major branches stay completely still? | |
| **Is the silhouette preserved** — does the tree still have the same outline? | |
| Does the exposed sky behind moving leaves look right? | The reconstruction, judged |
| Any rectangle edge visible at `[126,26]`, `[218,0]` or `[86,74]`? | |
| **Is the scene still peaceful?** | "More vitality" is not "more activity" |
| No stutter at the recomputed combined period | |
| Background restores exactly — `fbhash` against static Candidate B | |
| **Still outstanding from E05, and asked again** | The **30-minute soak**, the **application rate**, the **simultaneity counters**, and **per-element skipped poses for E01–E04** |

### Recommended sequence

| | |
|---|---|
| **1. Variation A alone**, as a selectable variant | One region, one new band, the most efficient candidate, and it directly replaces the rejected element |
| 2. Measure | 15.76% → 17.10%. The first measurement-against-measurement comparison this project would have |
| 3. If A reads correctly, stop there | The owner's objection was the canopy, and A answers it |
| 4. If more vitality is still wanted | **B before C** — A2 is free of bark, farthest from the trunk and more legible than A3 |
| 5. C only if a travelling gust is specifically wanted | And then with the shared cycle at 6,180 ms, to keep the long combined pattern |

---

## 11. Scope

| | |
|---|---|
| This contract | **PREPARED. Not commissioned, not approved, not implemented** |
| Replacement canopy artwork | **NOT GENERATED** |
| Firmware | **UNALTERED** |
| The existing canopy animation | **RETAINED unchanged as the comparison baseline** |
| Willow and flower artwork and timing | **LOCKED.** The owner approved their intensity specifically |
| The Candidate B background, and all E01–E04 artwork and timings | **PRESERVED** |
| A global vegetation intensity increase | **NOT proposed** |
| Animating the tree as one rigid object | **EXCLUDED** |
| Run-time foliage deformation, procedural geometry, alpha blending | **EXCLUDED** |
| Butterflies, birds, falling leaves, aquatic life, a moving-object renderer | **NOT implemented** — `docs/art/M1A_E06_SCOPE.md` |
| Weather simulation, further character production, M1-B | **NOT STARTED** |
| Candidates A and C | **RETAINED** |
| **Candidate B** | **NOT the final selection** |

**Preserved unchanged:** the single native 480 × 480 RGB565 framebuffer; the
11,520-byte staging band and staged complete-region composition; beam-aware
commits; the 15 MHz pixel clock; the **16 KiB SRAM reserve**; flash-resident
frame-critical assets; no frame-critical microSD access; no continuous
full-screen redraw; the provisional **30 FPS** target.

**M1-A stops at the E06-A art-agent handoff:** `docs/art/M1A_E06A_ART_PROMPT.md`.
