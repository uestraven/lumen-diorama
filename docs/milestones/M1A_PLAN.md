# M1-A — Artistic Resolution and Composition Study

**Coding agent. M1-A only. M0 complete, Gate B passed.**

M1-A exists to put three artistic approaches in front of the owner on the
physical panel, under identical conditions, and let the owner choose. This
document is the engineering half: what is built, what is measured, what the
numbers say about each approach, and what remains unknown.

**No artistic direction is selected here.** The art agent authors; the owner
chooses.

---

## 1. Status

| Deliverable | State |
|---|---|
| 1. Implementation plan | **this document** |
| 2. Housekeeping (R24) and regression results | **done** — §2 |
| 3. Art-agent asset specification | **done** — `docs/art/M1A_ASSET_SPEC.md` |
| 4. Candidate rendering architecture | **proposed** — §4 |
| 5. Flash and SRAM budget | **done** — §5 |
| 6. Asset import and validation tooling | **done** — `tools/asset_import.py`, 63 self-checks |
| 7. Ten-character benchmark | **implemented and physically validated** — `visual bench` — §6 |
| 8. Owner comparison procedure | **written and executed** — `M1A_STATIC_COMPARISON.md` |
| 9. Dependencies and risks | **§8** |
| Candidate render modes | **built, flashed and validated** — §7 |
| Static physical visual validation | **COMPLETE** — `M1A_PHYSICAL_VALIDATION.md` |
| Animation format confirmation | **COMPLETE** — `docs/art/M1A_ANIMATION_SPEC.md` |
| **Character designs** | **ALL NINE APPROVED** — owner, 2026-12-03. CH01 Miller, CH02 Traveler, CH03 Gardener × A, B, C |
| **Character animation contract** | **COMPLETE** — `docs/art/M1A_CHARACTER_CONTRACT.md` |
| Artistic selection | **PENDING — the owner's.** Preliminary preference: **Candidate B** |
| Final animated comparison | **NOT DONE** — no animation assets exist |

**M1-A is at the environmental animation handoff.**

### Development sequence, revised 2026-12-03

**Environmental animation is reprioritised ahead of further character animation
production**, by owner decision: *LUMEN is primarily a living diorama; the
environment must feel alive independently of its inhabitants.*

| # | Step | State |
|---|---|---|
| 1 | Three backgrounds integrated, physically validated | **DONE** |
| 2 | Character animation contract, 36 frames | **DONE, approved** |
| 3 | Motion Study 04 and the four-way separation | **DONE, approved** |
| 4 | Candidate B right-facing Traveler | **APPROVED** |
| 5 | Candidate B Traveler toward / left / away | **DELIVERED, approval pending** |
| **6** | **Environmental animation contract** | **DONE — `docs/art/M1A_ENVIRONMENT_CONTRACT.md`** |
| **7** | **E01 waterwheel** | **PHYSICALLY ACCEPTED** — *"it looks very good."* Two physical checks remain open: background-restoration hash and formal soak. `M1A_E01_ACCEPTANCE.md` |
| **9** | **E03 calm river motion** | **SCOPE NARROWED, contract and art prompt written, NOT implemented.** Currents + bridge channel approved; pool reflections optional; eddies not required. `docs/art/M1A_E03_CONTRACT.md` |
| **8** | **E02 water animation** | **APPROVED, IMPLEMENTED AND PACKAGED.** E02-A tailrace and E02-B downstream wake, 18 frames, alongside E01. **Physical validation pending** — `M1A_E02_PHYSICAL_VALIDATION.md`. E03–E05 **not commissioned** |
| 8 | The three specified code changes, plus environmental ones | Specified, **not written** |
| 9 | Physical environmental comparison | Procedure written: `M1A_ENVIRONMENT_COMPARISON.md` |
| 10 | Physical Traveler pilot | Planned: `M1A_TRAVELER_PILOT.md`. Waits on step 5's approval |
| 11 | Remaining character animation — Miller, Gardener, candidates A and C | **Paused**, not cancelled |
| 12 | Owner's final artistic selection | **PENDING** |

**Reprioritisation is a change of order, not of scope.** No Traveler work is
discarded, no approval is withdrawn, and all three candidates stay active.

### Environmental animation — what the contract found

Three architectural conflicts, identified **before** artwork production:

| | Finding |
|---|---|
| **Rectangles are wrong for water — measured** | **56.5% of the declared water rectangles is stationary scenery**, measured on the approved Candidate B background. `mill_cascade` is only **20.1%** water. Resolution: masked overlays (`opaque: false`), so stationary scenery comes from the background and a phase change cannot touch it |
| **The waterwheel has no background behind it** | The approved background contains the wheel in one position, so there are no pixels to restore when a spoke rotates away. Resolution: **opaque complete tiles** including the scene behind — and the owner's crop has **2,369 distinct RGB565 colours**, so an indexed tile cannot preserve pixel-identity and **RGB565 is forced** |
| **The waterfall lies 82% inside the wheel tile** | Overlap **3,286 px — 42% of the tile**. An opaque tile drawn after the fall erases it; drawn before, the fall paints over the spokes. Recommended: **merge them into one element**, since the water drives the wheel and their motion is not independent |
| **Dirty-region capacity overflows** | Ten characters (20 rects) + five elements (7 regions) = **27 against `kMaxDirtyRegions` 24**. **Approved fix:** raise to 40, costing **+256 B of stack** (the list is a local, not a global). The reserve is untouched |

| Budget | |
|---|---|
| Environment flash, candidate B | **280,696 B — 1.67%** of 16 MB |
| Flash total with Traveler and environment | **1,438,452 B — 8.57%** |
| **SRAM for assets** | **0** |
| SRAM for the larger dirty list | **+256 B** |
| Expected dirty area, ten characters + environment | **10.8%** of the panel |
| Worst case, everything changing in one update | **27.8%** |
| **Expected flash read** | **2.11 MB/s** |
| **Worst-case flash read** | **5.47 MB/s** — equivalent to **39.6%** coverage under the 2 B/px convention the 25% figure used |
| SRAM traffic including the scanout | 31.1 MB/s expected, **38.1 MB/s** worst |

**A correction the owner required.** An earlier revision compared the 27.8%
coverage figure against the plan's 25%-of-panel / 3.5 MB/s costing and concluded
it "sits on the boundary". That was wrong twice: coverage is not comparable to a
bandwidth figure derived under a background-only 2 B/px convention, and
accounted properly the worst case is **5.47 MB/s — 58% ABOVE the costed
figure**, while the expected case at 2.11 MB/s is comfortably below it. All
figures are **calculated, not measured.**

The recommended answer remains a **per-update area budget** with correct
character composition and background restoration always first, bounded deferral
and an explicit starvation cap — now **to be prototyped** rather than adopted on
paper. **The claim that a deferred update is visually imperceptible is
withdrawn**: deferral under load is systematic rather than random, so it is a
physical question.

Three preliminary backgrounds were integrated, built into one firmware,
flashed and validated on hardware: **A, B and C all render perfectly stably**,
and the ten-character benchmark is **smooth and stable**. The owner's
preliminary preference is **Candidate B**; the **final artistic selection is
pending** and is not made here. Nothing further can be built until the owner
selects a candidate and the art agent delivers animation to
`docs/art/M1A_ANIMATION_SPEC.md`. No substitute artwork was created.

---

## 2. Housekeeping — R24, with a verbosity control

### The defect

`console_periodic()` printed its heartbeat as `test=<name> phase=n/m …`, taking
both fields from the D01–D07 sequencer. The production baseline boots into a
visual mode, which **suspends** that sequencer — `main.cpp` only ticks it when
no visual mode is active — so the heartbeat reported a frozen test name while
the living landscape was on screen. The owner found it in a log.

### The fix

A single `describe_active_workload()` now produces the label, and **both** the
heartbeat and `status` use it, so the two cannot disagree:

```
[00:01:23] mode=V07 path=staged fps=30 panel_frames=4812 dma_err=0 heap_free=38392
[00:01:28] mode=bench10 path=staged fps=0 panel_frames=5101 dma_err=0 heap_free=38392
[00:01:33] mode=pat:vstripe1 held panel_frames=5390 dma_err=0 heap_free=38392
[00:01:38] test=D06 phase=3/5 panel_frames=5679 dma_err=0 heap_free=38392
```

The live fields — panel frames, DMA errors, free heap — are unchanged; they were
always correct. Only the label lied.

The `switch` over `VisualMode` is exhaustive with no `default`, so
`-Wswitch-enum` makes adding a mode without labelling it a compile error. That
already paid for itself: adding the benchmark mode failed the build until it was
labelled.

### Verbosity

```
log quiet      nothing unsolicited at all
log normal     heartbeat + periodic clock report   (default)
log verbose    adds the update timing breakdown
```

`quiet` is what a production build should eventually default to — a desk
ornament chattering into a port nobody reads is burning cycles. It is **not** the
default here, because this is diagnostic firmware and the owner's evidence comes
out of that stream. Reports on request (`status`, `report`, `memory`,
`visual status`) always work regardless of level.

### Regression results

| | |
|---|---|
| Host tests | **371 passing**, 19,277,952 assertions, clean under ASan/UBSan/LSan |
| Firmware | builds with **0 warnings** under `-Werror` |
| Memory | 488,052 B static, 36,236 B free, **19,852 B uncommitted** after the 16 KiB reserve |
| Hygiene | clean |
| Tools | `scripts/check_tools.sh` — importer self-test passes, now including the animation formats |
| Flash | 1,102,396 B — 6.57% of 16 MB, of which 979,224 B is artwork |

Twenty-six tests are new since M0: six covering the benchmark workload (§6) and
twenty covering `draw_asset_region()`, which is what turns a flash-resident
image into pixels in a staging band. The M0 artifact is untouched and
archived — §3.

---

## 3. M0 preservation

The accepted artifact is archived at **`releases/v0.1.0-m0/`**, committed,
including the binary. `dist/` is build output and `scripts/package_release.sh`
wipes it; an accepted artifact has to outlive that without depending on a future
rebuild reproducing it.

Provenance verified at archival:

| Check | Result |
|---|---|
| Tag `v0.1.0-m0` → closure commit | `8b30a3f` ✓ |
| Build commit `6ecf1b38` is an ancestor of the tag | ✓ |
| Commit embedded in the ELF | `6ecf1b388cb8` ✓ matches `BUILD_METADATA.txt` |
| Artifact SHA-256 | `605913cb5873e3ddd201fcf446dc83e6c6ba3f00b69828a65e42911cd4299fca` ✓ matches `SHA256SUMS.txt` |
| Size | 243,712 B ✓ |

`.gitignore` had blanket `*.uf2` / `*.elf` / `*.bin` rules that would have
silently excluded the archive; a negation for `releases/**` is restated after
them, where it takes effect.

`sha256sum -c SHA256SUMS.txt` against that archive reported five missing files —
the `.elf`, `.map`, `.bin`, `.hex` and `.dis` intermediates, which are not
archived. Correct behaviour that reads like a failure, so both archives now also
carry `SHA256SUMS_ARCHIVE.txt`, covering exactly the files present, which
verifies cleanly.

### The validated M1-A build is archived too

`releases/v0.2.0-m1a-static/` holds the exact firmware the owner flashed:
`3c2056e5c89bb97e8fe7f98b51c327a121aeb97e3a3f83a3a69ea0ed1f93bfae`,
2,221,568 B, built from `b51538778e81`.

**Erratum:** the published `v0.2.0-m1a-static` tag message abbreviates the M0
checksum as `605913cb…f30b`. The true value ends `d4299fca`. **The published tag
is not being rewritten** — anyone who already fetched it would silently hold a
different object under the same name — and the erratum is recorded in
`releases/v0.2.0-m1a-static/README.md`. Full-length checksums are used
everywhere now: a wrong abbreviation looks like a checksum and survives review.

**Nothing in `releases/` is modified by later work.** The firmware built from
here on is a different binary and is not an accepted one.

---

## 4. Proposed candidate rendering architecture

**Proposed, not adopted.** §7 of the brief is explicit that no permanent asset
architecture should be committed before the comparison and measured results
justify it. What follows is the minimum needed to render the three candidates
honestly, with the decisions that would become permanent flagged as such.

### The one property everything hangs off

**The scanout DMA reads SRAM, never flash.** So flash latency can delay
*composition* but can never starve the *panel*. A slow asset read costs frame
rate, not stability — which is exactly the trade we want, and it is why
flash-resident assets are compatible with the M0 architecture at all.

### Shared path: flash → staging band → framebuffer

M0's staged pipeline is unchanged. Only the *source* of background pixels
changes: procedural composition becomes a bounded read from flash.

```
flash (.rodata)                  staging band                 framebuffer
──────────────                   ────────────                 ───────────
background region  ──read──►  480 × 12 physical  ──memcpy──►  the panel's
sprite frames      ──blit──►   (11,520 bytes)                 460,800 bytes
foreground/mask    ──over──►        │                              ▲
                                    └── one finished band ─────────┘
```

Per band, in order: background from flash → characters intersecting, depth
sorted → foreground or occlusion → copy the finished band in. Identical to M0's
`compose_region()` with a different first step, so **atomicity and equivalence
are preserved by construction** and the existing tests still describe the
property that matters.

### Per candidate

| | A — classic 16-bit | B — native | C — mixed |
|---|---|---|---|
| Background source | 240×240 indexed 8bpp | 480×480 raw RGB565 | 480×480 raw RGB565 |
| Background read | 1 B/px + palette lookup | 2 B/px, **strided copy** | 2 B/px, strided copy |
| Scaling | 2× integer, in the band | none | none for background |
| Characters | 16×24 logical, 2× | 32×48 native | 16×24 logical, 2× |
| New code needed | palette-expand-and-scale into a band | strided flash copy into a band | both |
| Expected commit cost | lowest flash traffic, most CPU | most flash traffic, least CPU | between |

All three reuse the same dirty-region machinery, the same staging band and the
same beam-aware commit. The differences are confined to one function per
candidate that fills a band from flash.

### A consequence the owner should know before choosing

**Raw RGB565 backgrounds give up the cheap day/night lighting that M4 depends
on.**

M0 proved the palette trick: scaling 32 palette entries re-lights the whole
scene for free, which is why D06's day/night ramp costs nothing. An **indexed**
background keeps that. A **raw RGB565** background does not — re-lighting means
touching every pixel, so a lighting change dirties the whole screen and becomes
a full staged recompose rather than a palette write.

| | Indexed background (A) | Raw RGB565 background (B, C) |
|---|---|---|
| Day/night transition | 256 palette writes | full-screen recompose, band by band |
| Flash per background | 57,600 B (A at 240×240) | 460,800 B |
| Colours | 256 | unlimited |

This is **not** a reason to prefer A — a full staged recompose is exactly what
the M0 architecture does safely, and a day/night transition that takes a few
frames to sweep the screen may look *better* than an instant palette flip. But
it is a real difference in what M4 will cost, it is not obvious from looking at
the pictures, and the owner should hear it before choosing rather than after.

**Mitigation if B or C wins:** an indexed *overlay* path, or accepting a swept
transition. Neither is designed yet, deliberately.

### Deferred until a candidate is chosen

| Decision | Why it waits |
|---|---|
| Permanent asset container format | The blob format exists for the comparison; a production format should follow the chosen approach |
| Compression | Avoided entirely for now: no full-screen decompression buffers, per §7 |
| Tile-based vs whole-image backgrounds | Depends on whether the owner picks a tiled or painted look |
| Palette-based lighting architecture | Depends on A vs B/C, per above |
| Asset streaming or caching | Not needed: flash is read in place at zero SRAM cost |

---

## 5. Flash and SRAM budget

### Flash — not a constraint

16,777,216 B total; current firmware **118,868 B (0.71%)**.

| Candidate set | Contents | Flash |
|---|---|---|
| **A** | 240×240 indexed background, 3 × 16×24×4 sprites, foreground indexed 240×240, water phases | ≈ **130 KB** |
| **B** | 480×480 raw RGB565 background, 3 × 32×48×4 sprites, 480×480 indexed foreground, water phases | ≈ **740 KB** |
| **C** | 480×480 raw background, 3 × 16×24×4 sprites, occlusion mask, water phases | ≈ **530 KB** |
| **All three resident at once** | for A/B/C switching without reflashing | ≈ **1.4 MB — 8.4% of flash** |

**All three candidates can be in one build.** That matters: the owner compares
them by typing one command, with no reflash between, which removes any doubt
about the comparison being fair.

### SRAM — unchanged, and that is the point

| | Bytes |
|---|---|
| Framebuffer | 460,800 |
| Staging band | 11,520 |
| Everything else static | 15,724 |
| **Total static** | **488,044** (93.08%) |
| **Free** | **36,244** |
| Reserve | 16,384 |
| **Uncommitted** | **19,860** |

**Assets cost zero SRAM.** Read from flash in place, a region at a time, into
the staging band that already exists. No decompression buffer, no second
framebuffer, no asset cache — per §7 of the brief.

M1-A's own additions were 112 bytes: the `g_prev_mover` array grew from 3 to 10
entries for the benchmark.

### Flash read bandwidth

The number that could have been a problem, and is not:

| Scenario | Flash read rate |
|---|---|
| Steady state: 2% of the panel per update at 30 FPS, raw RGB565 | **276 KB/s** |
| Water-phase change: pond region recomposed | +1.2 MB/s momentarily |
| Worst realistic case: 25% of the panel per update at 30 FPS | **3.5 MB/s** |
| Pathological: full-frame recompose every frame at 30 FPS | 13.8 MB/s |

Against a W25Q128 in quad mode, which is comfortably above all but the last.
**And the scanout is unaffected either way**, because the DMA reads SRAM.

Two caveats, stated rather than assumed:

- **These are calculated, not measured.** The XIP cache behaviour under a
  strided read pattern — 480-pixel rows out of a 480×480 image — has not been
  measured on this board. A strided read has worse cache locality than a
  sequential one, and `visual bench` is where that will show up.
- **Composition is CPU work on the flash side.** A stall on an XIP miss costs
  update time, which is why the benchmark measures composition separately from
  the framebuffer write.

---

## 6. Ten-character benchmark — implemented

`visual bench`, then `visual bench status`.

### The workload

Ten characters, animated pond, chimney smoke. The mover table grew from 3 to 10
entries; **the first three are byte-identical to M0's**, so every M0 behaviour
and every existing test is unchanged — asserted by
`bench10.the_diagnostic_three_are_unchanged_by_the_benchmark_table`.

The seven benchmark-only characters were chosen to stress the renderer, not to
look like anything:

- **two pairs share a row**, so sprites genuinely overlap and the depth sort and
  sprite-over-sprite composition are exercised;
- **speeds vary by 6×**, so dirty rectangles vary in size frame to frame instead
  of all being identical;
- **two walk through the pond rows**, so characters and animated environment
  overlap;
- rows are spread so some regions merge and some stay apart.

`kMaxDirtyRegions` rose from 12 to 24: ten characters contribute 22 rectangles
before merging, and overflow is handled by *widening* a region — correct, but it
does more work, and a benchmark that silently did more work than a well-sized
list would is measuring the wrong thing. A test asserts the list never
overflows on this workload.

### What it reports

Every metric the brief lists: application update rate, mean/worst/last update
duration, composition time, framebuffer-write time (mean, worst, last),
vertical-blank wait, beam wait (total, mean, worst), whether the worst write
fits in blanking, merged region count, staging band count, dirty area in pixels
and as a share of the panel, DMA errors, stall recoveries, heap free and used,
and the core-0 stack high-water mark.

### What it is not

**Not a measurement of the production simulation.** Ten diagnostic sprites over
diagnostic scenery, with no simulation step, no weather, no lighting transitions
and no production artwork. The report says so in its own output, every time.

It is the engineering **floor** M1-C has to beat, not the ceiling it must reach.
The 10 FPS requirement, 20 FPS desired figure and 30 FPS provisional target all
still refer to the representative workload.

### Correctness first

Six new tests, because a benchmark has to be correct to be worth measuring:
ten-character equivalence against a full compose over 300 updates, atomicity
after every band copy, no dirty-list overflow across 30,000 ms of simulated
time, the overlap and speed-variation properties the workload claims, and the
M0 three being unmoved.

---

## 7. Candidate modes — built and validated

Three independently selectable modes, `cand a | b | c`, all in one firmware with
identical brightness, pixel clock and framing, no automatic cycling, and nothing
drawn over the artwork. Each is composed **once** through the staging band and
then held indefinitely; `fbhash` proves the framebuffer is not touched again.

| Delivered | Where |
|---|---|
| One band-fill function for all three formats | `engine/src/asset_image.cpp` — `draw_asset_region()` |
| Candidate table, render and reporting | `firmware/renderer/candidates.{h,cpp}` |
| Mode entry and selection | `firmware/diagnostics/visual.{h,cpp}`, `cand` in `console.cpp` |
| Build-time asset conversion | `firmware/CMakeLists.txt` loops the importer over `a b c` |
| Owner procedure, executed | `M1A_STATIC_COMPARISON.md` |
| Physical results | `M1A_PHYSICAL_VALIDATION.md` |

**One function, not three.** The original plan called for three band-fill
functions — indexed-and-scale, raw-strided, and a mix. Writing the first made it
obvious they were one function with different data: `draw_asset_region()` takes
format, palette and scale as fields of the image rather than as control flow.
That is why the three candidates differ only in the bytes they point at, and why
twenty host tests cover all three paths instead of each being separately
trusted.

### Owner's result

| | Result |
|---|---|
| A, B, C rendered and held | **Perfectly stable**, all three |
| Ten-character benchmark | **Smooth and stable** |
| Worst exposed framebuffer write | **668 µs**, inside the 986 µs blanking interval |
| Preliminary preference | **Candidate B** |
| Final selection | **PENDING** |

Full telemetry, and what it does and does not establish, in
`M1A_PHYSICAL_VALIDATION.md`. The achieved application rate was **truncated
from the owner's log and is unavailable**; it has not been reconstructed.

### Conversion fidelity

`tools/asset_import.py compare` checked the project's own conversion against the
art agent's RGB565 simulations: **230,400 of 230,400 pixels identical** for each
of the three. What the owner approved in the previews is byte-for-byte what is
in flash.

### Character designs approved, and the animation contract settled

**The owner approved all nine character designs on 2026-12-03** — CH01 Miller,
CH02 Traveler and CH03 Gardener, in candidates A, B and C. The earlier
refinement request for Candidate C's Traveler is **superseded** by that
approval. **Candidate B remains the owner's preferred direction; no final
selection has been made.**

`docs/art/M1A_CHARACTER_CONTRACT.md` settles the technical contract before
production sheets are commissioned. The headline numbers:

| | A | B | C |
|---|---|---|---|
| Authored frame | 16 × 24 | 32 × 48 | 16 × 24 |
| **Authored atlas** | **64 × 216** | **128 × 432** | **64 × 216** |
| Frames per character | **36** — 4 directions × (1 idle + 8 walk) | 36 | 36 |
| Flash per character | 13,888 B | **55,360 B** | 13,888 B |
| **SRAM** | **0** | **0** | **0** |

All nine atlases add **249,408 B**, taking flash from 6.57% to **8.06%**.

**Revised 2026-12-03 for Motion Study 04**, the owner's approved anatomical walk
reference: eight walk frames rather than four, so nine rows per direction. The
extra four poses cost **110,592 B — 0.66% of flash.** The contract and the
four-way architectural separation are **owner-approved**; the **Candidate B
right-facing Traveler is APPROVED**, and the complete four-direction atlas has
been delivered with **toward, left and away pending artistic approval**. A
focused physical pilot is planned in `M1A_TRAVELER_PILOT.md`, which also records
what the importer accepts **today** against what is only specified. Approved parameters,
their consistency check, the four-way distinction between simulation movement,
animation phase, world anchors and anatomical foot contacts, and the
distance-phasing evaluation: `docs/art/M1A_MOTION_STUDY_04.md`.

**Three things the evaluation found that were not assumed:**

| Finding | |
|---|---|
| **Neither existing draw function can render a frame from a 4-direction sheet** | `draw_indexed()` stacks frames in one column and is hard-coded to 2×, so it cannot draw candidate B at all. `draw_asset_region()` handles both scales and formats but has **no source-rect selection**. One new engine function, `draw_asset_frame()`, covers all three candidates |
| **`AssetImage` has no transparency concept** | It was written for opaque backgrounds. A sprite drawn through that path would paint its magenta key |
| **Horizontal mirroring is declarable but unimplemented** | A 3-direction mirrored manifest validates and builds today and would render wrongly. Recommendation: do not use it — all nine designs are approved at four directions |

**The contact shadow is feasible.** `dst = (dst >> 1) & 0x7BEF` halves each
RGB565 channel — verified exact for all 65,536 values — so a shadow *darkens the
ground* with no blending, no alpha parameter and no second source, at roughly
48 µs for ten characters. It composes inside the staging band before the
characters, so complete-region composition and atomicity are untouched. **The
flicker risk is not the darkening but the dirty rectangle:** a shadow outside the
mover's rect is drawn and never erased, leaving a trail. Shadow footprint ⊆
mover rect, asserted by a host test.

**Nothing is implemented.** The contract specifies; §7 of it lists the three
changes with signatures.

### What arrives with the owner's selection

1. Animation assets for **one** candidate, to `docs/art/M1A_ANIMATION_SPEC.md`.
2. Water and smoke overlay compositing, and sprite-sheet frame addressing.
3. The animated comparison, then the owner's final selection.
4. Re-run `visual bench` against real artwork — the first measurement of
   strided flash reads under repeated recomposition (risk R18).

**Do not produce animation for all three candidates.** Two thirds of it would be
discarded.

---

## 8. Dependencies and risks

### Blocking

| # | Dependency | On |
|---|---|---|
| 1 | **Three authored candidate asset sets** | Art agent. Everything in §7 waits on this |
| 2 | Animation region rectangles — water, smoke | Art agent, with the assets |
| 3 | Foot anchors on every character | Art agent; a wrong anchor is a visible depth bug |
| 4 | Owner's artistic selection | Owner, after the physical comparison |

### Risks

| # | Risk | Severity | Mitigation |
|---|---|---|---|
| 1 | **XIP cache behaviour under strided flash reads is unmeasured.** A 480-pixel-row stride has worse locality than a sequential read | Medium | `visual bench` measures composition separately; the first candidate implemented will show it immediately |
| 2 | **Raw RGB565 backgrounds give up cheap palette lighting** that M4 depends on | Medium | §4. Flagged to the owner *before* the choice, not after |
| 3 | Production memory headroom is ≈ 19.9 KB, and M1's projection is ≈ 16.4 KB | Medium | R20-series. Two levers identified: drop diagnostic-only allocations (≈ 2 KB), halve the staging band (5,760 B) |
| 4 | **Ten-character performance with real artwork is still unknown.** The benchmark uses diagnostic sprites | Medium | That is what the benchmark exists to re-run once assets land |
| 5 | Anti-aliased sprite edges produce magenta fringes | Low | The importer warns, with coordinates |
| 6 | Three candidate sets resident at once is ≈ 1.4 MB of flash | Low | 8.4% of 16 MB. Not a constraint |
| 7 | A candidate could be artistically preferred but technically worse | Medium | Measure all three and present both axes. **Artistic quality is the primary criterion among technically viable candidates** — the owner trades knowingly |
| 8 | The owner might not prefer any of the three | Low | A real outcome. The composition and the pipeline survive; only the artwork is re-authored |

### Carried from M0, unchanged

R1 (no non-touch schematic) · R10 (long-run stability beyond 30 min) · R19
(shimmer mechanism never instrumentally established) · R21 (RTC retention
deferred) · R22 (incremental vs clean build) · R23 (battery unspecified). None
is affected by M1-A.

---

## 9. What M1-A will not do

| | |
|---|---|
| Select the artistic direction | The owner's, after seeing all three |
| Generate or repaint artwork | The art agent's |
| Commit a permanent asset architecture | Waits for the comparison and the measurements |
| Begin M1-B, M1-C or M1-D | Out of scope |
| Modify the archived M0 firmware | `releases/v0.1.0-m0/` is immutable |
| Optimise performance | M1-A establishes a baseline; optimising is M1-C's problem |
