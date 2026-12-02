# Project Status

**Updated: 2026-12-02**

| | |
|---|---|
| **Milestone** | M0 — Hardware Validation and Repository Initialization |
| **Sub-milestone** | M0-F — visual stability and brightness |
| **Gate A** | **PASS** |
| **Gate B** | **PENDING** |
| **M0** | **OPEN — awaiting physical visual validation** |
| **M1** | **NOT STARTED** |
| **Blocking** | The board's owner running `docs/milestones/M0F_VISUAL_VALIDATION.md` |

---

## Where things stand

The firmware **has** run on the owner's board. It brought the panel up, the
benchmark produced real figures (18.62 FPS application rate against D06, 61.58 Hz
measured refresh, 99.97 % render CPU, zero DMA errors), and the owner reported
one material visual defect: the picture looked **dim and flashy rather than
stationary**.

M0-F investigated that before changing anything and found two confirmed causes —
D06's deliberate 16–100 % day/night brightness ramp, and full-frame redraw taking
~54 ms against a 16.24 ms scanout period, which erases sprites for part of every
cycle. Seven controlled visual modes (V01–V07) now exist to test that explanation
on glass. Reasoning: `docs/milestones/M0F_VISUAL_INVESTIGATION.md`.

**The completed per-test matrix has not been returned to this repository.** No
individual test is recorded as passed here, the eighteen functional tests stay
PENDING, and so do the eleven visual criteria (S1–S5, A1–A6). The owner's
`bench` figures above are their report, not a result this repository verified.

On the software side: zero warnings under `-Werror`, 264 host tests with
3,423,622 assertions clean under AddressSanitizer, UndefinedBehaviorSanitizer and
LeakSanitizer, memory budget derived from the linker map with 47.9 KiB free
against a 16 KiB requirement, and `lumen-m0.uf2` built, checksummed and
reproducible.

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
| Visual diagnostics (M0-F) | V01–V07, independently selectable; localized dirty-region updates; `bl` / `fps` / `vsync` controls |
| Host tests | 264 passing |
| Validation package | 20-section owner guide, 18-test matrix; plus a 14-section visual guide with the V01–V07 comparison checklist |
| Documentation | 14 documents |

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
| Core 0 stack usable | 8,192 B | `__StackTop − __StackLimit`; spans both non-striped banks because core 1 is never started |
| UF2 size | 192,000 B | build output |
| Computed refresh rate | 61.57 Hz | `display_timing.h`, from the PIO loop counts |
| Computed scanout bandwidth | 28.4 MB/s | derived |
| Vertical blanking window | 925 µs | derived |

## Measured on hardware — owner-reported

From the owner's `bench report` after flashing v0.0.1-m0. Reported, not verified
here, and all against the D06 workload, which M0-F left untouched.

| Metric | Value |
|---|---|
| Application render rate | 18.62 FPS (53.7 ms period) |
| Worst-case render time | 53.919 ms |
| Render CPU utilisation | 99.97 % |
| Measured refresh rate | 61.58 Hz (16.24 ms) |
| DMA errors | 0 |

Zero DMA errors means the transfers completed. It is **not** evidence that the
picture was visually correct — the owner's report says it was not.

## Not measured — needs hardware

Visual stability of V01–V07, perceived brightness at each backlight step,
backlight polarity, tearing severity, panel colour accuracy, runtime heap use,
stack high-water mark, RTC accuracy and retention, microSD behaviour, 30-minute
stability, power-cycle recovery, and whether V05's localized updates leave any
trail or seam.

Every one of these appears in a validation matrix as PENDING.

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

1. **Owner:** flash the M0-F `dist/lumen-m0.uf2` and work through
   `docs/milestones/M0F_VISUAL_VALIDATION.md` (~35 minutes).
2. **Owner:** return the §11 comparison table, the serial log, photographs of
   V01/V02/V05/V07, and ideally a video of V04 then V05 — the V01-vs-V03 and
   V04-vs-V05 comparisons are what decide the outcome.
3. **Then:** either confirm the localized-update approach and fold it into the
   M1 renderer, or — if V01 itself is unstable or V02 is still dim with no
   software dimming — investigate the ST7701S initialisation, which this round
   deliberately did not touch.
4. **Also outstanding:** the completed 18-test functional matrix from
   `M0_PHYSICAL_VALIDATION.md`, which Gate B still needs.

**M1 does not begin until Gate B passes and the owner says so.**

---

## Top risks

| # | Risk | Severity |
|---|---|---|
| R1 | No schematic exists for the non-touch board; the pinout is assumed | High |
| R2 | The display path cannot be tested without hardware | High |
| R10 | Long-term stability unproven; 30 minutes is not weeks | High |
| R3 | 150 MHz may be insufficient (Waveshare use 240 MHz) | Medium — the owner measured 18.62 FPS at 150 MHz, above the 10 FPS floor but below the 20 FPS target, at 99.97 % CPU |
| R4 | Tearing may be objectionable | Medium |
| R5 | Performance may fall below 10 FPS | Low — 18.62 FPS measured on D06; a localized update path should raise it further |

Full register with mitigations: `docs/RISKS.md`.
