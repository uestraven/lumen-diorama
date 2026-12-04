# LUMEN v0.2.6 — M1-A E06-A Passing Breeze

**Pre-release. Physical validation pending.**

Fourteen environmental animations on Candidate B: the complete water system,
chimney smoke, willow, flowers, and **a gust that travels along the great tree's
branch**.

| | |
|---|---|
| **Artifact** | `lumen-m0.uf2`, **3,993,600 bytes** |
| **SHA-256** | `3c2c6527529e78917d0f40e1b9b01c7692b7e9d17a1fd60f4557a072401316a1` |
| **Built from** | `0bf7da4` |
| **Procedure** | `docs/milestones/M1A_E06A_PHYSICAL_VALIDATION.md` |

**Owner authorisation:** Variation C approved; **A and B excluded as standalone
configurations.** A1 and A2 remain approved **components** of C, and no
standalone A or B production mode exists.

## E06-A, and what it replaces

| | Rect | Area | Bands | px/band | Source → runtime | **Moving** | Payload | Offset |
|---|---|---|---|---|---|---|---|---|
| **A1 main** | `[126,26,92,48]` | 4,416 | **5** | **883** | 16 → **9** | **1,088** | 79,488 B | **500 ms** |
| **A2 tip** | `[218,0,60,32]` | 1,920 | 3 | 640 | 16 → **10** | **748** | 38,400 B | **0 ms** |
| **A3 lower** | `[86,74,54,58]` | 3,132 | 5 | 626 | 16 → **10** | **527** | 62,640 B | **1,000 ms** |
| | | **9,468** | **13** | | **48 → 29** | **2,363** | **180,528 B** | |

All three: 200 ms phase, 3,200 ms gust, **2,800 ms hold, 6,000 ms cycle**.

| | Moving footprint | The owner's verdict |
|---|---|---|
| **E05-B canopy, RETIRED** | **195 px** | **too subtle** |
| E05-C flowers | 404 px | appropriate |
| **E06-A total** | **2,363 px** | **12× the retired element** |

**The retired canopy is not linked into this firmware at all.** A1's rectangle
**contains** the old `[159,35,40,33]`, so a `constexpr` scan of the entry table
fails the build if anything sits there. Source assets and all four delivered
manifests are preserved.

## The passing breeze

The offset is added **before** the modulo, so a **larger** offset puts an
element further along its cycle and makes it **lead**: **A3 → A1 → A2, outward
from the trunk.**

> **The offsets are exactly 500 ms apart; the visible departure spacing is
> 700 ms then 300 ms**, because A1's sequence carries three leading rest steps
> where A2's and A3's carry two. The order is as approved; the spacing is the
> artwork's.

**Coordination is structural, not maintained** — the phase derives from absolute
elapsed time plus a fixed offset, so no operation stores a start instant.
Compile-time asserts pin the shared cycle and the 500 ms ladder;
`env_breeze_coordinated()` reports it at run time; host tests check it after
pause, resume, hold, reconfigure and reset.

## Verification

| | |
|---|---|
| Delivery checksums | **391 / 391** |
| Background and **all twelve live atlases** | **byte-identical** |
| Atlas-to-frame equivalence | **48 / 48**, zero mismatches |
| **Frame 0 and the final source frame == approved background crop** | **3 / 3 each** |
| Stationary-pixel violations | **0** over 48 frames |
| Unique frames, sequences, footprints, masks, payloads, offsets | **all as delivered** |
| **91 active rectangle pairs disjoint** | asserted at compile time |
| **Silhouette extension** | max **4 px** right (A1), **3 px** (A2), **8 px** left (A3); leaf-run width **+1.1 / +1.9 / +2.0%** — a leaf leaning, not a canopy growing |

## Instrumentation

| | |
|---|---|
| **R47 — `env brief`** | **~25 lines** against `env status`'s ~150, abbreviated keys, two elements per line, fixed field order, **and a terminating `END` marker so truncation is detectable rather than silent.** `env status` unchanged |
| **R46 — three write durations** | worst single **band** (the only one comparable to its window), worst single **region**, and the per-update **sum**. **And a second conflation fixed:** `max_beam_wait_us` held the per-update total — **the 1,874 µs reported at twelve elements was that, not the worst single wait** |
| **R25 — still open** | `ticks`, `drawn`, `tickrate` and `panelrate` are reported separately and labelled **`UNPACED notfps`**. Environment mode returns before the frame pacer, so **no paced application FPS has been measured and none is claimed** |
| **Redraw accounting** | `advance_reason()` says **why** a draw happened. Forced against natural draws, forced updates, natural all-element changes, max natural simultaneous, and **max forced vs natural dirty area** counted apart — so the next worst-case observation can be **attributed**. `env on` forces all fourteen and produces the identical figure a natural alignment would |

None of it alters rendering behaviour or approved animation timing.

## Timing deliberately unchanged

| | |
|---|---|
| Combined pattern | **951,720,000 ms → 9,240,000 ms (2.57 hours)** |
| Why | The retired canopy's 6,180 ms carried a factor of **103**, unique in the scene. The new 6,000 ms cycles **divide** the other eleven elements' own 9,240,000 ms period |

**The loss of a number nobody engineered** — flagged as fragile in the contract
before the artwork was commissioned, and timing was not changed to optimise it.

## Resources

| | Bytes | Share |
|---|---|---|
| **Flash used** | **1,987,644** | **11.85%** of 16 MB |
| Animation payload, fourteen elements | 861,128 | 5.13% |
| of which E06-A | 180,528 | 1.08% |
| **Static SRAM** | **489,080** | 93.29% |
| **Free (heap + margin)** | **35,208** | |
| Reserve required | 16,384 | **PRESERVED** |
| **SRAM for animation assets** | **0** | read from flash in place |
| Worst unmerged dirty | **44,456 px** | **19.30%** |

**157 source → 129 runtime frames.** Unpadded payload **861,126 B** — exactly
the projected figure; the blob's 861,128 B is **2 bytes of alignment** on
`e05_willow`. Static SRAM grew **264 B**, measured.

## Gate

**469 tests / 22,720,243 assertions** clean under ASan/UBSan/LSan ·
**98 importer self-checks** · **0 firmware warnings** under `-Werror` ·
memory reserve preserved · hygiene clean.

## Known limitations

**A3 moves 527 px**, below the 600 px design target, and its backdrop is hazy
hill rather than open sky — so it will read less strongly than A1 or A2 for the
same displacement; this was flagged in the contract before the artwork existed.
The departure spacing is **700 / 300 ms**, not 500 / 500. **R25 remains
outstanding.** Blanking containment is **not** claimed from the aggregate write
duration. **The 30-minute soak is still unconfirmed**, carried forward from E05,
along with frame-stepping of every pose and the per-element skipped-pose
counters for E01–E04. Runtime foliage deformation, alpha blending, extra
framebuffers and a generalised scheduler: **none introduced.** Butterflies,
birds, falling leaves, aquatic life, weather, characters, candidates A and C and
M1-B: **not started.**

**Candidate B remains the preliminary artistic preference, not the final
resolution-strategy selection.**
