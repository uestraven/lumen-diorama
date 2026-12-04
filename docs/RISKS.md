# Risk Register and Known Limitations

As of M0-F round 2, after the owner's first physical visual validation. Risks
are ordered by expected impact, not by probability.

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

**Mitigation.** A focused electrical-safety audit of every pin the firmware
configures is in `docs/hardware/GPIO_SAFETY_AUDIT.md`. Its conclusion: **no path
to electrical damage can be constructed from the available documentation**, and
the realistic failure mode across every category is a non-functional display
with a diagnostic serial log. Three concrete changes came out of it — GPIO47
driven high, microSD bus init made lazy, backlight off until scanout runs.

The firmware also scans I2C1 and reports every device found. **That is a hint
about one bus, not proof of pinout equivalence**: it covers GPIO6 and GPIO7 and
says nothing about the other 23 configured pins. An earlier revision of this
register claimed a differing board would "announce itself"; that over-claimed.
Physical tests P03–P07 are the actual evidence.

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
on a host. 264 passing tests say nothing about it.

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
| **Status** | Accepted, deferred. **Now also gated on owner authorisation** — a card with the owner's data on it is installed |

A deliberate decision, not an oversight. The alternative was an untested
from-scratch FAT32 writer whose failure mode is corrupting the owner's card.
**That hypothetical card now exists**: a 32 GB card was fitted on 2026-12-03,
which makes the original reasoning stronger rather than weaker. Write support
waits for proven read paths **and** explicit owner authorisation.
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

M0 runs entirely on core 0, and because core 1 is never started no stack
section is placed in `SCRATCH_X` at all: `__StackLimit` sits at that bank's
base, so core 0's stack spans both non-striped banks contiguously — **8 KiB**.
Core 1's own usage is reported as **UNAVAILABLE** rather than 0. Starting core 1
in M1 would place its stack in `SCRATCH_X` and halve core 0's to 4 KiB; see
`docs/architecture/MEMORY_BUDGET.md`.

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

## R16 — Scanout recovery depends on code that has never run

| | |
|---|---|
| **Severity** | Medium |
| **Status** | Open |

The pre-validation review found that the original implementation counted DMA bus
errors but never cleared them — and RP2350 datasheet §12.6.7.1 states the DMA
"refuses to restart the offending channel until its error status is cleared".
A single bus error would therefore have frozen the display permanently while the
firmware carried on reporting healthy frame counts.

That is fixed: the handler now follows the documented recovery procedure, and
`scanout_health_check()` provides a second line of defence for a stall the
handler fails to clear.

**The residual risk is that none of this recovery code has ever executed.** A
bus error on a correctly configured channel reading from SRAM should not happen
at all, which means the path is both unlikely to be needed and unlikely to have
been exercised by the time it is. It cannot be tested without deliberately
inducing a fault, which is not worth doing on the owner's only board.

**Mitigation:** `stall recoveries` is reported by `status` and `report`, so if
the path ever runs it is visible rather than silent. A non-zero count is a
finding even when the display looks fine.

---

## R17 — The published display geometry belongs to a different product

| | |
|---|---|
| **Severity** | Medium (M6 only) |
| **Status** | Open, documented |

The wiki's `Display Size` (`Φ53.28mm`) and `Pixel Pitch` (`0.111mm`) rows for
the 4-inch board are **byte-identical to the 2.1-inch product's**, where
Φ53.28 mm is the diameter of a round panel (2.1 inch = 53.34 mm, and
53.28 / 480 = 0.111 exactly). Both rows are copy-pasted and do not describe this
board. A 53.28 mm square would have a 2.97-inch diagonal, contradicting the
four-inch designation on its own.

An earlier revision of `HARDWARE_REFERENCE.md` **derived a 53.28 mm square
active area from these figures**. That was a fabricated dimension and has been
withdrawn. No display or board dimension is now recorded anywhere in this
project.

**Not a blocker for firmware validation** — the firmware addresses the panel in
pixels, and 480 × 480 is independently corroborated by the schematic and by
`0xC0` LNESET in the initialisation sequence. **It is a blocker for M6**, and
compounds R7.

**Resolution:** physical measurement, or a mechanical drawing from Waveshare
support. The pixel pitch cannot be used as a shortcut.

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
| Flash is 0.52% used | Not a limitation; recorded so nobody optimises flash. |

---

## R18 — A localized update can expose a half-finished frame

| | |
|---|---|
| **Severity** | High, corrected |
| **Status** | **Fix physically validated by the owner** at 30 FPS; adopted as the production baseline |

The RGB interface has no frame memory, so the scanout DMA reads the framebuffer
continuously and any sequence of writes is visible in whatever intermediate
states it passes through. The first localized implementation restored the
background under each character and redrew the characters afterwards, so between
those passes the framebuffer held a frame with the characters missing. The owner
saw them blink several times a second in V07.

**Mitigation.** A dirty region is composed complete - including every character
covering it - in an 11,520-byte staging buffer and copied in whole, so the
framebuffer transitions directly from old content to new. Host-tested for
atomicity after every band copy. See `docs/milestones/M0F_BLINK_INVESTIGATION.md`.

**Validated.** The owner reported the staged path "worked flawlessly" at 30 FPS
with no objectionable blinking, across 1,827 updates and 3,514 panel frames with
zero DMA errors and zero stall recoveries.

**Residual.** The framebuffer-write interval was in the truncated part of the
log and is still not known as a number; the residual in the reported breakdown
bounds it from above but does not measure it. Beam-wait time was counted but not
totalled, which is now fixed. See `M0_CLOSURE_CANDIDATE.md` §2.

---

## R19 — Fine shimmer on detailed imagery, cause unknown

| | |
|---|---|
| **Severity** | Medium to High - affected the product's whole purpose |
| **Status** | **Practically corrected.** Mechanism not independently proven. |

The owner reports a fine shimmer across detailed imagery that is present when
the framebuffer is provably not being written, is unaffected by backlight
brightness, and is absent from flat colour fields. After the owner's pattern sweep the candidates rank:
marginal RGB data setup time (leading), DMA starvation (untested), panel
inversion interacting with the stripe period (plausible, needs a data sheet we
do not have), coupling into the two undriven panel inputs (weakened - severity
does not track the number of switching data lines), and panel inversion on
mid-tones (refuted - all three uniform grays are clean). See
`docs/milestones/M0F_TIMING_INVESTIGATION.md`.

**Corrected in firmware.** The owner's pattern sweep refuted panel inversion on
mid-tones and weakened the undriven-input hypothesis; the remaining candidate
was the fractional clock divider, and switching to an integer divider (15 MHz,
`pclk 15`) eliminated the visible shimmering. That configuration is now the
production baseline.

**What is not claimed:** that the electrical mechanism has been proven - no
oscilloscope was used - or that panel timing compliance has been demonstrated -
the ST7701S data sheet is not available. Panel inversion interacting with the
stripe period was never excluded as a contributor. The artefact is gone; why it
was there rests on arithmetic that matched the outcome, which is weaker than a
measurement and is recorded as such.

**Strengthened by M1-A, but still not proven.** Three 480×480 backgrounds far
more detailed than any pattern in the M0-F sweep - 15,870 and 15,168 distinct
colours in B and C, a 251-colour palette in A - were each held on the panel at
the production 15 MHz clock, and the owner reported all three **perfectly
stable** with no shimmer. Detail is what provoked the original artefact, so this
is the most demanding test the artefact has survived. It remains observation
across a harder set of images, not a measurement of the mechanism.

---

## R20 — Running at the rated 150 MHz halves the data setup margin

| | |
|---|---|
| **Severity** | Medium |
| **Status** | Accepted; a consequence of R3's decision, now quantified |

The divider 150/32 = 4.6875 is exactly representable but is not an integer, so
the hardware alternates between 4 and 5 system cycles per state-machine cycle.
The PCLK low phase is one state-machine cycle and is the window the panel's data
has to settle in, so that window alternates by exactly one system clock - 6.7 ns
- in a pattern repeating every 8 pixels. At the most likely latency the short
window is about **zero**.

An earlier revision of this entry said the data-to-clock delay varied because
the state machine sampled PCLK at a drifting phase, and quoted "roughly 11 ns".
Both were wrong; `docs/milestones/M0F_TIMING_INVESTIGATION.md` §3 has the
correction and `tests/test_scanout_timing.cpp` now checks the arithmetic.

The project does not overclock, so the remedies are a lower pixel clock at the
rated frequency (divider 5, implemented and selectable with `pclk 15`), an
asymmetric PCLK duty cycle in the PIO program (costed, not implemented), or pad
drive strength. The ST7701S's required setup time is unknown to this project, so
none of these figures can be called a violation - only a difference between
configurations.

---

## R21 — The RTC cannot retain time without a backup cell

| | |
|---|---|
| **Severity** | Low for M0, Medium for the product |
| **Status** | **Physically tested, FAILED, and explicitly DEFERRED by owner decision.** Not passed. A limitation of the board as delivered, not a firmware defect. |

The PCF85063A has a single supply pin and keeps time only while powered. This
board brings a backup supply in on `BAT1` (SH1.0 2-pin, through a 1N5819 diode
and a 100 kΩ resistor). With nothing fitted there, removing USB power stops the
oscillator, the chip sets its oscillator-stop flag, and the time is lost.

The owner's round-3 log reports exactly that. **A firmware audit found no
defect:** boot writes only Control_1 and never the seconds register, so it
cannot clear the flag or disturb a running clock; `rtc set` clears the flag and
verifies that it cleared. `M0_CLOSURE_CANDIDATE.md` §6 has the audit item by
item.

**Resolved as a decision, not as a fix.** The owner tested retention, it failed,
and the owner has deferred it: **RTC backup hardware is optional provided a
reliable date/time configuration mechanism exists.** Recorded in
`docs/architecture/POWER_AND_TIME.md`. It does not block M0 - retention was
always optional physical test P16, not a Gate B requirement.

**The product consequence is now an architecture, not an open question.** At
startup the firmware decides whether the RTC holds trustworthy time; if not, the
diorama runs in **fallback daytime operation with no real-world
synchronisation** and adopts a valid time the moment one is supplied, with no
menu and no prompt. A configuration mechanism is available beside the diorama -
USB serial now, a desktop utility or an enclosure control to be evaluated in
M7 - rather than presented in it.

**One earlier recommendation of this register's was overruled, correctly.** A
previous revision recommended flash-persisted time as the default. The owner's
rule is that a persisted timestamp is **never** presented as trustworthy current
time after an unknown interruption, because it is only a lower bound - the
outage could have been seconds or months, and a confidently wrong clock is worse
than an unsynchronised one. Persisted time may still be used as a monotonic
floor, for event ordering and for elapsed-time minima; see
`POWER_AND_TIME.md` §3.

**Battery operation would reduce the frequency, not remove the need.** With a
cell fitted the 3V3 rail stays up when USB is unplugged, so the clock survives
until the battery goes flat. Evaluated in M7, where constraint 6 - do not modify
charging circuitry - has to be resolved first.

---

## R22 — An incremental build is not always byte-identical to a clean one

| | |
|---|---|
| **Severity** | Medium - it undermines the published checksum, not the firmware |
| **Status** | Mitigated; root cause not identified |

Found while packaging the M0 closure candidate. Two clean builds in separate
directories agreed with each other and with a clean rebuild of the normal build
directory, and all three differed from the artifact produced by an *incremental*
build at the same commit with the same clean working tree and equivalent CMake
caches.

**Why it matters.** The published SHA-256 is meant to be a checksum anyone can
reproduce from the source. `scripts/verify_reproducible.sh` compares two clean
builds to each other, so an artifact packaged from an incremental build was
never actually inside its scope - the two agreeing told us nothing about the
file being shipped. In earlier rounds they happened to coincide.

**Mitigation.** `scripts/package_release.sh` now deletes the firmware build
directory before building, so the published artifact is by construction the one
a clean build produces, and the reproducibility check covers it.

**Not diagnosed.** Something in the build graph does not force a rebuild that a
clean configure does - a plausible candidate is a generated header whose
consumers do not depend on it, but this has not been chased down. It does not
affect the firmware's correctness: every build is a valid build of the source at
that commit. It affects only whether a third party can reproduce the exact
bytes.

---

## R23 — Battery operation is unspecified, and one prerequisite is unresolved

| | |
|---|---|
| **Severity** | Low now, Medium at M7 |
| **Status** | Open by design; evaluation deferred to M7 |

The owner has decided LUMEN should ultimately support rechargeable battery
operation *or* continuous USB power with a date/time configuration mechanism.
Battery operation is evaluated in M7 and nothing is selected before its
specifications are verified: connector pinout and polarity, the CS8501's
programmed charge current, power-path behaviour at plug-in, voltage monitoring,
chemistry, capacity, physical size, thermal behaviour in a closed enclosure, and
the protection and charge-termination arrangements.

**Two specific hazards, recorded now so they are not met as surprises:**

1. **Discrepancy D4 is still unresolved.** The vendor BSP says the battery ADC
   is GPIO41; the schematic labels GPIO41 as `IMU_INT1`. One is wrong, nobody
   has measured which, and battery monitoring depends on the answer.
2. **Constraint 6 conflicts with M7's scope.** It forbids modifying charging
   circuitry. Evaluating, measuring and connecting a cell to the existing
   connector are compatible with it; modifying the circuit is not, and needs the
   owner to relax it explicitly rather than someone deciding mid-implementation.

A lithium cell in an ornament that runs unattended for weeks is a safety
question, not only an engineering one. M7's first output is a decision about
whether to proceed at all.

---

## R24 — Heartbeat logging reports the diagnostic test, not the active visual mode

| | |
|---|---|
| **Severity** | Low — cosmetic, but it misleads in the evidence channel |
| **Status** | **Closed** in the M1-A firmware. Still present in the accepted M0 binary, deliberately |

`console_periodic()` prints its periodic heartbeat as:

```
[uptime] test=<name> phase=n/m panel_frames=... dma_err=... heap_free=...
```

The `test=` and `phase=` fields come from the D01–D07 sequencer. The production
baseline boots into a visual mode, which **suspends** that sequencer - `main.cpp`
only calls `runner_tick()` when no visual mode is active - so the sequencer's
state is frozen at whatever it held at boot. The heartbeat therefore reports a
stale test name and phase while the living landscape is what is actually on
screen.

`panel_frames`, `dma_err` and `heap_free` in the same line are live and correct,
so no measurement in this project is affected. What is affected is a reader of
the log believing the board was running D01 when it was running V07.

**Not fixed in the accepted artifact, on purpose.** The owner physically
accepted a specific binary and it is preserved byte-for-byte; changing it to
correct a log label would produce an unaccepted build. First item of
post-closure housekeeping: the heartbeat should report the active visual mode
when one is selected, and the sequencer's state only when it is actually
running.

**Fixed in M1-A.** `describe_active_workload()` now produces the label and
**both** the heartbeat and `status` call it, so the two cannot disagree. The
`switch` over `VisualMode` is exhaustive with no `default`, which makes
`-Wswitch-enum` reject a new mode that nobody labelled — and that has already
failed the build twice, once for the benchmark mode and once for the candidate
mode. `releases/v0.1.0-m0/` still contains the original behaviour and is not
modified.

---

## R25 — The ten-character application rate at 30 FPS has never been measured

| | |
|---|---|
| **Severity** | Medium — it is the figure that would settle whether the 30 FPS target survives ten characters |
| **Status** | **ADDRESSED IN CODE, NOT CLOSED**, 2026-12-04. A genuinely paced mode now measures and prints an application frame rate against a requested one; **no capture has been supplied** |

### Why it could not be measured before, and what changed

The environment mode is **not frame-paced**: `visual_tick()`'s `kEnvironment`
branch returns before the deadline check, so the loop runs free and the only
rate worth quoting from it is `drawn / elapsed`. There was no mode in which a
requested rate was a limit the firmware enforced.

`VisualMode::kMovingObjects` enforces its deadline. `obj_step()` returns -1 when
a step is not due; a step that became due while the previous one was still
running is counted as a **missed deadline** with its overrun recorded. `scene
report` prints requested FPS, achieved rate (`steps / elapsed`), drawn rate
(`steps that wrote / elapsed`), missed deadlines, worst overrun and the worst
update beside the 33,333 us budget.

**Closable by one `scene report` from the board.** Until then the figure exists
and has never been read.


The owner's M1-A benchmark log was **truncated before the achieved application
rate**. Everything either side of it survived: mean update 21,389 µs, worst
39,097 µs, framebuffer write worst 668 µs, 0 DMA errors, 0 stall recoveries.

**The rate has not been reconstructed and must not be.** It is not derivable
from the mean update duration, because the mean says nothing about how the
pacing loop actually behaved, and an estimate dressed as a measurement is worse
than a gap. `docs/milestones/M1A_PHYSICAL_VALIDATION.md` §2 records it as
unavailable.

What is known from the durations: the mean fits the 30 FPS budget (33,333 µs)
and the worst does not, while the worst fits the 20 FPS budget (50,000 µs). A
worst case inside the 20 FPS budget is **consistent with** sustaining 20 FPS and
is **not a measurement of it** — one slow update says nothing about how often
slow updates occur.

**Mitigation:** `visual bench` then `visual bench status` on the next physical
session, with the full block captured. Until then the 30 FPS figure remains a
provisional target, which is what it has always been.

**Still open after four physical sessions**, and now broader: no application
rate has been reported for the ten-character workload *or* for any
environmental build. Every outstanding measurement is collected in
`docs/milestones/M1A_OUTSTANDING_VALIDATION.md`, which exists so a future claim
cannot cite a figure that was never taken.

---

## R26 — Free heap figures disagree between the linker map and the firmware

| | |
|---|---|
| **Severity** | Low — no conclusion depends on it, and the reserve is untouched |
| **Status** | **CLOSED 2026-12-04**, and **independently corroborated** by the partial fourteen-element capture: 487,040 B runtime against 489,080 B from the map is **exactly 2,040 B** again, and 37,248 B runtime free heap against the script's 35,208 B is the same 2,040 B. The offset is a property of the two accounting methods, not of one build. `M1A_E06A_TELEMETRY.md` §3 |

### The explanation

At twelve elements the discrepancy is **2,040 B**, and the arithmetic is exact:

| | |
|---|---|
| `scripts/check_memory.py`, "total static" | **488,816 B** — the **sum of section sizes** placed in the main 512 KiB region: `.bss` 477,880 + `.data` 8,616 + **`.heap` 2,048** + `.ram_vector_table` 272 |
| Firmware, "static below heap" | **486,776 B** — `__end__ − 0x20000000`, from the linker symbol at run time |
| **Difference** | **2,040 B** |

And `__end__` = `__bss_end__` = **`0x20076D78`**, which is **exactly where the
`.heap` section begins**.

> **`+2,048 − 8 = 2,040`.**
>
> The script counts the SDK's **2,048-byte `.heap` section as static**, because
> it is a section placed in the RAM region. The firmware measures to `__end__`,
> which sits **below** `.heap`, so it does not count it.
>
> In the other direction, the firmware's address arithmetic includes **8 bytes
> of inter-section alignment padding** that summing section sizes misses. **That
> 8 B is the recurring discrepancy first seen at E01.**

| | |
|---|---|
| **Is either figure wrong?** | **No.** They answer different questions — "how much is reserved" and "how much lies below the heap" |
| Which is conservative | **The script's**, by 2,040 B, so the safety-margin gate errs on the safe side. That is the right direction for a budget check |
| The original 116 B | A different section layout at M1-A static; the **mechanism** is the same, and the 8 B component recurs exactly |
| What was never needed | The heap base and limit addresses the firmware prints. **They were not supplied and the risk closed without them** |

### The original entry, kept for the record

`M1A_STATIC_COMPARISON.md` §7 predicted 38,384 B free in the heap region, from
the linked image. The owner measured **38,268 B** — 116 bytes less.

**The cause is not established.** Lazily allocated stdio buffering on first
serial output, or an allocation made during console use before `memory` ran,
are both plausible and neither is confirmed. Heap **used** reads 0 B in the same
report, which makes the discrepancy harder to explain rather than easier.

It is recorded rather than dismissed because an unexplained memory figure is
the kind of thing that turns out to matter during M5's long-run stability work.
It is 0.3% of the free region and does not approach the 16 KiB reserve.

**Mitigation:** when the heap report is next touched, have it print the heap
region's base and limit alongside the free figure, so a discrepancy can be
attributed instead of guessed at.

**A second, smaller instance, 2026-12-03.** E01 added **28 B** of static state
(a phase tracker and two flags), and the measured heap region shrank by **20 B**
— 38,268 B before, **38,248 B** after. The 8-byte difference is almost certainly
alignment or section padding, but *almost certainly* is not a measurement. Two
unexplained discrepancies of the same kind in the same report is the argument
for printing the base and limit rather than only the free figure.

---

## R27 — The published v0.2.0 tag message carries a wrong checksum abbreviation

| | |
|---|---|
| **Severity** | Low — documentation only; no artifact is affected |
| **Status** | Accepted as a permanent erratum. The tag will not be rewritten |

The published `v0.2.0-m1a-static` tag message states that the archived M0
artifact "still checksums to `605913cb…f30b`". The true value is
`605913cb5873e3ddd201fcf446dc83e6c6ba3f00b69828a65e42911cd4299fca` — it ends
`d4299fca`. The owner caught it; the abbreviation had propagated through five
documents.

**The tag is not being rewritten.** It is published, and rewriting a published
tag means anyone who already fetched it silently holds a different object under
the same name — a worse failure than a documented erratum. The abbreviation is
corrected everywhere in the repository and the erratum is recorded in
`releases/v0.2.0-m1a-static/README.md`.

The M0 artifact was never in doubt. It was re-verified in full and matches its
manifest exactly, 243,712 bytes.

**Mitigation, adopted:** **full-length checksums everywhere, or none.** A wrong
abbreviation looks exactly like a right one and survives review indefinitely; a
wrong 64-character hash does not. `assets/M1A_SUBMISSION.md` carries the policy
note.

---

## R28 — SD bus traffic may disturb the scanout, and an underrun cannot be counted

| | |
|---|---|
| **Severity** | **High if real** — it would decide whether the microSD card is usable at all while the panel is live |
| **Status** | Open, unmeasured. The gate of `docs/milestones/M1B_STORAGE_FEASIBILITY.md` (task S9) |

The scanout DMA reads SRAM continuously at up to **30 MB/s** during active
pixels, 26.6 MB/s averaged over the frame, and it can never stop — the RGB
interface has no frame memory. An SD driver writing blocks into SRAM adds a
second bus master competing for the same striped banks.

If that contention extends the scanout DMA's read latency far enough, the PIO
TX FIFO starves and the panel shows a **visible smear**.

**It cannot be counted in software.** PIO has no TX-underrun status bit (risk
R15). There is no tearing-effect output from the panel either. So this risk can
only be settled by sustained reads with the panel live and the owner looking at
it — which is why S9 is structured as a gate with `fbhash` on both sides: an
unchanged framebuffer hash plus a visible defect localises the cause downstream
of the framebuffer, which is exactly the hypothesis.

**Mitigation if real:** confine reads to the 986 µs blanking interval, or to
moments when the scene is quiescent. Both reduce throughput; neither is
designed. A negative result is survivable — onboard flash already holds a
complete Willowbrook, so the variant library shrinks rather than the product
breaking.

**What makes this tolerable in principle:** the scanout reads SRAM only, never
flash and never the card, so a slow read costs *frame rate*, not *stability*.
That is the same trade that made flash-resident assets compatible with the M0
architecture. R28 is the question of whether it also holds for a second bus
master, which is a different question and is not answered by the flash result.

---

## R29 — microSD latency is not bounded, so frame-time asset access cannot be assumed

| | |
|---|---|
| **Severity** | Medium — it constrains the design rather than threatening it |
| **Status** | Accepted as a design constraint. Quantified in M1-B tasks S5–S6 |

An SD card contains its own controller doing wear levelling, garbage collection
and block remapping on its own schedule. A read issued while it is busy can
stall for far longer than the mean — a general property of the medium, **not a
figure measured for this card**.

| Consequence | |
|---|---|
| Mean read latency | The wrong statistic to design against. It will look reassuring |
| Worst case and the p99.9 tail | What would actually miss a transition |

Even at the theoretical ceiling, a full 480×480 RGB565 background is **295 ms**
over SPI at 12.5 MHz or **44 ms** over 4-bit PIO SDIO — 8.8 and 1.3 frames
respectively against a 33,333 µs budget. The card cannot deliver a background
inside a frame even when nothing goes wrong.

**Adopted design rule:** no SD read on any path that must complete within a
frame. Variant changes are **transitions** — swept through the existing staging
band over several frames, which M1-A §4 already notes may look better than an
instant change — and never per-frame work.

**Measurement requirement:** the tail only appears in a large sample. A clean
worst case over 500 reads establishes nothing about a card that stalls once in
10,000. M1-B specifies tens of thousands.

---

## R30 — The device must stay functional with no card, and that path is untested

| | |
|---|---|
| **Severity** | Medium — a product-level requirement, not a performance one |
| **Status** | Partially covered. Operation without a card is **proven**; graceful fallback from a *failing* card is not |

**Proven:** P13 passed in every M0 round with an empty socket, and the firmware
never brings the SD bus up unless asked.

**Not proven:** the three harder cases. A card that initialises but has an
unrecognised filesystem, a card whose contents are corrupt, and a card that
fails **mid-read** having already worked. The last is the dangerous one, because
it can leave a partially composed background on the panel — and a half-drawn
village held on screen is exactly the kind of thing that requires attention,
which LUMEN may never do.

| Must never happen | |
|---|---|
| An error message on the panel | LUMEN is observed, not operated |
| A perceptible retry loop | |
| A hang or a reset | A reset after nine days is a product failure |
| A partially drawn background held on screen | |

**Mitigation:** flash always holds a complete, self-sufficient Willowbrook, so
every failure path has somewhere to fall back to. M1-B task S12 tests all four
cases — card removal physically, corrupt filesystems against host mocks rather
than by corrupting the owner's card.

---

## R31 — The obvious SD streaming design does not fit in SRAM

| | |
|---|---|
| **Severity** | Low — found before implementation, which is the point of doing the arithmetic first |
| **Status** | Open. Two viable alternatives identified; neither designed |

Double-buffering a full staging band — so a card read overlaps composition of
the previous band — needs **2 × 11,520 = 23,040 B** against **19,852 B
uncommitted** after the 16 KiB reserve. **It does not fit**, and the reserve is
not available to make it fit.

| Alternative | SRAM | Cost |
|---|---|---|
| Reuse the existing staging band, sequencing read → compose → commit | **0** extra | Composition stalls on every read; transitions are slower |
| A smaller streaming unit, e.g. 2 × 4,096 B | 8,192 | More read commands, finer granularity |

Both leave room for the filesystem's own allocation, which is **estimated** at
1.2–2 KiB and **has not been measured** — M1-B task S7 replaces the estimate
with a linker-map figure.

`scripts/check_memory.py` enforces the reserve and fails the build if it is
breached. If the SD path does not fit, **the path changes, not the reserve**.

---

## R32 — An SD-resident active background collides with the dirty-region restore path

| | |
|---|---|
| **Severity** | **High if the active background is ever put on the card.** Zero if it is not |
| **Status** | Open as a design constraint. **An M1-B acceptance requirement** (task S13), with a leading answer |

Identified by the owner, 2026-12-03, and it is the sharpest problem in the
storage design.

The staged renderer composes each dirty region **complete** — background, then
smoke, then depth-sorted characters — because background-then-sprites is what
made characters blink in M0-F. So **every frame in which anything moves requires
clean background pixels for the region underneath it.** Those reads are random
access, small, numerous, and unavoidably inside the frame.

An active background held only on microSD makes the restore path an SD read
path, which R29 forbids. **The two are incompatible**, and R29 is not the one
that gives.

| Approach | Verdict |
|---|---|
| **Active environment always flash-resident** | **Leading.** Zero extra SRAM, bounded latency, and it is what the validated M1-A build already does |
| Flash region written at transitions | Deferred — R33 |
| SRAM background cache | **Does not fit.** 44,800 B for ten characters against 19,852 B uncommitted; it supports about four |
| Predictive prefetch | Rejected as primary. A misprediction *is* a frame-critical read, and a rare one — the worst kind |
| Active background read from SD per frame | **Incompatible** |

**What dissolves the risk rather than managing it:** all sixteen principal
variants fit in flash — **43.9%** of it at candidate B's resolution, **5.5%** at
candidate A's. The card becomes headroom for growth beyond the principal set,
not a prerequisite for it, and the restore path never changes.

**Adopted rule:** the active environment is always flash-resident. The card
holds the library; flash holds what is on screen. An environment is promoted
into flash *before* it becomes active, never streamed while active.

Analysis: `docs/architecture/STORAGE_ARCHITECTURE.md` §9a. **The ranking is
calculated, not measured** — no approach is assumed feasible until M1-B.

---

## R33 — Runtime flash programming would stop the scanout

| | |
|---|---|
| **Severity** | **High if attempted naively** — the failure mode is a dead panel |
| **Status** | Open. Evaluation only (M1-B task S14), and the task should ideally never run |

If a background is ever copied from the card into a reserved flash region at
transition time, the write collides with the display in a way that is **specific
to how this firmware is built**, not a generic caveat.

`firmware/hal/rgb_scanout.cpp` does **not** self-chain the framebuffer DMA. The
completion interrupt handler re-arms it every frame:

```cpp
dma_channel_set_read_addr(static_cast<uint>(chan), g_framebuffer, true);
```

**So if interrupts are masked for longer than one frame period — 17.3 ms at
57.726 Hz — the DMA is never re-armed and the panel stops being fed.** A 4 KiB
sector erase is ~45 ms typical and up to ~400 ms worst case **[vendor-typical
for the W25Q128JV family; confirm against the datasheet]**: 2.6 and 23 frame
periods. The conventional "mask interrupts and erase" sequence would kill the
scanout outright.

Not hopeless, because the handler was already written for a world without XIP:

```cpp
void __no_inline_not_in_flash_func(dma_vblank_handler)() {
```

It is RAM-resident and its body touches only SRAM globals and DMA registers. The
requirement is therefore precise and checkable: **every ISR that can fire during
a flash write, and everything it touches, must be RAM-resident, and interrupts
must stay enabled.**

| Audit item | Why it matters |
|---|---|
| `g_vblank_cb` | The ISR calls a function pointer. A flash-resident target means a ~45 ms stall **inside an interrupt handler** |
| `time_us_32()`, SDK DMA inlines | Must be confirmed RAM-resident or fully inlined — **from the map file** |

Other findings: **endurance is not the problem** (113 sectors per background,
~1,460 transitions a year, decades at a 100,000-cycle rating); XIP unavailability
stalls the main loop, which is **lateness, not instability**, and acceptable;
power-loss recovery needs **A/B banks with a validity marker and a checksum** so
the old background stays authoritative until the new one verifies.

**Mitigation, and the reason this is low-urgency:** the principal sixteen
variants fit in flash, so runtime flash programming is an optimisation for a
library that does not yet exist. **Not needed, so not built.**

---

## R34 — Scene geometry may drift across environmental variants

| | |
|---|---|
| **Severity** | Medium — the symptom is seasonal-only and so is hard to reproduce |
| **Status** | Open. Preventable in the importer; **not implemented** |

Sixteen principal backgrounds — four seasons × dawn, day, dusk, night — are the
**same place** at different times. **One `regions` block serves all sixteen**:
water rectangles, chimney origin, walkable routes, occlusion boundaries.

If the geometry drifts between variants — a pond three pixels left in winter, a
horizon a row lower at dusk — the shared metadata is right for some variants and
wrong for others. The water overlay lands off its pond in one season only; a
character clips scenery at one time of day only. **A bug that appears in one of
sixteen configurations is the hardest class to reproduce**, and it will be
reported as an art problem and investigated as a renderer problem.

| Must be identical across variants | |
|---|---|
| Scene geometry, perspective, horizon | |
| Animation coordinates — water, smoke | The `regions` block is shared |
| Navigation routes and widths | |
| Occlusion boundaries | |
| Canvas dimensions and `logical_scale` | Already enforced by the importer |

**Mitigation, cheap and not yet built:** have the importer treat variants as a
declared **set** and reject a set whose members disagree on dimensions,
`logical_scale` or the `regions` block. A small amount of validation standing
between the art agent and a whole class of seasonal-only bugs — the same trade
that the existing 63 importer self-checks already make.

**Recommended authoring method:** author the geometry once and re-light it
rather than painting sixteen independent pictures. Lighting, foliage, snow, sky
and water colour change; **nothing moves.** A deliberate seasonal difference — a
tree bare instead of in leaf — must not move the trunk or the occlusion
boundary.

---

## R35 — The importer silently ignores unknown manifest keys

| | |
|---|---|
| **Severity** | **Medium, and the most insidious of the current gaps** |
| **Status** | **CLOSED 2026-12-03.** The importer now rejects unknown keys, naming the offender and the accepted set, with a self-test asserting it |

`tools/asset_import.py` has **no unknown-key rejection.** A manifest entry
carrying `walk_frame_ms`, `walk_cycle_px` and `walk_phase_px` — the fields the
character contract specifies — validates, builds, and has those values
**silently dropped.**

**That is worse than an error.** The build succeeds, the firmware links, the
character animates with uniform phasing, and the manifest asserts a
contact-adjusted gait that nothing reads. Nothing anywhere says so. The symptom
would be mild foot slip, investigated as a renderer problem, with the manifest
sitting there looking correct.

| | |
|---|---|
| What makes it likely to bite | The art agent has been **given** these field names by the contract, so a delivery containing them is expected |
| What makes it hard to find | There is no failure. Only an absence |

**Mitigation, worth doing regardless of whether the phase fields are
implemented:** reject unknown keys in a manifest entry, naming the offender and
the accepted set. It is a few lines and it converts a silent drop into a build
failure. Every other validator in that tool already follows the rule that a
tool should state what it cannot honour.

Recorded in `docs/milestones/M1A_TRAVELER_PILOT.md` §3, which separates what the
importer accepts today from what is only specified.

---

## R36 — A fixed anchor against a varying figure can float or sink

| | |
|---|---|
| **Severity** | Low to medium — subtle, persistent, and easy to overlook |
| **Status** | Open. Cannot be settled from this repository; a named physical check |

The approved architecture separates the **fixed sprite-local anchor** from the
**anatomical ground contact**, which is correct — and it means the figure's lowest
opaque row legitimately varies while the anchor does not. The delivered Candidate
B Traveler declares `[16, 46]` with a lowest opaque row varying **42 to 46**;
only 14 of 36 frames coincide with the anchor row.

**The variation is correct anatomy.** A heel-to-toe cycle lifts a foot, so the
lowest row rises. **No approved pixels are to be changed to satisfy the older
"anchor on the lowest drawn row" rule**, which was written for a static sprite.

The risk is narrower than the rule it replaces:

| Case | Consequence |
|---|---|
| Any frame draws **below** the anchor | The character **sinks** into the scenery. An import **error** under the corrected rule — and the delivered atlas does not do this |
| An **idle** frame's lowest row is **above** the anchor | **A standing character floats**, by up to **4 displayed px — 8.3% of the figure's height** |
| A **walk** frame's lowest row is above the anchor | **Correct.** A lifted foot |

**The idle case is the live risk, and it cannot be checked from here** — the
files are not in this repository. It is also the hardest symptom to notice: a
four-pixel float on a *stationary* character is subtle, constant, and easy to
look at for a week without naming.

**Mitigation:** implement the all-frames anchor validation (sinking = error, idle
mismatch = warning, lifted feet = no complaint), and make it a named physical
check — stand the Traveler still beside a known ground feature such as the bridge
deck or the path edge and look deliberately, rather than hoping to notice.
`docs/milestones/M1A_TRAVELER_PILOT.md` §4E.

---

## R37 — The axial projection factor is an artistic guess

| | |
|---|---|
| **Severity** | Low — it is one constant, and wrong only costs a re-evaluation |
| **Status** | Open by design. **Explicitly not adopted as a production constant** |

The art agent's directional stride proposal implies an axial projection factor
of **0.40**: 16 displayed pixels of travel per cycle in depth against 40 across.
Both tables sum correctly and the cadence works out identical at 100 steps/min,
so the proposal is internally sound.

**But 0.40 is an artistic approximation, not a measured property of the
environment.** The background is a painted scene with no defined camera, so there
is no ground truth to measure against — the "correct" factor is whatever makes a
character look like it is walking into *that* picture, which is a judgement made
on the panel.

| | |
|---|---|
| If 0.40 is too large | Depth movement looks too fast; characters seem to slide into the distance |
| If too small | Depth movement crawls; walking away looks like walking on the spot |
| How it is settled | **Physical evaluation.** There is no calculation available |

**Mitigation, and the reason this is low severity:** keep `k` a **renderer
constant** rather than baked into supplied art data. Then re-evaluating costs one
number. If instead the factor lives in two separately delivered screen-space
phase tables, changing it means re-deriving and re-delivering artwork data.
`M1A_MOTION_STUDY_04.md` §4b.

**A related bug this risk makes likely**, recorded here because it is the kind of
thing that gets written once and lived with: the **direction hysteresis test must
compare ground deltas, not screen deltas.** A ground-space 45° diagonal projects
to `(1, 0.4)` on screen, so a screen-space dominant-axis test picks horizontal
every time and **a character walking diagonally away would face sideways.**

---

## R38 — Dirty-region capacity overflows with the combined workload

| | |
|---|---|
| **Severity** | Low — found by arithmetic before any artwork exists, and the fix is one constant |
| **Status** | **FIXED IN CODE 2026-12-04** in `v0.2.7-m1a-e06b1`. `kMaxDirtyRegions` is **64**, the bound is **asserted** rather than written down, and overflow is now **detectable**. **The capacity remains unexercised on hardware**, and the +384 B stack cost is still a projection |

### Closed in code, E06-B.1

| | |
|---|---|
| `kMaxDirtyRegions` | **40 -> 64** |
| The bound, asserted at compile time | `2 * kMaxMovingObjects <= kMaxDirtyRegions` in `moving_object.h`; `kEnvElementCount + 2 * kMaxMovingObjects <= kMaxDirtyRegions` in `environment.cpp` |
| Object pool bounded | `kMaxMovingObjects = 16`, fixed at compile time, no allocation. A full pool **refuses** a spawn and returns -1 |
| Worst case the pool can produce | 14 elements + 16 x 2 = **46**, which 40 did not fit |
| The despawn case | cannot coincide with the moved case - a despawned object has no current position - so 46 is the real ceiling, not 14 + 32 + 16 |
| **Overflow is now detectable** | `EnvStats::dirty_overflows` counts widened updates; `dirty_not_disjoint` checks the invariant `add()` maintains. Both are printed by `env brief` and `scene report`, and both must be zero |
| **Overflow is still non-corrupting** | Proven on the host: 144 rectangles into a 64-slot list, `overflowed()` true, every contributed rectangle still **covered** by a widened region, and the composed result still equals a full reference render |
| Stack | 648 -> **1,032 B**, +384 B, on the stack. Projects **2,624 B of 8,192 - 32.0%** from the measured 2,240 B. **ARITHMETIC, not a measurement** |

Why 64 and not 48: the constant has already been raised twice (12 -> 24 -> 40)
and each raise was prompted by a workload the previous number did not anticipate.
64 clears the real ceiling of 46 with room for the element count to grow without
revisiting it a fourth time.


### Reopened by the E06 assessment

| | Rectangles before merging |
|---|---|
| Twelve environmental elements, today | **12** |
| After the E06-A canopy refinement (-1 +3) | **14** |
| 2 butterflies + 4 birds + 6 leaves, **two rectangles each** | **+24 -> 38** |
| Ten inhabitants, two rectangles each | **+20 -> 58** |
| `kMaxDirtyRegions` | **40** |

**Re-counted for the E06-B assessment**, 2026-12-04, with the element set now at
fourteen:

| | Rectangles before merging |
|---|---|
| Fourteen environmental elements | **14** |
| + one butterfly (previous + current) | **16** |
| + two butterflies | **18** |
| **+ ten inhabitants** | **38 of 40 - at the limit** |

**Two butterflies and ten inhabitants is 38 of 40.** And the stack projection
is now measured rather than extrapolated: core-0 high-water was **2,240 B of
8,192** at twelve elements, so raising the limit to 64 (+384 B) projects
**2,624 B - 32.0%**.

**Moving objects cost two rectangles each** - the position vacated and the
position occupied - which is what the environment's twelve static rectangles do
not. That doubling is the whole of the overrun.

| Fix | |
|---|---|
| **Raise to 64** | `DirtyList` grows 648 -> 1,032 B, **+384 B of STACK** (a local in the tick function, not static SRAM). **Now supported by measurement:** core-0 stack high-water is **2,240 B of 8,192** at twelve elements, so the raise projects **2,624 B - 32.0%**. The earlier projection rested on M0-F's 1,776 B |
| **Bound the object pool** | With 14 environmental regions and ten inhabitants at 34 rectangles, only **3 concurrent moving objects** fit under 40. **The bound is derived from the list, not guessed** |
| **Recommendation** | **Both**, so the limit is never the thing that silently absorbs a design change |

**Merging makes the typical case far smaller**, but the list is sized for the
worst case by design, because overflow does not fail - it degrades.
`docs/architecture/MOVING_OBJECTS.md` §4.

**As re-counted against the real element set**, 2026-12-04:

| | |
|---|---|
| `kMaxDirtyRegions` | **40** |
| Nine accepted environmental elements | **9** |
| Four proposed vegetation elements (E05) | **4** |
| Ten characters | **10** — contact shadows stay inside the mover's rectangle |
| **Total** | **23** |

**The original count below was made before the element set existed** and assumed
two rectangles per character and seven environmental regions. It is kept because
the margin it bought is the reason 23 is comfortable.

| | |
|---|---|
| `kMaxDirtyRegions` then | **24** |
| Ten characters | **20** rectangles — previous and current position each |
| Environmental elements E01–E05 | **7** regions |
| **Total** | **27** |

Overflow is handled by *widening* an existing region — correct, but it does more
work, and a renderer that silently does more work than a well-sized list would is
exactly what `kMaxDirtyRegions` was raised from 12 to 24 to avoid when the
ten-character benchmark was built.

**Fix:** raise to **40**. `DirtyList` grows from **392 B to 648 B** — and the
increase lands on the **STACK**, not in static SRAM, because the list is a local
in `visual_tick()` rather than a global. Core-0 stack high-water was 1,776 B of
8,192, so **+256 B takes it to roughly 2,032 B**. Static SRAM and the 16 KiB
reserve are untouched.

**Mitigation beyond the constant:** extend the existing no-overflow test from the
benchmark workload to the combined environmental workload, so the number cannot
silently become wrong again as elements are added.

---

## R39 — The combined worst-case dirty area sits on a documented limit

| | |
|---|---|
| **Severity** | Medium — it is the first worst case in this project to coincide with a limit |
| **Status** | **CLOSED ON THE VALUE, OPEN ON THE FREQUENCY**, 2026-12-04 |

### Measured at last

**36,308 px was observed on hardware** — exactly the compile-time worst case,
and reachable only when all twelve elements commit in one update.

| | |
|---|---|
| Pixels written in that update | **72,616 B**, at **83.2 MB/s** of framebuffer write |
| Worst framebuffer write | **873 µs**, inside the 986 µs blanking interval by duration |
| Worst composition | **12,434 µs** |
| Worst total update | **15,565 µs** — 46.70% of the 30 FPS budget, 89.8% of one panel frame |
| **DMA errors / stall recoveries** | **0 / 0** over 42,312 frames |

**So the worst case is affordable**, which is what this risk existed to
establish. Three successive owner reviews also looked for the alignment
artefact at eight, nine and twelve elements and did not see it.

**What is still open:** `every element changed` and `most in one update` were
not supplied, and `env on` forces all twelve to commit at once - so whether a
**natural** twelve-way alignment occurred, and how often, is unknown.
Simulation puts it at about once an hour.

### The earlier analysis

### Where the projection stands after E04, 2026-12-04

Every accepted element is an **opaque RGB565 tile**: 2 B per dirty pixel and no
background read. That is a cheaper mix than this risk originally assumed, and it
moved the projection **down** even as the element count rose.

| | Dirty px | Share | Flash read at 30 FPS |
|---|---|---|---|
| Nine accepted elements, worst | 30,449 | 13.22% | **1.83 MB/s** |
| + E05-A willow (pilot) | 38,449 | 16.69% | 2.31 MB/s |
| + four vegetation elements | 52,105 | 22.62% | 3.13 MB/s |
| **+ ten characters** | **69,785** | **30.29%** | **4.65 MB/s** — equivalent to **33.6%** coverage |

**So the worst case is now 34% above the costed 3.46 MB/s point rather than
58%**, and the reason is the format decision, not optimism. It remains
**calculated**, and the measurement that would settle it is still the one the
register has been asking for since E01.

| | Dirty px | Share of panel |
|---|---|---|
| Ten characters with shadows | 17,680 | 7.7% |
| **+ environment, expected** | 24,900 | **10.8%** |
| **+ environment, worst case** | 64,154 | **27.8%** |

**An earlier version of this risk compared those coverage figures against the
plan's 25%-of-panel / 3.5 MB/s costing and concluded the worst case "is not over
that; it is at it". That was wrong twice**, and the owner required it corrected.

**The quantities were not comparable.** The 3.5 MB/s figure is
`0.25 × 230,400 × 30 × 2 B` — **background reads only**, at 2 bytes per dirty
pixel. The real workload reads a background pixel **plus** an overlay or sprite
source byte over most of the area, while an opaque RGB565 tile reads 2 bytes and
**no background at all**.

**And the direction was wrong.** Accounted per element:

| | Flash read per update | Rate at 30 FPS |
|---|---|---|
| Expected | 70,316 B | **2.11 MB/s** |
| **Worst case** | 182,402 B | **5.47 MB/s** |

Restated in the 2 B/px convention the costed figure used, the worst case is
equivalent to **39.6% coverage — 58% above the 3.5 MB/s point**, while the
expected case is comfortably below it.

**Staging was also omitted.** Each dirty pixel costs 6 B of SRAM traffic — 2 B
written into the band, 2 B read, 2 B written to the framebuffer — giving
**4.48 MB/s expected and 11.55 MB/s worst**, on top of the scanout's continuous
26.6 MB/s: **31.1 and 38.1 MB/s** total. Small against striped SRAM, and **this
project does not claim a bus headroom figure it has not measured.**

All of these are **calculated, not measured.**

The spike arises when all seven environmental elements change phase in the same
update. Expected elements changing per update is **≈ 1.1**, so the worst case is
a **6.6× spike** over the typical one.

| Mitigation | Effect |
|---|---|
| Mutually non-commensurate periods, staggered phase offsets | Makes a spike **rare**. Does not bound it |
| **A per-update area budget** | **Bounds it.** Correct character composition and background restoration always come first; environmental regions queue by how overdue they are, with a hard cap on consecutive deferrals so starvation is prevented by guarantee rather than by tendency |

**The owner's direction is to prototype the budget**, not to adopt it on paper.

**And a claim is withdrawn:** an earlier version called a 33 ms deferral
"imperceptible". That is an expectation, not a result. **Deferral under load is
systematic rather than random**, so it would bias toward the busiest moments and
could present as a stutter precisely when most is moving. It is a physical
question and is asked directly in
`docs/milestones/M1A_ENVIRONMENT_COMPARISON.md`. It is recorded now because the manifest must carry per-element period and
area for it to be possible, and retrofitting that means re-delivered manifests.

**This must be measured, not reasoned about.** `docs/art/M1A_ENVIRONMENT_CONTRACT.md`
§11 makes mean and worst dirty area, regions merged, and worst exposed
framebuffer write named acceptance measurements.

**PARTLY CLOSED, 2026-12-03.** The eight-element E03 build turned out to hit its
worst case **regularly rather than rarely** — every approved phase duration
divides 2,400 ms, so all eight elements redraw together about every 2.4 seconds,
28,391 px or 12.32% of the panel, measured 27 times in 67.2 s of simulation.

**The owner looked for the resulting artefact specifically and did not see it.**
So the alignment is real and its consequence is not visible, and **no
environmental scheduling budget is introduced** — there is now evidence that one
is unnecessary rather than merely an absence of evidence that one is needed.

**What remains open is the quantitative half**: no measured worst dirty area,
framebuffer-write duration or skipped-phase count exists for the eight-element
workload. `docs/milestones/M1A_OUTSTANDING_VALIDATION.md` tracks it.

---

## R40 — Reconstructed background patches may show visible seams

| | |
|---|---|
| **Severity** | Medium — the artefact looks like a bug rather than like art |
| **Status** | Open. Inherent to animating anything that occludes approved artwork |

The waterwheel, and any vegetation that hides scenery, require a **limited
background reconstruction**: the approved background contains the wheel in one
fixed position, so the pixels behind it do not exist anywhere and must be
repainted.

The owner's constraint bounds the work — *reconstruction limited to regions
necessary for independent environmental animation; do not regenerate the entire
environment* — but it does not remove the risk:

> **Every reconstructed pixel is approved artwork being repainted.** If the patch
> does not match its surroundings exactly at the rectangle's edges, the seam is
> visible **as a rectangle on screen** — the one artefact guaranteed to read as a
> defect rather than as art, because nothing in a painted landscape has
> axis-aligned straight edges.

| Mitigation | |
|---|---|
| Deliver reconstructions with a few pixels of **overlap** into unchanged artwork | So the match can be verified rather than trusted |
| Extend the importer to check **edge continuity** against the background | Specified, not implemented |
| A named physical check | `docs/milestones/M1A_ENVIRONMENT_COMPARISON.md` §2 and §4 ask for visible rectangle edges specifically, as a fault to report rather than a judgement to make |

**Opaque complete tiles make this more likely, not less** — they are the
recommended approach for the wheel because they remove the restore problem, but
they mean the reconstruction is baked into eight frames rather than one plate, so
a mismatch repeats eight times. The compensating check is the moving-footprint
report: pixels that differ across frames reveal whether the stationary part was
authored from one fixed plate.

### E05 is the case this risk was written for, 2026-12-04

The waterwheel turned out not to need reconstruction in the feared sense: it
occupies a fixed footprint and its tile simply carries it. **Vegetation is
different, and it is the real instance.**

| | |
|---|---|
| What is reconstructed | **Whatever is behind a frond that sways off a pixel.** The background contains the frond, not what is behind it — `M1A_E05_CONTRACT.md` §4a |
| How much | Only inside the permitted-change mask; the proposed willow rectangle is 8,000 px of which 33.6% is foliage |
| Why the seam risk is **lower** here | **Frame 0 must be byte-identical to the approved background crop**, whole rectangle. So the rectangle's edges are proven exact at rest, and any mismatch is a difference between a sway frame and a proven-correct rest frame rather than between artwork and its surroundings |
| Why it is **not** eliminated | A frond's interior can still be reconstructed wrongly — too flat, wrong hue, a hard edge where a soft one belongs. **That is an artistic judgement on the panel, not a check** |
| **What makes it canonical** | Once approved, those pixels *are* the scene behind that foliage. They are reviewed as artwork, not accepted as a side effect |

---

## R41 — RGB565 animation overlays are not supported, and the waterwheel needs them

| | |
|---|---|
| **Severity** | Medium — it blocked the first environmental pilot |
| **Status** | **CLOSED 2026-12-03.** Raw RGB565 overlays are implemented, the E01 atlas is stored at 212,544 B unquantised, and the permitted-change mask proves its stationary pixels equal the background exactly |

`tools/asset_import.py` stores every `animation_overlay` **indexed**: the build
path tests for `background_rgb565` and `occlusion_mask` and everything else falls
through to `quantise_palette()`. **Raw RGB565 overlays are not supported at
all.**

That matters because of a measurement, not a preference. The owner requires
stationary scenery inside the waterwheel tile to remain **pixel-identical to the
original background**, and the owner-supplied crop `[76,184,86,90]` of the
approved Candidate B background contains:

| | |
|---|---|
| Distinct RGB888 colours | **7,260** |
| **Distinct RGB565 colours** | **2,369** |
| Indexed 8bpp ceiling | **256** |

> **Pixel-identity and an indexed representation are mutually exclusive here.**
> 2,369 colours cannot fit 256 palette entries without quantisation, and any
> quantisation changes pixels. The importer refuses to quantise, so an indexed
> wheel tile would **fail the build** rather than degrade quietly — which is the
> right failure, but it means RGB565 is required, not merely preferable.

| | |
|---|---|
| Cost of RGB565 for the wheel | 123,840 B against 61,920 B indexed — **+0.37% of flash** |
| Scope | **Opaque tiles containing approved background pixels only.** Water masks stay indexed: a masked overlay paints only moving pixels, so there is no stationary scenery inside it to preserve |

**Mitigation:** implement RGB565 overlays before the waterwheel pilot. It is a
third branch in one `if` chain in the build path, plus the `AssetFormat` the
engine already has — `AssetImage` supports `kRgb565` today because the
backgrounds use it.

---

## R42 — Resting vegetation built from duplicate frames does not rest

| | |
|---|---|
| **Severity** | **Medium-high, and invisible.** The defect is a permanent cost that produces no symptom an observer can see |
| **Status** | **CLOSED 2026-12-04.** The sequence mechanism is implemented, and the delivered artwork needed it more than the analysis predicted |

### What the delivered artwork actually cost, measured

| Element | Redraws per cycle | A uniform-period atlas would need | |
|---|---|---|---|
| E05-A willow | **10** per 5,000 ms | 25.00 phases | **2.50x** |
| E05-B canopy | **7** per 6,180 ms | **28.09** phases | **4.01x** |
| E05-C flowers | **10** per 6,160 ms | 28.00 phases | **2.80x** |

**And for the canopy it was not merely wasteful but inexpressible.** Its 3,100 ms
hold at a 220 ms phase is 14.09 phases, so no uniform-period atlas can carry the
owner's approved timing without rounding it. That was NOT foreseen - the original
analysis assumed a hold would be a whole number of steps - and it is why
`rest_hold_ms` is a duration rather than a frame count.

A host test asserts the three redraw counts and that a resting element reports
**zero** changes across a whole hold, so this cannot silently regress.

The owner requires vegetation that *"responds to a gentle breeze rather than
remaining in perpetual motion"*. The obvious implementation needs no code at all:
a long atlas in which most frames are copies of the rest frame.

**It does not work, and the reason is a detail of the renderer rather than of the
artwork.** The dirty-region test compares the **phase index**, not the pixels:

```
    if (next_phase != current_phase) mark_dirty(rect);
```

Two successive phases holding identical images have **different indices**, so
the element redraws its entire rectangle — writing pixels identical to the ones
already there.

| | |
|---|---|
| Willow at rest, 24-frame atlas, 250 ms | **8,000 px redrawn every 250 ms, forever** |
| Four vegetation elements at rest | **21,656 px per period, forever** |
| Visible symptom | **None.** The scene looks right |
| What is actually consumed | Flash bandwidth, SRAM traffic, composition time and dirty-region slots — permanently, for nothing |

> **Rest would become the most expensive state in the scene while pretending to
> be the cheapest.** It also duplicates identical frames in flash.

**Fix:** a phase → frame **sequence** — an optional list of frame indices in
`lumen::AnimPhase`, with the dirty test comparing the **mapped** frame.
`M1A_E05_CONTRACT.md` §6c. Rest becomes **zero** redraws, repetition becomes
free in flash, and on the worked 24-step cycle it removes **42%** of the
redraws. It is one array index in `engine/`, so it is host-testable.

**Mitigation beyond the mechanism:** a host test asserting that an element
holding a repeated frame reports **no** phase change, so this cannot silently
regress when an element is added.

---

## R43 — Vegetation sway amplitude cannot be judged before hardware

| | |
|---|---|
| **Severity** | Medium — a wrong amplitude is a re-commission, not a code change |
| **Status** | **CLOSED 2026-12-04.** Answered twice, and the second answer validated the first as a design tool |

### Closed by the E06-A acceptance

| | Moving footprint | Owner |
|---|---|---|
| E05-B canopy | **195 px** | **too subtle** |
| E05-C flowers | 404 px | appropriate |
| **E06-A, three regions** | **2,363 px** | **clearly visible, appropriate** |
| **of which A3 alone** | **527 px**, against a **hillside** backdrop | **clearly visible** |

**A3 is the data point that closes this.** It was flagged twice before the
artwork existed - below the 600 px design target, and set against hazy hill
rather than open sky so the same displacement should read less strongly. **It
read anyway.** So 527 px against an unfavourable backdrop is sufficient, which
narrows the threshold further than the E05 review could and makes the
footprint criterion a usable design tool rather than an explanation after the
fact.

### The original analysis

### The panel's verdict, and the correction it forces

| | Moving footprint | Max tip displacement | Owner |
|---|---|---|---|
| willow | 875 px | **2.65 px** | **Appropriate** |
| flowers | 404 px | **2.05 px** | **Appropriate** |
| **canopy** | **195 px** | **1.95 px** | **TOO SUBTLE** |

**This risk framed the question as displacement, and displacement is not what
decided it.** 1.95 px against 2.05 px is not a perceptible difference in how far
a leaf travels, and one passed while the other failed. **The discriminator is
moving FOOTPRINT** - 195 px against 404 px, a factor of two in how much of the
scene moves at all.

So the risk was right that only the panel could decide, and wrong about what it
would be deciding. The correction matters because it changes the fix: a canopy
that moves **1,196 foliage pixels by 2.5 px** should read correctly, while one
that moves 195 pixels by 5 px would probably read as a twitch.
`docs/art/M1A_E06A_CANOPY_REFINEMENT.md` §1.

### It happened

| | |
|---|---|
| Delivered max tip displacement | **2.65 px** willow, **1.95 px** canopy, **2.05 px** flowers |
| Moving footprint | 875 / 195 / 404 px - **1,474 px, 0.64% of the panel** |
| The owner's first impression | *"i think they are on the subtler side and we can add more life"* |
| What that is | **Approval to integrate, not acceptance of the amplitude.** Two different claims, and only the first was made |

The delivery sits almost exactly in the uncertain band this risk described, and
the question is now on the panel rather than in a document. **The artwork was not
retuned** - it is the approved baseline, and
`docs/art/M1A_ENVIRONMENTAL_VITALITY.md` records the refinement direction with
the measured figures a future iteration would be compared against.

**One thing the delivery adds to this risk:** the rectangles are tight. The
willow's is 43x73, so a stronger sway may need a wider rectangle - and a frond
clipped at the boundary is a hard vertical edge, which is R40's artefact.
**Amplitude and rectangle size are not independent.**

At native 1×, a willow frond is about 40 px long. The sway amplitude is a choice
between a small number of whole pixels, and **both failure modes are plausible**:

| | |
|---|---|
| **Too small** | 1 px of tip movement is a 2.5% displacement. It may be invisible at desk distance — in which case the element costs 8,000 px of worst-case dirty area and buys nothing |
| **Too large** | 3–4 px may read as *wobble* rather than breeze, which is worse than stillness in a scene whose whole purpose is calm |
| What decides it | **Only the panel.** There is no measurement, and the E04 precedent is instructive: 525 changed pixels (0.23% of the panel) *did* read as atmosphere, and nobody could predict that either |

**Mitigation:** the art prompt asks for **two amplitudes as separate atlases**
where the art agent is unsure, turning a judgement call into a side-by-side
comparison on the board. That is what settled the smoke variants, and it costs
flash only.

**Related:** R19 (the shimmer mechanism was never instrumentally established) is
the standing reminder that a visual judgement is not a measurement, in either
direction.

---

## R44 — The first advance after enabling an element inflated its skip count

| | |
|---|---|
| **Severity** | Medium — it corrupted the one telemetry figure the acceptance gate reads as pass/fail |
| **Status** | **CLOSED 2026-12-04**, in `v0.2.5-m1a-e05`. Found by a new test, not on hardware |

`PhaseTracker::advance()` compared the frame it was holding against the frame the
clock implied, and charged the difference as **skipped phases**. For a tracker
that had just been configured, resumed or held, those two are unrelated: the
element was not running, so nothing was dropped.

| | |
|---|---|
| Symptom | `e01 on` partway through a 2,400 ms loop could report **up to 15 skipped phases** immediately |
| Why it mattered | **Skipped phases is one of the three headline telemetry figures**, and the proposed acceptance gate requires it to be **0** with "non-zero is a finding, not a tolerance". A count inflated by switching an element on would have read as the renderer falling behind |
| **Present since** | **E01.** It was invisible for four milestones because no telemetry was ever reported back — the register's §2 is, in this one respect, why the defect survived |

**Fix.** The first `advance()` after `configure()`, `resume()` or `hold()`
adopts the clock's phase without counting skips. Everything else is unchanged,
so a tracker that starts where the clock already is still reports no change and
composes nothing.

**And a second correction in the same place.** Skips now count **displayed
poses**, not logical phases. Three logical phases that all show a resting frame
are one pose nobody missed, not three dropped ones — on the approved E05
artwork the two counts differ by more than 2x, and it is the inflated one the
gate would have read.

> **The lesson is about the register, not the code.** A metric nobody reports is
> a metric nobody checks. This defect was found by writing a test that asserted
> a skip count should be zero — which is the first time anything had asserted
> that in four milestones of asking the owner for the number.

---

## R45 — Moving objects cannot keep the per-element commit

| | |
|---|---|
| **Severity** | **High for correctness, and it reintroduces a defect this project already fixed once** |
| **Status** | **IMPLEMENTED 2026-12-04** in `v0.2.7-m1a-e06b1`, and **pixel-exact on the host**. Not validated on hardware |

### Fixed, and the second defect fixed with it

`env_tick()` is now two phases: every element advances from the clock and
contributes its rectangle to **one** `DirtyList`; then each **merged** region is
composed complete through `compose_region()` and written **once**. Moving
objects contribute their previous and current bounds to the same list.

**A second, separate defect was fixed in the same place** - the one that a
single correctly-ordered committer would not have fixed. The old
`compose_band()` took one atlas and one frame index, so asked to recompose an
arbitrary region it drew **the static background only**: a sprite leaving a
position over the animated flowers would have left a rectangle of frozen,
out-of-phase artwork behind it for up to one full cycle. `MOVING_OBJECTS.md`
S1a.

Proven on the host by comparing the incremental renderer against a complete
reference render of the same logical state, pixel for pixel, after every step -
including a deliberate reproduction of the old behaviour which the comparison
correctly fails. `docs/milestones/M1A_E06B1_INTEGRATION.md` S5.


Every environmental element from E01 to E05 commits its own rectangle
independently: `env_tick()` composes *background + that element's current frame*
into the staging band and writes it. **That is safe only because all 66
rectangle pairs are disjoint**, asserted at compile time, so no two elements can
ever contend for a pixel and no composition order exists.

**A moving object has no such guarantee.** A butterfly over the waterwheel, a
leaf falling past the mill, a character walking through the millrace — each puts
**two owners in one region**.

| | |
|---|---|
| What the region then needs | To be composed **complete** — background, the wheel's current frame, then the sprite, in that order — and written **once** |
| What two independent committers do instead | Write it **twice**. The panel is being scanned out continuously, so the intermediate state is **visible on screen** |
| **What that is** | **The M0-F blink defect**, exactly. `docs/milestones/M0F_BLINK_INVESTIGATION.md` §4 settled that a dirty region is composed complete, never background-then-sprites, and this would walk it back |

**Fix.** `env_tick()` stops being the commit loop and becomes a *contributor* to
a shared one: it reports which rectangles changed, and composes its tiles on
request. `DirtyList` already merges transitively and
`commit_physical_region()` already takes a composer callback, so the pieces
exist — what does not exist is the single loop that drives both.

**A second requirement falls out of it:** an environmental element must be able
to draw its current frame **on demand**, not only when its phase changes,
because under a shared commit something else can make its rectangle dirty.
`env_redraw()` already does this for the diagnostic commands.

| | |
|---|---|
| **Cost now** | One refactor, no artwork, host-testable |
| **Cost later** | The same refactor, with two callers already depending on the old shape, and a visible defect to diagnose first |
| **Deferrable until** | The first moving object. Not past it |

`docs/architecture/MOVING_OBJECTS.md` §1 and §5.

---

## R46 — "Worst framebuffer write" is a sum, not a per-region duration

| | |
|---|---|
| **Severity** | Low for correctness, **medium for how the figure gets cited** |
| **Status** | **CLOSED 2026-12-04** in `v0.2.6-m1a-e06a`. Three durations are now reported, and a fourth conflation was found and fixed in the same place |

### What was implemented

| | |
|---|---|
| `CommitStats::max_band_commit_us` | **worst SINGLE band write** - the only one of the three that can be compared against the window it actually used |
| `CommitStats::max_region_commit_us` | **worst SINGLE region**, summed over its own bands |
| `commit_us` | the per-update **sum**, retained - it is a real quantity, just not a containment test |
| **And a second conflation, found while fixing the first** | `EnvStats::max_beam_wait_us` held the per-update **TOTAL** beam wait, not the worst single wait. **The 1,874 us reported at twelve elements was the per-update total.** Both are now kept and labelled apart |
| `env brief` prints | `bandfits yes SUMISNOTCONTAINMENT` - the comparison and its caveat on one line, so the line cannot be quoted without the caveat |

**Blanking containment is still not claimed from the aggregate.** It rests on the
architecture and on no tearing being reported across five owner reviews. What
changed is that the per-band figure now exists to be compared.

`EnvStats::max_commit_us` is the **sum** of framebuffer-write time across every
commit in one update — up to twelve separate regions. Each of those regions is
**independently beam-synchronised**: it waits for a safe window, writes, and the
next one waits again. The twelve-element session measured **4,065 beam waits
with a worst of 1,874 µs**, and a worst total update of 15,565 µs, so the
commits in a busy update are spread across most of a panel frame.

**Therefore comparing the 873 µs sum against one 986 µs blanking interval
compares two different things.** The sum fitting inside one interval is neither
necessary nor sufficient for every write to land inside its own window.

| | |
|---|---|
| Why it matters | **"Worst framebuffer write 873 µs, blanking 986 µs, fits"** is the single most quotable line in the telemetry, and it says less than it appears to |
| What would be sufficient | A **per-region** maximum, so each write can be compared against the window it actually used |
| What can never be measured here | Direct detection of writing during active scanout. **The panel has no tearing-effect output**; the only vsync signal is the scanout DMA completion interrupt (see the `PIO has no TX-underrun status bit` note in CLAUDE.md for the same class of limitation) |
| **Fix** | Track `max_region_commit_us` alongside the per-update sum, and ideally `max_band_commit_us` too, since the **band** is the unit that actually waits. A few bytes of statistics and one comparison; no behavioural change. Specified in `docs/architecture/INSTRUMENTATION_PROPOSAL.md` §3a |
| **Why it matters NOW** | **E06-A makes one region 3.3× larger.** "Does a bigger region's single write still fit in its window" is exactly the question Variation A raises, and the current statistic cannot answer it |
| Until then | Blanking containment is supported by **the architecture and the absence of visible tearing across four owner reviews**, not by this number. Say it that way |

**This does not weaken any conclusion already drawn** — the staged architecture
exists precisely so that a region write is short and atomic, and no tearing has
ever been reported. It bounds what the measurement proves.

---

## R47 — Serial reports are too long to capture

| | |
|---|---|
| **Severity** | **Medium, and it has already cost this project five milestones of telemetry** |
| **Status** | **CLOSED 2026-12-04, and PROVEN BY A CAPTURE.** The owner's E06-A session reported the **`END` marker present** |

> **"The `END` marker was present" is exactly the claim this risk makes and no
> more.** It establishes that the format survives a real session. It says
> nothing about what the report contained - and in fact **no figure from that
> block was supplied**, which is why the outstanding register's §2 is unchanged.

### What was implemented

`env brief`: about **25 lines** against `env status`'s ~150, abbreviated keys,
**two elements per line**, no prose, no section rules, a fixed field order so a
partial capture still reads positionally - and a terminating **`END`** marker.

> **The `END` marker is the point.** Every other item recovers a figure; that
> one recovers the ability to know whether a figure is missing. The physical
> procedure asks the owner to confirm they saw it.

`env status` is unchanged and remains the readable report. **Two audiences, two
formats.**

The diagnostic reports were written to be **read**, with explanatory prose,
section rules and per-element detail. Counted from
`firmware/diagnostics/console.cpp`:

| Command | Output calls | Lines |
|---|---|---|
| `env status` — summary block | 51 | |
| `report_env_element` — per element | up to 17 | × 12 elements |
| **`env status` total** | | **≈ 135** |
| `visual status` | 51 | ≈ 51 |
| `memory` | 22 | ≈ 22 |
| **The three together** | | **≈ 210** |

**A 210-line burst into a terminal with bounded scrollback loses the middle**,
and the middle is where the simultaneity counters live. The owner's session
supplied 25 figures and lost eight — **and seven of those eight were being
printed.**

| | |
|---|---|
| What was lost | `env updates`, `with a redraw`, `two or more changed`, `every element changed`, `most in one update`, `regions last`, per-element counters for E01–E04, the application rate |
| **What that cost** | The one observation of the predicted worst case (36,308 px) **cannot be attributed** to a natural alignment rather than to `env on`, because `every element changed` was lost |
| **Worse than losing it** | **Nothing indicated that anything was lost.** A truncated capture looks like a complete one |

**Fix.** A compact `env brief`: one screen, ~25 lines, abbreviated keys, two
elements per line, no prose — and **a terminating `END` marker, so truncation
becomes detectable rather than silent.** `env status` stays as it is: two
audiences, two formats. `docs/architecture/INSTRUMENTATION_PROPOSAL.md` §2.

> **The `END` marker is the most valuable line in the proposal.** Every other
> item recovers a figure; that one recovers the ability to know whether a figure
> is missing.
