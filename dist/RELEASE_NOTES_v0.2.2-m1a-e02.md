# LUMEN v0.2.2 — M1-A E02 Millrace and Tailrace

**Pre-release. Physical validation pending.**

Three environmental animations on Candidate B's approved background, each on its
own clock: the waterwheel, the tailrace at its foot, and the downstream wake.

| | |
|---|---|
| **Artifact** | `lumen-m0.uf2`, **2,824,704 bytes** |
| **SHA-256** | `726b4d32be9468566870a938799d31b776d20368273712fdedd6abb604190d73` |
| **Built from** | `512cc0fc0dd9195b942be1c4ca74354b5aeecaec` |
| **Validation procedure** | `docs/milestones/M1A_E02_PHYSICAL_VALIDATION.md` |

---

## What is in it

| Element | Rectangle | Frames | Phase | Loop | Atlas |
|---|---|---|---|---|---|
| **E01** waterwheel | `[78,188,82,81]` | 16 | 150 ms | 2,400 ms | 212,544 B |
| **E02-A** tailrace | `[86,269,61,51]` | 8 | 120 ms | 960 ms | 49,776 B |
| **E02-B** downstream wake | `[104,320,85,16]` | 10 | 160 ms | 1,600 ms | 27,200 B |
| | | | | **combined** | **289,520 B** |

E01 turns at the owner-approved **3.125 RPM** — eightfold symmetry means one
revolution is eight loops, 19.2 s.

**The three clocks are independent**, so the combined pattern repeats only at
**4,800 ms**, the least common multiple of the three loops. A shared clock would
collapse that into one visible beat and make the water pulse in time with the
wheel, which moving water does not do.

**The three rectangles are disjoint** — asserted at compile time, for all three
pairs. That is why this build needs no scheduler: nothing contends for a pixel.

---

## Verification, reproduced rather than reported

Every figure the art agent supplied was re-derived with the project's own
importer.

| | |
|---|---|
| Package checksums | **72 / 72** |
| Approved background vs our committed copy | **byte-identical** |
| **Approved E01 atlas vs our committed copy** | **byte-identical** — the sixteen locked frames are untouched |
| Unique frames after RGB565 conversion | **8 / 8** and **10 / 10** |
| **Stationary-pixel violations** | **0** for E01's 16 frames, **0** for E02-A's 8, **0** for E02-B's 10 |
| Max unmerged dirty area | **11,113 px = 4.823%** of the panel |

| Element | Rect | Permitted mask | Moving footprint |
|---|---|---|---|
| E01 | 6,642 px | 4,101 | 3,742 |
| E02-A | 3,111 px | 1,535 | **1,523** |
| E02-B | 1,360 px | 638 | **634** |

The E02 masks are **tight**: 1,523 of 1,535 permitted pixels actually move, and
634 of 638. The art agent declared almost exactly what changes.

---

## Budget

| | Bytes | Share |
|---|---|---|
| Flash | **1,403,860** | **8.37%** of 16 MB |
| Static SRAM | 488,220 | 93.12% |
| Free | 36,068 | |
| Reserve | 16,384 | **PRESERVED** |
| **SRAM for animation assets** | **0** | read from flash in place |

---

## Engineering notes

**Phase is derived from elapsed time, never accumulated and never counted in
application updates.** A phase counted in updates would run at the render rate:
at 30 FPS a 120 ms phase is 3.6 updates, so any integer choice gives the wrong
loop length and the error accumulates. Asserted drift-free over a simulated
week, and over 20,000 ms of 33 ms updates no element skips a phase.

**A region is marked dirty only when its own frame changes.** Measured over five
combined cycles: two or more elements change on 104 updates of 728 (14.3%), all
three on 11 (1.5%). The typical update redraws one element; the 11,113-pixel
worst case is reached about one update in 66.

**Skipped phases are counted.** A phase the clock passed through without being
drawn is a stutter that is otherwise invisible, because the average rate stays
correct. The count is modulo-aware, so a 15 → 0 rollover is one step and not
fifteen skips.

**Disabling an element restores the approved background over its rectangle.**
Frame 0 is an animation phase, not the still scene. With all three disabled the
framebuffer must be bit-identical to static Candidate B, and `fbhash` proves it —
§4.9 and §4.11 of the procedure.

**Heap base and limit are now printed** alongside the free figure, at the owner's
direction. Two unexplained discrepancies have been recorded between a change in
static size and the change in the free figure — 116 bytes in M1-A and 8 bytes
with E01 — and neither could be attributed because the report gave a total with
nothing to subtract it from. Risk R26.

**The mask-restricted wheel renderer proposed for E02 is not implemented.** The
approved rectangles do not overlap the wheel tile, so it is not needed, and the
analysis stands for whenever it is.

**The manifest was adapted to the project schema**, not the artwork. The art
agent did not have the E02 contract, so the supplied entry lacked `format`,
`period_ms`, `permitted_change_mask` and `background`. No approved pixel changed.

---

## Tests

**411 passing, 21,473,208 assertions**, clean under ASan/UBSan/LSan. Importer
self-test: **80 checks**. Firmware: **0 warnings** under `-Werror`.

New coverage: 8-frame and 10-frame atlas addressing, independent clocks, the
4,800 ms combined cycle and its minimality, simultaneous phase changes, skipped
phases with modulo-aware rollover, band-by-band composition equalling a single
pass, per-element enable and disable, **restoration bit-identity against the
background**, restoring one element leaving the others untouched, fixed-phase
determinism across passes, and the three rectangles' disjointness.

Three of my own test expectations were wrong and the tests caught them: 2,400 ms
does **not** realign E02-A (960 does not divide 2,400), "all three at phase 0" is
true throughout the first 120 ms and so was the wrong predicate for pattern
periodicity, and the simultaneous-change counts are 104/11 rather than the 46/3
I guessed.

---

## Not in this build

| | |
|---|---|
| **No physical validation.** Nothing here is claimed to look right on the panel | |
| The small headrace | Not animated, per the owner |
| E03 river, chimney smoke, vegetation, wildlife | Not started |
| Further character animation | Paused; the Traveler's three new directions are pending approval |
| Candidate A and C environmental animation | Not commissioned |
| An environmental scheduling budget | Not needed for three disjoint elements |
| Combined character + environmental performance | Unmeasured; no characters in this build |
| M1-B microSD | Not started |

**Candidate B remains the preliminary artistic preference, not the final
selection.** Candidates A and C are preserved and active.

---

## The question this build exists to answer

**Do the waterwheel and the flowing water feel like a naturally connected
system?** A wheel that turns and water that flows but which do not look
*causally* related is the failure mode to watch for. §4.5 of the procedure.
