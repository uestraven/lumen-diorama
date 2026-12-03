# LUMEN

A persistent, autonomous pixel-art diorama — a standalone desktop ornament that
displays a miniature living fantasy village called **Willowbrook** on a 4-inch
480×480 IPS panel, running on a Waveshare RP2350-LCD-4 board.

**LUMEN is not a game you play. It is a world you watch.**

No input device, no menus, no interaction. You give it power and it gets on with
being a village: ten inhabitants with occupations and daily routines,
real-world-synchronised day and night, weather and seasons, travellers,
wildlife, celebrations and rare events, with world state surviving power cycles.
Entirely offline.

The one thing it cannot work out for itself is the real-world date and time. If
nobody has told it, it runs a pleasant daytime village and waits — it never
shows a menu, a prompt or a configuration screen.
[`POWER_AND_TIME.md`](docs/architecture/POWER_AND_TIME.md)

---

## Status

| | |
|---|---|
| **Milestone** | **M0 — COMPLETE.** Closed 2026-12-03 on the owner's authorization |
| **Gate A** (software ready for physical validation) | **PASS** |
| **Gate B** (physical validation complete) | **PASSED** |
| **Accepted firmware** | `v0.1.0-m0` — SHA-256 `605913cb5873e3ddd201fcf446dc83e6c6ba3f00b69828a65e42911cd4299fca`, built from `6ecf1b38` |
| **Next milestone** | **M1-A — nine animations implemented; E04 awaiting physical validation** |
| **Validated M1-A build** | `v0.2.0-m1a-static` — SHA-256 `3c2056e5c89bb97e8fe7f98b51c327a121aeb97e3a3f83a3a69ea0ed1f93bfae`, built from `b5153877` |
| **Awaiting** | the owner's final artistic selection. Preliminary preference: **Candidate B** |
| **Final report** | [`docs/milestones/M0_FINAL_REPORT.md`](docs/milestones/M0_FINAL_REPORT.md) |

The firmware has run on the owner's board through three M0-F rounds. **Both
visual defects found during M0-F now have corrective implementations that the
owner has physically validated**, and both are the default at boot:

- **Defect A, character blinking — CORRECTED.** A localized update erased each
  character and redrew it in a later pass, so the panel could be shown a frame
  with the characters missing. Fixed by composing each dirty region complete in
  an 11,520-byte staging buffer and copying the finished region in. The owner
  reports it "worked flawlessly" at 30 FPS.
  [`M0F_BLINK_INVESTIGATION.md`](docs/milestones/M0F_BLINK_INVESTIGATION.md)
- **Defect B, a fine shimmer on detailed imagery — PRACTICALLY CORRECTED.** Not
  a rendering defect: it was present when the framebuffer was not being written.
  The owner's pattern sweep refuted panel inversion on mid-tones and weakened
  the undriven-input theory, leaving the clock divider: 4.6875 is not an integer,
  so the window the panel's data has to settle in alternated between 4 and 5
  processor cycles. An integer divider — **15 MHz, 57.726 Hz** — eliminated the
  visible shimmering. The mechanism is **not** independently proven and no panel
  timing compliance is claimed.
  [`M0F_TIMING_INVESTIGATION.md`](docs/milestones/M0F_TIMING_INVESTIGATION.md)

### M0 result

The board drives the panel at **57.726 Hz** from a single native 480×480 RGB565
framebuffer in SRAM, with **30 application updates per second**, **zero** DMA
errors, **zero** scanout stall recoveries, **zero** heap use after start-up, and
**19,972 bytes** of SRAM uncommitted above the 16 KiB reserve. The owner has
physically validated it, approved the architecture and authorized closure —
16 of 18 original tests passed, 2 deferred, none failed and open.

What is **not** claimed: the 30 FPS figure is the diagnostic workload, not the
future ten-villager simulation; the shimmer fix works but its electrical cause
was never instrumentally established; no panel timing compliance was
demonstrated; RTC retention failed and is deferred. All carried in
[`docs/RISKS.md`](docs/RISKS.md).

### The production baseline, selected automatically at boot

| | |
|---|---|
| System clock | 150 MHz, rated maximum |
| Pixel clock | **15 MHz, divider 5 (integer)** |
| LCD refresh | 57.726 Hz computed, **57.72 Hz measured** |
| Framebuffer | one, native 480 × 480 RGB565 |
| Update path | staged complete-region composition, 11,520 B band |
| Application target | 30 FPS, provisional |

No serial command is needed. The D01–D07 cycle (`visual off`), the superseded
renderer (`visual path legacy`) and the superseded timing (`pclk 16`) all remain
as diagnostics.

**M0 is closed and Gate B is passed.** **M1-A is in progress**: three
preliminary backgrounds for the same watermill scene — classic 16-bit at
240×240 indexed, native 480×480 RGB565, and a mixed-resolution variant — are
integrated into one firmware build and selected with `cand a | b | c`. Each is
composed once and held, with nothing drawn over the artwork.

The owner has run the comparison on hardware: **all three render perfectly
stably**, and the ten-character benchmark is **smooth and stable**. The worst
exposed framebuffer write was **668 µs**, comfortably inside the 986 µs
blanking interval. Full record:
[`M1A_PHYSICAL_VALIDATION.md`](docs/milestones/M1A_PHYSICAL_VALIDATION.md).

**Static physical visual validation is complete. The artistic selection is
not.** The owner's preliminary preference is Candidate B; the final selection
is pending, and revisions to any candidate remain a legitimate outcome. The
artwork is **preliminary** — all three were resampled from generated sources
rather than authored at target resolution. Characters, water animation and
occlusion masks were not supplied and were not fabricated.

The next step is the art agent's, to
[`M1A_ANIMATION_SPEC.md`](docs/art/M1A_ANIMATION_SPEC.md), which confirms the
four formats the owner required before animation production: four movement
directions, directions-across/frames-down sprite sheets, the water-phase
overlay format, and the animation-region metadata. All four are implemented as
validation in the importer, not merely written down.

| Measured | Where it came from |
|---|---|
| Host tests | 345 passing, 17,319,251 assertions, clean under ASan/UBSan/LSan |
| Firmware flash | 112,344 B (0.67% of 16 MB) |
| Firmware SRAM | 487,932 B of 512 KiB (93.06%), **35.5 KiB free** |
| Framebuffer | 460,800 B (450 KiB) |
| Staging buffer | 11,520 B — one 480 × 12 band, not a second framebuffer |
| Computed refresh rate | 61.57 Hz — derived from the PIO timing |
| **Measured refresh rate** | **61.58 Hz** — owner's `bench report` |
| **Measured application rate** | **18.62 FPS** on D06, 99.97% CPU — owner's `bench report` |
| **Measured localized rate** | **30.01 FPS** at the production baseline — owner's round-3 telemetry |
| **Measured refresh** | **57.72 Hz** against 57.726 Hz computed |
| **Runtime heap used** | **0 B** after 60 s — matches the linker map to the byte |

Those measured figures are the owner's. The D06 figure is against the
representative workload, which is unchanged; the localized figure is a different
workload and the two are not comparable.

---

## Quick start

```bash
scripts/setup_toolchain.sh      # install the pinned toolchain and SDK (~5 min)
scripts/verify_deps.sh          # confirm everything is present and pinned
scripts/run_tests.sh --asan     # 328 host tests, with sanitizers
scripts/build_firmware.sh       # build lumen-m0.uf2
scripts/package_release.sh      # assemble dist/ with checksums
```

Then flash `dist/lumen-m0.uf2` by following
[`docs/milestones/M0_PHYSICAL_VALIDATION.md`](docs/milestones/M0_PHYSICAL_VALIDATION.md).
That guide is written for someone who is comfortable with computers but has
never touched embedded firmware.

Prerequisites: `git`, `curl`, `tar`, `sha256sum`, CMake ≥ 3.20, Ninja, Python
≥ 3.8, and a host C++ compiler with real C++17 support. `verify_deps.sh` checks
all of them and tells you what is missing. Details in
[`docs/TOOLCHAIN.md`](docs/TOOLCHAIN.md).

---

## What the M0 firmware does

Flash `lumen-m0.uf2` and the board immediately starts testing itself, with no
terminal attached and no input required. A full cycle takes 58 seconds and
repeats forever.

| Test | What is on screen |
|---|---|
| **D01** | Solid black, white, red, green, blue — checks addressing and channel wiring |
| **D02** | Per-channel gradients, eight colour bars, and a byte-order check |
| **D03** | One-pixel border, corner markers, orientation labels, fine lines, checkerboard |
| **D04** | The same patterns drawn through the 240×240 logical system at 2× — proves one logical pixel is exactly four physical ones |
| **D05** | Bouncing squares and a sweeping bar, for motion and tearing |
| **D06** | A 15×15 tile village with ten walking characters, animated water, day/night lighting, rain and snow — the representative workload |
| **D07** | Five backlight brightness steps |

Since M0-F it also carries seven **controlled visual modes**, selected manually
and held until changed — no cycling, no weather, no brightness ramp:

| Mode | What it shows |
|---|---|
| **V01** | A still diorama composed once; the framebuffer is then never written again |
| **V02** | The same image with manual backlight steps |
| **V03** | The same image redrawn in full, continuously, with identical content |
| **V04** | Full-frame redraw plus one walking character |
| **V05** | The same character, updating only the ~1.3% of the screen that changed |
| **V06** | Localized updates at a requested 10 / 15 / 20 FPS |
| **V07** | Three characters, a shimmering pond and chimney smoke; everything else frozen |

V01 against V03 is the decisive pair: the two display a byte-identical picture
and differ only in whether the firmware keeps writing it. On hardware, V01 was
stable and V03 flickered — which is what the architecture predicted.

Round 2 adds eight **isolation workloads** (`visual iso 1..8`), each adding one
scene element, selectable against either update path (`visual path
legacy|staged`), and a suite of 26 **static patterns** (`pat list`) for the
shimmer investigation — each rendered once in physical pixels and held, with
`fbhash` to prove the framebuffer is not being written.

Connect a serial terminal for a diagnostic console:

```
help · info · status · report · memory · uptime
display cycle | pause | test D01..D07
bench start | stop | report
rtc get | set YYYY-MM-DDTHH:MM:SSZ
sd status | test
visual 1..7 | off | status | vsync on|off
visual iso 1..8 | path legacy|staged | beam on|off
pclk 16 | 15 | 12              pixel clock: baseline or integer divider
pat list | pat <name>          31 static patterns, held
fbhash                         CRC-32 of the framebuffer
signal · pads drive|slew · busprio · load
bl 0..100 · fps 0|10|15|20
```

`bench report` is the interesting one. It reports the **LCD refresh rate** and
the **application render rate** as separate numbers, because on this architecture
they are unrelated — and reports render-time percentiles as bucket upper bounds
so they can never understate.

---

## How it works

The ST7701S is driven over a **parallel RGB interface**, which has no frame
memory. Pixels must be supplied continuously, forever, in time with a clock the
host also generates. The RP2350 has no RGB peripheral, and its HSTX block is
wired to the wrong pins on this board, so the interface is synthesised by **four
PIO state machines** across two PIO blocks, fed by one DMA channel at 16 million
16-bit transfers per second.

```
flash (.rodata)            SRAM                           panel
───────────────            ────                           ─────
8-bit indexed    ┐
tiles, sprites   ├──→ composite ──→ 480×480 RGB565 ──→ DMA ──→ PIO ──→ ST7701S
                 │     at 2×          framebuffer       16-bit   4 SMs
32-entry palette ┘                    (450 KiB)         per px
```

The consequence worth understanding: **the panel refreshes at 61.57 Hz whatever
the processor is doing.** If the renderer manages 10 frames per second, the panel
still refreshes 61.57 times — it just shows the same picture six times. The
display never flickers, blanks or goes dark because the renderer is slow. A
dropped frame is invisible.

That is what makes a 450 KiB framebuffer on a 520 KiB part a reasonable idea
rather than a desperate one. Full reasoning, including the four rejected
alternatives, in
[`docs/architecture/DISPLAY_ARCHITECTURE.md`](docs/architecture/DISPLAY_ARCHITECTURE.md).

### The two-tier source rule

`engine/` contains no Pico SDK headers at all. That is what lets 328 host tests
exercise the same code the board runs — colour conversion, integer scaling,
clipping, sprite transparency, calendar arithmetic, RTC register packing,
command parsing, benchmark statistics and the microSD safety policy are all
tested on a desktop because none of them know what an RP2350 is.

`firmware/` holds only what genuinely must touch hardware. The dependency arrow
points one way.

---

## Layout

```
engine/      Platform-independent logic. No SDK. Host-testable.
firmware/    RP2350 code: hal/ renderer/ diagnostics/ storage/ boards/
tests/       328 host-native tests
scripts/     setup, build, test, package, verify
docs/        architecture/ hardware/ milestones/
simulator/   future: desktop preview
assets/      future: Willowbrook artwork
tools/       future: asset pipeline
enclosure/   future: 3D-printable case
third_party/ vendored dependencies and licences
```

---

## Documentation

**Start here**

| Document | What it is for |
|---|---|
| [`CLAUDE.md`](CLAUDE.md) | Project vision, constraints, milestone boundaries, approval gates, and the things that will bite you. Read before changing anything. |
| [`docs/milestones/M0.md`](docs/milestones/M0.md) | What M0 did, requirement by requirement, including six stated deviations |
| [`docs/milestones/M0_PHYSICAL_VALIDATION.md`](docs/milestones/M0_PHYSICAL_VALIDATION.md) | The owner's hands-on guide and the 18-test validation matrix |
| [`docs/architecture/STORAGE_ARCHITECTURE.md`](docs/architecture/STORAGE_ARCHITECTURE.md) | The hybrid storage tiers, and why a 32 GB microSD card is storage rather than more memory |
| [`docs/milestones/M1B_STORAGE_FEASIBILITY.md`](docs/milestones/M1B_STORAGE_FEASIBILITY.md) | M1-B Task S: the microSD feasibility test plan, and the gate it turns on |
| [`docs/milestones/M1A_PHYSICAL_VALIDATION.md`](docs/milestones/M1A_PHYSICAL_VALIDATION.md) | **The owner's physical results**: all three stable, telemetry, what it does and does not establish |
| [`docs/art/M1A_CHARACTER_CONTRACT.md`](docs/art/M1A_CHARACTER_CONTRACT.md) | **Current task.** The character animation contract: nine approved designs, **36 frames each**, atlas dimensions, anchors, palettes, flash and SRAM, the contact shadow, and the three code changes required |
| [`docs/art/M1A_MOTION_STUDY_04.md`](docs/art/M1A_MOTION_STUDY_04.md) | The approved anatomical walk reference, why contact adjustment must adjust animation **phase** rather than world **position**, and the ground-space/screen-space projection |
| [`docs/milestones/M1A_E04_PHYSICAL_VALIDATION.md`](docs/milestones/M1A_E04_PHYSICAL_VALIDATION.md) | **Current task — chimney smoke.** Nine animations, the offline-compositing proof, and every command |
| [`docs/architecture/M4_SMOKE_ACTIVATION.md`](docs/architecture/M4_SMOKE_ACTIVATION.md) | The approved M4 direction: smoke playback separated from activation policy |
| [`docs/art/M1A_E04_CONTRACT.md`](docs/art/M1A_E04_CONTRACT.md) | E04 preparation — The capped chimney, why dissipation needs no alpha blending, and resource estimates |
| [`docs/art/M1A_E04_ART_PROMPT.md`](docs/art/M1A_E04_ART_PROMPT.md) | The E04 art-agent brief |
| [`docs/milestones/M1A_E03_ACCEPTANCE.md`](docs/milestones/M1A_E03_ACCEPTANCE.md) | The complete water system's physical acceptance, and what was observation rather than telemetry |
| [`docs/milestones/M1A_OUTSTANDING_VALIDATION.md`](docs/milestones/M1A_OUTSTANDING_VALIDATION.md) | Every physical check asked for and not evidenced, in one register |
| [`docs/milestones/M1A_E03_PHYSICAL_VALIDATION.md`](docs/milestones/M1A_E03_PHYSICAL_VALIDATION.md) | **The executed procedure — the complete water system.** Eight animations, the artifact, every command, and the 2.4-second alignment finding |
| [`docs/art/M1A_E03_CONTRACT.md`](docs/art/M1A_E03_CONTRACT.md) | E03 preparation, superseded on delivery — Narrowed scope, measured regions verified disjoint, resource estimates for both scopes |
| [`docs/art/M1A_E03_ART_PROMPT.md`](docs/art/M1A_E03_ART_PROMPT.md) | The E03 art-agent brief |
| [`docs/milestones/M1A_E02_PHYSICAL_VALIDATION.md`](docs/milestones/M1A_E02_PHYSICAL_VALIDATION.md) | **Awaiting your panel — E01 + E02 physical validation.** All three animations, the artifact, every command, and the outstanding E01 checks now reproducible |
| [`docs/art/M1A_E02_CONTRACT.md`](docs/art/M1A_E02_CONTRACT.md) | E02 water animation: Every water feature measured on the approved artwork, the three wheel-interaction cases, and why this background has no waterfall |
| [`docs/milestones/M1A_E01_ACCEPTANCE.md`](docs/milestones/M1A_E01_ACCEPTANCE.md) | E01's physical acceptance, and the two checks that remain open |
| [`docs/milestones/M1A_E01_PHYSICAL_VALIDATION.md`](docs/milestones/M1A_E01_PHYSICAL_VALIDATION.md) | The E01 physical procedure. Artifact, checksums, every command, and what is automated against what is pending your eyes |
| [`docs/art/M1A_ENVIRONMENT_CONTRACT.md`](docs/art/M1A_ENVIRONMENT_CONTRACT.md) | The environmental animation contract: Environmental animation: the five elements, why water needs masks rather than rectangles, the waterwheel's missing background, capacity and budgets |
| [`docs/milestones/M1A_ENVIRONMENT_COMPARISON.md`](docs/milestones/M1A_ENVIRONMENT_COMPARISON.md) | How the owner judges whether the environment feels alive with nobody in it |
| [`docs/milestones/M1A_TRAVELER_PILOT.md`](docs/milestones/M1A_TRAVELER_PILOT.md) | The planned physical Traveler pilot, and what the asset importer accepts **today** against what is only specified |
| [`docs/art/M1A_ANIMATION_SPEC.md`](docs/art/M1A_ANIMATION_SPEC.md) | Movement directions, sprite-sheet layout, water-phase format, region metadata |
| [`docs/milestones/M1A_STATIC_COMPARISON.md`](docs/milestones/M1A_STATIC_COMPARISON.md) | How the owner compared the three backgrounds on the panel. Executed |
| [`assets/M1A_SUBMISSION.md`](assets/M1A_SUBMISSION.md) | The artwork submission: checksums, the art agent's caveats, what the importer measured, and the conversion cross-check |
| [`docs/art/M1A_ASSET_SPEC.md`](docs/art/M1A_ASSET_SPEC.md) | **The art-agent handoff**: canvases, formats, transparency, anchors, animation regions, the manifest schema and the budgets |
| [`docs/milestones/M1A_PLAN.md`](docs/milestones/M1A_PLAN.md) | M1-A: the candidate rendering architecture, flash and SRAM budgets, the ten-character benchmark, risks |
| [`docs/milestones/M1A_COMPARISON_PROCEDURE.md`](docs/milestones/M1A_COMPARISON_PROCEDURE.md) | How the owner compares the three candidates on the panel |
| [`docs/milestones/M0_FINAL_REPORT.md`](docs/milestones/M0_FINAL_REPORT.md) | **The M0 closure report**: objectives, timeline, defects, the reconciled acceptance matrix, measurements, owner acceptance, limitations, the locked baseline and M1 entry criteria |
| [`docs/milestones/M0_CLOSURE_CANDIDATE.md`](docs/milestones/M0_CLOSURE_CANDIDATE.md) | The closure candidate that preceded acceptance |
| [`docs/milestones/M0_FINAL_ACCEPTANCE.md`](docs/milestones/M0_FINAL_ACCEPTANCE.md) | The acceptance procedure the owner completed |
| [`docs/milestones/M0F_VISUAL_VALIDATION_3.md`](docs/milestones/M0F_VISUAL_VALIDATION_3.md) | Round 3, completed: the pixel-clock A/B |
| [`docs/milestones/M0F_TIMING_INVESTIGATION.md`](docs/milestones/M0F_TIMING_INVESTIGATION.md) | Round 3: hypothesis ranking after the pattern sweep, the corrected setup-window arithmetic, and the integer-divider feasibility assessment |
| [`docs/milestones/M0F_VISUAL_VALIDATION_2.md`](docs/milestones/M0F_VISUAL_VALIDATION_2.md) | Round 2, partly completed, with the pattern results recorded |
| [`docs/milestones/M0F_BLINK_INVESTIGATION.md`](docs/milestones/M0F_BLINK_INVESTIGATION.md) | Defect A: why the characters blinked, what was refuted along the way, and the staged-update fix |
| [`docs/milestones/M0F_SHIMMER_INVESTIGATION.md`](docs/milestones/M0F_SHIMMER_INVESTIGATION.md) | Defect B: four candidate causes for the shimmer, each with the pattern that tests it |
| [`docs/milestones/M0F_VISUAL_VALIDATION.md`](docs/milestones/M0F_VISUAL_VALIDATION.md) | Round 1, completed, with the owner's results recorded |
| [`docs/milestones/M0F_VISUAL_INVESTIGATION.md`](docs/milestones/M0F_VISUAL_INVESTIGATION.md) | Round-1 investigation: why the display looked dim and flashy, with how each prediction turned out |

**Engineering**

| Document | What it is for |
|---|---|
| [`docs/architecture/DISPLAY_ARCHITECTURE.md`](docs/architecture/DISPLAY_ARCHITECTURE.md) | The central investigation: five candidate architectures, why B won, and the fallbacks |
| [`docs/architecture/ARCHITECTURE.md`](docs/architecture/ARCHITECTURE.md) | System structure, layering, and every decision with its rationale |
| [`docs/architecture/MEMORY_BUDGET.md`](docs/architecture/MEMORY_BUDGET.md) | SRAM and flash, derived from the linker map rather than estimated |
| [`docs/hardware/HARDWARE_REFERENCE.md`](docs/hardware/HARDWARE_REFERENCE.md) | Board audit: full GPIO map, resource allocation, four discrepancies, ten open questions |
| [`docs/hardware/GPIO_SAFETY_AUDIT.md`](docs/hardware/GPIO_SAFETY_AUDIT.md) | Per-pin electrical safety audit: can this firmware harm the non-touch board? |
| [`docs/hardware/SOURCES.md`](docs/hardware/SOURCES.md) | Every source consulted, with URL, date and SHA-256 |
| [`docs/TOOLCHAIN.md`](docs/TOOLCHAIN.md) | Toolchain installation and build instructions |
| [`docs/architecture/POWER_AND_TIME.md`](docs/architecture/POWER_AND_TIME.md) | How LUMEN is powered and how it learns the time: USB now, battery evaluated in M7, and what happens when the clock is not trustworthy |
| [`docs/RISKS.md`](docs/RISKS.md) | 24 risks and the known limitations |
| [`docs/PROJECT_PLAN.md`](docs/PROJECT_PLAN.md) | M0 through M6 |
| [`docs/PROJECT_STATUS.md`](docs/PROJECT_STATUS.md) | Current state, updated as work proceeds |

---

## Constraints

These are not preferences. Changing one is the owner's decision.

1. C/C++ with the Raspberry Pi Pico SDK.
2. Prefer Cortex-M33. The Hazard3 RISC-V cores are unused.
3. **No overclocking.** 150 MHz is the rated maximum and the ceiling — note that
   Waveshare's own examples run at 240 MHz; we do not.
4. No external PSRAM required.
5. No additional electronics required.
6. Do not touch the charging circuitry.
7. Do not assume access to the physical board.
8. **Do not fabricate measurements.** Unmeasurable metrics are reported as
   unavailable, not guessed.
9. Do not modify unrelated repositories.
10. No remote pushes without explicit authorisation.
11. No M1 without human approval and successful physical validation.

An RTC backup cell is **optional**, never required — RTC retention was tested,
failed, and is deferred. Battery operation is evaluated in **M7**, after the
enclosure.

---

## Licensing

Project code: **MIT** — see [`LICENSE`](LICENSE).

Third-party components retain their own licences. The PIO scanout programs and
the ST7701S initialisation sequence are derived from Waveshare's demo package
under **BSD-3-Clause** and carry that notice. Full inventory:
[`THIRD_PARTY_LICENSES.md`](THIRD_PARTY_LICENSES.md).

Manufacturer datasheets, schematics and demo archives are **not** redistributed
here; `docs/hardware/SOURCES.md` records where to obtain them and the checksum
of each file consulted.
