# M1-A E05 — Vegetation Movement: Artistic and Technical Contract

**Candidate B only. Technical preparation authorised 2026-12-04.**

**Specification and analysis only. E05 is not implemented, no artwork is
generated, and nothing is substituted.** Implementation waits on artistic
approval.

> **E05 is the final planned environmental animation milestone for Candidate B.**
> Nine elements already move the water and light the chimney. Vegetation is what
> makes the air itself feel present — and the owner's requirement is that it
> **responds to a gentle breeze rather than moving perpetually.** That single
> sentence is the hardest technical requirement in the milestone, and §6 is
> about it.

---

## 1. What the approved background actually contains

Measured from `assets/m1a_review/assets/candidate_b/background.png`.
**No vegetation is invented.**

| | Finding |
|---|---|
| **Total foliage** | **30,597 px — 13.28% of the panel** (heuristic, §2a) |
| **The great tree** | Trunk and major branches from the left edge; canopy filling the whole top-left, plus a second foliage mass at the roots in the bottom-left. Reaches `x ≤ 275` in rows `0–36` |
| **The willow** | Right of the cottage, `x ≈ 400–479`, canopy `y ≈ 60–150`, trunk `y ≈ 115–170`. **Drooping fronds hanging free of the trunk** |
| **The blossom tree** | `x ≈ 347–412`, `y ≈ 90–175`. White blossom clusters on a slim trunk |
| **Riverbank vegetation** | Bottom-left: grass tufts, tall white flower spires and purple flowers, `x ≈ 50–200`, `y ≈ 365–480` |
| **Garden beds and trellis** | Lower right, `x ≈ 380–480`, `y ≈ 230–310`. Cabbage rows, a fence and a climbing trellis |
| **Cottage planting** | Window boxes and wall ivy. Small, architectural, against stonework |
| **Hillside and conifers** | Behind the willow and the blossom tree. **Distant scenery, not animation material** |

### Two measurements that shape everything below

| | |
|---|---|
| **Foliage is 30,597 px; the current worst-case dirty area is 30,449 px** | **Animating every identified foliage pixel would double the worst case in one milestone.** E05 is therefore a *selection* problem, not a coverage problem — which is exactly how the owner framed it: "proposed artistic categories, not requirements to animate every identified feature" |
| **Only 952 foliage pixels — 3.1% — sit against sky** | The other 96.9% of the foliage silhouette borders *more foliage*, the trunk, distant hills, the cottage or water. So "what is behind a leaf" is almost never "sky", and §5 is about that |

### 1a. Where the heuristics are and are not reliable

Foliage is `g > r + 12 and g > b + 20`; sky is `b > 140 and b > r + 25 and
b >= g + 5`. Both match things they should not — the foliage test catches moss
on stone and the grass-green of the hillside, and a blue-green bucket catches
hazy distant hills as readily as river water.

**The ratios, the collisions and the clearances below are robust to that
imprecision; exact boundaries are not. The art agent supplies the authoritative
mask**, exactly as for E01–E04.

---

## 2. Annotated diagrams

In `assets/e05_prep/`. **Diagnostic annotations, not artwork.** No approved
pixel is modified.

| File | What it shows |
|---|---|
| `annotated_e05_regions_480.png` | The full 480×480 background: proposed vegetation rectangles outlined **green** with their foliage tinted green and their bark/trunk pixels tinted **yellow**; the **nine locked** animation rectangles outlined **red**; and foliage pixels already owned by a locked element tinted **cyan** |
| `annotated_willow_4x.png` | `[392,48]`–`[480,172]` at 4×. The fronds, the trunk and the rectangle boundary |
| `annotated_great_tree_5x.png` | `[50,60]`–`[140,120]` at 5×. The hanging leaf spray, the stationary branch above it, and the sky behind |
| `annotated_riverbank_3x.png` | `[30,330]`–`[200,480]` at 3×. **The collision**: the locked E03 rectangles in red, the proposed bank rectangle in green, and the flower spires that straddle the boundary |
| `annotated_blossom_4x.png` | `[336,80]`–`[406,184]` at 4×. The blossom crown and its right-hand boundary against the willow |

**What the enlarged views show that the numbers do not:** the willow's fronds
hang clear of its trunk and read as a curtain, which is why they are the pilot;
the great tree's leaves interleave with its own branches at pixel scale; and the
riverbank's tall white spires are cut in half by a locked rectangle.

---

## 3. The regions, and the collision the owner predicted

### 3a. Vegetation already owned by a locked element

The owner's warning was exact:

> *The fact that vegetation appears stationary in existing opaque water tiles
> does not guarantee that it can be animated independently without composition
> conflicts.*

Measured against the nine accepted rectangles:

| Locked element | Foliage px inside it | Inside its permitted-change mask? |
|---|---|---|
| e03_b_bridge | **138** | **0** — all proven stationary |
| e03_c_pool | **100** | **0** |
| e03_a_approach | **96** | **0** |
| e01_waterwheel | 40 | **0** |
| e03_a_middle | 26 | **0** |
| e02_tailrace | 25 | **0** |
| e03_a_outflow | 19 | **0** |
| e02_wake, e04_smoke | 0 | — |
| **Total** | **444 px — 1.5% of all foliage** | **0 inside any mask** |

**Every one of those 444 pixels is currently proven stationary**, byte-identical
to the approved background in all 82 frames. **None of them is available to
E05**, for two independent reasons:

| | |
|---|---|
| **Ownership** | The thirteen rectangles must stay pairwise disjoint, asserted at compile time. An E05 rectangle may not contain a pixel a water element owns |
| **Contention** | Even with a mask-restricted renderer, two elements writing one pixel on two different clocks means the **last writer each update wins**. The result is flicker at the beat frequency of the two periods — the M0-F defect class, reintroduced deliberately |

### 3b. The riverbank spires, concretely

`e03_c_pool` holds 100 foliage pixels spanning `x 83–170, y 370–389` — the bank
fringe at the pool's lower edge, **including the tops of the tall white flower
spires.** The spires themselves run from about `y 367` to `y 410`.

| | |
|---|---|
| Their **stems and leaves**, `y ≥ 392` | Available to E05 |
| Their **tops**, `y 370–389` | **Owned by E03-C and proven stationary** |

**So a swaying spire would break at `y = 390`.** Three honest options:

| | |
|---|---|
| **1 — animate the low bank only** | The grass and purple flowers sway; the tall spires stay at rest. **Recommended.** No new mechanism, no locked frame touched |
| 2 — decline the bank | The riverbank stays entirely still. Also acceptable; it costs 6,448 px of worst case |
| 3 — the mask-restricted renderer | `M1A_E02_CONTRACT.md` §4 already establishes that *drawing an opaque tile restricted to its permitted-change mask is bit-identical to drawing it whole*, which would let E03-C hand its 100 stationary pixels back to a layer behind it. **The owner declined to implement this for E02** and nothing here changes that. It is named as the escalation, not proposed |

### 3c. The proposed rectangles

| | Element | Rect | Area | Foliage | Sky | Bands |
|---|---|---|---|---|---|---|
| **E05-A** | **willow fronds** | **`[400,60,80,100]`** | **8,000** | 33.6% | 8.1% | 9 |
| E05-B | great-tree spray | `[64,72,60,38]` | 2,280 | 35.2% | **33.3%** | 4 |
| E05-C | riverbank flowers and grass | `[56,392,124,52]` | 6,448 | 19.3% | 3.5% | 5 |
| E05-D | blossom crown | `[344,88,56,88]` | 4,928 | 15.7% | 15.0% | 8 |
| | **Total** | | **21,656 — 9.40% of the panel** | | | |

**All four are disjoint from all nine locked rectangles and from each other.**
With thirteen rectangles that is **78 pairs**, all checked; the existing
`constexpr` all-pairs assertion covers a larger table automatically.

| Why these four | |
|---|---|
| **E05-A willow** | The only vegetation whose moving part hangs **clear of its own trunk**. Fronds against sky, hillside and grass, 80 px of lateral room against a 28 px trunk, and **nothing else within 100 px**. This is the pilot |
| E05-B great-tree spray | The canopy's outermost spray, **33.3% sky** — the one place on the great tree where "behind the leaf" is trivially answerable. A cheap test of the hardest case |
| E05-C riverbank | The densest flower planting in the scene, and the one the eye rests on. Constrained by §3b |
| E05-D blossom crown | Visually striking, and the element most at risk of reading as *sparkle* rather than *breeze* |

### 3d. Two trees that cannot both have everything

**The blossom crown and the willow fronds interpenetrate.** Measured row by
row, willow frond pixels appear as far left as `x = 400` while blossom petals
reach `x = 409` in the same rows (`y 109–148`). **No vertical line separates
them.**

So the two rectangles abut exactly at `x = 399 / 400`, and the consequence is
stated rather than hidden:

| | |
|---|---|
| The blossom crown's pixels at `x ≥ 400` | become **stationary scenery inside the willow's tile** |
| The willow's leftmost fronds at `x ≤ 399` | become **stationary scenery inside the blossom's tile** |
| Either tree animated **alone** | unaffected — which is another argument for one element at a time |

### 3e. Not proposed

| | Why |
|---|---|
| **The whole great-tree canopy** | 24,700 px for the top-left box alone — 10.7% of the panel in **one** element, against 13.22% for all nine today. Its leaves interleave with its own trunk and branches at pixel scale, and 96.9% of its silhouette borders something other than sky |
| Cabbage rows in the garden | Vegetables do not sway. Animating them would read as wrong |
| Wall ivy and window boxes | Small, against stonework, no sky. Reviewable later; no breeze read |
| The hillside and the conifers | Distant scenery. Animating them would flatten the depth the background works for |
| The trellis vine | Plausible but small and behind a fence. A candidate for a later addition, not this contract |

---

## 4. Animation representation — the four approaches compared

| Approach | New renderer work | Flash | Can a leaf **leave** a pixel? | Verdict |
|---|---|---|---|---|
| **A — complete opaque RGB565 tiles** | **None** | area × 2 B × frames | **Yes** | **RECOMMENDED** |
| B — masked transparent overlays | None (indexed path exists) | about half of A | **NO — see below** | **Incapable of the required motion** |
| C — authored localised foliage sprites | Per-sprite position state, a dirty rect each, alpha, overlap order | Smallest | Yes | Most flexible, four new mechanisms |
| D — run-time row shear or offset | A deformation path the renderer does not have | Smallest | Yes | **Excluded by the brief** |

### 4a. Why a masked overlay cannot move a leaf

This is the single most important technical finding in this document, and it is
new — every previous element either carried its own background (E01, E04) or
moved water whose rectangle was mostly scenery (E02, E03).

**A masked overlay restores the approved background underneath itself.** The
approved background, behind a leaf, **contains the leaf.** There is no
"behind the foliage" layer anywhere in the project, and there never was: the
background is a single flat 480×480 RGB565 image.

So a masked overlay can *add* foliage pixels, or *recolour* them — but when a
frond sways out of a pixel, the restore writes the frond back. **Masked overlays
can make vegetation shimmer. They cannot make it move.**

There is a second, independent objection. The importer requires
`format: "rgb565"` to carry `opaque: true` — a masked overlay is **indexed**,
and therefore **quantised**. Vegetation sits against a background whose
approved pixels must not change, and the same argument that forced the
waterwheel to raw RGB565 applies: quantisation and pixel-identity are mutually
exclusive.

### 4b. Why opaque tiles win, and how the vacated pixel is reconstructed

With an opaque tile the artist paints the whole rectangle, so **the pixel a
frond vacates is authored**, not derived. That answers the owner's question
directly:

> *Where foliage movement reveals previously obscured background pixels,
> establish how those pixels will be reconstructed and validated.*

| | |
|---|---|
| **Reconstruction** | **Authored offline by the art agent, inside the permitted-change mask.** The artist decides what is behind each frond — sky, hillside, grass, trunk — and paints it. Nothing is inferred, inpainted or generated at run time |
| **Where it may happen** | **Only inside the mask.** Outside it, every frame must stay byte-identical to the approved background, which the importer already proves for all 82 existing frames |
| **What makes it canonical** | Once approved, the reconstructed pixels *are* the scene behind that foliage. They are reviewed as artwork, not accepted as a side effect |
| **Validation** | §9, and in particular the **rest-frame identity check**, which is new for E05 |

### 4c. The rest frame must be the background, exactly

Water and smoke have no resting state — frame 0 is a motion phase, which is why
disabling an element has to *restore* the background rather than draw frame 0.

**Vegetation does have a resting state, and that changes what can be proven.**

> **E05 frame 0 must be byte-identical to the approved background crop, over the
> whole rectangle — inside the mask as well as outside it.**

| What that buys | |
|---|---|
| **Rest is the approved art** | The scene at rest is the scene the owner approved, pixel for pixel. Not "very close to" |
| **`e05 off` is trivially exact** | Restoring the background and drawing frame 0 are the same operation |
| **Return to rest is bit-exact** | The sway cannot leave a residue, because its last step is a known image |
| **Rest can be free** | §6b. An element holding frame 0 need not redraw at all |

This is a **stronger** property than any existing element has, it costs the art
agent nothing (frame 0 is a crop of a file they already have), and it is checked
at build time.

---

## 5. Artistic direction

| Required | Avoid |
|---|---|
| **A gentle breeze, not perpetual motion** | Continuous swaying |
| **Authored resting frames** | Vegetation that never settles |
| **Gentle sway cycles** | Wind that looks like weather |
| **Quiet intervals** | A loop the eye can count |
| **Natural return to the resting position** | A snap back to rest |
| **Independent timing between elements** | Every plant moving in step |
| Small amplitude — a frond tip, not a whole branch | Trunks or major branches moving |

**The environment must remain peaceful.** Nine animations already run. The test
is whether the scene feels *touched by air* rather than *busier*.

### 5a. The calm checks, calibrated for vegetation

The E03 calm-water checks (per-frame luminance spread, changed fraction between
consecutive frames, amplitude of change) transfer. **The calibration does not.**

| | Changed fraction of its own rectangle |
|---|---|
| E03-C pool reflections — calmest water | **52.6%** |
| E04 smoke | **25.5%** |
| **E05 vegetation, expected** | **lower still, and lower again at rest** |

**Vegetation will legitimately have the lowest changed fraction of anything in
the scene, and at rest it will be exactly zero.** A threshold calibrated on
water — or on smoke — would flag correct artwork.

> **If the approved artwork fails a proposed threshold, the discrepancy is
> reported. The artwork is not changed and the check is not waived.** That rule
> was set for E04 and it carries forward unchanged.

### 5b. The amplitude question only the panel can answer

A frond that moves **one pixel** at 1× is a 2.5% displacement of a 40 px frond.
At native size that may read as breeze or as nothing. A frond that moves
**three** pixels may read as breeze or as wobble. **No measurement decides
this**, and the physical procedure asks it directly (§10).

---

## 6. Movement behaviour — and the one mechanism E05 needs

### 6a. What the renderer does today

Each element derives `phase = (elapsed_ms / period_ms) % frames` and marks a
dirty region **only when the phase index changes**. There is no concept of
dwelling on a frame, and no per-element start offset: all elements' clocks begin
together at `env on`.

### 6b. Why "rest" is not expressible today, and what that costs

The obvious way to get quiet intervals with no code change is a long atlas in
which most frames are copies of the rest frame. **It does not work, and the
reason is worth stating precisely.**

The dirty-region test compares the **phase index**, not the pixels. Two
successive phases holding identical images still have different indices, so the
element redraws its whole rectangle — writing pixels identical to the ones
already there.

| | |
|---|---|
| Willow at rest, 24-frame atlas, 250 ms | **8,000 px redrawn every 250 ms, forever**, for no visible change |
| Four vegetation elements at rest | **21,656 px per period, forever** |
| What the owner asked for | Vegetation that **rests** |

**So "resting vegetation" implemented as duplicate atlas frames is not resting
at all** — it is the most expensive state in the scene pretending to be the
cheapest. It also wastes flash duplicating identical frames.

### 6c. The mechanism: a phase → frame sequence

> **One small addition to `lumen::AnimPhase`: an optional sequence — a list of
> frame indices the element steps through, instead of `0, 1, 2, … frames-1`.**

```
  frames        8 unique images: 0 = rest, 1..7 = the sway
  sequence      [0,0,0,0,0,0, 1,2,3,4,5,6,7,6,5,4,3,2,1, 0,0,0,0,0]
  steps         24
  period_ms     250          -> a 6,000 ms cycle
```

| | |
|---|---|
| Phase lookup | `frame = sequence[(elapsed_ms / period_ms) % steps]` |
| **Dirty region marked when** | the **mapped frame** changes — so the six rest steps are **one** redraw, not six |
| Measured on the worked sequence above | **14 index changes per 24 steps.** Against a continuous 24-frame loop that is **42% fewer redraws**, and at rest it is **zero** |
| Flash | **8 unique frames, not 24** — 128,000 B for the willow rather than 384,000 B |
| SRAM | **0.** The sequence is a `constexpr` array in flash |
| Drift | **None.** Still a pure function of elapsed time; no accumulation |
| New rendering concept | **None.** One array index. Not deformation, not procedural geometry, not a particle system |

**This is the only renderer change E05 requires**, and it is in `engine/`, so it
is host-testable with the existing 434-test suite.

### 6d. Independent timing

Two vegetation elements sharing a period and a sequence length would move in
lockstep, which reads as mechanical. Two cheap answers, in order of preference:

| | |
|---|---|
| **1 — different sequence lengths and periods per element** | **Free.** Four elements with different step counts desynchronise on their own, and it is the art agent's lever rather than the engine's |
| 2 — an optional `phase_offset_ms` | `frame = sequence[((elapsed + offset) / period) % steps]`. Exact, no drift, ~4 B per element. **Proposed only if the art needs it** |

### 6e. Natural return to rest

The worked sequence returns through the same poses it went out through
(`…7,6,5,4,3,2,1,0`). **That is cheap and it may read as mechanical** — real
foliage does not retrace its path. Distinct return frames cost flash only, and
flash is the cheapest thing in this project. **This is an artistic choice and
the art agent should make it deliberately**, not inherit the palindrome because
it was in a worked example.

### 6f. A future wind state — proposed direction, not implemented

**A future M4 wind state may influence foliage, smoke and weather together.**
Recorded in `docs/architecture/M4_WIND_STATE.md`, with the same separation E04
established for smoke:

| | Playback | Wind policy |
|---|---|---|
| What it is | Authored frames on a sequence | *How hard the air is moving* |
| Owned by | `firmware/renderer/environment.cpp` | **M4. Does not exist** |
| Knows about time or weather | **Nothing** | Everything |

**During M1-A vegetation plays its authored cycle unconditionally**, exactly as
smoke does, and **nothing in the vegetation path may consult the RTC** — for the
same reason: plants freezing because the clock is unset would be a visible
symptom of a missing battery, which `POWER_AND_TIME.md` forbids.

**No weather engine is implemented during E05.**

---

## 7. Resource analysis

**Baseline: the accepted nine-element E04 environment.** All E05 figures are
**calculated, not measured.**

### 7a. Flash

| | Bytes | Share of 16 MB |
|---|---|---|
| Firmware + background + nine animations today | **1,724,652** | **10.28%** |
| **E05-A willow**, 8 frames of 8,000 px | +128,000 | +0.76% |
| **Pilot total (willow only)** | **1,852,652** | **11.04%** |
| E05-B spray, 8 frames | +36,480 | +0.22% |
| E05-C riverbank, 8 frames | +103,168 | +0.61% |
| E05-D blossom, 8 frames | +78,848 | +0.47% |
| **All four** | **2,071,148** | **12.35%** |
| All four at **16** unique frames each | 2,417,644 | 14.41% |

**Flash is not a constraint.** Doubling every atlas leaves it under 15%.

### 7b. SRAM

| | Bytes |
|---|---|
| **Resident SRAM for E05 artwork** | **0** — read from flash in place |
| Renderer state per element | ≈ **20** (a `PhaseTracker` plus a flag) |
| Sequence tables | **0 SRAM** — `constexpr`, in flash |
| Staging band | **11,520, unchanged** |
| Static SRAM today | 488,392, with **35,896** free |
| 16 KiB reserve | **PRESERVED** |

### 7c. Dirty area

| | Px | Share of panel |
|---|---|---|
| Worst case today, nine elements aligned | 30,449 | **13.22%** |
| **+ willow (pilot)** | **38,449** | **16.69%** |
| + all four | **52,105** | **22.62%** |
| Expected, willow with the worked sequence | **≈ 18,667 px/s** (14 redraws per 6 s) | |
| Expected, willow **at rest** | **0** | |

> **The worst case is a real number and it is large.** Four vegetation elements
> would add 9.40 points to a figure the owner has twice looked for and not seen.
> **That is a reason to commission one element at a time, and to measure before
> adding the fourth** — not a reason to assume it is fine.

### 7d. Staging traffic and composition

Per dirty pixel: 2 B written into the staging band, then 2 B read and 2 B
written into the framebuffer — **6 B of SRAM traffic per dirty pixel**, the same
convention as every previous element.

| | SRAM traffic | Plus the continuous scanout | Total |
|---|---|---|---|
| Nine elements, worst | 5.48 MB/s | 26.6 MB/s | 32.1 MB/s |
| **Thirteen elements, worst** | **9.38 MB/s** | 26.6 MB/s | **36.0 MB/s** |
| Thirteen + ten characters, worst | 12.56 MB/s | 26.6 MB/s | **39.2 MB/s** |

**Calculated, not measured.** This project does not claim a bus headroom figure
it has not taken.

### 7e. Flash read rate, in the one convention

Every element is an opaque RGB565 tile: **2 B per dirty pixel, and no background
read**, because the tile replaces the background.

| | Flash read per update | **Rate at 30 FPS** | Equivalent coverage in the 2 B/px convention |
|---|---|---|---|
| Nine elements, worst | 60,898 B | **1.83 MB/s** | 13.2% |
| **Ten (pilot), worst** | 76,898 B | **2.31 MB/s** | 16.7% |
| Thirteen, worst | 104,210 B | **3.13 MB/s** | 22.6% |
| **Thirteen + ten characters, worst** | 154,930 B | **4.65 MB/s** | **33.6%** |
| The figure `M1A_PLAN.md` §5 costed | — | 3.46 MB/s | 25% |

**Two things worth saying plainly.** First, the all-opaque-tile architecture
*reduced* the projected flash rate even as the element count rose: the
environment contract's eight-element worst case was **5.47 MB/s** when the water
was expected to be masked overlays at 3 B/px, and thirteen opaque-tile elements
plus ten characters come to **4.65 MB/s**. Second, that is still **34% above**
the last costed point, it is **calculated**, and XIP cache behaviour under
strided reads remains unmeasured (risk R18).

### 7f. Dirty-region capacity and overlap

| | |
|---|---|
| Regions with four vegetation elements | **13**, against `kMaxDirtyRegions` **40** |
| **+ ten characters** | **23**, still under 40 |
| **Overlap cost** | **ZERO.** All 78 rectangle pairs are disjoint |

That retires the arithmetic behind risk **R38** — 23 regions, not 27 — though
the capacity remains **unexercised** on hardware.

### 7g. Combined ten-character projection

| | Px | Share |
|---|---|---|
| Ten characters with shadows | 17,680 | 7.7% |
| + nine elements, worst | 48,129 | 20.9% |
| **+ thirteen elements, worst** | **69,785** | **30.29%** |

**Calculated. No character animation exists in any build**, the ten-character
application rate has never been measured (risk R25), and this projection is a
planning figure, not a result.

---

## 8. Required renderer and importer changes

### Renderer and engine

| # | Change | Where | Required? |
|---|---|---|---|
| 1 | **Optional phase → frame sequence** on `AnimPhase` / `PhaseTracker`, with the dirty-region test comparing the **mapped** frame | `engine/` | **YES.** §6b–6c. Without it, rest is the most expensive state in the scene |
| 2 | One table row and one enum value per element | `firmware/renderer/environment.{h,cpp}` | **YES** — the same per-element work E04 needed |
| 3 | `e05a`…`e05d` diagnostic commands and a `env e05` group | `firmware/diagnostics/console.cpp` | **YES**, by precedent |
| 4 | Optional `phase_offset_ms` | `engine/` | **Only if §6d option 1 is insufficient** |
| 5 | A wind-state seam, `env_wind_set_state()` | `firmware/renderer/environment.h` | **NO.** M4. Proposed direction only |

### Importer

| # | Change | Why |
|---|---|---|
| 1 | **`sequence`** — a list of frame indices | §6c. Validated: non-empty, every index `< frames`, and the mapped set must use every frame at least once, or the unused frame is dead flash |
| 2 | **Rest-frame identity check** — frame 0 byte-identical to the background crop over the **whole** rectangle | §4c. The strongest property any element has had; it must be enforced, not assumed |
| 3 | **`class`** (`water`, `smoke`, `vegetation`) | So the calm thresholds dispatch and the report says which calibration it applied. Noted as needed in the E04 contract and still not implemented |
| 4 | **Report repeated mapped frames; never reject them** | Repetition is the mechanism here. This follows the owner's standing rule for repeated raster poses |

> **Note that unknown manifest keys are rejected, not ignored**, so a manifest
> carrying `sequence` or `class` will fail the build until changes 1 and 3 land.
> **That is the intended behaviour** (risk R35, closed).

**Not required, and explicitly not introduced:** runtime alpha blending,
run-time row shear or any deformation path, procedural vegetation geometry,
per-sprite position state, a particle engine, additional framebuffers, palette
quantisation, resident artwork SRAM, a generalised rendering scheduler.

---

## 9. Proposed manifest entries

```json
{
  "name": "e05_a_willow_fronds",
  "kind": "animation_overlay",
  "class": "vegetation",
  "file": "e05_vegetation/e05_a_willow_fronds.png",
  "frame_width": 80,
  "frame_height": 100,
  "frames": 8,
  "sequence": [0,0,0,0,0,0,1,2,3,4,5,6,7,6,5,4,3,2,1,0,0,0,0,0],
  "origin": [400, 60],
  "opaque": true,
  "format": "rgb565",
  "period_ms": 250,
  "permitted_change_mask": "e05_vegetation/e05_a_willow_fronds_mask.png",
  "background": "m1a_review/assets/candidate_b/background.png",
  "logical_scale": 1
}
```

```json
"regions": {
  "animated": [ … , {"name": "e05_a_willow_fronds", "rect": [400, 60, 80, 100]} ]
}
```

**Atlas: 80 × 800** for 8 frames of 80 × 100, one column, frames stacked
downward. Frame 0 is the **rest** frame and must equal the background crop.

The other three, if commissioned:

| Element | Rect | Atlas at 8 frames |
|---|---|---|
| `e05_b_tree_spray` | `[64,72,60,38]` | 60 × 304 |
| `e05_c_riverbank` | `[56,392,124,52]` | 124 × 416 |
| `e05_d_blossom` | `[344,88,56,88]` | 56 × 704 |

---

## 10. Timing, and the period lever

Every one of the nine approved phase durations divides 2,400 ms, so the whole
scene's motion repeats on a **4,800 ms** pattern. A new element's period is
still free to break that — and with a sequence, the loop is `period × steps`,
which gives two factors to choose rather than one.

| Period × steps | Loop | **Combined pattern, all elements** |
|---|---|---|
| 200 ms × 24 | 4,800 ms | **4.8 s — no improvement** |
| 300 ms × 16 | 4,800 ms | **4.8 s — no improvement** |
| **250 ms × 24** | 6,000 ms | **24.0 s** |
| 280 ms × 24 | 6,720 ms | 33.6 s |
| 220 ms × 24 | 5,280 ms | 52.8 s |
| 350 ms × 18 | 6,300 ms | 100.8 s |
| **250 ms × 20** | 5,000 ms | **120.0 s** |

**Avoid any period dividing 2,400 ms**: 150, 200, 240, 300, 400, 600, 800,
1,200.

> **This is a recommendation, not a requirement, and the record should be
> honest about how it has fared.** The same lever was offered for E04 at 220 ms;
> the art agent chose 200 ms for the artwork's natural pace, the owner approved
> it, and the owner then directed that **approved timings are not changed merely
> to extend a mathematical repetition period**. That ruling stands. The lever
> applies only to a *new* element's *unapproved* period, and the artwork's pace
> comes first.

**250 ms is a comfortable sway step** — slow enough for gentle motion, and both
`×20` and `×24` avoid the 2,400 ms factor.

---

## 11. Acceptance criteria

### Automated, before any build is handed over

| | |
|---|---|
| Atlas dimensions exactly `frame_width × (frame_height × frames)` | |
| **Frame 0 byte-identical to the approved background crop**, whole rectangle | §4c. New for E05 |
| **Zero pixels outside the permitted-change mask differ from the background**, every frame | The trunk, branches, stonework, sky and hillside must be byte-identical |
| Rectangle disjoint from **all** existing elements | `constexpr` all-pairs assertion |
| Sequence valid: every index in range, every frame used | §8 |
| **Repeated mapped frames reported, not rejected** | |
| Calm checks on a **vegetation** calibration | §5a |
| Loop seam: last mapped frame → first, against the typical consecutive delta | |
| Moving footprint reported against the mask | |
| All 82 existing frames byte-identical | |
| Host tests, sanitizers, memory reserve, importer self-test, hygiene | As for every build |

### Physical, the owner's judgement

| | |
|---|---|
| **Does the scene feel touched by air?** | **The primary question.** Not "is the vegetation moving" |
| **Is the amplitude right** — breeze, not wobble, not imperceptible? | §5b. The check no measurement can make |
| Does the vegetation **rest** convincingly, and for long enough? | |
| Is the **return to rest** natural, or a snap? | |
| Do the elements look **independent**, or synchronised? | |
| Do **trunks and major branches** stay completely still? | |
| Is the loop obvious after two minutes? | |
| Does the scene remain **peaceful** — alive rather than busy? | |
| No stationary scenery change anywhere | |
| No flicker, shimmer, tearing or stutter; **and specifically no recurring stutter** at the new combined period | |
| Background restores exactly on `e05 off` — `fbhash` against static Candidate B | |
| 30-minute soak | |
| **Telemetry**: `env status`, `visual status`, `memory` — the register's whole §2 | `M1A_OUTSTANDING_VALIDATION.md` |

---

## 12. Recommended commissioning order

| | |
|---|---|
| **1. E05-A willow fronds, alone** | 8,000 px, +0.76% flash, no collisions, no architecture, the clearest breeze read in the scene. It also exercises the **sequence mechanism** and the **rest-frame identity check** for the first time, on one element |
| 2. Measure | The telemetry session the register has been waiting for, now with a worst case of 16.69% |
| 3. E05-B great-tree spray | The hardest case, cheaply: 2,280 px against 33.3% sky |
| 4. E05-C riverbank, low bank only | §3b option 1 |
| 5. E05-D blossom crown | Last, because it is the one most likely to read as sparkle |

**This follows the precedent that settled E01 through E04: one element at a
time, physically validated, then the next.**

---

## 13. Status and scope

| | |
|---|---|
| E05 technical preparation | **Authorised and complete — this document** |
| E05 artwork | **NOT COMMISSIONED.** Handoff: `docs/art/M1A_E05_ART_PROMPT.md` |
| E05 implementation | **NOT STARTED.** Waits on artistic approval |
| The sequence mechanism | **SPECIFIED, NOT IMPLEMENTED** |
| The M4 wind state | **PROPOSED DIRECTION ONLY** — `docs/architecture/M4_WIND_STATE.md` |
| A weather engine | **NOT STARTED, and not during E05** |
| The nine accepted elements and all **82** frames | **Untouched, byte-identical** |
| Ambient wildlife, further character animation, candidates A and C, M1-B | **NOT STARTED** |
| All three artistic candidates | **PRESERVED** |
| Candidate B | **Preliminary** preference, **not** the final selection |

**Preserved unchanged:** single native 480 × 480 RGB565 framebuffer; the
11,520-byte staging band and staged complete-region composition; beam-aware
commits; 15 MHz pixel clock; the **16 KiB SRAM reserve**; flash-resident
frame-critical assets; no frame-critical microSD access; no continuous
full-screen redraw; the provisional **30 FPS** application target; all accepted
M0 functionality.

**M1-A stops at the E05 art-agent handoff.**
