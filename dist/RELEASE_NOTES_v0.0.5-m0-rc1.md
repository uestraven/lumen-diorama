# LUMEN v0.0.5 — M0 Closure Candidate

**Release candidate. The production baseline, selected automatically at boot.**

Target hardware: **Waveshare RP2350-LCD-4, non-touch variant.**

Both visual problems you found are fixed, you have confirmed both, and this
build makes them the default. Flash it, don't open a terminal, and the board
should simply be a living landscape.

---

## ⚠ M0 is not closed

Nine acceptance items remain, and they need you and the board — autonomous boot,
a 30-minute soak, three power cycles, runtime memory, the RTC, and operation with
no computer attached. They are in `M0_FINAL_ACCEPTANCE.md`, about 50 minutes of
which 30 is the board running on its own.

| Gate | Status |
|---|---|
| **M0 Gate A** | **PASS** |
| **M0 Gate B** | **PENDING** — final acceptance outstanding |
| **M0** | **OPEN — closure candidate** |
| **M1** | **NOT STARTED** |

---

## What changed

| Before | Now |
|---|---|
| Booted into the D01–D07 test cycle | **Boots into the living landscape** |
| 16 MHz pixel clock — the shimmer | **15 MHz, divider 5 — the configuration you validated** |
| Needed `visual 7`, `pclk 15`, `fps 30` typed in | **No commands at all** |

Nothing is removed. `visual off` restores the D01–D07 cycle, `pclk 16` the old
timing, `visual path legacy` the old renderer. None of them is the default.

### The production baseline

| | |
|---|---|
| System clock | 150 MHz, rated maximum, not overclocked |
| Pixel clock | **15 MHz, divider 5 (integer)** |
| LCD refresh | 57.726 Hz computed, **57.72 Hz measured on your board** |
| Framebuffer | one, native 480 × 480 RGB565 |
| Update path | **staged** complete-region composition |
| Staging band | 11,520 bytes |
| Scanout-aware commits | on |
| Application rate | **30 FPS**, provisional |
| SRAM reserve | 16 KiB minimum, 19,972 bytes uncommitted |

The boot banner prints this, so you can confirm it without typing anything.

---

## Your results, and what they do and do not prove

| You reported | Disposition |
|---|---|
| Test B successful | recorded |
| `pclk 15` eliminated the visible shimmering | **practical correction accepted** |
| Staged path at 30 FPS worked flawlessly | **correction accepted** |
| No objectionable character blinking | recorded |

**Character blinking — corrected.** Supported by your observation *and* by 345
host tests that check the framebuffer never contains a frame with a character
missing from it.

**Shimmering — practically corrected, mechanism not proven.** The explanation is
that the fractional divider made the data settling window alternate between 4
and 5 processor cycles, and an integer divider removes the shorter one. Your
measured 57.72 Hz against 57.726 Hz predicted confirms the *arithmetic*
describes the hardware. It does **not** confirm why the artefact went away:
there was no oscilloscope, the ST7701S data sheet is not available so no figure
can be checked against a manufacturer specification, and panel inversion
interacting with the stripe period was never excluded as a contributor.

A fix that works for a reason we believe but cannot measure is worth having.
Saying so is the point.

### Two things your telemetry settled

**Memory reconciles to the byte.** Your `memory` output matched the linker map
exactly — 485,896 bytes below the heap, 38,392 bytes of heap region, **0 used**
after a 60-second run. First exact agreement, and the first confirmation on
hardware that nothing allocates after start-up.

**An instrumentation gap, now fixed.** Your run reported a 12,534 µs mean update
against 3,630 µs of blanking wait and 2,748 µs of composition, leaving 6,156 µs
unaccounted. Beam-wait time was counted but never totalled, so it had nowhere to
go. `visual status` now reports the beam-wait total, mean and worst. The
framebuffer-write figure was in the truncated part of your log and is **not**
inferred anywhere — the residual bounds it from above, nothing more.

---

## Experiments deferred, not passed

Per your instruction, none of these is marked passed:

| Experiment | Disposition |
|---|---|
| Asymmetric clock duty (would keep 61.6 Hz) | **deferred, not required** — would buy 3.85 Hz at the cost of editing the one file with no test coverage |
| `pads drive` / `slew` sweep | **deferred, not required** — the hypothesis it tested was already weakened and the symptom is gone |
| `load` / `busprio` | **deferred, not required** — zero DMA errors across 3,514 frames, and a clock change fixed it |
| Commensurability probes `vstripe3/5/6/8/16` | **deferred, not required** — they would answer a mechanism question we already decline to claim |
| `pclk 12` dose-response | **not required** — only needed if 15 MHz had helped insufficiently |
| Panel register changes | **suspended** — needs the data sheet |
| `fbhash` | **still outstanding** — one optional command in the acceptance procedure |

All of the commands remain available if anything recurs.

---

## The clock

Your log reported `RTC OSCILLATOR_STOPPED`. **This is expected, and not a
firmware fault.**

The PCF85063A has a single supply pin and keeps time only while powered. This
board brings a backup supply in on the `BAT1` connector (SH1.0 2-pin, via a
1N5819 diode and a 100 kΩ resistor). With nothing fitted there, the clock stops
whenever USB power is removed, and the chip sets a flag it never clears itself.

A line-by-line audit found no defect: boot writes only Control_1 and never the
seconds register, so it cannot clear the flag or disturb a running clock; a valid
clock is never overwritten, so your time survives a reflash; and `rtc set`
clears the flag and *verifies* that it cleared. `rtc get` now explains all of
this on screen.

**Setting and reading the clock is what M0 requires, and that is two commands in
the acceptance procedure.**

**Retention is already settled.** You tested it, it failed, and you have
deferred it — deferred, not passed. RTC backup hardware is optional provided a
reliable date/time configuration mechanism exists, and battery operation is
evaluated in the new milestone **M7**. So §7B of the acceptance procedure asks
nothing of you; `OSCILLATOR_STOPPED` after a power cycle is the expected and
accepted behaviour of the board as it stands.

How the firmware will handle it from M1 onwards, per
`docs/architecture/POWER_AND_TIME.md`: decide at startup whether the time is
trustworthy; if it is not, run a **fallback daytime village** with no real-world
synchronisation and adopt a valid time the moment one is supplied — **no menu,
no overlay, no prompt, ever**. A **persisted timestamp is never presented as the
current time** after an unknown interruption, because it is only a lower bound.
That last rule overrules this project's own earlier recommendation, correctly.

---

## Artifact

| | |
|---|---|
| File | `lumen-m0.uf2` |
| Size | 243,712 bytes |
| **SHA-256** | `605913cb5873e3ddd201fcf446dc83e6c6ba3f00b69828a65e42911cd4299fca` |

```powershell
Get-FileHash .\lumen-m0.uf2 -Algorithm SHA256 | Format-List
```

Must match exactly.

### A correction worth knowing about

While packaging this release the published checksum turned out not to be
reproducible: the packager built incrementally, and an incremental build of this
project is not always byte-identical to a clean one. Two clean builds agreed with
each other and all of them differed from the file about to be shipped — so the
reproducibility check had never actually covered the published artifact. The
packager now builds from scratch, and **this checksum is confirmed identical
across two independent clean builds**. Recorded as R22, with the build-graph
root cause left open rather than guessed at.

---

## Provenance

| | |
|---|---|
| Built from commit | `6ecf1b388cb8f889627be673a0eabac92158e5bb` |
| Commit read back from the ELF | `6ecf1b388cb8` ✓ |
| Working tree | clean (excluding `dist/`) |
| Reproducible | byte-identical across two clean builds |

---

## Build

| | |
|---|---|
| Toolchain | Arm GNU 14.2.Rel1 (GCC 14.2.1, binutils 2.43.1) |
| SDK | Pico SDK 2.3.1 (`079c6f39`), TinyUSB `86ad6e56` |
| Flash | 113,488 B (0.68% of 16 MB) |
| SRAM | 487,932 B of 512 KiB (93.06%), 36,356 B free |
| — framebuffer / staging band | 460,800 / 11,520 B |
| Uncommitted after the 16 KiB reserve | 19,972 B |
| Host tests | **345/345**, 17,319,251 assertions, clean under ASan + UBSan + LSan |
| Warnings | 0, with `-Werror` |

---

## Assets

| File | What it is |
|---|---|
| `lumen-m0.uf2` | **The firmware to flash** |
| `M0_FINAL_ACCEPTANCE.md` | **Start here.** The final acceptance procedure |
| `M0_CLOSURE_CANDIDATE.md` | The closure report: baseline, dispositions, RTC, memory |
| `M0_PHYSICAL_VALIDATION.md` | The original 18-test matrix, with the round-3 record appended |
| `SHA256SUMS.txt`, `BUILD_METADATA.txt` | Checksums and provenance |

---

## What to do

`M0_FINAL_ACCEPTANCE.md`, in order. Flash it, **look at the screen before
opening PuTTY** — that is test 1 — then work through static stability, the
animation at 30 FPS, the 30-minute soak, three power cycles, the clock, and ten
minutes on a phone charger with no computer attached.

Then two questions at the end, which are yours alone:

1. Do you approve the rendering and timing architecture?
2. Do you approve closing M0 and starting M1?

The retention question that used to be third is answered: you deferred it.

---

## Known limitations

- **Owner observations are not automated results**, and the two are labelled
  separately throughout. Every claim about how the display looks is yours.
- **No electrical measurement was ever made.** No oscilloscope, no logic
  analyser, no photometer. Every setup-window figure is arithmetic.
- **The ST7701S data sheet is not available to this project**, so no panel
  timing compliance is claimed.
- **The shimmer's mechanism is not proven**, only consistent with the
  arithmetic and with the outcome.
- **RTC retention is deferred, not passed.** Tested, failed, and deferred by
  your decision; a backup cell on `BAT1` is optional and must never be required.
- **Battery operation is unspecified.** Evaluated in M7, and nothing is selected
  before its specifications are verified. Two prerequisites: discrepancy D4
  (battery ADC on GPIO41 or not) is unresolved, and constraint 6 — do not modify
  charging circuitry — has to be resolved before that milestone starts.
- **30 FPS is provisional** — the rate that was tested and worked. The 10 FPS
  floor and 20 FPS target for the representative workload are unchanged.
- **The worst update in your run took 30,009 µs**, 90% of a frame period at
  30 FPS. It did not show, and the new beam-wait figures should explain it.
  Worth watching during the soak.
- **The 18-test functional matrix was never returned** from round 1. It
  succeeded functionally; the paperwork is outstanding.
- **An incremental build may not reproduce this checksum.** Build clean, or use
  `scripts/package_release.sh`, which now does.

See `docs/RISKS.md` — 23 risks, R18 through R23 added or revised during M0-F.
