# Environmental Vitality — Open Artistic Refinement Direction

**Recorded 2026-12-04 from the owner's E05 integration brief.**

> *"this iteration is approved for integration. i think they are on the subtler
> side and we can add more life."*

**These are proposals, not authorised production scope. Nothing here is
implemented, commissioned or scheduled.** The document exists so the owner's
assessment is recorded as a direction rather than lost in a commit message, and
so a future session cannot mistake "integrated" for "artistically final".

---

## 1. What is and is not settled

| | |
|---|---|
| The three E05 animations | **Approved for integration**, and integrated |
| The artwork itself | **Preserved as the approved baseline.** Not retuned, not scaled, not regenerated |
| **The movement intensity** | **OPEN.** The owner's own assessment is that it is on the subtler side |
| Whether the integration is technically sound | **Unverified** — physical validation pending |

> **A technically stable animation is not an artistic acceptance of its movement
> intensity.** The physical procedure asks the two questions separately, in §5a
> and §5b of `docs/milestones/M1A_E05_PHYSICAL_VALIDATION.md`, precisely so a
> clean telemetry block cannot be read as approval of the amplitude.

---

## 2. The baseline a future iteration would be compared against

Measured on the delivered artwork, so there is a number to improve on rather
than an impression:

| | Max tip displacement | Moving footprint | Share of its own rectangle |
|---|---|---|---|
| **E05-A willow fronds** | **2.65 px** | 875 px | 27.9% |
| **E05-B canopy foliage** | **1.95 px** | 195 px | 14.8% |
| **E05-C flowers** | **2.05 px** | 404 px | 28.9% |
| **All three together** | | **1,474 px** | **0.64% of the panel** |

| | |
|---|---|
| Gust : rest ratio | willow 56:44, canopy 50:50, flowers 46:54 |
| Cycles | 5,000 / 6,180 / 6,160 ms |
| Resting pose | **Byte-identical to the approved background**, proven at build time |

**Risk R43 predicted this exact question** before any vegetation artwork
existed: at native 1×, one pixel of tip movement may be invisible and three or
four may read as wobble, and **only the panel can decide**. The delivery sits at
about two pixels, and the owner's first impression is that it is subtle. That is
the risk materialising as expected, not a failure of the artwork.

---

## 3. Potential future explorations

The owner's list, recorded as stated, with what each would actually cost.

### 3a. Stronger authored foliage sway

| | |
|---|---|
| What it is | The same three elements, re-authored with larger displacement |
| Renderer change | **None** |
| Importer change | **None** |
| Cost | New artwork. Flash in proportion to frame count; the rectangles need not grow unless the sway exceeds them |
| **The one caution** | The rectangles are tight. The willow's is `[405,83,43,73]`, and a frond that swings beyond it would be clipped at the boundary — a hard vertical edge, which is the artefact `R40` exists to warn about. **A stronger sway may need a wider rectangle**, and widening costs worst-case dirty area in proportion |
| **Cheapest useful form** | Deliver two amplitudes as separate atlases and compare them on the panel, as the smoke variants were compared. It turns an argument into a side-by-side |

### 3b. Additional wind-response sequences

| | |
|---|---|
| What it is | More than one authored cycle per element — a calm stir and a stronger gust |
| Renderer change | **Small.** The sequence mechanism already exists; selecting between two sequences is one more indirection |
| **Why selection and not scaling** | Amplitude cannot be scaled at run time without blending or deformation, and E05's architecture exists to avoid both. **A wind state picks between authored cycles** — `docs/architecture/M4_WIND_STATE.md` |
| Cost | Artwork and flash, both cheap. Flash is at 10.85% |

### 3c. More noticeable coordinated breezes

| | |
|---|---|
| What it is | A gust that visibly *crosses* the scene — willow, then canopy, then flowers |
| Renderer change | **None, if done with offsets.** `phase_offset_ms` already exists and is already in use (0 / 440 / 880 ms) |
| **The honest limitation** | Coordination needs the cycles to share a period, and the three currently do not: 5,000, 6,180 and 6,160 ms drift apart deliberately. **A legible travelling breeze and an 11-day combined pattern are in tension** — the first wants the elements locked together, the second is what makes the scene never repeat |
| What would resolve it | A shared cycle length with authored offsets, giving a coordinated breeze on one fixed rhythm. **That is an artistic trade, not an engineering one**, and it is the owner's to make |

### 3d. Occasional falling leaves or blossoms

| | |
|---|---|
| What it is | A leaf detaching and drifting down, rarely |
| **Renderer change** | **Substantial, and this is the first proposal on the list that needs new mechanisms.** A falling leaf moves *across* the scene rather than within a fixed rectangle, so it needs per-object position state, a dirty rectangle that follows it, a composition order against whatever it passes in front of, and a background restore behind it — the four mechanisms approach C was rejected for in E04 |
| Cheaper approximation | A fixed rectangle containing the whole fall path, animated as opaque tiles. **Costs area**: a leaf falling 150 px through a 60 px-wide corridor is a 9,000 px rectangle, a quarter again of the entire current worst case, redrawn for every frame of the fall |
| **Honest assessment** | Lovely, and the most expensive thing on the list. Worth a dedicated analysis rather than an estimate |

### 3e. Ambient wildlife

| | |
|---|---|
| Status | **Deferred by owner decision** at the environmental reprioritisation, and still deferred |
| What it needs | The same moving-object mechanisms as 3d, plus behaviour |
| Note | A bird that lands and sits is far cheaper than one that flies across: a landing is two fixed rectangles, a flight is a moving object |

### 3f. Other infrequent environmental events

| | |
|---|---|
| What it is | Rare, surprising, memorable — the thing that makes a persistent diorama worth glancing at for a year |
| Where it belongs | **M4 and beyond.** It needs a time or event model to be *infrequent* rather than merely periodic |
| **The architectural point worth recording now** | Rarity is a property of the *scheduler*, not of the artwork. Every element today plays an unconditional loop, so "rare" currently means "a long cycle" — which is not the same thing and the eye eventually learns it |

---

## 4. What this costs in the order it is cheapest

| | Renderer change | Artwork | Flash | Dirty area |
|---|---|---|---|---|
| **3c coordinated breezes, via offsets** | **none** | none | none | none |
| **3a stronger sway** | **none** | yes | small | only if rectangles widen |
| **3b extra sequences** | small | yes | small | none |
| 3d falling leaves | **substantial** | yes | moderate | **large** |
| 3e wildlife | substantial | yes | moderate | large |
| 3f rare events | needs a scheduler | yes | — | — |

**The first three need nothing the renderer does not already have.** That is
worth knowing before anything is commissioned: "more life" does not
automatically mean new mechanisms, and the cheapest two interventions are
artwork and a number already in the manifest.

---

## 5. Scope

| | |
|---|---|
| This direction | **RECORDED as an open refinement direction** |
| Stronger vegetation artwork | **NOT produced, NOT commissioned** |
| Additional wind-response sequences | **NOT implemented** |
| Falling leaves, blossom, wildlife, rare events | **NOT started** |
| A weather engine or wind state | **NOT implemented.** `M4_WIND_STATE.md` is direction only |
| The delivered E05 artwork | **Unchanged, and the approved baseline** |
| Candidate B's environment | **NOT artistically final.** The owner's call, after physical review |

**Related:** `M1A_E05_INTEGRATION.md` (what was delivered and reconciled);
`M1A_E05_CONTRACT.md` (the technical contract and the four candidate
rectangles); `docs/architecture/M4_WIND_STATE.md` (a wind state selects between
authored sequences and never deforms a frame); `docs/RISKS.md` R43 (amplitude
cannot be judged before hardware) and R40 (a rectangle edge is the artefact that
reads as a defect).
