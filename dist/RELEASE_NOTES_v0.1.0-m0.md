# LUMEN v0.1.0 — M0 Complete

**M0 is closed. Gate B is passed. Authorized by the owner on 2026-12-03.**

Target hardware: **Waveshare RP2350-LCD-4, non-touch variant.**

This is the same firmware you physically accepted as `v0.0.5-m0-rc1`, re-released
under its milestone version. **The binary was not rebuilt** — the checksum below
is byte-for-byte the one you tested.

---

## The result

The board drives the panel at **57.726 Hz** from a single native 480×480 RGB565
framebuffer in SRAM, with **30 application updates per second**, **zero** DMA
errors, **zero** scanout stall recoveries, **zero** heap use after start-up, and
**19,972 bytes** of SRAM uncommitted above the 16 KiB safety reserve.

| Gate | Status |
|---|---|
| **M0 Gate A** | **PASS** |
| **M0 Gate B** | **PASSED** |
| **M0** | **COMPLETE** |
| **M1** | **READY TO BEGIN — not started** |

Acceptance: **16 of 18 original tests passed, 2 deferred, none failed and open**,
plus all twelve of your final acceptance items. The reconciled matrix, with the
evidence kind named for every row, is in `M0_FINAL_REPORT.md` §6.

---

## Artifact — unchanged from v0.0.5-m0-rc1

| | |
|---|---|
| File | `lumen-m0.uf2` |
| Size | 243,712 bytes |
| **SHA-256** | `605913cb5873e3ddd201fcf446dc83e6c6ba3f00b69828a65e42911cd4299fca` |
| Build commit | `6ecf1b388cb8f889627be673a0eabac92158e5bb` |

**If you have already flashed `v0.0.5-m0-rc1`, there is nothing to do.** It is
the same file. Verify with:

```powershell
Get-FileHash .\lumen-m0.uf2 -Algorithm SHA256 | Format-List
```

### Build commit versus closure commit

The tag points at the **documentation closure commit**; the binary was built from
`6ecf1b388cb8`, several commits earlier. That is deliberate — rebuilding to match
a new tag would embed a different commit string and produce a different, equally
valid, but **unaccepted** binary.

So when tracing a serial log: the firmware reports `6ecf1b388cb8`, and that is
the only commit a log can be traced to. `BUILD_METADATA.txt` records it in place.

Reproducible: byte-identical across two independent clean builds. **Build clean**
— an incremental build may not reproduce this checksum (R22).

---

## Locked architecture baseline

| | |
|---|---|
| MCU clock | 150 MHz, rated maximum. **No overclocking** |
| Pixel clock | **15 MHz, PIO divider 5, integer** |
| Panel refresh | ≈ **57.726 Hz** |
| Display | native **480 × 480 RGB565** |
| Framebuffer | **one**, 460,800 bytes, SRAM-resident |
| Rendering | **complete-region staged composition** |
| Staging buffer | **11,520 bytes** |
| Commits | **beam-aware** |
| Application target | **30 FPS, provisional** |
| Representative workload | **≥ 10 FPS** required, **≥ 20 FPS** desired |
| SRAM reserve | **16 KiB minimum** |
| Assets | **flash-resident** |
| PSRAM | **none** |
| Power | **continuous USB-C**; battery evaluated in M7 |

Selected automatically at boot. The superseded configurations remain as
diagnostics: `visual off`, `visual path legacy`, `pclk 16`, `pclk 12`, the
isolation workloads and the 31 static patterns.

---

## What is explicitly not claimed

- **The 30 FPS figure is the diagnostic workload**, not the future ten-villager
  simulation. That performance is **unverified** and is carried as a risk.
- **The shimmer's electrical cause was never instrumentally established.** No
  oscilloscope, no logic analyser. The fix works; the arithmetic that predicted
  it is arithmetic.
- **No formal panel timing compliance.** The ST7701S data sheet is not available
  to this project.
- **RTC retention is deferred, not passed.** Tested, failed, accepted.
- **The thirty-minute soak is your observation**; the serial excerpt covers only
  part of the window.
- **The current artwork is not production artwork.** It exists to make
  instability visible.

---

## Known limitations carried forward

Ten items, none silently dropped, all in `docs/RISKS.md` (24 risks):

production memory headroom is thin (≈ 3.5 KiB over the reserve against the M1
projection) · ten-character performance unverified · shimmer mechanism not
instrumentally established · no panel timing compliance · RTC retention deferred
· battery ADC pin discrepancy D4 unresolved · battery integration needs
specification verification and constraint 6 resolved first · incremental-versus-
clean build reproducibility (R22) · **heartbeat logging reports the diagnostic
test name rather than the active visual mode (R24, new)** · current artwork is
not production artwork.

R24 was found during closure and is **not fixed in this binary**, on purpose —
the accepted artifact is preserved exactly. The `panel_frames`, `dma_err` and
`heap_free` fields in that same log line are live and correct; only the `test=`
label is stale. It is the first item of post-closure housekeeping.

---

## Assets

| File | What it is |
|---|---|
| `lumen-m0.uf2` | The accepted firmware — same file as v0.0.5-m0-rc1 |
| `M0_FINAL_REPORT.md` | **The closure report.** Objectives, timeline, defects, reconciled matrix, measurements, owner acceptance, limitations, locked baseline, M1 entry criteria |
| `M0_FINAL_ACCEPTANCE.md` | The procedure you completed |
| `M0_CLOSURE_CANDIDATE.md` | The candidate that preceded acceptance |
| `M0_PHYSICAL_VALIDATION.md` | The original 18-test matrix, reconciled |
| `HARDWARE_REFERENCE.md` | Board audit: GPIO map, 4 discrepancies, 10 open questions |
| `SHA256SUMS.txt`, `BUILD_METADATA.txt` | Checksums and provenance |

---

## M1

Ready to begin, not started. Proposed phases: **M1-A** artistic resolution and
composition study, **M1-B** production asset architecture, **M1-C** production
rendering engine, **M1-D** artistic proof of concept and physical validation.

Art and engineering are now separate responsibilities — the coding agent owns
engineering, asset integration, rendering, validation and performance; the art
agent owns artistic exploration and asset creation. **All production art
requires your approval.**

Two things worth doing before M1-C commits to a design: measure ten-character
performance, and fix the heartbeat label.

---

Thank you for four rounds of careful physical testing. Every defect in this
milestone was found by looking at the panel, and none of them would have been
found any other way.
