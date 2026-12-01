# Risk Register and Known Limitations

As of M0 Gate A. Risks are ordered by expected impact, not by probability.

Severity: **High** — could invalidate the architecture or block the milestone ·
**Medium** — would need rework · **Low** — inconvenient.

---

## R1 — No schematic exists for the non-touch board

| | |
|---|---|
| **Severity** | High |
| **Status** | Open, mitigated |

Waveshare publishes one wiki page and one schematic, both for the
RP2350-**Touch**-LCD-4. `https://www.waveshare.com/wiki/RP2350-LCD-4` and
`https://files.waveshare.com/wiki/RP2350-LCD-4/RP2350-LCD-4.pdf` both return
HTTP 404 (verified 2026-12-01).

Every pin assignment in this project therefore comes from the touch variant and
assumes the non-touch board is identical apart from the GT911 controller and its
two signals.

**If the assumption is wrong**, the display may not initialise at all, or may
initialise with scrambled colour channels.

**Mitigation.** The firmware scans the whole I2C bus on `info`/`report` and lists
every device found, including whether a GT911 is present. A board that differs
from the assumption announces itself on the first boot rather than failing
mysteriously. Physical tests P01–P07 settle it.

**If it fails.** Compare against Waveshare's own prebuilt `lcd_image.uf2`
(§17 of the validation guide). If theirs works and ours does not, the fault is
in our code. If neither works, the pinout differs and the board must be traced
by hand — or Waveshare support asked for the non-touch schematic.

---

## R2 — The display path cannot be tested without hardware

| | |
|---|---|
| **Severity** | High |
| **Status** | Open by nature |

The entire scanout chain — four PIO programs, the DMA configuration, the ST7701S
initialisation sequence, the clock divider, the porch timing — is unverifiable
on a host. 217 passing tests say nothing about it.

**Mitigation, in order of weight:**

1. The PIO programs and the init sequence are **copied from the vendor driver
   that ships working on this board**, deliberately with no functional changes.
   This is the strongest evidence obtainable without hardware.
2. Every derived quantity is asserted at compile time: the clock divider's exact
   representability, the porch arithmetic, the framebuffer size, the refresh
   rate's plausible range. A change that breaks an assumption fails the build.
3. `scanout_start()` returns a named error for each failure mode rather than
   panicking, so a failure is diagnosable from the serial log.
4. Everything except the display works independently of it — a dark panel still
   gives a working console, RTC and memory report.

**If it fails.** `DISPLAY_ARCHITECTURE.md` §5 has a fallback per failure mode.

---

## R3 — 150 MHz may be insufficient

| | |
|---|---|
| **Severity** | High |
| **Status** | Open |

Waveshare's examples run at **240 MHz** — a 60% overclock. Constraint 3 forbids
it. If the display genuinely needs it, we have a conflict between a constraint
and the hardware.

**Analysis suggests it does not** (`DISPLAY_ARCHITECTURE.md` §7):

- The PIO clock divider is **exactly** representable at 150 MHz
  (4.6875 = 4 + 176/256), so the pixel clock is exactly 16 MHz with no drift.
- The two plausible reasons Waveshare overclock — LVGL CPU headroom, and the
  mid-frame DMA re-arm deadline — do not apply to us. We do not run LVGL, and we
  deleted the mid-frame deadline by using a whole-frame transfer.

**Residual risk.** The analysis could be wrong in a way that only hardware
reveals: instantaneous divider jitter (±6.67 ns against a 62.5 ns pixel period)
might matter to this panel in a way the datasheet does not describe.

**If it fails.** Determine first whether the clock is actually the cause —
compare the vendor prebuilt (which runs at 240 MHz) with ours. **Changing
constraint 3 is the owner's decision, not ours.** Intermediate options exist
(e.g. a lower pixel clock at 150 MHz, trading refresh rate for timing margin)
and should be explored before asking.

---

## R4 — Tearing may be objectionable

| | |
|---|---|
| **Severity** | Medium |
| **Status** | Open, by design |

A single framebuffer cannot make updates atomic with respect to a scanout that
never stops. Two framebuffers would need 900 KiB on a 520 KiB part.

Why it is expected to be acceptable: LUMEN is a slowly-changing ambient scene,
dirty-region updates confine the exposure to the rectangles that changed (a few
percent of the panel), and a one-frame discontinuity at 61.6 Hz lasts 16 ms.

**Mitigation available but not yet implemented:** `scanout_estimated_line()`
reports where the beam is, so the renderer can draw behind it. Worth
implementing only if P07 says it is needed.

**P07 is written specifically to find out**, and asks the owner the design
question directly: would it bother you on an ornament on your desk?

---

## R5 — Performance may fall below 10 FPS

| | |
|---|---|
| **Severity** | Medium |
| **Status** | Open |

The D06 workload is sized to match the eventual product. If it cannot reach
10 FPS, the product as specified does not fit this board.

Reasons for optimism: the scanout DMA costs the CPU nothing, dirty regions
should cut per-frame writes by an order of magnitude versus a full redraw,
assets are in flash so there is no decompression, and the SRAM striping spreads
DMA and CPU accesses across four banks.

Reasons for caution: `draw_indexed()` is currently written for obvious
correctness at every clip boundary rather than for speed — it iterates
destination pixels and samples the source, with a divide per axis per pixel. It
has not been optimised at all. And the real cost of DMA bus contention is
unmeasured.

**If it fails.** Profile before changing anything. The blitter has easy
headroom: 32-bit paired writes, hoisting the source-row pointer out of the inner
loop, run-length skipping of transparent spans. Only if the limit turns out to
be memory bandwidth rather than instruction count does the architecture need
revisiting. **The 10 FPS floor will not be lowered to make a result pass.**

---

## R6 — microSD filesystem write is not implemented

| | |
|---|---|
| **Severity** | Low |
| **Status** | Accepted, deferred to M0-F |

A deliberate decision, not an oversight. The alternative was an untested
from-scratch FAT32 writer whose failure mode is corrupting the owner's card.
The brief makes P14 optional and allows deferral unless the architecture needs a
card; Architecture B does not.

Read-only block-level support **is** implemented, so `sd status` works. The
safety policy is implemented and host-tested against mocks. Full rationale in
`firmware/storage/sd_card.h`; scope in `docs/milestones/M0.md` §7.

---

## R7 — No mechanical drawing exists

| | |
|---|---|
| **Severity** | Medium (for M6 only) |
| **Status** | Open, blocks M6 |

Waveshare publishes board dimensions only as a wiki *image*. No DXF, STEP or
dimensioned PDF is available. Mounting-hole positions and board thickness are
not published at all.

**This document deliberately records no board dimensions**, because a guessed
dimension produces an enclosure that does not fit — and a 3D print is only
cheap if you print it once.

**Resolution.** Either physically measure the owner's board (callipers, and
ideally a photograph of the back on graph paper), or ask Waveshare support for a
mechanical drawing. Must happen before M6 design work begins.

---

## R8 — Backlight polarity is unverified

| | |
|---|---|
| **Severity** | Low |
| **Status** | Open |

Waveshare's driver computes the PWM compare level as `wrap/100 × (100 − percent)`,
implying an active-low control input. We reproduce their formula exactly rather
than deriving polarity from the schematic.

**If inverted**, the panel still lights — D07's five brightness steps simply run
backwards. Cosmetic, and a one-line fix. **P15** asks the owner explicitly which
direction the brightness goes.

---

## R9 — RTC retention cannot be verified

| | |
|---|---|
| **Severity** | Low |
| **Status** | Open by nature |

There is a backup connector footprint (`BAT1`) but no way to detect whether a
cell is fitted, and no way to test retention without physically removing power
with one installed.

`rtc_backup_battery_detectable()` returns `false` as a compile-time constant so
the impossibility is explicit at every call site rather than implied by absence.

**Consequence for the product:** LUMEN must behave sensibly when the clock is
lost. The firmware already distinguishes `OSCILLATOR_STOPPED` from `VALID`, so
M4's day/night cycle can fall back to a default rather than believing a stale
time. **P16** is optional and needs a cell.

---

## R10 — Long-term stability is unproven

| | |
|---|---|
| **Severity** | High (for the product) |
| **Status** | Open |

LUMEN is meant to run for weeks unattended. The longest planned test is 30
minutes (**P17**), which is three orders of magnitude short of "weeks".

Things that pass in 30 minutes and fail in weeks: slow memory leaks, counter
wraps, thermal drift, flash wear from state persistence, and accumulated
floating-point or fixed-point error in the simulation clock.

**Partial mitigations already in place:** no dynamic allocation after init (so
there is nothing to leak); `time_us_64()` throughout, so the 71.6-minute 32-bit
wrap cannot bite; P17 reports heap free before and after so a leak shows as a
decline; integer-only scene arithmetic with no accumulating error.

**Not yet addressed.** A multi-day soak test belongs in M5. P17 is a necessary
first filter, not sufficient evidence.

---

## R11 — Core 1 is unused and untested

| | |
|---|---|
| **Severity** | Low |
| **Status** | Accepted |

M0 runs entirely on core 0. Core 1's stack is reserved (4 KiB in `SCRATCH_X`)
but the core is never started, so its usage is reported as **UNAVAILABLE**
rather than 0.

Starting it would introduce shared-state synchronisation for a problem that does
not exist yet. If M1's measured render rate turns out to need it, the obvious
split is simulation on core 1 and rendering on core 0 — but that decision should
follow a measurement, not precede one.

---

## R12 — PSRAM population is unknown

| | |
|---|---|
| **Severity** | Low |
| **Status** | Open, does not block |

Footprint U11 exists on `QSPI_SS2` (GPIO47). Whether a chip is fitted on the
owner's board cannot be determined from documentation.

Constraint 4 forbids requiring it and Architecture B does not need it. GPIO47 is
left unconfigured. Resolution, if ever needed: visually inspect U11.

---

## R13 — The host toolchain needed a workaround

| | |
|---|---|
| **Severity** | Low |
| **Status** | Resolved, documented |

This build host runs glibc 2.26; the published Arm toolchain requires 2.27+. The
compiler driver runs but `ld` and `as` fail at the point of use, producing a
confusing error well downstream.

`setup_toolchain.sh` detects it and invokes `patch_toolchain_glibc.sh`, which
retargets the toolchain's *host* binaries at a newer glibc already present. The
generated ARM code is unaffected; `verify_reproducible.sh` confirms output is
byte-identical across clean builds.

**Residual risk:** a different host with a different glibc arrangement may need a
different workaround. `verify_deps.sh` tests the linker specifically — not just
the compiler driver — so the failure is caught early with a clear message rather
than mid-build.

---

## R14 — The ST7701S init sequence is not understood

| | |
|---|---|
| **Severity** | Medium |
| **Status** | Accepted |

The sequence contains gamma tables (`0xB0`, `0xB1`), charge-pump levels, and
panel-specific gate and source timing (`0xE0`–`0xED`) that are **not derivable
from the ST7701S datasheet**. They are tuned for this specific panel module by
its manufacturer, and no panel module datasheet is published.

They are copied verbatim and will stay that way. Consequences:

- We cannot adjust gamma, colour temperature or contrast with confidence.
- If a future board revision uses a different panel module, the sequence may be
  wrong and we would have no way to derive a correct one.
- Any observed colour or brightness anomaly in P03/P04 cannot be fixed from
  first principles; it would need Waveshare support.

Accepted because the alternative — guessing at charge-pump voltages on hardware
we cannot measure — risks damaging the panel.

---

## R15 — DMA/PIO underruns cannot be counted

| | |
|---|---|
| **Severity** | Low |
| **Status** | Accepted, reported honestly |

The RP2350 PIO has no TX-FIFO-underrun status bit. Because the `rgb` program uses
a blocking `pull`, an underrun stalls the state machine rather than emitting a
wrong pixel — the visible effect is a short horizontal smear, which the operator
sees but the firmware cannot detect.

`scanout_underruns_observable()` returns `false` and the reports say
**UNAVAILABLE**, not zero. The distinction matters: "0 underruns" would be a
false reassurance.

DMA *bus errors* are a different thing and **are** counted, from the channel's
error flags.

---

## Known limitations summary

Not risks — things that are simply true and should not surprise anyone.

| Limitation | Note |
|---|---|
| No external static analyser was run | `clang-tidy` unavailable on this host. GCC's full warning set with `-Werror`, plus ASan/UBSan/LSan, is what was used. |
| macOS is untested | Expected to work; not claimed. |
| No hardware-in-the-loop CI | Everything hardware-dependent requires the owner. |
| Percentiles are quantised to 500 µs | Histogram buckets. Reported as upper bounds, so never understating. |
| CPU load is an estimate | Render time ÷ wall time, excluding interrupt time. Labelled as an estimate everywhere it appears. |
| Stack high water is a lower bound | Paint-pattern scanning cannot see a write that happened to match the pattern. |
| D06 approximates, not replicates, the eventual workload | Geometric placeholders with the right *shape* of cost (tile count, sprite count, transparency, animation, palette work), not the real artwork. |
| The firmware contains no touch support at all | Intentional. The non-touch board is the target. |
| Flash is 0.45% used | Not a limitation; recorded so nobody optimises flash. |
