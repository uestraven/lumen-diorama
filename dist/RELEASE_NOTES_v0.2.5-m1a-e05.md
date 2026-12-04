# LUMEN v0.2.5 — M1-A E05 Vegetation Movement

**Pre-release. Physical validation pending.**

Twelve environmental animations on Candidate B: the complete water system,
continuous chimney smoke, and **three vegetation elements that rest**.

| | |
|---|---|
| **Artifact** | `lumen-m0.uf2`, **3,657,216 bytes** |
| **SHA-256** | `fe56ae13293b4368818edd0ac0e7cc19bde2ae9821adf5d850b85f73c0023011` |
| **Built from** | `48c5af8` |
| **Procedure** | `docs/milestones/M1A_E05_PHYSICAL_VALIDATION.md` |

**Owner authorisation:** *"this iteration is approved for integration. i think
they are on the subtler side and we can add more life."* — approval to
**integrate**, not final acceptance of the movement intensity. The artwork is
preserved as the approved baseline and was **not** retuned.

## E05

| | Rect | Area | Source → runtime frames | Phase | Gust + hold | Cycle | Offset |
|---|---|---|---|---|---|---|---|
| **E05-A willow fronds** | `[405,83,43,73]` | 3,139 | **14 → 9** | 200 ms | 2,800 + 2,200 | **5,000 ms** | 0 |
| **E05-B canopy foliage** | `[159,35,40,33]` | 1,320 | **14 → 6** | 220 ms | 3,080 + 3,100 | **6,180 ms** | 440 ms |
| **E05-C flowers** | `[144,432,40,35]` | 1,400 | **13 → 9** | 220 ms | 2,860 + 3,300 | **6,160 ms** | 880 ms |

## Five quantities that used to be one

Water and smoke never rest and every frame is distinct, so logical phase, phase
duration, runtime frame, resting hold and displayed frame all collapsed into one
number. Vegetation separates them.

| | |
|---|---|
| **The dirty test compares the DISPLAYED FRAME** | A logical phase transition resolving to the frame already shown writes nothing. **At rest the cost is zero** |
| **`rest_hold_ms` carries the holds exactly** | The canopy's 3,100 ms at a 220 ms phase is **14.09 phases** — a uniform-period atlas cannot express it without rounding an approved timing |
| **The sequence is derived from the pixels** | In RGB565, first-occurrence order. It cannot disagree with the artwork, and two builds give the same table |
| **`phase_offset_ms`** | 0 / 440 / 880 ms, so the canopy and the flowers — same 220 ms phase — do not share a beat |

Measured on the approved artwork: **10, 7 and 10 redraws per cycle**, against
25.00, 28.09 and 28.00 phases for the obvious implementation — **2.50×, 4.01×
and 2.80×** fewer.

## The resting frame is the background

For each vegetation element the importer proves **frame 0 and the final logical
phase are byte-identical to the approved background over the whole rectangle**,
mask included — a stronger property than any element has had.

| | |
|---|---|
| The scene at rest | **is** the approved artwork, pixel for pixel |
| A sway | **cannot leave a residue** — its last step is a known image |
| `e05x off` | restoring the background and drawing frame 0 are the same image |

## Deduplication

| | Source | Runtime | Raw | Stored | Saved |
|---|---|---|---|---|---|
| willow | 14 | 9 | 87,892 B | 56,502 B | 31,390 B |
| canopy | 14 | 6 | 36,960 B | 15,840 B | 21,120 B |
| flowers | 13 | 9 | 36,400 B | 25,200 B | 11,200 B |
| **Total** | **41** | **24** | **161,252 B** | **97,542 B** | **63,710 B (39.5%)** |

The blob pads each asset to four bytes, so the payload in flash is **97,544 B** —
two bytes of alignment, not a discrepancy.

## Timing

| | |
|---|---|
| **Combined phase pattern** | **951,720,000 ms — 11.0 days**, up from 4,800 ms |
| Why | None of 5,000, 6,180 or 6,160 divides 4,800, and 6,180 contributes a factor of 103 |
| **The 2.4-second alignment persists** | The nine accepted elements are unchanged: still every 2.40 s, 1,500 times an hour |
| **But all twelve align once an hour** | Simulated at 30 FPS: 53% of nine-element alignments have no vegetation joining, 43% one, 3% two, **0.07% three** |

## Verification

| | |
|---|---|
| Package checksums | **219 / 219** |
| Background, eight prior water atlases | **byte-identical** |
| **82 previously approved frames** | **preserved byte-identically** |
| Atlas-to-frame equivalence | **41 / 41**, zero mismatches |
| Stationary-pixel violations | **0** over 41 frames |
| **Resting frame and final phase == background** | **3 / 3** each |
| Moving footprints | 875 / 195 / 404 px against masks of 1,559 / 328 / 596 |
| **All 66 rectangle pairs disjoint** | asserted at compile time |

## A latent defect fixed

The first `advance()` after an element was configured, resumed or held charged
the clock's distance as **skipped phases** — so enabling an element mid-cycle
inflated the one telemetry figure the acceptance gate requires to be zero. It
now synchronises without counting skips, and **skips count displayed poses
rather than logical phases**. E01–E04 timing and appearance are untouched.

## Resources

| | Bytes | Share |
|---|---|---|
| **Flash used** | **1,819,532** | **10.85%** of 16 MB |
| Animation payload, twelve elements | 696,440 | 4.15% |
| **Static SRAM** | **488,816** | 93.24% |
| **Free (heap + margin)** | **35,472** | |
| Reserve required | 16,384 | **PRESERVED** |
| **SRAM for animation assets** | **0** | read from flash in place |
| Sequence tables | **0 B SRAM** | `constexpr`, in flash |
| Worst unmerged dirty area | **36,308 px** | **15.76%** |

Static SRAM grew **424 B**, measured: three `PhaseTracker`s, one counter and the
new report strings.

## Gate

**453 tests / 22,713,845 assertions** clean under ASan/UBSan/LSan ·
**98 importer self-checks** · **0 firmware warnings** under `-Werror` ·
memory reserve preserved · hygiene clean.

## Not introduced

Runtime vegetation deformation, row shear, procedural geometry, alpha blending,
a particle engine, dynamic sprites, additional framebuffers, palette
quantisation, resident artwork SRAM, a generalised rendering scheduler, a wind
state, any RTC dependency, and any change to E01–E04.

## Known limitations

The movement is **subtle by the owner's own assessment** and this build does not
change it — max tip displacement **2.65 / 1.95 / 2.05 px**, and the canopy moves
**195 px, 0.085% of the panel**. Whether that registers at native size is
unknown (risk R43). Each element's own gust is deterministic and repeats every
5.0, 6.18 and 6.16 s; only the *combination* takes 11 days. The great tree's
main canopy, the blossom tree and the riverbank bank are not animated. Wildlife,
weather, further character animation, candidates A and C, and M1-B are not
started. The full list is §6 of the validation procedure.

**Candidate B's environment is NOT artistically final.** That is the owner's
call, after physical review — and the procedure asks about the integration and
the intensity as two separate questions.
