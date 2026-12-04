# M1-A E05 — Delivery Reconciliation and Integration Record

**Owner authorisation 2026-12-04:**

> *"this iteration is approved for integration. i think they are on the subtler
> side and we can add more life."*

| | |
|---|---|
| **Approval for integration** | **GIVEN**, all three delivered elements |
| **Final artistic acceptance of movement intensity** | **NOT GIVEN.** An open refinement direction — `M1A_ENVIRONMENTAL_VITALITY.md` |
| **The artwork** | **Preserved as the approved baseline.** Amplitude unchanged, and not to be changed without a further artistic review |
| Physical validation | **PENDING** — `docs/milestones/M1A_E05_PHYSICAL_VALIDATION.md` |

---

## 1. What was delivered

Extracted and committed under `assets/e05_vegetation/`.

**The delivery archive itself is not in the repository.** At 116.0 MiB it
exceeds GitHub's 100 MiB per-file limit, and 114 MB of it is full-scene preview
animations. It is kept beside the repository at
`../art-archives/LUMEN_E05_B_review.zip`, SHA-256
`75d6bc5d3eff836e9059ac6d34dcbfadb6cfaeae7a9abbce3b8ce641ac1a2b87`, and
`assets/e05_vegetation/PACKAGE_SHA256SUMS.txt` carries all 219 per-file
checksums so the committed assets remain verifiable without it.

| | Rect | Area | Source frames | Runtime frames | Phase | Gust | Rest hold | Cycle | Offset |
|---|---|---|---|---|---|---|---|---|---|
| **E05-A willow fronds** | `[405,83,43,73]` | 3,139 | 14 | **9** | 200 ms | 2,800 ms | **2,200 ms** | **5,000 ms** | 0 |
| **E05-B canopy foliage** | `[159,35,40,33]` | 1,320 | 14 | **6** | 220 ms | 3,080 ms | **3,100 ms** | **6,180 ms** | 440 ms |
| **E05-C flowers** | `[144,432,40,35]` | 1,400 | 13 | **9** | 220 ms | 2,860 ms | **3,300 ms** | **6,160 ms** | 880 ms |

**Every specification in the brief was verified against the actual delivery and
every one matched**, including the three cycle lengths, the three rectangles,
the source frame counts and the deduplicated payload figures of 56,502 /
15,840 / 25,200 B.

### Verification reproduced with the project importer

| | |
|---|---|
| Package checksums | **219 / 219** |
| Approved background | **byte-identical** to our committed copy |
| Eight previous water atlases | **8 / 8 byte-identical** |
| 82 previously approved frames | **preserved byte-identically** |
| Atlas-to-frame equivalence | **41 / 41**, zero pixel mismatches |
| Stationary-pixel violations | **0** across all 41 frames |
| **Resting frame 0 == approved background, whole rectangle** | **3 / 3** |
| **Final logical phase == approved background** | **3 / 3** |
| Rectangle overlaps | **0** — all 66 pairs |
| Masks / moving footprints | 1,559 / 328 / 596 px against 875 / 195 / 404 px |

The art agent also reports 41/41 editable OpenRaster reconstructions and 192/192
lossless full-scene preview frames. **Those are the art agent's own checks and
are recorded as reported**, not reproduced here: the OpenRaster layers and the
multi-megabyte previews are review material, and the properties that matter for
the firmware are the ones above.

---

## 2. Reconciliation against the E05 contract

**The delivery differs from the contract's proposal in three ways. All three are
improvements, and none is silently adopted.**

| | Contract proposal | Delivered | Assessment |
|---|---|---|---|
| **E05-A willow** | `[400,60,80,100]`, **8,000 px** | `[405,83,43,73]`, **3,139 px** | **Inside the proposed rectangle**, 39% of its area. The contract's box included the trunk's upper section and 100 px of height for swing room; the delivery animates only the frond curtain. **Smaller is better here** — 4,861 px less worst-case dirty area for the same gesture |
| **E05-B canopy** | `great_tree_spray [64,72,60,38]`, 2,280 px | `[159,35,40,33]`, **1,320 px** | **A different spray on the same tree** — the outermost one, near the cottage roof. The contract's survey independently identified a silhouette cluster at `[178,47,17,18]`, which sits inside the delivered rectangle, so the two analyses converged on the same feature from different directions |
| **E05-C flowers** | `riverbank_flowers [56,392,124,52]`, 6,448 px | `[144,432,40,35]`, **1,400 px** | **A different, smaller cluster, and it sidesteps the collision the contract found.** §2a |
| **E05-D blossom crown** | `[344,88,56,88]` | **not delivered** | Not commissioned. The contract recommended one element at a time; three were delivered and the blossom was not among them |
| **Period** | 250 ms recommended | 200 / 220 / 220 ms | §2b |
| **Sequence** | a worked 24-step example | 14 / 14 / 13 logical phases | The art agent authored its own cycles, which is what the contract asked for |
| **`phase_offset_ms`** | "proposed only if the art needs it" | **used: 0 / 440 / 880 ms** | The art agent needed it, for exactly the stated reason |

### 2a. The riverbank collision the delivery avoided

The contract measured **444 foliage pixels already inside the nine accepted
rectangles**, every one of them outside its element's permitted-change mask and
therefore proven stationary. The worst case was concrete:

> `e03_c_pool` owns bank foliage spanning `x 83–170, y 370–389`, **including the
> tops of the tall white flower spires.** A swaying spire would break at
> `y = 390`.

**The delivered flowers element sits at `y 432–466`** — 43 rows below the pool's
lower edge, in a different flower cluster entirely. The collision is not
resolved, it is **declined**, which was option 2 of the three the contract
listed and the cheapest correct answer. The spires remain still.

### 2b. Periods, and the lever that mattered more than expected

The contract recommended avoiding any period that divides 2,400 ms. The willow's
200 ms does divide it; the canopy's and the flowers' 220 ms does not. **But the
period is no longer the thing that matters**, because with a resting hold the
element's *cycle* is what repeats:

| | Divides 4,800 ms? |
|---|---|
| willow cycle **5,000 ms** | no |
| canopy cycle **6,180 ms** | no |
| flowers cycle **6,160 ms** | no |

| | |
|---|---|
| Nine-element combined pattern | **4,800 ms** |
| **Twelve-element combined pattern** | **951,720,000 ms — 11.0 days** |

**6,180 ms contributes a factor of 103**, which nothing else in the scene has.
The contract's best case for the lever was 120 seconds; the delivery achieved
**11 days** without being asked, because the resting hold gave the art agent a
second number to choose.

> **What this does and does not mean.** The nine accepted elements are unchanged,
> so **they still align every 2.40 s**. What is now rare is all *twelve*
> aligning: simulated at 30 FPS over an hour, once. The worst case is reachable
> and its frequency fell.

---

## 3. The mechanism that was implemented

The contract specified a phase→frame sequence as the one renderer change E05
needs. **The delivery required two things beyond it**, both of which the
contract anticipated as options and neither of which was a surprise:

| | |
|---|---|
| **A resting hold expressed as a DURATION, not frames** | The canopy's 3,100 ms at a 220 ms phase is **14.09 phases**. The contract's worked example assumed the hold was a whole number of steps; the delivery proves it need not be, and rounding it would change an approved timing |
| **`phase_offset_ms`** | Listed as "option 2, proposed only if the art needs it". The canopy and the flowers share a 220 ms phase, so it was needed |

### Five quantities that used to be one

For E01–E04, logical phase, phase duration, runtime frame, resting hold and
displayed frame all collapsed into a single number. The engine now holds them
apart (`engine/include/lumen/anim_phase.h`), and the consequence is measurable:

| Element | Redraws per cycle | A uniform-period atlas would need | |
|---|---|---|---|
| willow | **10** per 5,000 ms | 25.00 phases | **2.50×** |
| canopy | **7** per 6,180 ms | 28.09 phases | **4.01×**, *and inexpressible* |
| flowers | **10** per 6,160 ms | 28.00 phases | **2.80×** |

**At rest the figure is zero**, because a logical phase transition that resolves
to the frame already displayed marks no dirty region.

### Deduplication is derived, not declared

The importer compares frames in **RGB565 — the runtime representation** — and
keeps the first occurrence of each. So the mapping is a pure function of the
atlas: it cannot disagree with the artwork, two builds produce the same table
and the same checksum, and frame 0 stays frame 0, which the resting-frame proof
depends on.

```
  willow   [0,0,0,1,2,3,4,5,6,7,0,8,0,0]     14 -> 9
  canopy   [0,0,0,1,2,3,4,2,5,0,0,0,0,0]     14 -> 6   (frame 2 recurs)
  flowers  [0,0,1,2,3,4,5,6,7,0,8,0,0]       13 -> 9
```

| | |
|---|---|
| Raw, every source frame stored | 161,252 B |
| **Stored** | **97,542 B** |
| **Saved** | **63,710 B — 39.5%** |

> The willow's resting pose appears at **six of its fourteen logical phases**,
> not only at the ends: the gust settles, stirs once more at phase 11, and
> settles again. That is why deduplication saves 36% on an element whose
> artwork looks continuous.

### A latent defect the new tests found

The first `advance()` after an element was configured, resumed or held charged
the clock's distance as **skipped phases**. Enabling an element mid-cycle
therefore inflated the one telemetry figure the acceptance gate requires to be
zero, and it would have read as the renderer falling behind.

| | |
|---|---|
| Fixed | The first advance synchronises without counting skips |
| Also changed | **Skips count displayed poses, not logical phases.** Three phases that all show the resting frame are one pose nobody missed |
| Effect on E01–E04 | **Skip counting only, and only for the better.** Timing and appearance untouched |

**This is a defect that existed since E01 and was invisible until vegetation
made the two counts differ.**

---

## 4. Resource outcome

**Measured from the linked image, not projected.**

| | Before (nine elements) | **After (twelve)** | Δ |
|---|---|---|---|
| Flash used | 1,724,652 B (10.28%) | **1,819,532 B (10.85%)** | +94,880 B |
| Animation payload | 598,896 B | **696,440 B** | +97,544 B |
| Static SRAM | 488,392 B | **488,816 B** | **+424 B**, measured |
| Free (heap + margin) | 35,896 B | **35,472 B** | −424 B |
| 16 KiB reserve | preserved | **preserved** | |
| **Resident artwork SRAM** | **0** | **0** | |
| Worst unmerged dirty area | 30,449 px (13.22%) | **36,308 px (15.76%)** | +5,859 px |
| Rectangles / pairs asserted | 9 / 36 | **12 / 66** | |
| Combined phase pattern | 4,800 ms | **951,720,000 ms** | |

**The 424 B of static SRAM is three more `PhaseTracker`s, one statistics counter
and the new report strings.** The sequence tables cost **0 B of SRAM** — they
are `constexpr` and live in flash.

### Bandwidth, in the one convention

Every element is an opaque RGB565 tile: 2 B per dirty pixel and no background
read, because the tile replaces the background.

| | Flash read per update | Rate at 30 FPS | Equivalent coverage |
|---|---|---|---|
| Nine elements, worst | 60,898 B | 1.83 MB/s | 13.2% |
| **Twelve elements, worst** | **72,616 B** | **2.18 MB/s** | **15.8%** |
| The figure `M1A_PLAN.md` §5 costed | — | 3.46 MB/s | 25% |

| | SRAM traffic (6 B/px) | Plus the continuous scanout |
|---|---|---|
| **Twelve elements, worst** | **6.54 MB/s** | 26.6 MB/s |

**Calculated, not measured.** The worst case is now *below* the last costed
point, which it was not at the eight-element projection — the difference is the
all-opaque-tile format decision, not optimism.

### Dirty-region capacity

| | |
|---|---|
| Regions | **12**, against `kMaxDirtyRegions` **40** |
| With ten characters | **22** |
| Overlap cost | **ZERO.** All 66 pairs disjoint |

---

## 5. What was not introduced

| | |
|---|---|
| Runtime vegetation deformation, row shear, procedural geometry | **None** |
| Alpha blending, particle engine, dynamic sprites | **None** |
| Additional framebuffers, palette quantisation, resident artwork SRAM | **None** |
| A generalised environmental rendering scheduler | **NOT introduced.** No measured evidence of need |
| A wind state | **NOT implemented.** Direction only — `docs/architecture/M4_WIND_STATE.md` |
| Any RTC dependency in the vegetation path | **None, and none permitted** |
| Any change to E01–E04 artwork or timing | **None.** All 82 frames byte-identical |
| Stronger vegetation artwork | **NOT produced.** §6 |

---

## 6. The owner's "we can add more life"

**Recorded as an open artistic refinement direction, not as approved scope** —
`docs/art/M1A_ENVIRONMENTAL_VITALITY.md`.

**Nothing in this integration pre-empts it.** The delivered artwork was not
retuned, its amplitude was not scaled, and the measured displacement is
preserved as the baseline a future iteration would be compared against:

| | Max tip displacement | Moving footprint | Share of its own rectangle |
|---|---|---|---|
| willow | **2.65 px** | 875 px | 27.9% |
| canopy | **1.95 px** | 195 px | 14.8% |
| flowers | **2.05 px** | 404 px | 28.9% |
| **All three** | | **1,474 px** | **0.64% of the panel** |

> **Risk R43 predicted exactly this question** before the artwork existed: at
> native 1×, 1 px of tip movement may be invisible and 3–4 px may read as
> wobble, and only the panel can decide. The delivery sits at about 2 px, the
> owner's first impression is "subtler side", and the physical procedure asks
> the question directly and separately from whether the integration is sound.

---

## 7. Status

| | |
|---|---|
| E05 artwork | **APPROVED FOR INTEGRATION**, preserved as the baseline |
| E05 integration | **COMPLETE AND PACKAGED** — `v0.2.5-m1a-e05`, pre-release |
| E05 physical validation | **PENDING** — `docs/milestones/M1A_E05_PHYSICAL_VALIDATION.md` |
| **Movement intensity** | **OPEN** — owner's own assessment, recorded as a refinement direction |
| The twelve-element environment | **NOT artistically final.** That is the owner's call |
| E05-D blossom crown, the great tree's main canopy, the riverbank bank | **Not commissioned** |
| Wildlife, weather, further character animation, candidates A and C, M1-B | **NOT STARTED** |
| All three artistic candidates | **PRESERVED** |
| Candidate B | **Preliminary** preference, **not** the final selection |

**M1-A stops at the E05 physical validation handoff.**
