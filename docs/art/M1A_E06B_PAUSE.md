# E06-B Butterflies — Paused, Preserved, Not Cancelled

| | |
|---|---|
| Decision | **Owner, 2026-12-04.** Butterfly production is **paused** while the complete environment is reassessed |
| Status of the motion studies | **PENDING ARTISTIC APPROVAL.** Neither approved nor rejected |
| Next artistic priority | **E06-C — Birds.** `M1A_E06C_CONTRACT.md` |
| Engineering impact | **None.** The shared moving-object foundation stands and its validation continues |

---

## 1. What is preserved

The brief requires five things preserved. What this repository actually holds:

| To preserve | Present? | Where |
|---|---|---|
| **The three approved butterfly static concepts** | ✅ **SUPPLIED BY THE OWNER 2026-12-04, verified and preserved** | `M1A_E06B_ARTWORK_PROVENANCE.md` |
| **All delivered butterfly motion studies** | ✅ **SUPPLIED BY THE OWNER 2026-12-04, verified and preserved** | `M1A_E06B_ARTWORK_PROVENANCE.md` |
| **Butterfly engineering references** | ✅ **present and untouched** | `docs/art/M1A_E06B_CONTRACT.md`, `M1A_E06B_ART_PROMPT.md`, `M1A_E06B_HANDOFF_PACKAGE.md`, `assets/e06b_prep/` (5 diagrams + README) |
| **Existing E06-B documentation** | ✅ **present and untouched** | the three documents above, plus `docs/architecture/MOVING_OBJECTS.md` |
| **The shared moving-object rendering foundation** | ✅ **present, and its validation continues** | `v0.2.7-m1a-e06b1`; `docs/milestones/M1A_E06B1_INTEGRATION.md` |

Nothing was deleted, edited or moved. The butterfly contract and commission are
additionally carried inside the E06-C handoff archive, under
`butterfly_paused/`, so an art agent reading the bird commission can see that
butterflies are paused rather than abandoned.

---

## 2. The artwork has since been supplied — this section is superseded

> **CORRECTED 2026-12-04.** Everything below was true when written and is **no
> longer true**. The owner supplied both originals in response to it:
> `LUMEN_E06B_concepts.zip` (13,529,436 B, SHA-256 `b54d3163…cb39c3ac`) and
> `LUMEN_E06B_motion_studies.zip` (51,201,535 B, SHA-256 `c6558364…26a0e7fe`).
> Both match the owner's stated digests exactly and their internal checksums
> verify 91/91 and 237/237. **All three static concepts are approved; the motion
> studies are retained pending owner reassessment.**
> Record: `M1A_E06B_ARTWORK_PROVENANCE.md`.
>
> The section is kept rather than deleted, because recording the absence is what
> caused the supply.

## 2. The artwork had not reached this repository (as written, 2026-12-04)

**No butterfly static concepts and no butterfly motion studies exist in this
repository, and none has been received in any session recorded here.**

What `assets/e06b_prep/` contains is **engineering preparation** I generated:
zone maps, a crossing map, two enlarged zone views and a flower-scale
comparison. They are diagrams about *where* a butterfly could fly, not artwork
*of* a butterfly.

Checked: `assets/`, `dist/`, `docs/`, and `~/workplace/lumen/art-archives/`
(which holds only the E05 and E06-A background-review archives).

So "preserve the approved static concepts and the delivered motion studies"
cannot be an action I take — **I do not hold them.** They are presumably held by
the art agent and the owner. This section exists so that their absence here is a
recorded fact rather than an assumption that they were safe all along.

**If they should be archived in this repository, send them and I will store them
under `assets/e06b_butterfly/` with checksums.**

---

## 3. The motion studies' status is unchanged

**Pending artistic approval. Not approved. Not rejected.**

The project's standing rule is that evidence is supplied or not supplied, and
nothing is marked passed because a later review went well
(`M1A_OUTSTANDING_VALIDATION.md`). The same applies in the other direction: a
pause is not a rejection, and reprioritising birds says nothing about the
butterfly artwork's quality.

No document in this repository records an approval or a rejection of them, and
none should be added.

---

## 4. What does not change

| | |
|---|---|
| **The shared renderer** | A butterfly and a bird are the same thing to it: a `MovingObject` with a transparent sprite, a pivot, a layer and a behaviour outside the renderer. The foundation was never butterfly-specific, which is why a change of species costs no engineering |
| **Its physical validation** | **Continues unchanged.** `M1A_E06B1_PHYSICAL_VALIDATION.md` is still the open handoff, and the change in artistic priority does not supersede its acceptance requirements |
| **The 14×12 sprite tile** | Was derived for a butterfly from the scene's own small objects. **Birds do not inherit it** — E06-C derives its own sizes, and the contract says so explicitly |
| **The crossing-cost survey** | Measured for a 14×12 sprite over 219,023 positions: 73.3% cross no animated rectangle, 24.6% one, 2.1% two, none three. Still valid for a sprite of that size, and still the reason the shared compositor exists |
| **Risk R45** | Implemented, and independent of which species flies |

---

## 5. What the birds inherit from the butterfly work

The butterfly preparation was not wasted by the pause:

| | |
|---|---|
| **The scene scale, 28 px/m** | Derived in `M1A_E06B_CONTRACT.md` §1 from a 48-px character at 1.7 m. E06-C's bird sizes rest on it directly |
| **The lesson about realistic sizes** | A realistic butterfly is 2.0 px and unusable, which forced a ~6× stylisation. A realistic dove is 14.3 px and needs ~1.4×. **Knowing that the realistic figure can be unusable is what made E06-C compute it first rather than pick a size** |
| **`foot_anchor` carries two meanings** | Found while specifying a butterfly's wing-root pivot. Birds have exactly the same conflict, and `MovingObject` now holds the two apart because of it |
| **The animated-background restore requirement** | Identified for a butterfly over the flowers; implemented for everything |

---

## 6. Resuming

Butterflies resume on the owner's word. Nothing needs undoing first: the
foundation is shared, the references are intact, and the motion studies are
waiting on an artistic decision that has not been made.

If both exist eventually, the pool and the dirty list have room for birds and
butterflies together — but **the pool binds before the dirty list**: five birds,
ten inhabitants and two butterflies is **17 objects against 16 slots** while
using only 48 of 64 dirty regions. `M1A_E06C_CONTRACT.md` §8.
