# E06-B Butterfly Artwork — Provenance, Contents and Acceptance Status

| | |
|---|---|
| Supplied by | **The owner, 2026-12-04**, in response to the E06-C preparation report recording that the artwork was not in this repository |
| Both checksums | **VERIFIED — exact match to the digests the owner stated** |
| Internal integrity | **VERIFIED — 91 of 91 and 237 of 237 per-file checksums** |
| Preservation | **Byte-identical, in two locations.** §2 |
| Firmware integration | **NONE. Not authorised, not attempted** |

---

## 1. The archives

### `LUMEN_E06B_concepts.zip` — **APPROVED**

| | |
|---|---|
| **SHA-256** | **`b54d31637e2542f6c02cc018fbdc465bf180213759fdab4db0000541cb39c3ac`** |
| Size | **13,529,436 bytes** |
| Entries | **111** (73 PNG, 10 MD, 6 JSON, 2 TXT, 1 APNG, 1 PY) |
| Uncompressed | 13,641,905 B |
| Internal `SHA256SUMS.txt` | **91 listed, 91 verified, 0 mismatched, 0 missing** |
| **Acceptance** | **ALL THREE STATIC CONCEPTS ARE APPROVED** — owner, 2026-12-04 |

### `LUMEN_E06B_motion_studies.zip` — **PENDING REASSESSMENT**

| | |
|---|---|
| **SHA-256** | **`c6558364c7e99bc308fcbd18394987e5520de8a083d4ec2b05c9dfb026a0e7fe`** |
| Size | **51,201,535 bytes** |
| Entries | **238** (123 PNG, 45 APNG, 45 GIF, 11 JSON, 10 MD, 2 TXT, 2 PY) |
| Uncompressed | 54,898,866 B |
| Internal `SHA256SUMS.txt` | **237 listed, 237 verified, 0 mismatched, 0 missing** |
| **Acceptance** | **RETAINED PENDING OWNER REASSESSMENT — neither approved nor rejected** |

The owner's stated digests were compared against the files as received. **Both
match exactly**, so the archives arrived intact and are the ones the owner
intended to supply.

---

## 2. Preservation

**Byte-identical, unmodified, in two locations** — neither of which any build
script touches:

| Path | |
|---|---|
| `/home/paulcoh/workplace/lumen/art-archives/LUMEN_E06B_concepts.zip` | the **permanent** location, outside the repository |
| `/home/paulcoh/workplace/lumen/art-archives/LUMEN_E06B_motion_studies.zip` | same |
| `<repo>/assets/LUMEN_E06B_concepts.zip` | where the owner placed them. **Left in place** — a second copy is the point |
| `<repo>/assets/LUMEN_E06B_motion_studies.zip` | same |

Both in-repo copies are matched by `/assets/*.zip` in `.gitignore`, so they are
**not in Git** — which is why the permanent copy exists and why this document,
which *is* in Git, records their checksums. That is the policy in CLAUDE.md §9:
*large original archives may reside outside Git, with committed provenance and
checksum records.*

**Nothing was extracted into the repository, re-compressed, converted or
renamed.** The contents below were read directly out of the archives.

---

## 3. The three static concepts — approved

| Concept | Poses | Canvas | Format |
|---|---|---|---|
| **BF01 copper** | `open`, `partial`, `three_quarter` | **14 × 12** | 8-bit indexed PNG |
| **BF02 azure** | same three | **14 × 12** | 8-bit indexed PNG |
| **BF03 lemon** | same three | **14 × 12** | 8-bit indexed PNG |

From the delivery's own `checks.json`, for BF01:

| Pose | Visible bbox | Visible size | Opaque px | Unique RGB565 | Palette | Pivot | Lowest drawn row |
|---|---|---|---|---|---|---|---|
| `open` | `[1,1,13,10]` | 12 × 9 | **66** | 9 | 10 | **(7, 5)** | 9 |
| `partial` | `[3,1,12,10]` | 9 × 9 | **49** | 9 | 10 | **(7, 5)** | 9 |
| `three_quarter` | `[2,1,12,9]` | 10 × — | — | — | — | **(7, 5)** | — |

**The delivery matches the contract it was commissioned against.** `14 × 12` is
exactly the tile `M1A_E06B_CONTRACT.md` §1 derived from the scene's own small
objects — violet flower heads at 12 × 9 median and 16 × 18 largest — after
establishing that a realistic 7 cm wingspan at 28 px/m is 2.0 px and unusable.
Palette use is ≤ 10 entries against a 256 ceiling.

The delivery also contains placement previews for each concept over five zones
(Z1–Z5) at 480 × 480, a 12× enlargement, a native-size sheet, a surface
comparison, a character-scale and flower-scale reference, and an APNG of the
static concepts over animated water.

---

## 4. The motion studies — pending, and one engineering note worth keeping

**Status: retained pending owner reassessment. Neither approved nor rejected.**
No document in this repository records an approval or a rejection, and none
should be added until the owner reassesses.

| | |
|---|---|
| Species | BF01 copper, BF02 azure, BF03 lemon |
| Orientations | **4** — `away`, `right`, `toward`, `left` |
| Frames per orientation | **6** |
| Total authored frames | **72** (3 × 4 × 6), all **14 × 12**, 8-bit indexed |
| Wingbeat phase order | `open`, `raising`, `partially_raised`, `closed`, `return_partial`, `return_open` |
| Previews | per-orientation at native and 8×, hover at native and 5×, contact sheets, directional loops, full-scene flight at 480 and 960, all three together, a 10× wingbeat comparison, and an **exploratory** landing study |
| Flight paths | `illustrative_paths.json` — the delivery states *"illustrative only; no runtime implementation"* |

### The per-frame durations are non-uniform, and the engine can express them

From `timing_and_anchors.json`:

| Species | Frame durations (ms) | Cycle |
|---|---|---|
| BF01 copper | 60, 50, 50, 60, 50, 60 | **330 ms** |
| BF02 azure | 60, 50, 40, 50, 40, 60 | **300 ms** |
| BF03 lemon | 70, 60, 50, 60, 50, 60 | **350 ms** |

`AnimPhase` carries **one** `period_ms` per element, so at first reading a
non-uniform wingbeat looks inexpressible — the same shape of problem the
canopy's 3,100 ms resting hold presented.

**It is expressible, exactly, and the existing sequence mechanism is how.** The
greatest common divisor of every duration above is **10 ms**, so a 10 ms logical
period with a phase-to-frame sequence reproduces each timing with no rounding:

| Species | Sequence length at 10 ms | Steps per frame |
|---|---|---|
| BF01 | **33** steps | 6, 5, 5, 6, 5, 6 |
| BF02 | **30** steps | 6, 5, 4, 5, 4, 6 |
| BF03 | **35** steps | 7, 6, 5, 6, 5, 6 |

And it costs nothing: the dirty test compares the **displayed frame**, not the
logical phase, so a 10 ms period means the phase is *checked* often and the
rectangle is *redrawn* only on the six transitions that change the image. This
is the mechanism built for resting vegetation, applied to a different problem.

**Recorded as a finding, not as a plan.** No sequence has been generated, no
manifest written, and no integration authorised.

### The art agent independently hit the two-anchor conflict

`timing_and_anchors.json` records:

> `"depth_anchor": "not defined for airborne sprite; renderer layer required;`
> `importer foot_anchor deferred"`

That is the same conflict `M1A_E06B_CONTRACT.md` §7 identified and
`MovingObject` resolved by holding the pivot and the depth reference apart, with
`ObjLayer` compared first. **The artwork and the renderer reached the same
conclusion independently**, which is the best available evidence that the
separation is real rather than an engineering preference.

The delivery states the render pivot as **(7, 5)** for every frame of every
species — satisfying the stability requirement that a pivot must not move during
a wingbeat.

---

## 5. What has NOT been done

| | |
|---|---|
| **Firmware integration** | **None.** No atlas built, no manifest written, no entry added, no `kEntryCount` changed. Explicitly not authorised |
| Importer execution | Not run on this artwork |
| Sequence generation | The 10 ms arithmetic in §4 is on paper only |
| Artistic approval of the motion studies | **The owner's, and not given** |
| Repackaging or conversion | Nothing was re-compressed or re-encoded |

---

## 6. Where the butterfly work now stands

| | |
|---|---|
| Three static concepts | **APPROVED** |
| Motion studies | **PENDING REASSESSMENT** — neither approved nor rejected |
| Production | **PAUSED** while the complete environment is reassessed. `M1A_E06B_PAUSE.md` |
| Next artistic priority | **E06-C birds.** `M1A_E06C_CONTRACT.md` |
| The renderer | Unchanged and species-agnostic: a butterfly and a bird are both a `MovingObject` with `ObjLayer::kAir`, a pivot, and behaviour outside the renderer |

**Correction to `M1A_E06B_PAUSE.md` §2.** That section recorded that the
concepts and motion studies were *not in this repository*, which was true when
written and is **no longer true** — the owner supplied them, and this document
is their record. The absence was the reason for the supply.
