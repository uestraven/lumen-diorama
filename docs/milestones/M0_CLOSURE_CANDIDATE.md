# M0 Closure Candidate

**Status: CANDIDATE. M0 is not closed. Closure requires the owner to complete
the acceptance procedure in `M0_FINAL_ACCEPTANCE.md`.**

Both visual defects found during M0-F have corrective implementations that the
owner has physically validated under the reported test conditions. This document
records what was validated, what was not, what is deferred and why, and what
still blocks closure.

---

## 1. Owner-reported physical validation

Round 3, firmware commit `747eae2d1685`. **These are the owner's observations,
not automated results.**

| Reported | |
|---|---|
| Test B | **successful** |
| `pclk 15` | **eliminated the visible shimmering** |
| Staged rendering path at 30 FPS | **worked flawlessly** |
| Character blinking | **none objectionable during this test** |

No results were reported for individual static patterns, framebuffer checksums,
the load or pad-drive experiments, or the commensurability probes. **Nothing in
this document rests on any of them**, and §5 records each as deferred or not
required with a reason.

### Telemetry, as supplied

The serial log was truncated. Everything below is quoted; nothing is inferred
except where §2 says so explicitly.

| Quantity | Value |
|---|---|
| Application updates | 1,827 |
| Elapsed | 60,882 ms |
| Application rate | ~30.01 FPS |
| Panel frames | 3,514 |
| Panel refresh | ~57.72 Hz |
| Rendering path | staged |
| Mean total update | 12,534 µs |
| Worst total update | 30,009 µs |
| Mean vertical-blank wait | 3,630 µs |
| Mean off-screen composition | 2,748 µs |
| Dirty regions, last update | 3 |
| Staging bands, last update | 12 |
| Panel share updated | 2.00% |
| Beam waits | 600 |
| DMA errors | **0** |
| Stall recoveries | **0** |
| Runtime free heap | 38,392 B |
| Heap used | 0 B |
| Static below heap | 485,896 B |
| Core 0 stack reservation | 8,192 B |
| Core 0 stack high-water, lower bound | 1,500 B |

---

## 2. What the telemetry confirms, and what it leaves open

### The timing arithmetic is confirmed against hardware

| | Predicted | Measured | Error |
|---|---|---|---|
| Panel refresh at ÷5 | 57.726 Hz | **57.72 Hz** | < 0.02% |

`3,514 frames ÷ 60.882 s = 57.718 Hz`. The arithmetic in
`engine/include/lumen/scanout_timing.h` describes this hardware. **That is a
confirmation of the model, not of why the shimmer went away** — see §4.

Application rate: `1,827 ÷ 60.882 s = 30.009 FPS` against 30 requested. The
pacing works.

### The memory model reconciles to the byte

This is the first exact agreement between the linker map and the running board:

| | Value | Source |
|---|---|---|
| `__end__ − 0x20000000` | **485,896 B** | linker map |
| Static below heap | **485,896 B** | owner's `memory` |
| `__HeapLimit − __end__` | **38,392 B** | linker map |
| Runtime free heap | **38,392 B** | owner's `memory` |
| `485,896 + 38,392` | 524,288 B | = exactly 512 KiB |
| Heap used | 0 B | no allocation after init, as designed |
| Core 0 stack | 8,192 B | `__StackTop − __StackLimit`, both scratch banks |

The remaining 2,024 B difference against the linker-derived *total* of 487,920 B
is the documented structural offset: the 2,048-byte reserved `.heap` section,
which the section-size sum includes and `__end__` excludes, less 24 bytes of
inter-section alignment. See `MEMORY_BUDGET.md` §7.

**Heap used is zero after a 60-second run**, which is the no-dynamic-allocation
rule holding on real hardware rather than by inspection.

### What the telemetry does NOT establish

The breakdown does not close, and the missing fields were in the truncated part
of the log:

```
mean total update                12,534 µs
  mean vertical-blank wait        3,630 µs   (writes nothing)
  mean off-screen composition     2,748 µs   (invisible to the panel)
  ───────────────────────────────────────
  unattributed                    6,156 µs
```

**The framebuffer-write time was not supplied and is not inferred here.** The
residual is an *upper bound* on it, not a measurement, because the total is
timed around the whole update — it also contains the dirty-region computation,
the scene-state update, loop overhead, and the beam waits.

The beam waits are the most likely home for most of it. There were **600 of
them across 1,827 updates** with **12 bands in the last update**, and each wait
is bounded by a band's height in line periods — about 410 µs at 15 MHz. An
update in which many bands each waited could spend milliseconds there. That is
consistent with the **worst total of 30,009 µs**, which is 90% of a 33.3 ms
frame period at 30 FPS.

**This was an instrumentation gap, now fixed.** Beam-wait time was counted but
never totalled, so there was nowhere to attribute it. `visual status` now
reports the beam-wait total, mean and worst per update, so the next run's
arithmetic closes instead of being argued about.

It is not a defect: the owner reported the result as flawless, 30 FPS was
sustained, and `visual beam off` remains available if pacing ever matters more
than tear-free band commits. It is recorded as something to watch during the
30-minute soak.

---

## 3. The production baseline

Adopted, and **selected automatically at boot with no serial command**.

| Parameter | Value | Where it is set |
|---|---|---|
| System clock | 150 MHz, rated maximum | SDK default; `timing::kSysClockHz` |
| Pixel clock | **15 MHz, divider 5 (integer)** | `hal::kProductionPixelClock`, applied before the first frame |
| LCD refresh | ~57.726 Hz computed, 57.72 Hz measured | derived |
| Framebuffer | one, native 480 × 480 RGB565, 460,800 B | `fb::g_lumen_framebuffer` |
| Update path | **staged dirty-region composition** | `VisualPath::kStaged`, the default |
| Staging buffer | **11,520 B**, 480 × 12 physical | `fb::kStageRows` |
| Scanout-aware commits | on | `visual_set_beam_aware(true)` |
| Application target | **30 FPS, provisional** | `timing::kProductionTargetFps` |
| Representative workload minimum | 10 FPS | unchanged requirement |
| Representative workload desired | ≥ 20 FPS | unchanged requirement |
| SRAM safety reserve | 16 KiB minimum | `fb::kSafetyMarginBytes`, enforced at build time |

30 FPS is **provisional**: it is the rate that was tested and worked, which is
not the same as a rate the product requires. The 10 FPS floor and 20 FPS target
for the representative workload are unchanged.

### Retained as diagnostics only

| Superseded configuration | Still reachable by | Why it is kept |
|---|---|---|
| D01–D07 diagnostic sequencer | `visual off` | The 18-test functional matrix uses it |
| Legacy update path (restore-then-draw) | `visual path legacy` | Reproduces defect A on demand; a fix that cannot be turned off cannot be demonstrated |
| 16 MHz fractional divider | `pclk 16` | Reproduces defect B on demand; also the fallback if 15 MHz ever proves wrong |
| 12.5 MHz divider | `pclk 12` | Dose-response diagnostic; below the flicker floor, never a candidate |
| Isolation workloads 1–8 | `visual iso N` | Localising a future regression |
| 31 static patterns | `pat <name>` | Characterising a future artefact |
| Pad drive / slew, bus priority, load | `pads`, `busprio`, `load` | Untested hypotheses, see §5 |

None of these is the default. Boot prints the active baseline so it can be
confirmed without typing anything.

---

## 4. Defect dispositions

### Defect A — character blinking · CORRECTED, physically validated

| | |
|---|---|
| Cause | A localized update restored the background under each character and redrew the characters in a later pass, so the framebuffer held a frame with characters missing while the scanout was reading it. `M0F_BLINK_INVESTIGATION.md` |
| Correction | Each dirty region is composed complete — scenery, water, smoke and every intersecting character in depth order — into an 11,520-byte staging band, and the finished band is copied in. No intermediate state is exposed. |
| Owner's result | **Staged path at 30 FPS worked flawlessly; no objectionable blinking.** |
| Automated support | 345 host tests. Atomicity after every band copy; equivalence against a full compose over hundreds of updates at five band heights; the legacy path's violation demonstrated rather than described. |
| Retained | Complete-region composition and bounded staging, as required. |

The failed approach is recorded, not deleted:
`atomicity.the_legacy_path_violates_it_which_is_the_defect` demonstrates it, and
`visual path legacy` reproduces it on hardware.

### Defect B — fine shimmering · PRACTICALLY CORRECTED, mechanism not proven

| | |
|---|---|
| Correction | 15 MHz integer-divider scanout. `pclk 15`, now the boot default. |
| Owner's result | **Eliminated the visible shimmering.** |
| Status of the explanation | The divider 4.6875 is not an integer, so the PCLK low phase — the window the panel's data has to settle in — alternated between 4 and 5 system cycles. Divider 5 makes it constant at 5. |

**What is explicitly not claimed:**

- **The electrical mechanism has not been independently proven.** No
  oscilloscope, no logic analyser. Every setup-window figure is arithmetic over
  the PIO programs. The artefact disappearing when the arithmetic predicted it
  would is consistent with the explanation and is not a proof of it.
- **No formal panel timing compliance is claimed.** The ST7701S data sheet is
  not available to this project, so no figure can be checked against a
  manufacturer specification. 15 MHz is *below* the 16 MHz that demonstrably
  drove this panel, which is the conservative direction, and that is the whole
  of the safety argument.
- **Panel inversion interacting with the stripe period was never excluded.** It
  remains a plausible alternative contributor that could not be tested without
  the data sheet. That the fix works does not retire it as an explanation.

A practical correction that works for a reason we believe but cannot measure is
worth having, provided the distinction is recorded. It is recorded here, in
`display_timing.h` beside the constant, and in the release notes.

---

## 5. Experiments deferred or not required

Per the brief: **none of these is marked passed.** Each is suspended with a
reason, and each remains available if new evidence warrants it.

| Experiment | Disposition | Justification |
|---|---|---|
| Asymmetric PCLK duty (2 cycles low, 1 high) | **DEFERRED — not required** | Would roughly double the setup margin at 16 MHz while keeping 61.6 Hz. The artefact is gone at 15 MHz, so the only gain would be 3.85 Hz of refresh rate at the cost of editing the one file with no test coverage and a known-good vendor implementation. Arithmetic retained in `M0F_TIMING_INVESTIGATION.md` §6 if 57.7 Hz ever proves insufficient. |
| `pads drive` / `pads slew` sweep | **DEFERRED — not required** | Was designed to discriminate setup marginality from coupling into the undriven inputs. The coupling hypothesis was already weakened by the pattern sweep (severity independent of switching-line count) and the pixel-clock change resolved the symptom. Commands retained. |
| `load` / `busprio` (DMA starvation) | **DEFERRED — not required** | Zero DMA errors and zero stall recoveries across 3,514 frames, and the artefact resolved by a change that has nothing to do with bus contention. Retained because PIO cannot count underruns, so perturbation is the only test available if anything similar recurs. |
| Commensurability probes `vstripe3/5/6/8/16` | **DEFERRED — not required** | Built to discriminate the pixel-clock hypothesis from panel-side explanations. The fix landed first. They would now answer a question about mechanism, not about the product, and §4 already declines to claim the mechanism. Patterns retained. |
| `pclk 12` dose-response | **NOT REQUIRED** | Only needed if 15 MHz had helped but insufficiently. It did not. |
| Panel register changes (`0x21`, `0xC2` inversion) | **SUSPENDED** | Needs the ST7701S data sheet. Speculative modification is excluded by the brief and by project policy. The two writes are identified for whoever has it. |
| `fbhash` during a static pattern | **OUTSTANDING, not deferred** | Still never run. Cheap, and it is the only empirical support for "the firmware is not writing to the framebuffer during a static hold". Carried into the acceptance procedure as a single optional command. |
| Individual static pattern ratings at 15 MHz | **NOT REQUIRED for closure** | The owner's judgement is that ordinary imagery is clean, which is the criterion that matters. Artificial stress patterns are recorded separately and a residual artefact in one is not equivalent to one in artwork. |

---

## 6. RTC findings

The physical log reports `RTC OSCILLATOR_STOPPED` and the timestamp cannot be
trusted. Investigated against the PCF85063A register map and the board
schematic, both recorded in `docs/hardware/HARDWARE_REFERENCE.md`.

### Conclusion: missing backup hardware, not a firmware defect

**The PCF85063A has a single supply pin. It keeps time only while it is
powered.** There is no separate always-on backup input on the chip. This board
brings a backup supply in on `BAT1` — an SH1.0 2-pin connector, through a
1N5819 Schottky diode and a 100 kΩ resistor — which ORs into the RTC's supply.

With nothing connected to `BAT1`, removing USB power stops the oscillator. The
chip sets the oscillator-stop flag and **never clears it itself**. So
`OSCILLATOR_STOPPED` on every power-up is the **expected** behaviour of this
board in its as-delivered state.

### Firmware audit — no defect found

| Checked | Finding |
|---|---|
| Does boot clear the OS flag? | **No, deliberately.** `rtc_configure()` writes only Control_1. The flag lives in bit 7 of the Seconds register, which boot never writes. Clearing it without setting the time would hide the fact that the time is wrong. |
| Does boot reset the RTC or its status? | **No.** Control_1 is read first and written only if bits differ, clearing STOP, the 12-hour bit and EXT_TEST, and preserving everything else including CAP_SEL (the crystal load selection, which depends on the fitted crystal). A software reset needs the value `0x58` written to Control_1, which the firmware never writes. |
| Does boot overwrite a valid clock? | **No.** If the chip holds a plausible time with the flag clear, it is left alone — so the owner's clock survives a reflash. |
| Does `rtc set` clear the flag? | **Yes, and it verifies it.** `encode_time` writes the seconds register with bit 7 clear, and `rtc_set` re-reads, decodes, and **fails** if the flag is still set. It also halts the counter across the seven-register write so a carry cannot land mid-write, and checks the read-back against the requested time within a tolerance. |
| Is the oscillator stopped by clearing STOP? | **No.** STOP gates the counter, not the oscillator; the chip keeps the crystal running while STOP is set, which is why `rtc_set` can use it safely. |

**One residual observation, low severity, not changed:** if a bus fault made
Control_1 read back as `0xFF` while still acknowledging, the masked write would
set CAP_SEL and the interrupt-enable bits. It would not trigger a reset (`0x58`
is required) and the condition implies a broken I2C bus anyway, so working code
is left alone. Recorded here rather than silently fixed.

### Owner decision, 2026-12-03 — the question is closed

The owner tested retention, **it failed**, and has deferred it:

> **RTC backup hardware is optional provided a reliable date/time configuration
> mechanism is available. RTC retention across power loss is explicitly deferred
> for M0 — deferred, not passed.**

Also decided: continuous USB power remains the primary development
configuration, and rechargeable battery operation is evaluated in a new
milestone **M7**. At startup the firmware determines whether the RTC holds
trustworthy time; if it does not, the diorama runs **fallback daytime operation
with no real-world synchronisation** and adopts a valid time the moment one is
supplied — with no menu and no overlay, ever. A **flash-persisted timestamp is
never presented as trustworthy current time** after an unknown interruption.
Time is stored internally in UTC; the time-zone configuration and owner
preferences persist. USB serial configuration is retained for development, and a
desktop utility and physical enclosure controls are to be evaluated for
production. No touch capability is assumed.

Full decision record: `docs/architecture/POWER_AND_TIME.md`. **None of it is
implemented during M0.**

### Does this block M0?

**No, and it no longer needs a decision — the owner has made it.** The
distinction:

| Criterion | Status |
|---|---|
| RTC is detected on I2C1 at 0x51 | owner-reported working in round 1 |
| RTC can be set and reads back correctly | **to be confirmed** in the acceptance procedure — two commands |
| RTC retains time across a power cut | **tested, FAILED, DEFERRED by owner decision** |

Retention was always physical test **P16, optional, needs a cell**. It is not in
the Gate B mandatory list. So M0 can close with retention **UNVERIFIED** —
provided the owner accepts the limitation explicitly rather than by omission.

### Product consequence — now decided

LUMEN's premise includes **real-world-synchronised day and night**. Without
retention the wall-clock time is lost on every power interruption. The options
that were open last round, with the owner's decision marked:

| Option | Owner's decision |
|---|---|
| Fit a cell or supercap on `BAT1` | **Optional.** Permitted as an accuracy upgrade, never required — constraint 5 forbids requiring added electronics. |
| Persist the last known time and resume from it | **REJECTED as a source of current time.** A persisted timestamp is a lower bound, not a time; presenting it as now means a confidently wrong clock, which is worse than an unsynchronised one. It may still be used as a monotonic floor, for event ordering and for elapsed-time minima. |
| Ask the owner to set the clock after an outage | **Adopted, but never as a demand.** The mechanism is *available*, not presented: the diorama shows no menu and no prompt. |
| Run unsynchronised until told otherwise | **Adopted as the fallback.** Fallback daytime operation, with a valid time adopted the moment one arrives. |
| Battery operation | **Evaluated in M7.** Would turn "power loss" from *every time the ornament moves* into *the battery went flat*. |

**My earlier recommendation was flash-persisted time as the default, and the
owner overruled it.** Correctly: the outage length is unknown, so the persisted
value is a lower bound and nothing more. The reasoning is written out in
`POWER_AND_TIME.md` §3 along with the uses that remain legitimate.

Recorded as risks **R21** (retention, deferred) and **R23** (battery operation
unspecified, with discrepancy D4 and constraint 6 as prerequisites).

---

## 7. Memory

### Reconciliation

Byte-exact; see §2. The two runtime figures match the linker map exactly and the
2,024-byte offset against the section-size total is structural and explained.

### Current state

| | Bytes | Note |
|---|---|---|
| Framebuffer | 460,800 | |
| Staging band | 11,520 | preserved as required |
| Bus-load generator scratch | 1,024 | **diagnostic only** |
| Everything else static | 14,588 | |
| **Total static** | **487,932** | 93.06% of 512 KiB |
| **Free** | **36,356** | |
| Required reserve | 16,384 | |
| **Uncommitted** | **19,972** | |

### Diagnostic-only memory reclaimable in a production build

| Item | Bytes | Reclaim by |
|---|---|---|
| Bus-load generator scratch | 1,024 | Dropping `signal_tuning`'s load generator; it exists only to test a hypothesis now deferred |
| Benchmark frame-time histogram | 1,048 | Dropping D06's benchmark, which the production baseline does not use |
| Serial line reader | 104 | Only if the console goes entirely, which is not recommended |
| **Reclaimable without touching anything load-bearing** | **≈ 2,072** | |

Plus one structural lever: halving the staging band to 6 physical rows returns
**5,760 B** at the cost of twice as many copies per region. The worst exposed
write is already microseconds against a ~987 µs blanking window, so this is
close to free — but it is not needed and will not be done speculatively.

### M1 projection, updated

| Item | Estimate |
|---|---|
| 10 inhabitants × 128 B | 1,280 |
| Tilemap, 3 layers × 15×15 | 675 |
| Weather particles, 64 × 16 B | 1,024 |
| Travellers and wildlife, 8 entities | 1,024 |
| World clock, calendar, season, event state | 256 |
| Persistence staging (one flash sector) | 4,096 |
| Lighting palette sets, 8 × 64 B | 512 |
| Pathfinding working set (15×15 A*) | 2,048 |
| Dirty-region list | already implemented, 192 B, counted |
| Region composition scratch | covered by the staging band |
| **Subtotal** | **≈ 10,900** |
| Contingency, 50% | 5,450 |
| **Projected** | **≈ 16,400** |

Against 19,972 B uncommitted: **≈ 3.5 KiB spare on top of the 16 KiB reserve**,
or ≈ 5.5 KiB once the diagnostic-only allocations are dropped from a production
build, or ≈ 11 KiB if the staging band is also halved.

**The projection fits, with thin but real headroom, and two identified levers
before anything architectural is on the table.** No change to the framebuffer
resolution is contemplated.

---

## 8. Automated verification

| | |
|---|---|
| Host tests | **345 passing**, 17,319,251 assertions |
| Sanitizers | clean under AddressSanitizer, UndefinedBehaviorSanitizer, LeakSanitizer |
| Firmware warnings | 0, with `-Werror` |
| Memory budget | enforced at build time; passes |
| Hygiene | clean |
| Reproducibility | byte-identical across two clean builds from separate directories |

Tests added during M0-F, by what they protect:

| Area | Tests |
|---|---|
| Dirty-region merging, disjointness, overflow | `test_dirty.cpp` |
| Staged update: band geometry, blit, equivalence, atomicity, depth order, content presence | `test_staged_update.cpp` |
| Static pattern suite: determinism, exact values, periods, commensurability | `test_still_patterns.cpp` |
| Scanout timing arithmetic, baseline pinned against firmware constants | `test_scanout_timing.cpp` |

Every one of those suites was mutation-tested: the code it covers was broken
deliberately and the failure confirmed. Three mutations survived the first
attempt and the gaps they exposed were fixed — recorded in
`M0F_BLINK_INVESTIGATION.md` §8.

**What none of it establishes:** anything about the panel. Every claim about how
the display looks in this document is the owner's observation.

---

## 9. What still blocks closure

| # | Item | Why it is outstanding |
|---|---|---|
| 1 | Automatic baseline selection on boot | Implemented this round; never run on hardware |
| 2 | 30-minute soak at the production baseline | Never run at 15 MHz or on the staged path |
| 3 | Three power cycles | Never run at the production baseline |
| 4 | Autonomous operation with no terminal attached | Never run since the boot default changed |
| 5 | RTC set and read-back | Two commands; never confirmed in a returned log |
| ~~6~~ | ~~RTC retention~~ | **RESOLVED: tested, failed, deferred by owner decision 2026-12-03. Not passed.** |
| 7 | Runtime memory stability over the soak | One `memory` reading before and after |
| 8 | The 18-test functional matrix | Round 1 succeeded functionally but the completed matrix was never returned |

Items 1–5 and 7 are covered by `M0_FINAL_ACCEPTANCE.md`, which reuses existing
evidence and does not repeat any diagnostic already completed. Item 6 is closed
by owner decision. Item 8 is a
paperwork gap, not a technical one, and the acceptance procedure asks for the
minimum that closes it.

**M0 does not close until the owner completes that procedure and says so.**
