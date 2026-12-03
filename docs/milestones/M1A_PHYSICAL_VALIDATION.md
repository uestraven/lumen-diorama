# M1-A Physical Validation Record — static background comparison

**Owner's results from real hardware, 2026-12-03.** This records what the owner
observed and measured; it does not interpret the artwork or select anything.

| | |
|---|---|
| Firmware | `v0.2.0-m1a-static`, `lumen-m0.uf2`, 2,221,568 B |
| SHA-256 | `3c2056e5c89bb97e8fe7f98b51c327a121aeb97e3a3f83a3a69ea0ed1f93bfae` |
| Built from | `b51538778e8161903610ceef80254a5f3880bea0` |
| Archived at | `releases/v0.2.0-m1a-static/` |
| Hardware | Waveshare RP2350-LCD-4, non-touch, USB-C power |
| **microSD** | **A 32 GB card was physically installed throughout** — owner confirmation. See §1a |
| Procedure followed | `docs/milestones/M1A_STATIC_COMPARISON.md` |

---

## 1. Result

| Item | Owner's result | Status |
|---|---|---|
| Candidate A rendered and held | **Perfectly stable** | **PASS** |
| Candidate B rendered and held | **Perfectly stable** | **PASS** |
| Candidate C rendered and held | **Perfectly stable** | **PASS** |
| Ten-character benchmark | **Smooth and stable** | **PASS** |
| **Static physical visual validation** | | **COMPLETE** |
| Preliminary artistic preference | **Candidate B** | preliminary |
| **Final artistic selection** | | **PENDING** |
| Final animated comparison | not performed — no animation assets exist | **NOT DONE** |

**Static physical visual validation is complete.** All three candidate
backgrounds render correctly and hold indefinitely on the panel with no
instability of any kind reported, and the ten-character benchmark runs smoothly
over the diagnostic scenery.

**The artistic selection is not complete and is not made here.** The owner's
preference for Candidate B is recorded as *preliminary*. The owner may still
request revisions to any candidate, or reject all three. Nothing in this
document authorises production artwork for any candidate.

## 1a. A microSD card was installed throughout — and it changes one thing

**The owner confirms a 32 GB microSD card was physically installed during the
static comparison of candidates A, B and C and during the ten-character
benchmark.** This was established after the tests were run, so it is recorded
here rather than having been a planned condition.

It is worth recording because it answers a question that was open:

| | |
|---|---|
| **Established** | A fitted but **un-initialised** card does not disturb a live 480×480 scanout at 15 MHz — across three detailed backgrounds and a ten-character workload. **Evidence level 0a: PASS** |
| Why the qualifier matters | No `sd` command was run during these tests, so the microSD bus was never brought up and GPIO10–15 stayed unconfigured. The card sat in its socket, undriven |
| **Not established** | Initialisation, filesystem access, read performance, and **concurrent SD access with a live scanout** — the last being risk R28, the gate of M1-B. All **pending** |

So **no repeat of the static comparison is required**, and the `[UNVERIFIED]`
note that `HARDWARE_REFERENCE.md` §8 carried on electrical coupling is resolved.

It also means the M0 and M1-A results now cover both socket states: **P13
established operation with no card**, and these tests establish operation with a
card fitted and idle. Neither says anything about operation with the bus
clocked.

Ladder and architecture: `docs/architecture/STORAGE_ARCHITECTURE.md` §9d and §1.

---

### What "perfectly stable" establishes, and what it does not

It establishes that, for three detailed 480×480 images held on the panel at the
production 15 MHz pixel clock, **no shimmer, flicker, tearing, banding or
corruption was visible to the owner.** That is the strongest available evidence
on the question M0-F round 3 left open, because these backgrounds are far more
detailed than any pattern tested then, and detail is what provoked the original
shimmer.

It does **not** establish that the shimmer mechanism is understood. Risk R19
stands: the mechanism was never instrumentally established, no oscilloscope or
logic analyser was used, and no panel timing compliance is claimed. The
production clock is validated by observation across an increasingly demanding
set of images, not by measurement of the signal.

---

## 2. Telemetry, as supplied

Reported by the owner from the ten-character benchmark at the 30 FPS pacing
target. **Figures are the firmware's own, as printed; none is derived here.**

| Metric | Value |
|---|---|
| Requested application rate | 30 FPS |
| **Achieved application rate** | **not available — truncated from the supplied log** |
| Panel refresh rate | 57.72 Hz |
| Update duration, mean | 21,389 µs |
| Update duration, worst | 39,097 µs |
| Framebuffer write, mean | 394 µs |
| Framebuffer write, worst | 668 µs |
| Beam wait, mean | 571 µs |
| DMA errors | 0 |
| Stall recoveries | 0 |
| Heap free | 38,268 B |
| Heap used | 0 B |
| Core-0 stack high-water | 1,776 B of 8,192 |

### The achieved application rate is unavailable

**It was truncated from the owner's log and has not been reconstructed.** It is
not estimated from the mean update duration, not inferred from the requested
rate, and not reported as a range. The figure is missing; that is all that can
be said about it.

This is the one number that would settle whether ten characters hold 30 FPS, so
its absence is worth stating plainly rather than papering over. It can be
recovered in seconds on the next physical session with `visual bench status`.

### What the durations do and do not establish

| Frame budget | Budget | Mean 21,389 µs | Worst 39,097 µs |
|---|---|---|---|
| 30 FPS (provisional target) | 33,333 µs | fits | **exceeds** |
| 20 FPS (desired) | 50,000 µs | fits | fits |
| 10 FPS (requirement) | 100,000 µs | fits | fits |

**The worst recorded update exceeds the 30 FPS frame budget and remains below
the 20 FPS budget. This does not independently establish a sustained frame
rate.** A worst case inside the 20 FPS budget is consistent with sustaining
20 FPS; it is not a measurement of it. One slow update tells you nothing about
how often slow updates occur, and the rate counter — which would — is the
figure that was truncated.

The 30 / 20 / 10 FPS figures are **retained unchanged**: 30 FPS provisional
target, 20 FPS desired, 10 FPS requirement, all against the representative
production workload. The benchmark is not that workload (§3).

### Framebuffer write time — the number that matters most

| | Value | Against |
|---|---|---|
| Worst framebuffer write | **668 µs** | vertical blanking 986 µs |

**The worst exposed write fits inside one vertical blanking interval, with 318 µs
to spare.** This is the measurement the whole staged architecture exists to
produce. Composition — 21,389 µs of it on average — happens off-screen into the
staging band where its duration is irrelevant; only the write is exposed to the
scanout, and it is 1.8% of the mean update.

That ratio, roughly 32:1, is why the architecture is stable at 30 FPS despite a
worst-case update that overruns the 30 FPS budget: overrunning the budget costs
*frame rate*, not *stability*. A late frame is invisible; a torn frame is not.

Mean beam wait of 571 µs confirms the beam-aware commit is doing real work
rather than being a no-op — the renderer is genuinely waiting for the scanout to
leave each band before writing it.

### An unexplained 116-byte discrepancy in free heap

`M1A_STATIC_COMPARISON.md` §7 predicted **38,384 B** free in the heap region.
The owner measured **38,268 B** — 116 bytes less.

**The cause is not established.** Candidates considered and not confirmed:
stdio buffering allocated lazily on first serial output, or an allocation made
during console use before `memory` was run. Both are speculation.

It is recorded rather than dismissed because an unexplained memory figure is
exactly the kind of thing that turns out to matter later. It does not affect any
conclusion: heap **used** is 0 B, the 16 KiB reserve is untouched, and 116 bytes
is 0.3% of the free region. The prediction in the procedure document is left as
written rather than retrofitted to the measurement.

---

## 3. What the benchmark did not measure

The ten-character benchmark runs **diagnostic sprites over diagnostic scenery**,
deliberately, so its numbers stay comparable with M0's. It does not use the
candidate artwork, and no diagnostic character was ever drawn over a candidate
background.

So the telemetry above says nothing about:

- composing real artwork from flash — the candidate backgrounds were each
  composed **once** and held, which is the cheapest possible case;
- **XIP cache behaviour under strided flash reads** (risk R18) — a 480-pixel row
  stride out of a 480×480 image has worse locality than a sequential read, and
  that cost appears only when a real background is recomposed repeatedly, which
  nothing in this build does;
- the production simulation, weather, lighting transitions or day/night.

It is the engineering **floor** M1-C must beat, not the ceiling it must reach.

---

## 4. Outstanding before the final animated comparison

| # | Item | Blocked on |
|---|---|---|
| 1 | Achieved application rate at 30 FPS with ten characters | one serial command on the next physical session |
| 2 | Owner's final artistic selection | **the owner** |
| 3 | Whether any candidate needs background revision | **the owner** |
| 4 | Character, water-phase, smoke and occlusion assets | the art agent, to `docs/art/M1A_ANIMATION_SPEC.md` |
| 5 | Strided-flash-read cost with a real background recomposed per frame | item 4 |
| 6 | Candidate A's chimney clearance, 19 logical rows against 20 | the owner, if A is selected |

Items 4–6 are the art-agent handoff. **M1-A stops there.**

---

## 5. Formats confirmed for animation production

The owner required four formats to be settled before final animation production
begins. All four are now implemented as validation in `tools/asset_import.py`,
covered by its self-test, and documented in **`docs/art/M1A_ANIMATION_SPEC.md`**:

| # | Confirmed |
|---|---|
| 1 | **Character movement directions** — four: `down`, `left`, `right`, `up`, in that fixed order. Three with left mirrored from right is accepted for symmetrical characters; eight is rejected, because the routes are axis-aligned and diagonal facing would render on the dominant axis and appear to slide |
| 2 | **Sprite-sheet representation** — directions across columns, animation frames down rows; sheet exactly `frame_width × directions` by `frame_height × frames`, no padding; frame 0 of each direction is the idle pose |
| 3 | **Water-phase manifest format** — `kind: "animation_overlay"`, phases stacked vertically in one column, with mandatory `origin` (where the patch sits on the background), `frames ≥ 2`, and `opaque` declared explicitly because both values are correct for something |
| 4 | **Animation-region metadata** — a `regions` block in the candidate manifest with `water`, `smoke`, `walkable` and `occlusion`, and an explicit `region_scale` of 1 (480×480 physical) or 2 (240×240 logical) |

The importer rejects malformed geometry as a build error and warns about the
things that are legal but probably wrong: water rectangles loose enough to
contain stationary scenery, chimney clearance under 20 logical rows, routes
narrower than a character, diagonal route segments, and foot anchors above the
character's lowest drawn row.

`assets/m1a_review/preliminary_regions.json` remains **visual estimation, not
approved data** — several of its route segments are diagonal and its water
rectangles trip the looseness warning. It is retained as supplied.

---

## 6. Evidence kinds

Stated explicitly, because the distinction has mattered in this project before.

| Claim | Evidence kind |
|---|---|
| A, B, C render and hold without visible instability | **Physical observation**, owner, on hardware |
| Benchmark smooth and stable with ten characters | **Physical observation**, owner |
| All telemetry in §2 | **Firmware self-measurement**, printed over serial |
| Worst framebuffer write fits in blanking | Firmware measurement compared against **calculated** blanking of 986 µs |
| 57.726 Hz refresh, 986 µs blanking | **Calculated** from the timing constants; the owner's panel reports 57.72 Hz, which agrees |
| Imported assets identical to the art agent's simulations | **Host tooling**, 230,400/230,400 pixels per candidate |
| Signal margins at 15 MHz | **Calculated only.** No oscilloscope or logic analyser was used. No panel timing compliance is claimed |
| Shimmer mechanism | **Not established.** Risk R19 stands |
| A fitted, un-initialised microSD card does not disturb the scanout | **Physical observation**, owner — the card was installed throughout these tests. Evidence level 0a |
| microSD initialisation, filesystem, read performance, concurrent access | **No evidence.** Nothing has clocked the bus. Pending M1-B |
| Achieved application rate | **Unavailable.** Truncated from the log, not reconstructed |

---

## 7. Milestone status after this record

| | |
|---|---|
| M0 | **COMPLETE**, Gate B passed |
| M1-A static integration | **COMPLETE** |
| M1-A static physical visual validation | **COMPLETE** |
| M1-A artistic selection | **PENDING — the owner's** |
| M1-A final animated comparison | **NOT DONE** — no animation assets exist |
| M1-A animation format confirmation | **COMPLETE** — `docs/art/M1A_ANIMATION_SPEC.md` |
| M1-B, M1-C, M1-D | **NOT STARTED** |

**M1-A is at the character-art handoff.**
