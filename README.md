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

---

## Status

| | |
|---|---|
| **Milestone** | **M0 — Hardware Validation and Repository Initialization** |
| **Gate A** (software ready for physical validation) | **PASS** |
| **Gate B** (physical validation complete) | **PENDING** |
| **Next action** | **The board's owner runs [`docs/milestones/M0_PHYSICAL_VALIDATION.md`](docs/milestones/M0_PHYSICAL_VALIDATION.md)** |

Nothing in this repository has been run on hardware. 224 host-side tests pass
and the firmware compiles cleanly, which is a necessary but entirely
insufficient condition for anything. Every hardware-dependent claim is marked
PENDING.

| Measured so far | |
|---|---|
| Host tests | 224 passing, 2,590,121 assertions, clean under ASan/UBSan/LSan |
| Firmware flash | 78,148 B (0.47% of 16 MB) |
| Firmware SRAM | 474,944 B of 512 KiB (90.59%), **48.2 KiB free** |
| Framebuffer | 460,800 B (450 KiB) — 97% of static SRAM use |
| Computed refresh rate | 61.57 Hz |
| Actual frame rate | **unknown — needs hardware** |

---

## Quick start

```bash
scripts/setup_toolchain.sh      # install the pinned toolchain and SDK (~5 min)
scripts/verify_deps.sh          # confirm everything is present and pinned
scripts/run_tests.sh --asan     # 224 host tests, with sanitizers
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

Connect a serial terminal for a diagnostic console:

```
help · info · status · report · memory · uptime
display cycle | pause | test D01..D07
bench start | stop | report
rtc get | set YYYY-MM-DDTHH:MM:SSZ
sd status | test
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

`engine/` contains no Pico SDK headers at all. That is what lets 224 host tests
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
tests/       224 host-native tests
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
| [`docs/RISKS.md`](docs/RISKS.md) | 15 risks and the known limitations |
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
