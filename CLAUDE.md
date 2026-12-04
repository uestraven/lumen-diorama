# CLAUDE.md — Project LUMEN

Instructions for any AI agent or engineer working in this repository. Read this
before changing anything.

---

## 1. What LUMEN is

LUMEN is a persistent, autonomous pixel-art diorama: a standalone desktop
ornament that displays a miniature living fantasy village called **Willowbrook**
on a 4-inch 480×480 IPS panel driven by a Waveshare RP2350-LCD-4 board.

**LUMEN is not a game the user plays. It is a world the user observes.**

That sentence is the design constraint behind most decisions in this project. It
implies:

- There is no input device and no menu. The owner's only interaction is to
  supply power. The one piece of information the firmware cannot work out for
  itself is the real-world date and time; a mechanism for supplying it is
  *available beside* the diorama and is never presented *in* it. See
  `docs/architecture/POWER_AND_TIME.md`.
- Nothing may ever require attention. No crash screens, no "press any key", no
  state that needs clearing.
- Latency does not matter; **stability over weeks does**. A frame that arrives
  5 ms late is invisible. A reset after nine days is a product failure.
- Visual quality is judged by whether the scene is pleasant to glance at, not by
  frame rate. 20 FPS of calm village life beats 60 FPS of anything.

The eventual product features original SNES-inspired pixel art, ten autonomous
inhabitants with occupations and daily routines, real-world-synchronised day and
night, simulated weather and seasons, travellers, wildlife, celebrations and
rare events, world state persisted across power cycles, fully offline operation,
continuous USB-C power, and a custom 3D-printed enclosure.

## 2. Hardware, and what must not be assumed about it

Target: **Waveshare RP2350-LCD-4, the non-touch variant.**

| Component | Specification | Verified? |
|---|---|---|
| MCU | RP2350B, QFN-80, 48 GPIO, 8 ADC | Yes, datasheet + schematic |
| Cores | 2 × Cortex-M33 **or** 2 × Hazard3 RISC-V, 150 MHz max | Yes, datasheet |
| SRAM | 520 KiB (512 KiB striped + 2 × 4 KiB) | Yes, datasheet |
| Flash | 16 MB W25Q128JVSIQ, external QSPI | Yes, schematic |
| Display | 4" IPS, 480×480, ST7701S, 16-bit parallel RGB | Yes, schematic + vendor driver |
| RTC | PCF85063A on I2C1 @ 0x51 | Yes, schematic |
| IMU | QMI8658 on I2C1 | Yes, schematic |
| Storage | microSD, 4-bit SDIO (SPI-mode aliases present) | Yes, schematic |
| **microSD card** | **32 GB, installed** | Owner confirmation 2026-12-03. Present and idle during the stable M1-A tests; **never read by firmware** |
| PSRAM | Footprint U11 on QSPI_SS2 (GPIO47), **population unknown** | Footprint yes, fitted no |

**Do not assume the owner has:** an RTC backup cell, a main battery, an external
PSRAM chip, a debug probe, or any additional electronics. The project targets
the unmodified board on USB power.

**A 32 GB microSD card is installed** (owner, 2026-12-03), but **the device must
remain fully functional without one** — with no card, an unreadable card or a
card that fails mid-read, and silently in every case. Onboard flash always holds
a complete, self-sufficient Willowbrook; the card supplies variants of things
that already exist in flash, never the only copy of anything.

**The card is storage, not working memory.** Unlike XIP flash it is not
memory-mapped, so an SD-resident asset must be copied into SRAM before it can be
composed, while a flash-resident asset costs **zero** SRAM. The card adds
unlimited capacity and no working memory at all.

**Never format the installed card or modify its contents** without explicit
owner authorisation. See `docs/architecture/STORAGE_ARCHITECTURE.md` and
`docs/milestones/M1B_STORAGE_FEASIBILITY.md`.

See `docs/hardware/HARDWARE_REFERENCE.md` for the full audit, including the
complete GPIO map and the list of things that remain unverified.

## 3. Engineering constraints

These are not preferences. Violating one is a change to the project, not an
implementation detail, and needs the owner's agreement.

1. **C/C++ with the Raspberry Pi Pico SDK**, unless evidence establishes a
   compelling reason to change.
2. **Prefer Cortex-M33** for the initial implementation. (`PICO_PLATFORM` is
   `rp2350-arm-s`. The Hazard3 RISC-V cores are not used.)
3. **Do not overclock.** 150 MHz is the rated maximum and the ceiling. Note that
   Waveshare's own examples run at 240 MHz; we do not. See
   `docs/architecture/DISPLAY_ARCHITECTURE.md` §7 for why that is safe.
4. **Do not require external PSRAM.**
5. **Do not require additional electronics.** An RTC backup cell on `BAT1` is
   permitted as an optional accuracy upgrade and must never be required.
6. **Do not modify charging circuitry or battery configuration.** M7 evaluates
   battery operation; evaluating, measuring and connecting a cell to the
   existing connector are compatible with this, modifying the circuit is not and
   needs the owner to relax this constraint explicitly.
7. **Do not assume access to the physical board.** Nothing may be reported as
   working on hardware without physical evidence.
8. **Do not fabricate hardware measurements or validation results.** See §6.
9. **Do not modify unrelated repositories.**
10. **Do not push commits to a remote without explicit authorisation.**
11. **Do not proceed to M1** without human approval and successful mandatory
    physical validation.

## 4. Milestone boundaries

| Milestone | Scope |
|---|---|
| **M0** | Dev environment, hardware investigation, diagnostic firmware, host tests, physical validation package. **COMPLETE — Gate B passed 2026-12-03. `docs/milestones/M0_FINAL_REPORT.md`.** |
| M1 | Rendering engine and first Willowbrook scene. **Current milestone.** M1-A **twelve environmental animations implemented** — nine physically accepted (`docs/milestones/M1A_E04_ACCEPTANCE.md`), **E05 PARTIALLY accepted: willow and flowers approved, canopy rejected as too subtle, canopy function and the soak UNCONFIRMED** (`docs/milestones/M1A_E05_PARTIAL_ACCEPTANCE.md`); **the FOURTEEN-ELEMENT FIXED ENVIRONMENT IS ARTISTICALLY ACCEPTED on hardware** (`docs/milestones/M1A_ENVIRONMENT_ACCEPTANCE.md`), fixed-scenery production **concluded**, **quantitative requirements OUTSTANDING**; **CH02 TRAVELER: all 36 frames ARTISTICALLY APPROVED and LOCKED, pilot IMPLEMENTED and host-validated, NOT validated on hardware** (`docs/art/M1A_CH02_ARTWORK_PROVENANCE.md`, `M1A_CH02_PILOT.md`, handoff `docs/milestones/M1A_CH02_PHYSICAL_VALIDATION.md`); **CH02-P2 character depth perspective IMPLEMENTED, host-validated, OFF BY DEFAULT, NOT validated on hardware** (`docs/art/M1A_CH02_PERSPECTIVE.md`, handoff `docs/milestones/M1A_CH02_PERSPECTIVE_VALIDATION.md`); E06-B butterflies **PAUSED by owner decision 2026-12-04, preserved, motion studies PENDING ARTISTIC APPROVAL** (`docs/art/M1A_E06B_PAUSE.md`); **E06-B.1 shared moving-object rendering IMPLEMENTED and host-validated pixel-exact, NOT validated on hardware - its validation is NOT superseded by the change in artistic priority** (`docs/milestones/M1A_E06B1_INTEGRATION.md`, handoff `M1A_E06B1_PHYSICAL_VALIDATION.md`); **E06-C birds PREPARED, NOT AUTHORISED; archive NOT DELIVERED** (`docs/art/M1A_E06C_CONTRACT.md`, `M1A_E06C_HANDOFF_PACKAGE.md`); static comparison validated on hardware (`docs/milestones/M1A_PHYSICAL_VALIDATION.md`), **artistic selection pending**, animation formats confirmed (`docs/art/M1A_ANIMATION_SPEC.md`); then M1-B asset architecture, M1-C production renderer, M1-D artistic proof of concept. |
| M2 | Village construction and environment art. |
| M3 | Inhabitant simulation: occupations, routines, needs. |
| M4 | Time, weather, seasons, events. |
| M5 | Persistence and long-run stability. |
| M6 | Enclosure design and fabrication. |
| M7 | Battery-operation evaluation and the production configuration mechanism. `docs/architecture/POWER_AND_TIME.md`. |

**M0 is closed. M1-A stops after the CH02-P2 perspective physical validation
handoff. THREE handoffs are now open and none supersedes another: the E06-B.1
shared moving-object validation, the CH02 Traveler pilot built on it, and the
CH02-P2 perspective built on that. The E06-C bird archive remains undelivered.**
Do not begin M1-B, M1-C or M1-D, and do not make the artistic selection — that
is the owner's.

**Art and engineering are separate responsibilities**, by owner decision:

| Agent | Responsible for |
|---|---|
| **Coding agent** | Engineering, asset integration, rendering, validation, performance |
| **Art agent** | Artistic exploration and graphical asset creation |

**All production art requires the owner's approval.** The diagnostic artwork in
`engine/src/still_scene.cpp` and `diag_assets.h` is **not** production artwork —
it exists to make instability visible — and must not be presented as a
candidate.

## 5. Repository layout

```
lumen-diorama/
├── engine/        Platform-independent logic. NO SDK headers. Host-testable.
├── firmware/      RP2350-specific code. Depends on engine, not vice versa.
│   ├── hal/         board pins, display timing, PIO/DMA scanout, ST7701,
│   │                RTC, I2C, backlight, system instrumentation
│   ├── renderer/    the framebuffer
│   ├── diagnostics/ test sequencer, benchmark, serial console
│   ├── storage/     microSD
│   └── boards/      Pico SDK board header
├── tests/         Host-native tests, run on every change.
├── simulator/     Future: desktop preview of the engine.
├── assets/        Future: Willowbrook artwork and the asset pipeline.
├── tools/         Future: asset conversion.
├── enclosure/     Future: 3D-printable enclosure.
├── third_party/   Vendored dependencies and their licences.
├── scripts/       Setup, build, test, package, verification.
└── docs/          architecture/, hardware/, milestones/
```

### The two-tier source rule

**`engine/` must not include a single Pico SDK header.** This is load-bearing,
not stylistic. It is what lets 371 host tests exercise the same code that runs
on the board: colour conversion, coordinate transforms, integer scaling,
clipping, sprite transparency, animation indexing, calendar arithmetic, RTC
register packing, command parsing, benchmark statistics and the storage safety
policy are all tested on the host because none of them know what an RP2350 is.

When adding functionality, ask first: *can this be pure logic?* If yes, it goes
in `engine/` with tests. Only the parts that genuinely must touch hardware
belong in `firmware/`.

## 6. Testing requirements

### What the host tests establish
- Arithmetic and logic correctness, exhaustively where feasible.
- Memory safety, via AddressSanitizer and UndefinedBehaviorSanitizer.
- Bounds and clipping behaviour, probed with deliberately out-of-range inputs.

### What they cannot establish — ever
- That the PIO timing drives this panel.
- That 150 MHz is sufficient.
- The real frame rate, refresh rate, or render time.
- That the RTC, SD socket or backlight work.
- That the board runs for 30 minutes without resetting.

**Host-native tests, compilation and static analysis are not substitutes for
physical hardware validation.** Any claim about hardware behaviour must cite
physical evidence from `docs/milestones/M0_PHYSICAL_VALIDATION.md`.

### Rules for reporting measurements
- Never invent a number. If a metric cannot be measured, report it as
  **unavailable** and say why.
- Percentiles from the benchmark histogram are bucket **upper bounds**; they
  never understate. Say so when quoting them.
- Distinguish **LCD refresh rate** (counted in the scanout DMA interrupt) from
  **application render rate** (counted in the render loop). They are different
  numbers and conflating them hides the architecture's main property.
- A target is not a result. `20 FPS` in a table is a target until a physical
  test produces a figure.

### Before every commit
```bash
scripts/verify_deps.sh      # dependencies present and pinned
scripts/run_tests.sh --asan # host tests, including sanitizers
scripts/build_firmware.sh   # firmware compiles, warnings are errors
scripts/check_memory.py     # SRAM budget still has its safety margin
scripts/check_hygiene.sh    # no absolute paths, secrets or build output
scripts/check_tools.sh      # host-side asset pipeline self-test
```

## 7. Human approval gates

Progress stops and waits for the owner at each of these:

| Gate | Requirement |
|---|---|
| **M0 Gate A** | Software ready for physical validation: hardware investigated, toolchain established, firmware compiles, host tests pass, memory analysed, UF2 packaged, validation instructions written. |
| **M0 Gate B** | Physical validation complete: all mandatory tests pass on real hardware, ≥10 FPS achieved, memory measurements support the architecture, display stable, RTC works, USB diagnostics work, runs without a microSD card, 30-minute soak passes, rendering architecture formally approved, owner approves progression. |
| M1 start | Gate B passed **and** the owner says so. |

Passing Gate A does **not** mean M0 is complete.

If the board cannot meet the performance or memory requirements, document the
failure and propose a corrective sub-milestone. **Do not silently reduce product
requirements to manufacture a passing result.**

## 8. Decision records

Every material architectural decision is recorded with its rationale and the
alternatives rejected. The existing ones:

| Decision | Where |
|---|---|
| Localized dirty-region updates instead of full-frame redraw | `docs/milestones/M0F_VISUAL_INVESTIGATION.md` §3 |
| Dirty regions composed COMPLETE, never background-then-sprites | `docs/milestones/M0F_BLINK_INVESTIGATION.md` §4 |
| An 11,520-byte staging band, so a region update is atomic | `firmware/renderer/staging.h` |
| Overlapping dirty rectangles merged transitively | `engine/include/lumen/dirty.h` |
| `Surface` carries an origin, so staging addresses scene coordinates | `engine/include/lumen/raster.h` |
| Pad drive/slew and DMA priority exposed, not changed, at boot | `firmware/hal/signal_tuning.h` |
| No panel register is written for the shimmer investigation | `docs/milestones/M0F_SHIMMER_INVESTIGATION.md` §4 |
| **The M0 architecture baseline is LOCKED** | `docs/milestones/M0_FINAL_REPORT.md` §13 |
| **Assets are flash-resident and read in place; they cost zero SRAM** | `docs/art/M1A_ASSET_SPEC.md` §9 |
| **No permanent asset architecture until the candidate comparison justifies one** | `docs/milestones/M1A_PLAN.md` §4 |
| **One `draw_asset_region()` for all candidate formats, not three band-fill functions** | `engine/include/lumen/asset_image.h` |
| **Four character movement directions, directions-across/frames-down sheets; eight rejected** | `docs/art/M1A_ANIMATION_SPEC.md` §2-3 |
| **36 frames per character: 4 directions x (1 dedicated idle row + 8 walk rows)** | `docs/art/M1A_CHARACTER_CONTRACT.md` §3, `M1A_MOTION_STUDY_04.md` |
| **Contact-adjusted gait adjusts animation PHASE, never world POSITION** - nonuniform position steps would make characters surge and hesitate eight times a cycle | `M1A_MOTION_STUDY_04.md` §4 |
| **Distance phasing REDUCES foot skating and bounds slip to one phase interval; it does not eliminate it** | `M1A_MOTION_STUDY_04.md` §4a |
| **Repeated raster poses are permitted and reported, never treated as defects** | `M1A_MOTION_STUDY_04.md` §6 |
| **Left- and right-facing character artwork is independently authored; mirroring is excluded** | `M1A_MOTION_STUDY_04.md` §6a |
| **The anchor is the GROUND PLANE, not the lowest drawn row.** No frame may draw below it; lifted feet above it are correct anatomy | `M1A_CHARACTER_CONTRACT.md` §4, risk R36 |
| **Placement, depth sorting and shadow placement all read the fixed anchor; the raster bounding box is used for nothing** | `M1A_CHARACTER_CONTRACT.md` §4 |
| **The simulation moves in GROUND space; the renderer projects to screen. Phase accumulates ground distance** | `M1A_MOTION_STUDY_04.md` §4b |
| **Direction hysteresis compares GROUND deltas, never screen deltas** | `M1A_MOTION_STUDY_04.md` §4b, risk R37 |
| **Calm comes from destinations, pauses, activities and resting - not from slow walking** | `M1A_MOTION_STUDY_04.md` §2 |
| **The world anchor is fixed in every frame; anatomical foot-contact positions move** - contacts feed the phase table and are never used for positioning | `M1A_MOTION_STUDY_04.md` §3 |
| **One sheet per character, so one palette per character** - two sheets means a shade shift when the character stops | `M1A_CHARACTER_CONTRACT.md` §5 |
| **Contact shadows darken the ground with `(c >> 1) & 0x7BEF`** - no blending, no alpha, no second source; footprint must stay inside the mover's dirty rect | `M1A_CHARACTER_CONTRACT.md` §8 |
| **One `draw_asset_frame()` for all three candidates, in the engine** - not three per-candidate blitters | `M1A_CHARACTER_CONTRACT.md` §7 |
| **No dynamic perspective scaling** | Owner decision, `M1A_CHARACTER_CONTRACT.md` §8 |
| **Environmental animation is reprioritised ahead of further character animation production** - the environment must feel alive without inhabitants | `docs/art/M1A_ENVIRONMENT_CONTRACT.md` |
| **Water animates as a MASKED overlay, never an opaque rectangle** - 56.5% of the declared water rects is stationary scenery, measured | `M1A_ENVIRONMENT_CONTRACT.md` §4a |
| **The waterwheel ships as opaque complete tiles, not a clean plate plus masked frames** - there is no background behind the wheel to restore | `M1A_ENVIRONMENT_CONTRACT.md` §4b |
| **The wheel tile is RGB565, not indexed** - the crop has 2,369 distinct RGB565 colours against a 256 ceiling, so pixel-identity and indexing are mutually exclusive | `M1A_ENVIRONMENT_CONTRACT.md` §4b, risk R41 |
| **Validators compare each frame against the BACKGROUND inside a permitted-change mask, not phases against each other** - a region wrong the same way in every frame defeats a phase diff | `M1A_ENVIRONMENT_CONTRACT.md` §4b |
| **The wheel and the water striking it are ONE element** - the declared waterfall lies 82% inside the wheel tile and their motion is not independent | `M1A_ENVIRONMENT_CONTRACT.md` §4c |
| **One environmental element is commissioned at a time; the waterwheel is first** | `M1A_ENVIRONMENT_CONTRACT.md` §13 |
| **Animation phase is DERIVED from elapsed time, never accumulated** - an accumulated remainder drifts systematically, and a phase counted in updates runs at the render rate | `engine/include/lumen/anim_phase.h` |
| **A dirty region is marked only when the animation frame actually changes** - at 30 FPS a 150 ms phase changes one update in 4.5 | `firmware/renderer/waterwheel.cpp` |
| **Disabling an animation RESTORES the background** - frame 0 is a rotation phase, not the still scene | `firmware/renderer/waterwheel.cpp` |
| **One `draw_asset_frame()` serves both vertical overlay atlases and directions-across character sheets** | `engine/include/lumen/asset_image.h` |
| **The importer rejects unknown manifest keys** | `tools/asset_import.py`, risk R35 closed |
| **All sixteen E01 waterwheel frames are LOCKED byte-identically**, and the E02 package's copy was verified identical to ours | `docs/art/M1A_E02_CONTRACT.md` §1 |
| **All 28 environmental rectangle pairs are disjoint, asserted at compile time** - eight elements is where a hand-checked list stops being reviewable | `firmware/renderer/environment.cpp` |
| **Disjointness resolves pixel OWNERSHIP only; it does not bound per-update cost** | `M1A_E03_PHYSICAL_VALIDATION.md` §3 |
| **EVERY approved phase duration divides 2,400 ms**, so all eight elements redraw together about every 2.4 s - 12.32% of the panel, regularly rather than rarely. Measured, not inferred. **The owner looked for the artefact and did not see it**, so the alignment is real and its consequence is not visible | `M1A_E03_PHYSICAL_VALIDATION.md` §3, `M1A_E03_ACCEPTANCE.md` |
| **Choose a new element's period so it does NOT divide 2,400 ms** - it is free and it stretches the whole scene's combined pattern. 220 ms adds a factor of 11: 4.8 s becomes 52.8 s | `docs/art/M1A_E04_CONTRACT.md` §6 |
| **When the background behind an animation is static, dissipation is PAINTED and no alpha blending is needed** - the artist pre-composites against a background that will never change | `M1A_E04_CONTRACT.md` §4 |
| **Binary-alpha artwork is composited OFFLINE into opaque RGB565** - background pixel where alpha is 0, source where 255. A selection, not a blend, so it is exact by construction and provable per-pixel | `firmware/renderer/environment.h`, `tests/test_asset_image.cpp` |
| **Smoke PLAYBACK is separate from smoke ACTIVATION POLICY.** The seam is `env_smoke_set_active()`; M4 replaces a caller, never the renderer | `docs/architecture/M4_SMOKE_ACTIVATION.md` |
| **Nothing in the smoke path may consult the RTC** - smoke stopping because the clock is unset would be a visible symptom of a missing battery, which POWER_AND_TIME forbids | `M4_SMOKE_ACTIVATION.md` §2 |
| **Do not change approved timings merely to extend a mathematical repetition period** | Owner decision, `M1A_E04_PHYSICAL_VALIDATION.md` §3 |
| **A MASKED OVERLAY CANNOT MOVE A LEAF** - the approved background, behind a frond, *contains the frond*. There is no "behind the foliage" layer anywhere in the project, so a restore writes the frond back. Masked overlays can make vegetation shimmer; only an opaque tile can make it move | `docs/art/M1A_E05_CONTRACT.md` §4a |
| **A pixel that moving foliage vacates is AUTHORED, not derived** - the art agent paints what is behind each frond, inside the permitted-change mask, and once approved that *is* the scene behind that foliage | `M1A_E05_CONTRACT.md` §4b |
| **A vegetation element's frame 0 must be byte-identical to the approved background crop, over the WHOLE rectangle** - rest *is* the approved art, disabling is trivially exact, and the sway cannot leave a residue | `M1A_E05_CONTRACT.md` §4c |
| **"Resting vegetation" built from duplicate atlas frames does not rest** - the dirty test compares the phase INDEX, so identical successive frames still redraw the whole rectangle. Rest becomes the most expensive state in the scene pretending to be the cheapest | `M1A_E05_CONTRACT.md` §6b |
| **Quiet intervals need a phase-to-frame SEQUENCE, not duplicate frames** - one array index in the engine; rest costs zero redraws, repetition costs zero flash, and it is neither deformation nor procedural geometry | `M1A_E05_CONTRACT.md` §6c |
| **Vegetation already inside a locked rectangle is unavailable** - 444 foliage px sit inside the nine accepted rectangles and every one is already proven stationary. Disjointness forbids claiming them, and two elements writing one pixel on two clocks flickers at the beat frequency | `M1A_E05_CONTRACT.md` §3a |
| **A wind state SELECTS between authored sequences; it never scales, shears or deforms a frame at run time** | `docs/architecture/M4_WIND_STATE.md` |
| **A LARGER `phase_offset_ms` LEADS, not trails** - it is added before the modulo, so the element sits further along its cycle. That is what makes the E06-A gust travel A3 -> A1 -> A2, outward from the trunk | `engine/src/anim_phase.cpp`, `M1A_E06A_INTEGRATION.md` §3 |
| **Offset spacing is not departure spacing.** E06-A's offsets are exactly 500 ms apart but the visible departures are 700 then 300 ms, because A1's sequence carries one more leading rest step. Report the order as approved and the spacing as the artwork's | `M1A_E06A_INTEGRATION.md` §3 |
| **Coordinated motion across elements is STRUCTURAL, not maintained** - phases derive from absolute elapsed time plus a fixed offset, so no operation stores a start instant that could drift. Pause, resume, hold, reconfigure and reset cannot break it | `firmware/renderer/environment.h`, `env_breeze_coordinated()` |
| **A superseded element is REMOVED from the firmware, not disabled**, when its rectangle is contained by its replacement - and a `constexpr` scan asserts nothing sits at the retired rectangle | `firmware/renderer/environment.cpp`, `retired_canopy_absent()` |
| **"Changed pixels beyond the resting leaf extent" is the WRONG silhouette metric** - a leaf arriving in sky is the intended behaviour. Measure each frame's own foliage extent against the resting frame's | `M1A_E06A_INTEGRATION.md` §2 |
| **Three framebuffer-write durations, not one**: worst single BAND (the only one comparable to its window), worst single REGION, and the per-update SUM. And the worst beam wait is per-BAND, separate from the worst per-UPDATE total - the 1,874 us figure was the latter | `firmware/renderer/staging.h`, risk R46 closed |
| **`env brief` is the capturable report; `env status` is the readable one** - ~25 lines against ~150, and a terminating `END` marker so truncation is detectable rather than silent | `firmware/diagnostics/console.cpp`, risk R47 |
| **FORCED draws are not NATURAL phase changes.** `env on` forces every element and produces the identical dirty-area figure a natural alignment would; `max_natural_dirty_px` is the figure the performance analysis wants | `engine/include/lumen/anim_phase.h` `Advance`, `EnvStats` |
| **LOGICAL PHASE, PHASE DURATION, RUNTIME FRAME, RESTING HOLD and DISPLAYED FRAME are five different things.** They collapse into one number only because water and smoke never rest and every frame is distinct | `engine/include/lumen/anim_phase.h` |
| **The dirty test compares the DISPLAYED FRAME, not the logical phase** - so a phase transition resolving to the frame already shown writes nothing, and resting costs zero | `anim_phase.h`, `PhaseTracker::advance()` |
| **A resting hold is a DURATION, not a frame count** - the canopy's 3,100 ms at a 220 ms phase is 14.09 phases, and a uniform-period atlas cannot express it without rounding an approved timing | `anim_phase.h`, `M1A_E05_INTEGRATION.md` §3 |
| **The frame-dedup sequence is DERIVED from the pixels, in RGB565, first-occurrence order** - never hand-written, so it cannot disagree with the artwork and two builds give the same table and checksum | `tools/asset_import.py` `dedup_rgb565_frames()` |
| **`frames` in a built record means FRAMES IN THE BLOB; `source_frames` is what the artwork was authored as** - conflating them makes the renderer read past the payload | `tools/asset_import.py` `build()` |
| **A sequenced element must END its cycle on runtime frame 0** - that is what lets the hold be "keep showing the last step" with no extra state | `firmware/renderer/environment.cpp`, `sequences_end_at_rest()` |
| **Skips count DISPLAYED POSES, not logical phases, and the first advance after enable/resume/hold charges none** - an element switched on mid-cycle had been inflating the one telemetry figure the gate requires to be zero | `anim_phase.h`, fixed in v0.2.5 |
| **Vegetation movement intensity is judged PER ELEMENT, not globally** - the owner approved the willow and the flowers and rejected the canopy. A global increase is explicitly not wanted | `docs/milestones/M1A_E05_PARTIAL_ACCEPTANCE.md` §3 |
| **FOOTPRINT, not displacement, is what makes vegetation read** - the canopy's 1.95 px over 195 px failed; the flowers' 2.05 px over 404 px passed. 0.1 px of travel is not the difference; a factor of two in moving area is. **The panel bracketed the threshold: 195 fails, 404 passes. Target >= 600 moving px** | `M1A_E05_PARTIAL_ACCEPTANCE.md` §3, `M1A_E06A_CANOPY_REFINEMENT.md` §1 |
| **SYNCHRONISATION IS PAID PER BAND, NOT PER REGION.** `commit_physical_region()` writes 12 rows at a time and each band may wait for the beam - measured, 2.50% of 162,556 band commits blocked, worst 1,874 us. So **px/band is the cost metric**, and **shape beats size**: one region split into three side-by-side columns costs 3x the bands for the same pixels, because every column spans the same rows. Vertical stacking costs 1.4x. **Never split a cluster horizontally** | `M1A_E06A_CANOPY_REFINEMENT.md` §6 |
| **ENVIRONMENT MODE IS NOT FRAME-PACED** - `visual_tick()`'s `kEnvironment` branch returns before the `g_requested_fps` deadline check, so the loop runs free and `env_tick()` does nothing on most iterations. The 33,333 us budget is a production target, **not a limit that mode enforces**, and the rate worth quoting is **`drawn / elapsed`**, never `ticks / elapsed` | `firmware/diagnostics/visual.cpp`, `INSTRUMENTATION_PROPOSAL.md` §4 |
| **Most "missing" telemetry was never missing - it was TRUNCATED.** `env status` is ~135 lines and the three report commands ~210; a burst into a bounded scrollback loses the middle. The fix is a compact `env brief` with a terminating `END` marker, so truncation becomes detectable rather than silent | `INSTRUMENTATION_PROPOSAL.md` §1-2 |
| **The 11-day combined pattern is an ACCIDENT of one cycle length, not a design property** - it exists only because the canopy's 6,180 ms carries a factor of 103. The other eleven elements repeat at 2.57 hours. Do not report its loss as a regression | `M1A_E06A_CANOPY_REFINEMENT.md` §5b |
| **RESTORING A MOVING SPRITE'S OLD POSITION MUST REPRODUCE THE CURRENT ENVIRONMENTAL FRAME**, not the static background. `compose_band()` takes one atlas and one frame index, so for an arbitrary region it draws the background only - leaving frozen, out-of-phase artwork trailing the sprite for up to a full cycle. **This is SEPARATE from the double-write problem: a single correctly-ordered committer would still restore the wrong pixels** | `docs/architecture/MOVING_OBJECTS.md` §1a |
| **OPEN SKY IS DEFINED BY CONNECTIVITY TO THE TOP EDGE, NEVER BY COLOUR** - in this artwork the river is LIGHTER AND BLUER than the sky (tailrace `(170,213,250)` against sky `(113,180,252)`), so a colour test called 40.9% of the tailrace "sky" and would have authorised a bird to fly along the river. 13,352 sky-coloured pixels are rejected by the flood fill | `tools/e06c_survey.py`, `M1A_E06C_CONTRACT.md` §0 |
| **A SINGLE HORIZON PER COLUMN IS THE WRONG MODEL for this background** - 276 of 480 columns have foliage at row 0 yet plenty of sky below, reached sideways, and 61 columns contain more than one separate sky run. Use per-column SPANS | `tools/e06c_survey.py` `column_spans()` |
| **A BIRD CANNOT CROSS THIS PANEL.** Open sky is 8.55% and none of it is below row 149; there is NO left-edge opening at any sprite height and NO full-width crossing altitude at any height 8-24 px. Entry and exit are the top edge x 276-479 or the right edge rows 0-55 | `M1A_E06C_CONTRACT.md` §0 |
| **Corridor length trades against altitude freedom** - at h=12, x 246-479 gives 234 px of travel and only 3 altitudes; x 276-479 gives 204 px and 20. The artwork's own top-edge opening starts at 276, which is where the corridor belongs | `M1A_E06C_CONTRACT.md` §2 |
| **BAND ALIGNMENT IS A 2x COST LEVER for a moving sprite** - a 12-row sprite inside one 12-row band costs one band commit, straddling costs two. Only y=12 and y=24 of C1's twenty altitudes are aligned | `M1A_E06C_CONTRACT.md` §2 |
| **THE OBJECT POOL BINDS BEFORE THE DIRTY LIST** - five birds, ten inhabitants and two butterflies is 17 objects against 16 slots while using 48 of 64 regions. The answer is a SPAWN PRIORITY, not a bigger array | `M1A_E06C_CONTRACT.md` §8 |
| **THE >=600 MOVING-PIXEL TARGET DOES NOT TRANSFER FROM SWAY TO TRANSLATION** - it was derived for vegetation that moves in place. A ~90-px bird that travels 204 px is expected to read by a different mechanism, and that is an ASSUMPTION listed first in the acceptance criteria, not a conclusion | `M1A_E06C_CONTRACT.md` §3 |
| **A diagram whose answer is guaranteed is not evidence** - the first occlusion diagram shaded "corridor pixels overlapping scenery" and found zero, which is a tautology because a corridor is DEFINED as all-sky. Replaced with the altitude-clearance profile, which has a contingent answer | `assets/e06c_prep/README.md` |
| **AN ART HANDOFF ARCHIVE IS A BUILD PRODUCT AND NEEDS A COMMITTED, DETERMINISTIC BUILDER** - `dist/` is wiped by `package_release.sh`, and the E06-B zip was destroyed because it had none. Fixed timestamps and sorted entries make the published checksum identify the SOURCE, not the build run; a copy also lives outside the repository | `tools/build_e06c_handoff.py` |
| **THE COTTAGE DOOR IS THE PERSPECTIVE CALIBRATION POINT** - 54 px tall for a ~1.9 m door is **28.4 px/m**, and the character's own scale (48 px at 1.7 m, derived two milestones earlier) is **28.2 px/m**. They agree within **1%**, so a character at the door is drawn at its authored size and `unity_y = 243` is MEASURED | `engine/include/lumen/perspective.h`, `M1A_CH02_PERSPECTIVE.md` §1 |
| **THE PERSPECTIVE ANCHOR IS MEASURED; THE GRADIENT IS NOT** - three attempts at a second human-scale reference failed: door detection finds only 5-6 px specks, the river's apparent width is dominated by its meander (and runs the WRONG WAY, 0.70 far-to-near), and the garden fence only agrees if you assume its height. The background's perspective is WEAK, which is why the owner's modest +-12.5% is right and a larger range would fight the artwork | `M1A_CH02_PERSPECTIVE.md` §2 |
| **THE DEPTH CURVE IS HINGED AT THE MEASURED POINT, NOT A SINGLE LINE** - y=243 is 50 rows into a 243-row span, so one straight line from 42 to 54 px would draw the character 44 px tall at the door: the ONE measured figure would be the one the curve missed | `Perspective::ideal_height()` |
| **QUANTISE TO WHOLE DESTINATION PIXELS FIRST, not to a scale factor** - the panel can only show whole rows, so quantising first makes the quantisation the thing that is controlled, hysteresed and tested rather than a rounding step hidden at the end | `engine/include/lumen/perspective.h` |
| **ONE-PIXEL HEIGHT INCREMENTS BEAT DISCRETE TIERS ON EVERY AXIS AND COST NOTHING** - 13 sizes 20 ground rows apart against 5 sizes 60 rows and 3 px apart. With runtime sampling the size is a parameter, not an asset | `M1A_CH02_PERSPECTIVE.md` §4 |
| **RUNTIME SAMPLING, NOT PRE-SCALED VARIANTS - decided by the ten-inhabitant projection**: 3.3% of flash against **43.1%**. Pre-scaling is affordable for one character and fails at the population the project is heading for. It also keeps exactly one copy of the approved atlas, so "do not modify the source artwork" holds by construction | `draw_asset_frame_scaled()`, §5 |
| **SCALE AROUND THE PIVOT WITH ONE ROUNDING CONVENTION** shared by the bounds and the draw - two different roundings make the character bob or drift as it resizes, which is "unintended movement caused by scaling alone" | `perspective.h`, `MovingObjectPool::recompute_bounds()` |
| **THE PERSPECTIVE SCALE IS APPLIED ONCE, TO TWO THINGS AT THE SAME TIME** - the screen velocity AND the stride the gait is measured against. They cancel in the cadence, so a distant character slows on screen and keeps its step rate. Scaling only the velocity makes it mince; only the stride makes it glide | `CharacterWalk::set_perspective_scale()` |
| **AT EXACTLY 1.0 THE UNSCALED CODE PATHS ARE TAKEN VERBATIM** - so perspective disabled is BIT-IDENTICAL to before it existed, asserted by comparing position, distance, phase, advances, skips, turns and facing over a four-segment route | `character_walk.cpp`, `set_dest_size(0,0)` |
| **PERSPECTIVE SCALE NEVER ENTERS DEPTH SORTING** - a larger sprite is not a nearer one; the anchor's depth decides. Swapping two characters' sizes must not reorder them | `tests/test_scene_compositor.cpp` |
| **A PARTIALLY OFF-ATLAS SOURCE IS REFUSED BY THE SCALED BLIT, NOT GUESSED** - the unscaled path can draw the overlap because the mapping is 1:1; scaled, "which part of the destination does the missing source occupy" has no honest answer | `draw_asset_frame_scaled()` |
| **A FAR-TO-NEAR ROUTE CANNOT AVOID THE BRIDGE'S ANIMATED RECTANGLE** - the bridge is the only river crossing, and a rule that treats all dark structure as unwalkable cannot cross at all, because the stone deck IS dark structure | `M1A_CH02_PERSPECTIVE.md` §13 |
| **A VERIFIED ROUTE IS SEARCH-DERIVED, NOT HAND-DRAWN** - breadth-first over anchors clean at all three extreme sizes, then line-of-sight simplified until no waypoint can be removed. All 16 of Route C's waypoints are load-bearing | `firmware/diagnostics/traveler.cpp` |
| **THE COMPOSITOR MUST SELECT AN ATLAS COLUMN AS WELL AS A ROW** - it drew `Rect{0, frame*fh, ...}`, column zero always, so a DIRECTIONS-ACROSS sheet rendered every character facing down. One field, `MovingObject::col`, closes the standing "a four-direction sheet cannot be drawn by either" warning | `engine/src/scene_compositor.cpp`, `MovingObjectPool::set_cell()` |
| **THE WALKING PHASE IS DRIVEN BY GROUND DISTANCE, NEVER BY TIME** - so a character stopping mid-stride freezes mid-stride instead of pedalling, and walking slower moves the legs slower instead of skating. Equal distance gives equal pose whatever the time taken | `engine/src/character_walk.cpp` |
| **PER-DIRECTION STRIDES DIFFER SO THE CADENCE DOES NOT** - 14/40/40/12 px per 1,200 ms. Vertical travel is foreshortened, so it covers less ground at the same gait. Turning a corner must not jump the cycle | `WalkConfig::stride_px` |
| **A STOP RETAINS THE GAIT PHASE** - it settles to idle after `settle_ms` and resumes from where it stopped, so a character does not restart on the same foot every time | `CharacterWalk::advance()` |
| **33.333 px/s IS NOT REPRESENTABLE IN 8.8 FIXED POINT** - the reference cycle covers 10,239 of 10,240 units and lands one row short: 0.0098%, 0.35 s of cadence drift per hour. Recorded with its arithmetic so it cannot later be mistaken for a phase bug | `tests/test_character_walk.cpp` |
| **FOOT SLIDE IS BOUNDED BY stride/8 AND THE ARTWORK CUTS IT ~8x** - the artist draws the planted foot sweeping backward at 4.375 px/frame, so at a 40 px stride the residual is 0.625 px/frame rather than 5.0. The artwork's own implied stride is 32-38 px/cycle | `tools/ch02_survey.py`, `M1A_CH02_PILOT.md` §4 |
| **A VERTICAL STRIDE CANNOT BE MEASURED FROM A SPRITE** - the travel axis is y while the only visible foot motion is in x, dominated by the lift. Report it as not derivable rather than estimating it; estimating it produced -64 px/cycle | `tools/ch02_survey.py` `MEASURABLE` |
| **COLOUR CANNOT DECIDE WALKABILITY IN CANDIDATE B** - the sunlit path tone `(253,208,158)` is the same warm family as thatch, so admitting it would admit roofs. The NEGATIVES (water, vegetation, dark structure) are reliable and the POSITIVES are not; a route is machine-checked against the negatives and the rest is the owner's eye | `M1A_CH02_PILOT.md` §5 |
| **THE GROUND FOOTPRINT IS THE ANCHOR, NEVER THE SPRITE RECTANGLE** - 1 px against 1,536. Route B walks the anchor along a path while the drawn rectangle sits over a flower bed and a pool | `M1A_CH02_PILOT.md` §5 |
| **A ROUTE THAT NEVER CROSSES AN ANIMATED ELEMENT CANNOT TEST THE RESTORE** - the art agent's route overlaps none of the fourteen, so a second route exists purely to put the sprite over the flowers and the pool | `firmware/diagnostics/traveler.cpp` |
| **A realistic insect is ~2 px and unusable.** 28 px/m from a 48-px character at 1.7 m; the measured visibility floor is 195 moving px. Scale small creatures from the scene's own small objects instead - violet flower heads are 12x9 px median, 16x18 largest | `docs/art/M1A_E06B_CONTRACT.md` §1 |
| **FOOTPRINT, validated as a design tool, not just an explanation** - A3 moved 527 px against a hillside backdrop, below the 600 px target, and still read. 195 px did not | `M1A_E06A_ACCEPTANCE.md` §2, risk R43 closed |
| **Artistic acceptance is not engineering acceptance.** The fourteen-element environment is artistically accepted and has only a **PARTIAL** quantitative measurement. **There are TWO hardware records** - a complete twelve-element session and a partial fourteen-element one - and neither is complete quantitative acceptance | `M1A_ENVIRONMENT_ACCEPTANCE.md` §4, `M1A_E06A_TELEMETRY.md` |
| **RUNTIME MEMORY ACCOUNTING AND LINKER-MAP ACCOUNTING ARE DIFFERENT NUMBERS ON PURPOSE, and they agree to the byte** - 487,040 B runtime against 489,080 B from the map is **exactly 2,040 B**: the SDK's 2,048 B `.heap` the script counts and the firmware does not, less 8 B of padding the sum misses. The script's figure is CONSERVATIVE and is the budget; the runtime figure is a measurement. Never substitute one for the other | `M1A_E06A_TELEMETRY.md` §3, risk R26 |
| **STALL RECOVERIES AND DMA ERRORS ARE SEPARATE COUNTERS** - the fourteen-element capture reported 0 stall recoveries and did NOT report DMA errors, so the DMA error count at fourteen elements is unknown. Zero of one does not imply zero of the other | `M1A_E06A_TELEMETRY.md` §2 |
| **"The END marker was present" says nothing about what the report contained** - it establishes the format survives capture, which is R47's whole claim, and no figure from that block was supplied | `M1A_E06A_ACCEPTANCE.md` §3 |
| **`foot_anchor` carries two meanings and warns when they conflict** - a flying sprite wants a wing-root pivot, while depth sorting wants the lowest drawn row. Set it to the lowest row and report the pivot separately until the two are separated | `tools/asset_import.py`, `M1A_E06B_CONTRACT.md` §7 |
| **MOVING OBJECTS BREAK THE PER-ELEMENT COMMIT.** Twelve elements commit independently only because all 66 rectangle pairs are disjoint. A butterfly over the waterwheel puts two owners in one region, which must then be composed COMPLETE and written ONCE - environmental and moving-object rendering must share one dirty list and one composer, or the M0-F blink defect returns | `docs/architecture/MOVING_OBJECTS.md` §1 |
| **ONE `compose_region()` for the whole scene: background, then every intersecting element AT ITS CURRENT FRAME, then every intersecting sprite in draw order** - and it lives in `engine/`, with no SDK header, so the identical function composes one 480x12 staging band on the device and the whole 480x480 scene on the host | `engine/include/lumen/scene_compositor.h` |
| **The incremental renderer is proved against a COMPLETE REFERENCE RENDER of the same logical state, pixel for pixel, after every step** - and a negative control reproduces the old broken restore, so the harness is known to be capable of failing. Both sides call the same composer deliberately: that is what makes it a test of the BOOKKEEPING | `tests/test_scene_compositor.cpp` |
| **A PARKED OBJECT CONTRIBUTES NO DIRTY RECTANGLE.** `prev` is the erase mechanism and must never be skipped when the object moved - but for a parked object `prev == cur`, so adding it unconditionally redraws a motionless rectangle forever. And SUB-PIXEL MOTION THAT CROSSES NO PIXEL BOUNDARY IS NOT A CHANGE: the pixels would be identical | `MovingObject::needs_redraw` |
| **Dirty collection iterates every ACTIVE slot, never the draw order** - `draw_order()` returns only VISIBLE objects, and a just-hidden object is precisely the one whose rectangle must be recomposed to erase it | `firmware/renderer/environment.cpp` |
| **The visual PIVOT and the depth-sort REFERENCE are different numbers, held apart in the struct** - a character's coincide, a hovering flyer's do not, and `layer` is compared before either | `engine/include/lumen/moving_object.h` |
| **Draw order is layer, then depth row, then SPAWN ID** - the id tiebreak is what stops two objects at identical depth swapping order between frames | `engine/src/moving_object.cpp` |
| **A full object pool REFUSES a spawn and returns the index, not a bool** - dropping an ambient creature is correct and dropping an inhabitant is a bug, so the caller must be able to tell | `moving_object.h` |
| **`kMaxDirtyRegions` is 64, DERIVED and asserted**: `kEnvElementCount + 2 x kMaxMovingObjects`. Overflow widens rather than drops, so it is non-corrupting - and it is now COUNTED, because an update that silently did more work than a well-sized list would invalidates every figure taken from it | `engine/include/lumen/dirty.h`, `EnvStats::dirty_overflows` |
| **Merged area and per-element area are reported SEPARATELY** - `last_merged_px` is what was written, `last_dirty_px` is the sum of the changed elements' own rectangles. They differ as soon as anything overlaps, and conflating them would break comparability with the accepted baseline | `firmware/renderer/environment.h` |
| **THE MOVING-OBJECT MODE IS GENUINELY PACED; THE ENVIRONMENT MODE IS NOT** - `obj_step()` refuses a step that is not due and counts one that became due while the previous was still running, so it produces a real application frame rate against a requested one. That is the figure R25 has always wanted | `firmware/diagnostics/scene_objects.h` |
| **OCCLUSION IS NOT IMPLEMENTED, and the absence is stated rather than left to be inferred** - the importer emits a 1bpp mask, no renderer reads one, no candidate supplies one, so DIAGNOSTIC SPRITES RENDER IN FRONT OF ALL SCENERY | `SceneState::occlusion`, `M1A_E06B1_INTEGRATION.md` §8 |
| **Diagnostic sprites are synthetic engineering patterns, never candidates** - white one-pixel edge, transparent corners, per-frame marker, and a footprint that CHANGES between frames, asserted at compile time, because a constant footprint would hide its own trail | `firmware/diagnostics/diag_sprites.h` |
| **An environmental element must be able to draw its current frame ON DEMAND, not only when its phase changes** - under a shared commit something else can make its rectangle dirty | `MOVING_OBJECTS.md` §5 |
| **Inhabitants, wildlife and particles are ONE mechanism with different behaviours** - an inhabitant is a moving object with no lifetime. A wildlife-only sprite path would duplicate the character renderer | `MOVING_OBJECTS.md` §3 |
| **Draw order needs a LAYER BYTE as well as y** - a bird is not behind a character merely by being higher on screen, and an integer class cannot drift between frames | `MOVING_OBJECTS.md` §3 |
| **A full object pool drops a spawn SILENTLY** - an invisible butterfly is nothing; a heap allocation in the render path is forbidden | `MOVING_OBJECTS.md` §6 |
| **Nothing in the vegetation path may consult the RTC either** - same reason as smoke | `M4_WIND_STATE.md` §4 |
| **The cottage chimney is CAPPED** - vent slots beneath the cap, not an open flue. Smoke must leave the vents, not materialise above the cap | `M1A_E04_CONTRACT.md` §1 |
| **Evidence supplied or not supplied; nothing is marked passed because a later review went well** | `docs/milestones/M1A_OUTSTANDING_VALIDATION.md` |
| **Each element has its OWN clock.** Nine elements repeated at 4,800 ms; twelve at 951,720,000 ms (11.0 days) because the E05 canopy's 6,180 ms carried a factor of 103; **fourteen at 9,240,000 ms - 2.57 hours**, because that canopy is retired and the E06-A 6,000 ms cycles divide the rest. **The 11 days was an accident of one cycle length, not a design property.** A shared clock would make the water pulse in time with the wheel | `firmware/renderer/environment.h` |
| **Skipped poses are counted, modulo-aware** - a pose passed over without being drawn is a stutter the average rate hides | `engine/include/lumen/anim_phase.h` |
| **The heap report prints base and limit, not only the free total** | `firmware/diagnostics/console.cpp`, risk R26 **closed** |
| **The budget script and the firmware disagree about static SRAM by design** - the script sums section sizes and so counts the SDK's 2,048-byte `.heap` section; the firmware measures to `__end__`, which sits below it. Plus 8 B of inter-section padding the sum misses. **+2,048 - 8 = 2,040 B.** Both are right; the script's is conservative | `docs/milestones/M1A_E05_TELEMETRY.md` §4, risk R26 |
| **`fb write, worst` is a SUM across every commit in an update, not a per-region duration** - each region is independently beam-synchronised, so comparing the sum against one 986 us blanking interval compares two different things. Blanking containment rests on the architecture and on no tearing being reported, not on that number | risk R46 |
| **The measured twelve-element baseline is the reference for all future comparison** - 36,308 px worst dirty, 15,565 us worst update, 873 us worst fb write, 0 DMA errors, 2,240 B stack, 21,128 B free above the reserve | `M1A_E05_TELEMETRY.md` |
| **E03 is CALM river motion, not turbulence** - E02's tailrace is the only agitated water Willowbrook gets. Eddies are NOT REQUIRED, not deferred | `docs/art/M1A_E03_CONTRACT.md` §1 |
| **Pool reflections are an OPTIONAL reviewable test, separable from the locked E03 scope** - rejecting them must need no change to the other three | `M1A_E03_CONTRACT.md` §8 |
| **Period choice is a design lever: 280 ms adds a factor of 7 and stretches the combined pattern from 4.8 s to 33.6 s** | `M1A_E03_CONTRACT.md` §5 |
| **"No flashing, no sparkle, no brightness variation" is made MEASURABLE** - per-frame luminance spread, changed fraction between consecutive frames, and amplitude of those changes, calibrated against the approved E02-A tailrace | `M1A_E03_CONTRACT.md` §7 |
| **Drawing an opaque tile restricted to its permitted-change mask is bit-identical to drawing it whole** - every pixel outside the mask already equals the background, so this frees pixels for a layer BEHIND the tile without touching a locked frame | `M1A_E02_CONTRACT.md` §4 |
| **Water overlapping the wheel tile is not necessarily drawn OVER the wheel** - behind, in front and independent are three cases with three orders | `M1A_E02_CONTRACT.md` §4 |
| **Environmental phase changes have no deadline, so a per-update area budget may refuse a spike** | `M1A_ENVIRONMENT_CONTRACT.md` §7, risk R39 |
| **Region kinds are VALIDATION CLASSES, not identity labels** - hence one new `animated` kind rather than one per element | `M1A_ENVIRONMENT_CONTRACT.md` §2 |
| **Animation regions live in the candidate manifest, validated in the same pass as the art** | `docs/art/M1A_ANIMATION_SPEC.md` §5 |
| **Full-length checksums everywhere, never abbreviations** | risk R27 |
| **Three storage tiers: SRAM working set, flash fallback, microSD variant library** | `docs/architecture/STORAGE_ARCHITECTURE.md` §3 |
| **The microSD card is storage, not working memory — it is not memory-mapped** | `STORAGE_ARCHITECTURE.md` §2 |
| **Onboard flash always holds a complete, self-sufficient Willowbrook** | `STORAGE_ARCHITECTURE.md` §3 |
| **No SD read on any path that must complete within a frame** | `STORAGE_ARCHITECTURE.md` §4, risk R29 |
| **Variant changes are swept transitions, never continuous full-screen redraw or video playback** | `STORAGE_ARCHITECTURE.md` §5 |
| **World state stays in flash even though a card is installed** | `docs/PROJECT_PLAN.md` M5 |
| **THE ACTIVE ENVIRONMENT IS ALWAYS FLASH-RESIDENT** — the card holds the library, flash holds what is on screen | `STORAGE_ARCHITECTURE.md` §9a, risk R32 |
| **Weather is independently animated effects, not a background per condition** | `STORAGE_ARCHITECTURE.md` §9c |
| **Blending, when it comes, happens in the existing staging band** — no full-screen blend buffer, no second framebuffer | `STORAGE_ARCHITECTURE.md` §9c |
| **One `regions` block per environment, shared by all sixteen variants** | `STORAGE_ARCHITECTURE.md` §9b, risk R34 |
| Heartbeat and `status` share one workload description | `firmware/diagnostics/console.cpp` |
| **Production baseline: 15 MHz / divider 5 / staged updates / 30 FPS, selected at boot** | `firmware/hal/display_timing.h`, `firmware/main.cpp` |
| **Power: USB primary; battery evaluated in M7** | `docs/architecture/POWER_AND_TIME.md` §2 |
| **Time: UTC internally; untrustworthy clock ⇒ fallback daytime operation, never a menu** | `docs/architecture/POWER_AND_TIME.md` §3-4 |
| **A flash-persisted timestamp is never presented as the current time** | `docs/architecture/POWER_AND_TIME.md` §3 |
| **RTC retention deferred: tested, failed, optional hardware** | `docs/architecture/POWER_AND_TIME.md` §1, risk R21 |
| Pixel clock selectable at run time, so the owner can A/B it in one session | `firmware/hal/rgb_scanout.h` |
| Scanout timing arithmetic in the engine, with tests, not in a document | `engine/include/lumen/scanout_timing.h` |
| Divider 5 (15 MHz) chosen over a 128 MHz system clock with divider 4 | `docs/milestones/M0F_TIMING_INVESTIGATION.md` §5 |
| Clip rectangle on `Surface`, so a region compose is bit-identical to a full one | `engine/include/lumen/raster.h` |
| The M0-F diorama is unlit — no day/night multiplier | `engine/include/lumen/still_scene.h` |
| V01–V07 are selected manually and never auto-cycle | `firmware/diagnostics/visual.h` |
| GPIO47 driven high to deselect the PSRAM footprint | `firmware/hal/psram_guard.h` |
| Depth ordering extracted as `depth_order()` so it is testable | `engine/include/lumen/scene.h` |
| Heap probe moved behind `memory probe` | `firmware/hal/sysinfo.h` |
| Single native framebuffer in SRAM (Architecture B) | `docs/architecture/DISPLAY_ARCHITECTURE.md` |
| Whole-frame DMA instead of the vendor's mid-frame chunking | `DISPLAY_ARCHITECTURE.md` §6 |
| 150 MHz, not Waveshare's 240 MHz | `DISPLAY_ARCHITECTURE.md` §7 |
| Static framebuffer, not `malloc` | `firmware/renderer/framebuffer.h` |
| ST7701 init sequence copied verbatim | `firmware/hal/st7701.cpp` |
| PIO0 left entirely free for a future SD driver | `firmware/hal/rgb_scanout.cpp` |
| microSD filesystem write deferred to M0-F | `firmware/storage/sd_card.h` |
| `-Wuseless-cast` not enabled | `cmake/LumenWarnings.cmake` |
| Per-source strict warnings so SDK code does not break `-Werror` | `cmake/LumenWarnings.cmake` |
| No build timestamp in the binary | `cmake/LumenVersion.cmake` |

When you make a new one, add a row and write the rationale next to the code.

## 9. Artifact preservation policy

**Owner requirement, 2026-12-04**, after `dist/LUMEN_E06B_ART_HANDOFF.zip` was
destroyed by a routine packaging run. These are not preferences.

### The rules

1. **`dist/` is disposable build output, not archival storage.**
   `scripts/package_release.sh` wipes it on every run, by design.
   `.gitignore` excludes `/dist/*` apart from a short allow-list of text
   reports. Nothing whose loss would matter may live only there.

2. **Approved artwork, engineering handoffs and accepted firmware must have a
   durable preservation location.** In practice:
   `~/workplace/lumen/art-archives/` for artwork and handoff archives — outside
   the repository, outside `dist/`, untouched by every build script — and
   `releases/<tag>/` for an accepted firmware image.

3. **Every engineering reference archive must have a reproducible committed
   generator.** `tools/art_handoff_lib.py` is the shared machinery;
   `tools/build_e06b_handoff.py` and `tools/build_e06c_handoff.py` are the
   packages. Deterministic: sorted entries, a fixed 1980-01-01 timestamp and
   fixed permissions, so two runs at one commit are byte-identical and the
   published SHA-256 identifies the **source**, not the build run. That is what
   makes "regenerate it" a remedy rather than a replacement.

4. **Build cleanup must never delete the sole copy of an accepted or transferred
   artifact.** Before adding anything to a path a cleanup step touches, ask
   where the second copy is. If there is no second copy, make one first.

5. **Original third-party and art-agent deliveries are preserved
   byte-identically.** Never re-compress, re-encode, rename or repackage an
   original. Record its checksum and read its contents in place.

6. **Large original archives may reside outside Git, with committed provenance
   and checksum records.** `/assets/*.zip` is gitignored, so a supplied archive
   is not in Git — which makes the committed provenance document
   (`docs/art/M1A_E06B_ARTWORK_PROVENANCE.md` is the model) the only durable
   record of what arrived and whether it was intact. Write it.

7. **Package creation does not establish successful delivery.** A built,
   validated, checksummed archive sitting on the development host has been
   delivered to nobody. Generation, validation, delivery and receipt are four
   states.

8. **Owner receipt and art-agent receipt are confirmed separately.** The owner
   holding a file is not the art agent holding it, and a commission gated on
   receipt is gated on the second one.

### What this cost to learn

`dist/LUMEN_E06B_ART_HANDOFF.zip` — 3,592,643 B, 52 files, SHA-256
`004c7f9f41061855ae8ac70f83f5117983d0356457c22499eff9ab0a15ee84ca` — was
destroyed by my own `scripts/package_release.sh` run during the E06-B.1 release.
It was recoverable only because the art agent's delivery happened to carry a
verbatim copy of the handoff tree with its own per-file checksums: all 51
payload files were recovered **byte-identically**, verified individually, while
the container necessarily differs
(`docs/art/M1A_E06B_HANDOFF_PACKAGE.md` records both digests separately).

**That recovery was luck, not design.** Rule 3 exists so the next one is design.

`dist/LUMEN_E06A_ART_HANDOFF.zip` was destroyed by the same run and had **no**
embedded verbatim copy anywhere, so it was recorded as unrecoverable and no
rebuild was attempted. **The owner still had the original and supplied it** —
7,032,057 B, SHA-256 `5fe34bce…13c1a3`, matching the pre-loss record exactly,
84 of 84 internal checksums verified. Two archives destroyed, one recoverable by
luck and one only because the owner happened to keep a copy. **Neither is a
preservation strategy.**

### Where things are kept

| | |
|---|---|
| `~/workplace/lumen/art-archives/` | **the permanent location.** Art-agent originals and engineering handoff archives, outside the repository and untouched by every build script. 12 archives |
| `assets/*.zip` | second copies. Matched by `/assets/*.zip` in `.gitignore`, except for five tracked before that rule existed — **an ignore rule does not untrack an existing file** |
| `releases/<tag>/` | an accepted firmware image. Nothing there yet; the first image to pass physical validation belongs in it |
| `dist/` | disposable. Assume it will be deleted |

**Every surviving art-agent original is in at least two locations** as of
2026-12-04 — 13 of 13, verified with both `cmp` and SHA-256. Inventory and
checksums: `docs/ARTIFACT_AUDIT.md`. Duplication does **not** shrink `.git`
(329 MB); only a history rewrite would, and that is not worth doing.

## 10. Code conventions

- C++17. `-std=c++17`, not `gnu++17`. No exceptions, no RTTI in firmware.
- Four-space indent, no tabs, 100-column soft limit.
- `snake_case` functions, `kPascalCase` constants, `PascalCase` types,
  `g_` prefix for file-scope mutable state, trailing `_` for private members.
- SPDX header on every project-owned source file.
- No dynamic allocation after init. The one exception (storage scratch) is
  documented at the allocation site.
- Comments explain **why**, not what. A comment that restates the code is
  noise; a comment recording a hardware quirk, a rejected alternative or a
  non-obvious constraint is the most valuable thing in the file.
- Every magic number from a datasheet carries a reference to where it came from.

## 11. Things that will bite you

- **The published schematic is for the *touch* variant.** No schematic exists
  for the non-touch RP2350-LCD-4. Pin assignments are inherited and assumed
  identical apart from the GT911. Treat that as an assumption, not a fact.
- **`PICO_SMPS_MODE_PIN 23` in the vendor board header is wrong for this
  board.** GPIO23 is LCD_PCLK. Our board header omits it deliberately.
- **`bsp_battery.h` says the battery ADC is GPIO41; the schematic labels GPIO41
  as IMU_INT1.** Unresolved. LUMEN does not use either.
- **Both display PIO blocks are locked to GPIO base 16.** They cannot touch
  GPIO 0–15, which is where the microSD lives. PIO0 must stay free.
- **The RGB interface has no frame memory.** Pixels must be supplied
  continuously, forever. There is no "stop drawing" state.
- **Flash is memory-mapped; the microSD card is not.** This is the whole reason
  the card is not "more memory". A flash asset is read in place at zero SRAM
  cost; an SD asset must be copied into SRAM first, and SRAM is 93% committed by
  the framebuffer. Only 19,852 B is uncommitted after the 16 KiB reserve, and
  double-buffering a full staging band needs 23,040 B — **the obvious SD
  streaming design does not fit** (risk R31).
- **SD read latency has no upper bound** the host can rely on: the card's own
  controller does garbage collection on its own schedule. Design against the
  worst case and the p99.9 tail, never the mean (risk R29).
- **Every frame in which anything moves needs clean background pixels for the
  region underneath it**, because dirty regions are composed complete. So the
  active background can never live on the card — the restore path would become a
  frame-critical SD read (risk R32). All sixteen planned variants fit in flash
  anyway: 43.9% of it at candidate B's resolution.
- **The framebuffer DMA does not self-chain.** `dma_vblank_handler` re-arms it
  every frame, which is why it is `__no_inline_not_in_flash_func`. **Masking
  interrupts for longer than one frame period (17.3 ms) stops the panel** — so a
  45 ms flash sector erase with interrupts off would kill the scanout. Anything
  that runs during a flash write must be RAM-resident with interrupts enabled,
  and `g_vblank_cb`'s target is the first thing to check (risk R33).
- **The panel has no tearing-effect output.** The only vsync signal is the
  scanout DMA completion interrupt.
- **PIO has no TX-underrun status bit.** An underrun shows as a visible smear
  and cannot be counted in software. Reported as unavailable, not as zero.
- **`clk_sys / hsync_sm_clk` is 4.6875, exactly representable but NOT an
  integer.** The average pixel clock is exactly 16 MHz, but the hardware cannot
  emit a fractional number of system cycles, so each PCLK phase is 4 **or** 5
  system cycles - 11 of every 16 are the long kind. The PCLK low phase is the
  window the panel's data has to settle in, so that window alternates by one
  system clock in a pattern repeating every 8 pixels. At the most likely latency
  the short one is about zero. `engine/include/lumen/scanout_timing.h` has the
  arithmetic and the tests; `docs/milestones/M0F_TIMING_INVESTIGATION.md` §3-4
  has the derivation and the correction of an earlier wrong figure.
- **Divider 5 (15 MHz, 57.7 Hz) is the only integer divider at 150 MHz that
  keeps the refresh rate above 50 Hz.** Selectable at run time with `pclk 15`.
- **The panel's `LCD_R0` and `LCD_B0` inputs are not wired to any GPIO.** COLMOD
  selects RGB666 and we drive 16 of 18 lines. Whether those two are tied or
  floating is not visible in any published schematic.
- **`draw_indexed()` stacks frames in a single vertical column and is hard-coded
  to `kScale`.** So it cannot address a direction column, and it cannot draw
  candidate B's native 1x sprites at all. `draw_asset_region()` handles both
  scales and formats but has no source-rect selection and no transparency. **A
  four-direction sprite sheet cannot be drawn by either** until
  `draw_asset_frame()` exists - `docs/art/M1A_CHARACTER_CONTRACT.md` §7.
- **Horizontal mirroring is declarable in the manifest but unimplemented in the
  renderer.** A 3-direction `mirror_left_from_right` sheet validates, builds and
  renders wrongly. Do not rely on it - and for characters it is excluded anyway,
  since the owner requires independently authored left and right artwork.
- **The importer rejects unknown manifest keys** (`ENTRY_KEYS`, risk R35 closed).
  So adding a key to a manifest is a two-part change: a manifest carrying
  `sequence` or `class` fails the build until the importer learns it. **That is
  the intended behaviour** - it was deliberately made an error rather than a
  silent drop.
- **The importer does not check that an atlas's frames are unique.** That check
  lives in the per-delivery verification scripts, not in the build. Do not cite
  "all frames unique" as a build-time property - and for vegetation, repeated
  frames are the *mechanism*, so uniqueness must be reported rather than
  required.
- **Cadence is fixed by speed and stride together**, so slowing a character
  without shortening its stride does not make it calm, it makes it unnatural.
  With the approved 40 px stride, `steps/min = 120 x speed / 40`: 33.33 px/s is
  100 steps/min and 10 px/s is 30, which is not a walk. Below ~23 px/s the
  approved stride stops reading as walking.
- **The river does not decompose into axis-aligned rectangles that clear the
  locked regions without deliberate effort.** Four of the first E03 rectangles
  overlapped something: E03-A1 clipped E01's left edge, a wider version also hit
  E02-A, the middle reach cut 656 px out of E02-B, and the pool overlapped two
  siblings. A coordinate table did not show it; the annotated picture did
  (`assets/e03_prep/`).
- **Candidate B's background has no waterfall.** It has a millrace, a downstream
  pool, two small eddies and one turbulent foam patch at the wheel's foot
  (`[94,260,58,50]`, 697 foam px). "E02 waterfall" does not describe this
  artwork - `docs/art/M1A_E02_CONTRACT.md` §2.
- **Dirty-rectangle overlap is expensive when rectangles are wide and shallow
  and nearly free when they stack vertically.** The wheel and the tailrace stack:
  their union is 10,168 px against 10,338 px drawn separately, so merging is
  *cheaper*. The general warning about overlap does not apply to every pair.
- **A rectangle around water is mostly not water.** Measured on the approved
  candidate B background: the three declared water rectangles are **43.5% water
  and 56.5% stationary scenery**, and `mill_cascade` is only 20.1% water. Any
  difference between phases in that 56.5% is flicker in scenery that should be
  still - the M0-F defect class. Animate water as a **masked** overlay
  (`opaque: false`) so the background supplies the still parts and a phase change
  cannot touch them.
- **`kMaxDirtyRegions` is 64 since E06-B.1**, derived from `kEnvElementCount +
  2 x kMaxMovingObjects` and asserted at compile time; the real ceiling the pool
  can produce is 46, which 40 did not fit. Overflow still **widens** rather than
  drops - correct but more work - and is now counted in `EnvStats`. **The
  capacity is still unexercised on hardware**, and the +384 B stack cost is a
  projection (2,624 B of 8,192). The note below records how it was reasoned
  about when the limit was 40.
- **`kMaxDirtyRegions` was 40 and the full planned workload needs 58.** Twelve
  environmental elements plus ten characters is 22 and fits; add the canopy
  refinement (14) and twelve wildlife objects at two rectangles each (24) and
  it does not. Overflow does not fail, it **widens** regions - doing more work
  and inflating every measurement. Raise to 64 (+384 B of STACK, not static
  SRAM) and bound the object pool at 8 before the combined workload exists
  (risk R38, reopened). The capacity is **unexercised on hardware**.
- **Dirty-area coverage is not comparable to a flash-bandwidth figure.** The
  plan's "25% of the panel = 3.5 MB/s" assumed 2 B/px, background reads only.
  The real workload reads background **plus** an indexed source byte over most of
  the area, while an opaque RGB565 tile reads 2 B and **no background**. Account
  per element, then restate in a single convention before comparing anything
  (risk R39).
- **`animation_overlay` assets accept `format: "rgb565"` as well as indexed**
  (`OVERLAY_FORMATS`, risk R41 closed). All nine accepted elements are raw
  RGB565, because an indexed tile cannot preserve pixel-identity against a
  background with 2,369 distinct colours in one crop. **Indexed remains the
  default**, so a new overlay that omits `format` is quantised.
- **Anything composed directly into the framebuffer is visible half-finished.**
  There is no moment when the scanout is not reading it. Compose into staging
  and copy the finished region in.
- **The application update rate has never been CAPTURED, but it is measured**
  (risk R25). `visual.cpp` increments `g_frames` once per update in the
  environment branch and `visual status` prints the derived rate; it was
  truncated out of the owner's session. 42,312 *panel* frames in 733 s gives
  57.7244 Hz, which is the **LCD refresh rate** - a different number from the
  application render rate by design. Do not quote one as the other, and do not
  claim an FPS figure: none has been supplied.
- **`time_us_32()` wraps every ~71.6 minutes**, uncomfortably close to the
  30-minute soak. Use `time_us_64()` for anything cumulative.
- **The Pico SDK ships its sources as INTERFACE libraries**, so SDK `.c` files
  compile with *your* target's warning flags. This is why strict warnings are
  applied per source file.
- **The SDK's TinyUSB submodule must be initialised** or the firmware builds
  with no USB serial at all, with only a configure-time warning.
