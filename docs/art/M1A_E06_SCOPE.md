# Proposed E06 — Environmental Vitality: Scope and Feasibility

**Exploratory proposals, prepared 2026-12-04. Awaiting owner scope approval.**

**No implementation is begun, no artwork is produced, and nothing here is
authorised.** The owner's E05 review found the overall vitality insufficient —
*"more life needed"* — and this assesses five candidate additions against what
the renderer can actually do.

| | |
|---|---|
| What prompted it | Canopy **too subtle**; willow and flowers **appropriate**; overall vitality **more life needed** |
| What is locked | Willow and flower artwork and timing; all E01–E04 assets |
| What this is | A feasibility assessment with costs, not a plan |

---

## 1. The five proposals, summarised

| | | New renderer mechanism | Flash | Worst dirty | Verdict |
|---|---|---|---|---|---|
| **E06-A** | **Canopy refinement** | **NONE** | +0.43% (A1) | +1.34 pts | **FEASIBLE NOW. Recommended first** |
| **E06-B** | Butterflies | **Shared moving-object renderer** | small | +0.25 pts | Feasible after the shared commit loop |
| **E06-C** | Birds | Same, plus a flight path | small | +0.67 pts | Feasible after B |
| **E06-D** | Falling leaves and blossoms | Same, plus spawn-at-source | small | +0.19 pts | Feasible after B |
| **E06-E** | Aquatic life | Same, **plus mask-restricted water draw** | small | +0.1 pts | **Feasible but needs a declined mechanism** |

> **The honest ranking is not by appeal, it is by prerequisite.** E06-A needs
> nothing that does not exist. B, C and D all need the same one thing — a shared
> commit loop, `docs/architecture/MOVING_OBJECTS.md` §1 — and once that exists
> they are variations on a single mechanism. E06-E additionally needs a
> mechanism the owner declined once.

---

## 2. E06-A — Canopy refinement

**Fully specified separately: `docs/art/M1A_E06A_CANOPY_REFINEMENT.md`.**

| | |
|---|---|
| What it fixes | The one element the owner rejected |
| Why it is first | **It needs no new renderer mechanism at all** — three more vegetation elements on the existing sequence machinery |
| The measured case | The canopy moves **195 px**; the flowers move 404 px and read correctly. The tree's legible moving edge is **4,218 px**, of which the current element reaches 360 |
| Cost, A1 alone | +3,096 px worst case (15.76% → **17.10%**), +72,480 B flash |
| Risk | Low. The only new judgement is amplitude, and the proposal asks for **two amplitudes to be compared on the panel** |

**Recommended as the entire next step**, before any moving-object work.

---

## 3. E06-B — Butterflies

| | |
|---|---|
| What it is | One or two butterflies, drifting over the flower beds and the riverbank |
| Why it is the right *first* moving object | **The smallest and most forgiving.** A 12 × 12 sprite, erratic flight is natural so no path realism is required, and nothing bad happens if one is briefly hard to see |
| Sprite | ≈ 12 × 12 = 144 px, indexed with a transparency key, 4–6 frames |
| Where | Over the flower cluster at `[144,432,40,35]` and the riverbank. **Low altitude, so depth class `ground`** and no interaction with the sky |
| Dirty cost | 2 rectangles each (previous + current), merged when slow: **576 px unmerged worst for two**, ≈ 294 typical |
| **Prerequisite** | **The shared commit loop.** A butterfly over the flowers overlaps a vegetation rectangle, and two independent committers cannot write one region |
| Flash | ≈ 6 frames × 144 px × 1 B indexed = under 1 KB. Negligible |
| **Honest caution** | A butterfly is a *character*, behaviourally. Erratic flight that reads as alive rather than as a bouncing sprite is the hard part, and it is art and behaviour, not rendering |

---

## 4. E06-C — Birds

| | |
|---|---|
| What it is | A small group crossing the sky, or settling on the roof ridge |
| Sprite | ≈ 16 × 12 = 192 px, 4 frames of wingbeat |
| **Two very different costs** | **A bird that crosses the sky** travels hundreds of pixels and its previous/current rectangles barely overlap, so it costs ≈ 2 × 192 px per bird per update, continuously. **A bird that lands and sits** is two fixed rectangles and then nothing |
| Dirty cost, four crossing | **1,536 px unmerged worst** |
| Where | The sky is **31,638 px** of the panel and nothing animates in it except the smoke at `[318,15,42,49]` — so a flight path has room, and overlap with the smoke is the one case to order explicitly |
| Depth | Class `air`, above everything except foreground occluders |
| **The appeal, and the trap** | Birds are the single most "alive" addition available. They are also the one most likely to read as **busy** rather than peaceful if they are frequent. **A flight every minute or two, not every ten seconds** — and that is what the event system's variable intervals are for |

---

## 5. E06-D — Falling leaves and blossoms

| | |
|---|---|
| What it is | A leaf detaching from the great tree, or blossom from the tree at `x ≈ 347–412`, drifting down |
| Sprite | ≈ 6 × 6 = 36 px, 2–4 frames of rotation |
| Dirty cost | **432 px unmerged worst for six**, the cheapest of the four |
| **Why it fits this project unusually well** | It is the only proposal that is **thematically tied to what already exists**: a leaf falling from the canopy that just swayed is a visible consequence of the wind that moved it. With E06-A, a gust and a falling leaf can share a cycle |
| Where it spawns | Inside or just below a canopy rectangle — so the spawner has a natural source, rather than needing a path authored |
| Where it despawns | At the ground plane, or into a water rectangle. **A leaf landing on the millrace and being carried off would be lovely and is a second, harder feature** — it would need the leaf to follow the water's flow direction |
| **The caution** | Falling objects cross many rectangles on the way down. A leaf falling 150 px passes over the roof, the path and possibly the river, so **it exercises the shared commit loop harder than a butterfly does** — which is an argument for doing butterflies first, not for skipping leaves |

---

## 6. E06-E — Aquatic life

| | |
|---|---|
| What it is | A fish rising in the downstream pool, a ripple, a glimpse |
| **Why it is last** | It is the only proposal that needs a mechanism **the owner declined once** |
| The problem | The water elements are **opaque tiles** that carry their own background. A fish drawn *before* the tile is erased by it; a fish drawn *after* it floats on top of the water rather than in it |
| The resolution | `M1A_E02_CONTRACT.md` §4 already proves that **drawing an opaque tile restricted to its permitted-change mask is bit-identical to drawing it whole** — which frees the pixels behind it for a layer underneath. **That was analysed for E02 and not implemented**, by decision |
| Cheaper alternative | A fish that breaks the surface — drawn *over* the water, accepted as being *at* the surface rather than below it. **No new mechanism**, and arguably the more legible image at 1× |
| Dirty cost | Tiny. A 12 × 8 sprite appearing briefly |
| **Recommendation** | If aquatic life is wanted, **take the surface-breaking version first.** It needs nothing new. The mask-restricted draw should be implemented only if the submerged look is specifically wanted, and then as its own decision |

---

## 7. What they share, and why that matters for sequencing

**B, C, D and E are one mechanism with four behaviours.** The assessment in
`docs/architecture/MOVING_OBJECTS.md` concludes that inhabitants, wildlife and
particles should share a single `MovingObject` pool — so the work is not four
features, it is **one renderer change plus four small behaviours**.

| | |
|---|---|
| **The gate for all four** | The **shared commit loop**: environmental elements must stop committing independently, because a moving object's rectangle overlaps theirs. Required once, benefits all |
| Also needed once | `kMaxDirtyRegions` raised to 64 and a bounded object pool — the full workload needs 58 rectangles before merging against a limit of 40 |
| Already present | Sub-pixel positions, previous+current dirty rectangles, transitive merging, depth ordering, transparent indexed sprites, flash-resident assets, complete-region composition. **Most of it ran on hardware at M0-F** with ten movers crossing animated water |
| **Not needed** | A particle engine, alpha blending, run-time deformation, dynamic allocation |

---

## 8. Combined performance projection

**Baseline measured; everything added calculated.**

| | Worst dirty | Share | Flash read at 30 FPS |
|---|---|---|---|
| **Twelve elements, today — MEASURED ON HARDWARE** | **36,308 px** | **15.76%** | **2.18 MB/s** |
| + E06-A canopy refinement, full | 44,456 px | 19.30% | 2.67 MB/s |
| + E06-B/C/D wildlife and leaves | 47,000 px | 20.40% | 2.90 MB/s |
| **+ ten future inhabitants** | **64,680 px** | **28.07%** | **4.49 MB/s** |
| *the figure `M1A_PLAN.md` §5 costed* | *57,600 px* | *25%* | *3.46 MB/s* |

| | |
|---|---|
| SRAM for a pool of 8 objects | **192 B** of the **19,088 B** usable after the reserve |
| Resident sprite artwork | **0 B** — flash-resident |
| Flash for all of E06-B/C/D | **under 10 KB** of sprites. Negligible against 10.85% used |
| `DirtyList` at 64 entries | +384 B of **stack** |

**Nothing in E06 is constrained by memory**, and the measured baseline confirms
it: **21,128 B free above the 16 KiB reserve**, **0 B of heap used**, and
**2,240 B of 8,192** stack in use.

The constraints are the dirty-region list (R38, reopened), the worst-case dirty
area, and — far more than either — the **artistic risk of making a peaceful
scene busy**.

> **One measured caution for the moving-object steps.** The twelve-element worst
> case cost 15,565 µs of total update, of which composition was 12,434 µs — and
> the session recorded **4,065 beam waits with a worst of 1,874 µs**. Each
> region pays its own beam wait, so **adding objects adds waiting as well as
> pixels**, and cost will not scale linearly with area.
> `docs/architecture/MOVING_OBJECTS.md` §7.

---

## 9. Recommended implementation sequence

| | | Why here |
|---|---|---|
| ~~1~~ | ~~The outstanding E05 telemetry~~ | **DONE 2026-12-04** — `M1A_E05_TELEMETRY.md`. Closed R26, confirmed the sequence mechanism to 0.2%, and settled that the canopy works and is merely too subtle |
| **1b** | **The 30-minute soak, and four missing counters** | The soak is **still unconfirmed** — the session ran 733 s. And the application rate (R25) plus the simultaneity counters were not supplied |
| **2** | **E06-A canopy refinement, A1 alone, as a selectable variant** | Fixes the rejected element, needs **no new mechanism**, and settles the amplitude question by A/B on the panel |
| **3** | Measure again | 15.76% → 17.10%. The first measurement-against-measurement comparison this project would have |
| **4** | E06-A A2, then A3 if wanted | Cheap, incremental, same mechanism |
| **5** | **The shared commit loop and the dirty-list raise** | No artwork, host-testable, and **required before any moving object**. Cheap now, expensive once two callers exist |
| **6** | **E06-B butterflies — one or two** | The smallest, most forgiving first moving object |
| 7 | Measure again | The first moving-object measurement |
| 8 | **E06-D falling leaves** | Thematically tied to the canopy, cheapest dirty cost, exercises the commit loop harder |
| 9 | **E06-C birds**, infrequent | Highest impact, highest risk of busyness. Last of the three for that reason |
| 10 | E06-E aquatic life, surface-breaking version | Only if wanted; the submerged version is a separate decision |

> **Steps 1 and 5 produce nothing visible and are the two most valuable items on
> the list.** One closes a register that has been open since E01; the other is
> the only thing standing between this project and every moving object it will
> ever have.

---

## 10. Proposed acceptance criteria

### Artistic, for any E06 addition

| | |
|---|---|
| **Is the scene still peaceful?** | **The overriding question.** "More life needed" is not "more activity wanted", and the failure mode of E06 is a diorama that fidgets |
| Is there still somewhere for the eye to rest? | |
| **Would you be happy glancing at this for a year?** | The same question the environment gate asks |
| Does the addition read as *alive* or as *a sprite moving*? | The distinction that separates a butterfly from a bouncing rectangle |
| For E06-A: **is the canopy now visible without looking for it?** | The specific failure being fixed |
| For E06-C: is the frequency right, or too often? | |
| Does anything move that should be still? | |

### Functional, for any moving object

| | |
|---|---|
| **No flicker where a sprite crosses an environmental tile** | The shared commit loop's whole purpose. **This is the M0-F blink defect's natural habitat** |
| No tearing or half-drawn sprite | A region is composed complete and written once |
| Correct draw order, stable between frames | Two sprites at equal depth must not flicker past each other |
| **Background restores exactly** when every object has despawned | `fbhash` against static Candidate B |
| **Dirty-list overflow never occurs** | Reported by `visual status`; non-zero is a finding |
| Skipped poses **zero** | |
| Spawn failure when the pool is full is **silent and harmless** | |
| Deterministic with a fixed seed, on the host | |
| 30-minute soak with objects spawning and despawning throughout | |
| **No RTC dependency** | |

### Automated, before any build is handed over

| | |
|---|---|
| For E06-A: frame 0 and the final logical phase byte-identical to the approved background, whole rectangle | As for all vegetation |
| **Silhouette extent reported** — a canopy that grows is a finding | |
| All rectangle pairs disjoint, asserted at compile time | 91 pairs with the full canopy refinement |
| Moving-object pool bounds asserted at compile time | |
| Host tests, sanitizers, memory reserve, importer self-test, hygiene | |

---

## 11. Scope

| | |
|---|---|
| These proposals | **EXPLORATORY. Awaiting owner scope approval** |
| Implementation | **NOT BEGUN** |
| Artwork | **NOT PRODUCED, NOT COMMISSIONED** |
| Replacement canopy artwork | **NOT GENERATED** |
| Wildlife, a particle engine, aquatic life | **NOT IMPLEMENTED** |
| Willow and flower artwork and timing | **LOCKED** |
| Water and smoke artwork | **UNCHANGED** |
| The existing canopy animation | **RETAINED as the comparison baseline** |
| Further character production | **NOT STARTED** |
| M1-B | **NOT STARTED** |
| Candidates A and C | **RETAINED** |
| **Candidate B** | **NOT artistically final** |

**Related:** `M1A_E05_PARTIAL_ACCEPTANCE.md` (what the owner reported),
`M1A_E06A_CANOPY_REFINEMENT.md` (E06-A in full),
`docs/architecture/MOVING_OBJECTS.md` (the shared mechanism),
`M1A_ENVIRONMENTAL_VITALITY.md` (the owner's direction as first recorded),
`docs/milestones/M1A_ENVIRONMENT_ACCEPTANCE_GATE.md` (the gate this feeds).
