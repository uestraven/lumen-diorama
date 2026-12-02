# Project Status

**Updated: 2026-12-01**

| | |
|---|---|
| **Milestone** | M0 — Hardware Validation and Repository Initialization |
| **Gate A** | **PASS** |
| **Gate B** | **PENDING** |
| **M0** | **IN PROGRESS — awaiting physical validation** |
| **M1** | **NOT STARTED** |
| **Blocking** | The board's owner running `docs/milestones/M0_PHYSICAL_VALIDATION.md` |

---

## Where things stand

The software side of M0 is complete. The firmware compiles with zero warnings
under `-Werror`, 264 host tests pass with 3,423,622 assertions and are clean
under AddressSanitizer, UndefinedBehaviorSanitizer and LeakSanitizer, the memory
budget is derived from the linker map with 47.9 KiB free against a 16 KiB
requirement, and `lumen-m0.uf2` is built and checksummed.

**No part of it has run on hardware.** Eighteen physical tests are defined and
all eighteen are PENDING.

---

## Completed

| Area | Result |
|---|---|
| Repository and structure | Initialised, branch `main` |
| Toolchain | Arm GNU 14.2.Rel1 (SHA-256 verified), Pico SDK 2.3.1 (tag-pinned), TinyUSB initialised |
| Scripts | 11, covering setup, verification, build, test, packaging, reproducibility and hygiene |
| Hardware audit | Complete to the limit of published documentation; 4 discrepancies, 10 open questions |
| GPIO map | All 48 pins, cross-checked between the schematic and the vendor BSP |
| Display architecture | 5 candidates evaluated, Architecture B selected with fallbacks per failure mode |
| Memory budget | Derived from the ELF, enforced at build time |
| Diagnostic firmware | D01–D07, benchmark, RTC, read-only microSD, 17-command serial console |
| Host tests | 264 passing |
| Validation package | 20-section owner guide, 18-test matrix |
| Documentation | 12 documents |

## Measured

| Metric | Value | How |
|---|---|---|
| Host tests | 264 passing / 0 failing | `scripts/run_tests.sh --asan` |
| Assertions | 3,423,622 | test harness |
| Firmware flash | 87,852 B (0.52% of 16 MB) | `arm-none-eabi-size` |
| Firmware SRAM, static | 475,236 B (90.64% of 512 KiB) | linker map |
| — framebuffer | 460,800 B | `nm`, symbol size |
| — everything else | 14,436 B | derived |
| Free SRAM | 49,052 B (47.9 KiB) | derived |
| Uncommitted after the 16 KiB margin | 32,668 B (31.9 KiB) | derived |
| Core 0 stack reserved | 4,096 B | `SCRATCH_Y`, raised from the SDK's 2 KiB default |
| UF2 size | 192,000 B | build output |
| Computed refresh rate | 61.57 Hz | `display_timing.h`, from the PIO loop counts |
| Computed scanout bandwidth | 28.4 MB/s | derived |
| Vertical blanking window | 925 µs | derived |

## Not measured — needs hardware

Frame rate, render time distribution, actual refresh rate, runtime heap use,
stack high-water mark, DMA error count, tearing severity, panel colour accuracy,
backlight polarity, RTC accuracy and retention, microSD behaviour, 30-minute
stability, power-cycle recovery.

Every one of these appears in the validation matrix as PENDING.

---

## Deferred

| Item | Why | Blocks M0? |
|---|---|---|
| microSD filesystem write (M0-F) | An untested from-scratch FAT32 writer risks the owner's card for an optional test. Policy implemented and host-tested; only the backend is absent. | No |
| External static analysis | `clang-tidy` unavailable on this host. GCC's full warning set plus sanitizers used instead. | No |
| macOS verification | No macOS host available. Expected to work; deliberately not claimed. | No |
| Beam-following rendering | Only worth implementing if P07 shows tearing is objectionable. | No |
| Core 1 | No shared-state problem exists yet. Revisit when M1 measurements justify it. | No |
| Enclosure measurement | No published dimensions. Blocks M6, not M0. | No |

---

## Immediate next steps

1. **Owner:** flash `dist/lumen-m0.uf2` and work through
   `docs/milestones/M0_PHYSICAL_VALIDATION.md`.
2. **Owner:** return the completed matrix, the serial log, photographs of
   D01–D05 and D07, and ideally a video of D05.
3. **Then:** assess against Gate B. Either approve the architecture and begin
   M1, or document the failure and propose a corrective sub-milestone.

**M1 does not begin until Gate B passes and the owner says so.**

---

## Top risks

| # | Risk | Severity |
|---|---|---|
| R1 | No schematic exists for the non-touch board; the pinout is assumed | High |
| R2 | The display path cannot be tested without hardware | High |
| R3 | 150 MHz may be insufficient (Waveshare use 240 MHz) | High |
| R10 | Long-term stability unproven; 30 minutes is not weeks | High |
| R5 | Performance may fall below 10 FPS | Medium |
| R4 | Tearing may be objectionable | Medium |

Full register with mitigations: `docs/RISKS.md`.
