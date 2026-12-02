# LUMEN M0 — Diagnostic Firmware for Physical Hardware Validation

**Pre-release. Diagnostic firmware only — this is not a LUMEN product build.**

Target hardware: **Waveshare RP2350-LCD-4, non-touch variant.**

---

## ⚠ No physical validation test has been performed or passed

This firmware has **never run on hardware**. All 18 tests in
`docs/milestones/M0_PHYSICAL_VALIDATION.md` are **PENDING**, and only physical
evidence can change that.

| Gate | Status |
|---|---|
| **Gate A** — software ready for physical validation | **PASS** |
| **Gate B** — physical validation complete | **PENDING** |
| **M0** | **IN PROGRESS** |
| **M1** | **NOT STARTED** |

If something does not work, that is useful information, not a failure on your
part.

---

## Artifact

| | |
|---|---|
| File | `lumen-m0.uf2` |
| Size | 172,544 bytes |
| **SHA-256** | `a94a714d13dd285d4a9d4dddf0f54fd7f7c68c1d6ddc6ee38d67725d48e0402a` |

### Verify before flashing

**Windows (PowerShell):**

```powershell
Get-FileHash .\lumen-m0.uf2 -Algorithm SHA256 | Format-List
```

**Windows (Command Prompt):**

```cmd
certutil -hashfile lumen-m0.uf2 SHA256
```

**macOS / Linux:**

```bash
sha256sum -c SHA256SUMS.txt      # or: shasum -a 256 lumen-m0.uf2
```

The hash must match exactly. A corrupted UF2 can leave the board needing the
recovery procedure in §17 of the validation guide.

> **If you rebuilt the firmware yourself and your hash differs, that is
> expected.** The firmware embeds its own source commit so a diagnostic log can
> be traced to the exact code that produced it — which means the binary
> legitimately changes whenever the commit does. Two clean builds *at the same
> commit* are byte-identical.

---

## Provenance

| | |
|---|---|
| Built from commit | `ac70ec38f8954de3b108de46d386c5fe6b75d4bb` |
| Commit read back from the ELF | `ac70ec38f895` ✓ matches |
| Tag points at | `5584985b552196c296c0f563cbedfd328d6cd398` |
| Working tree at build time | clean |

The tag points at `5584985`, not `ac70ec3`, because `5584985` is the commit
whose `dist/` metadata (`SHA256SUMS.txt`, `BUILD_METADATA.txt`) describes this
artifact. A checksum manifest cannot contain its own commit hash, so the
one-commit offset is expected — `BUILD_METADATA.txt` explains it in place.

**Reproducible:** byte-identical across two clean builds at the same commit from
separate build directories.

---

## Build

| | |
|---|---|
| Toolchain | Arm GNU 14.2.Rel1 (GCC 14.2.1, binutils 2.43.1) |
| SDK | Raspberry Pi Pico SDK 2.3.1 (`079c6f39`), TinyUSB `86ad6e56` |
| Platform | `rp2350-arm-s` — Cortex-M33, secure |
| System clock | **150 MHz — rated maximum, NOT overclocked** |
| Flash | 78,148 B (0.47% of 16 MB) |
| SRAM | 474,944 B of 512 KiB (90.59%), **49,344 B free** |
| — of which framebuffer | 460,800 B (450 KiB) |
| Host tests | **224/224 passing**, clean under ASan + UBSan + LSan |
| Warnings | 0, with `-Werror` |

---

## What this firmware does

Flash it and the board starts testing itself immediately — no terminal, no
input, no microSD card and no RTC backup cell required. A full cycle takes 58
seconds and repeats forever.

| Test | On screen |
|---|---|
| **D01** | Solid black, white, red, green, blue — addressing and channel wiring |
| **D02** | Per-channel gradients, eight colour bars, byte-order check |
| **D03** | One-pixel border, corner markers, orientation labels, fine lines |
| **D04** | The 240×240 logical system at 2× — one logical pixel = four physical |
| **D05** | Bouncing squares and a sweeping bar, for motion and tearing |
| **D06** | A 15×15 tile village, ten walking characters with depth ordering, animated water, day/night lighting, rain and snow |
| **D07** | Five backlight brightness steps |

A USB serial console provides: `help` · `info` · `status` · `report` ·
`memory` · `memory probe` · `uptime` · `display cycle|pause|test D01..D07` ·
`bench start|stop|report` · `rtc get|set` · `sd status|test`

`bench report` reports the **LCD refresh rate** and the **application render
rate** as separate numbers — on this architecture they are unrelated, and
conflating them would hide the property the whole design turns on.

---

## Assets in this release

| File | What it is |
|---|---|
| `lumen-m0.uf2` | **The firmware to flash** |
| `SHA256SUMS.txt` | Checksums for every build artifact |
| `BUILD_METADATA.txt` | Full provenance: commit, toolchain, SDK, host |
| `M0_PHYSICAL_VALIDATION.md` | The step-by-step validation guide and 18-test matrix |

---

## How to use this

**Read `M0_PHYSICAL_VALIDATION.md` first.** It is written for someone
comfortable with computers but unfamiliar with embedded firmware, and it covers
identifying the board, entering BOOTSEL, flashing, connecting serial, running
every diagnostic, the 30-minute soak, power-cycle recovery, recovering from a
failed flash, and what to do when things go wrong.

### Windows note

The guide's command examples are written for macOS and Linux. On Windows 11:

| Task | Windows equivalent |
|---|---|
| Verify checksum | `Get-FileHash .\lumen-m0.uf2 -Algorithm SHA256` |
| Find the BOOTSEL drive | It appears in Explorer as a removable drive named `RP2350` or `RPI-RP2` |
| Install the firmware | Drag `lumen-m0.uf2` onto that drive, or `copy lumen-m0.uf2 E:\` |
| Find the serial port | Device Manager → Ports (COM & LPT), look for a new `COMn`; or `mode` at a Command Prompt |
| Open the serial console | PuTTY (Serial, your `COMn`, any speed), or Windows Terminal, or the Arduino IDE's Serial Monitor |

The board presents a standard USB CDC device, so Windows 10/11 needs no driver.
Baud rate is ignored — pick anything.

The drive disappearing on its own immediately after the copy is **correct**: the
board reboots as soon as the transfer completes. Windows may warn about a device
being removed unexpectedly. Ignore it.

---

## Known limitations

- **microSD read/write is deferred** (sub-milestone M0-F). Read-only card
  identification works; `sd test` reports `DEFERRED` and does not write to the
  card. This is deliberate — an untested filesystem writer risks your card's
  contents for an optional diagnostic.
- **No display or board dimensions are documented.** The published figures
  belong to a different Waveshare product and have been withdrawn.
- **The non-touch schematic does not exist publicly.** Pin assignments are
  inherited from the touch variant. A per-pin electrical safety audit
  (`docs/hardware/GPIO_SAFETY_AUDIT.md`) concludes no path to damage can be
  constructed from available documentation.
- **Backlight polarity is unverified.** If D07's brightness steps run backwards,
  that is a one-line fix — please report it.

See `docs/RISKS.md` for the full register.

---

## Reporting results

Please return:

1. `M0_PHYSICAL_VALIDATION.md` with every "Actual result" and "Status" filled in
2. The serial log (`report`, `memory`, `info`)
3. Photographs for D01–D05 and D07
4. A video of D05 if you can manage one
5. Anything that struck you as odd, even if no test asked about it
