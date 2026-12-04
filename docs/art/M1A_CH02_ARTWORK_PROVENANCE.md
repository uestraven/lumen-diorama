# CH02 Traveler — Artwork Provenance and Owner Acceptance

| | |
|---|---|
| Delivery | `LUMEN_CH02_B_resumed_review.zip` |
| **SHA-256** | **`7cacffbcd6e753bd06d5694e63ac3085c50d550b7884d6b5218803850f724a7a`** |
| Size | **41,490,176 bytes**, 341 entries |
| Supplied by | The owner, 2026-12-04 |
| **Acceptance** | **ALL 36 FRAMES ARTISTICALLY APPROVED.** Owner, 2026-12-04 |
| Artwork status | **LOCKED byte-identically** |

---

## 1. The owner's acceptance

The resumed CH02 artistic review is complete:

| | |
|---|---|
| Front-facing walking | **Approved** |
| Rear-facing walking | **Approved** |
| Complete environment movement | **Satisfactory** |
| Additional artistic corrections | **None** |

Combined with the previous approvals, **all 36 Candidate B Traveler frames are
artistically approved** and the artwork is locked.

---

## 2. Independent verification

Every claim in the owner's brief was reproduced here from the delivery itself,
using the project importer where applicable. Nothing is taken on report.

| Claim | Result |
|---|---|
| 340/340 delivery checksums | ✅ **340 listed, 340 verified, 0 mismatched, 0 missing** |
| 20/20 previously approved frames preserved | ✅ **20 of 20 byte-identical** to the `locked_20_hashes` the delivery declares |
| 36/36 original atlas-to-frame matches | ✅ **36 of 36**, matched **by pixel comparison**, not by filename |
| 32 × 48 native sprite dimensions | ✅ every one of the 36 frames |
| 128 × 432 atlas dimensions | ✅ |
| Binary transparency | ✅ **only alpha 0 (34,605 px) and 255 (20,691 px)**. No intermediate value anywhere |
| No RGB565 transparency-key collisions | ✅ **0 pixels** convert to the magenta key `0xF81F` |
| 31 palette colours including transparency | ✅ **30 distinct opaque RGB, 30 distinct opaque RGB565, + the key = 31** |
| No newly generated replacement artwork | ✅ **all 36 frames byte-identical** to the `final_review` delivery embedded in `references/` |
| `testzip()` | ✅ clean |

### The atlas layout, verified by pixels rather than by metadata

The delivery's manifest entry declares `direction_order: [down, left, right, up]`.
Rather than trust it, every one of the 36 atlas cells was compared against every
delivered frame PNG:

```
row 0: down/idle        left/idle        right/idle        up/idle
row 1: down/down_01     left/left_01     right/right_01    up/up_01
  ...
row 8: down/down_08     left/left_08     right/right_08    up/up_08

matched 36 of 36 cells
column 0 = down, 1 = left, 2 = right, 3 = up
IDLE row = 0
```

**Directions run across, frames run down; row 0 is idle in all four columns.**
That matches the importer's fixed `DIRECTIONS` tuple exactly.

### The fixed anchor rule holds

| | |
|---|---|
| Declared anchor | **[16, 46]** |
| Frames whose lowest drawn row **is** row 46 | **18 of 36** |
| Frames drawing **below** row 46 | **0** |
| Lowest-row histogram | 43: 2, 44: 12, 45: 4, **46: 18** |

The project's rule is *the anchor is the GROUND PLANE, not the lowest drawn row;
no frame may draw below it, and lifted feet above it are correct anatomy*. The
delivery satisfies it, and the delivery's own
`contract_amendment.md` states the same figure — 18 of 36 — independently.

---

## 3. The importer converts it exactly

Run through `tools/asset_import.py` with no changes to the tool:

```
validated 16 asset(s) for candidate B
ch02_traveler_walk   sprite_sheet   128x432   55,296 bytes
```

| | |
|---|---|
| Runtime payload | **55,296 B — exactly 1 byte per pixel**, indexed-8 |
| Palette | **31 entries**, index 0 = `0xF81F`, the magenta key |
| SRAM cost | **0 bytes.** Flash-resident, read in place |
| **Frames reconstructed exactly from the built blob** | **36 of 36** |

The reconstruction check is the one that matters: every pixel of every frame was
rebuilt from the generated blob and palette and compared against the delivered
frame PNG. **Zero mismatches** — the conversion is lossless, which the 31-colour
palette against a 256 ceiling makes possible.

---

## 4. Preservation

| Path | |
|---|---|
| `/home/paulcoh/workplace/lumen/art-archives/LUMEN_CH02_B_resumed_review.zip` | the **permanent** location, outside the repository |
| `<repo>/assets/LUMEN_CH02_B_resumed_review.zip` | where the owner placed it. **Left in place** — a second copy is the point |

Both byte-identical, verified with `cmp` and SHA-256. Matched by `/assets/*.zip`
in `.gitignore`, so neither is in Git — which is why this committed document
records the checksum. `CLAUDE.md` §9 rules 5 and 6.

The atlas itself is extracted into the asset tree as
`assets/ch02_traveler/ch02_traveler_walk.png`, SHA-256
**`8090397a6e82df53c1968e4ff8542f2585e86136f47cc853f54b6f18d9ff041f`** — the
digest the delivery declares for it, so the extraction is verified rather than
assumed.

---

## 5. What is in the delivery

| | |
|---|---|
| `assets/candidate_b/ch02_traveler_walk.png` | **the production atlas**, 128 × 432 |
| `assets/manifest_candidate_b.entry.json` | the proposed manifest entry |
| `frames/` | all 36 frames as individual 32 × 48 PNGs |
| `editable/` | 18 `.ora` layered sources (down and up) |
| `annotations/` | `contacts.json`, `phase_distances.json`, `environment_timeline.json`, `resumed_demo_route.json` |
| `previews/` | 26 files: per-direction loops at native and 6×, a 36-pose comparison, a village-path detail, four-direction sheets, and `environment_walk_480` over the live environment |
| `references/` | 250 files — four prior deliveries carried verbatim with their own checksums |
| `contract_amendment.md` | the art agent's note that the archived contract is superseded |
| `checks.json`, `SHA256SUMS.txt`, `build_review_previews.py` | the delivery's own verification |

**The `references/` tree is why the E06-B archive could be recovered**, and it is
the same habit that let the 36 frames here be checked against the previous
delivery byte for byte. Worth saying out loud: the art agent carrying its inputs
forward has twice now been the thing that made verification possible.

---

## 6. What was NOT done to the artwork

| | |
|---|---|
| Rearranged | no |
| Resized | no |
| Recoloured | no |
| Mirrored | no — and mirroring is **declarable but unimplemented** in the renderer, so a mirrored sheet would render wrongly |
| Re-encoded or re-compressed | no |
| Modified in any way | **no** |

The atlas in the asset tree is the delivered bytes. The importer reads it and
emits an indexed payload; the PNG is untouched.

---

## 7. The delivery's own metadata, recorded

From `assets/manifest_candidate_b.entry.json` and `contract_amendment.md`:

| | |
|---|---|
| `frame_width` / `frame_height` | 32 / 48 |
| `frames` | 9 |
| `directions` | 4 |
| `direction_order` | down, left, right, up |
| `foot_anchor` | [16, 46] |
| `logical_scale` | 1 |

The amendment states, correctly, that the archived
`M1A_CHARACTER_CONTRACT.md` describes **20** frames and that its
lowest-drawn-row guidance conflicts with the later fixed-anchor requirement. It
also says *"Importer compatibility is not certified."* **It is now:** §3 above.

---

**Integration record:** `docs/art/M1A_CH02_PILOT.md`.
**Physical validation:** `docs/milestones/M1A_CH02_PHYSICAL_VALIDATION.md`.
