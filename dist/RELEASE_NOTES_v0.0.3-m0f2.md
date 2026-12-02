# LUMEN M0-F Round 2 — Blink Fix and Shimmer Diagnostics

**Pre-release. Diagnostic firmware only — this is not a LUMEN product build.**

Target hardware: **Waveshare RP2350-LCD-4, non-touch variant.**

Your round-1 results split one complaint into two unrelated defects. This build
fixes one of them and builds the experiment that will identify the other.

---

## ⚠ Nothing below is marked passed

No visual acceptance criterion is passed. All of them — S1–S5 carried over, plus
B1–B7 and C1–C5 — are **PENDING**, and only what you see on the glass can change
that. Host tests and screenshots establish nothing about physical display
stability.

| Gate | Status |
|---|---|
| **M0 Gate A** — software ready for physical validation | **PASS** |
| **M0 Gate B** — physical validation complete | **PENDING** |
| **M0-F** — visual stability | **ROUND 2, awaiting physical validation** |
| **M0** | **OPEN** |
| **M1** | **NOT STARTED** |

---

## What your round-1 results established

| Mode | Your result | What it told us |
|---|---|---|
| V01, V02 | stable, slight fine shimmer | The panel and scanout engine are sound. The shimmer is something else. |
| V03, V04 | visible flickering | **Confirmed the main round-1 hypothesis.** V01 and V03 display a byte-identical picture and differ only in whether the firmware keeps writing it. |
| V05, V06 | stable to 60 FPS | Localized updates work for one character. |
| V07 | **each character blinks several times a second** | A second, narrower defect in the update path. |

Two problems, investigated separately, with no assumption that fixing one fixes
the other:

### Defect A — the blinking. Found, explained, fixed.

A localized update rubbed out the background under each character's old
position, then animated the pond, then the smoke, and only then drew the
characters back. **Between the first step and the last, the picture in memory has
no characters in it** — and the panel is reading that memory continuously. There
is no moment when it is not.

That explains why V05 was fine and V07 was not: with one character the gap
between erasing and redrawing is the very next instruction; with three plus the
pond and the smoke, the gap spans all of that other work.

Two parts of our first explanation turned out to be wrong, and the tests caught
both:

- Character 0 **cannot** be affected by the pond, because its row does not reach
  the pond at all.
- The characters walk at 5 to 10 pixels per *second*, so they take 12 to 19
  seconds to reach the pond in the first place.

Since you saw all three blinking from the start, the pond can only be part of
it, and the per-character gap has to be the main mechanism. Both are fixed by
the same change. Full reasoning, including the correction:
`docs/milestones/M0F_BLINK_INVESTIGATION.md`.

**The fix.** Each changed rectangle is now built **complete** — scenery, water,
smoke and characters together — in a separate 11,520-byte buffer, and the
finished rectangle is copied onto the screen in one pass. The screen goes
straight from the old picture to the new one and never holds a half-finished
state. The worst single copy is about 3 µs, against a 925 µs gap between frames.

The old method is still there, selectable, so you can switch between them and
see the difference:

```
visual path legacy     the old way, which blinked
visual path staged     the new way (the default)
```

### Defect B — the shimmer. Not ours, and not yet identified.

In V01 the firmware draws the picture once and then never touches the
framebuffer again. You can now confirm that yourself:

```
visual 1
fbhash          (wait ten seconds)        fbhash
```

Two identical checksums mean the picture in memory did not change by a single
bit while you watched it shimmer — **which rules out every line of drawing code
in this project.**

Four candidates remain, in the signal path and the panel, and they make
different predictions about *which* patterns shimmer. So this build ships 26
static patterns, each drawn once and held, chosen so that your results identify
the cause:

| If this shimmers | and this does not | then |
|---|---|---|
| `vstripe1` | `hstripe1` | the data lines are being sampled too close to their transitions |
| both equally | flat colours | data starvation or coupling — `load` and `pads` tell them apart |
| `gray50` | — | panel inversion; needs the ST7701S data sheet |
| in proportion to how many colour lines change | — | coupling into two panel inputs this board leaves unconnected |

`vstripe1` and `hstripe1` are the same colours, the same contrast and the same
stripe width, differing only in whether the stripes run up-and-down or across.
**That one comparison is the most valuable thing in this release.**

No speculative fix has been applied, and nothing writes to the panel's
registers. Full reasoning:
`docs/milestones/M0F_SHIMMER_INVESTIGATION.md`.

---

## Artifact

| | |
|---|---|
| File | `lumen-m0.uf2` |
| Size | 229,376 bytes |
| **SHA-256** | `22af0206df9f2c3dcd6bb7a233a4b59b54410a46c7478cda9640b930b88e3e47` |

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
sha256sum -c SHA256SUMS.txt
```

The hash must match exactly. It is a different hash from v0.0.2-m0f — a
different binary, as expected.

---

## Provenance

| | |
|---|---|
| Built from commit | `6e3c2f6bef3420952703e08f8f64c0f3e6048863` |
| Commit read back from the ELF | `6e3c2f6bef34` ✓ matches |
| Working tree at build time | clean (excluding `dist/`, which is build output) |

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
| Flash | 106,308 B (0.63% of 16 MB) |
| SRAM | 487,884 B of 512 KiB (93.06%), **36,404 B free** |
| — of which framebuffer | 460,800 B (450 KiB) |
| — of which staging band | 11,520 B (480 × 12 physical pixels) |
| Uncommitted after the 16 KiB reserve | 20,020 B |
| Host tests | **328/328 passing**, 16,138,929 assertions, clean under ASan + UBSan + LSan |
| Warnings | 0, with `-Werror` |

Still **one** framebuffer. Still no PSRAM, no overclocking, native 480×480.

---

## New commands

```
visual iso [1..8]              isolation workloads; no argument lists them
visual path legacy | staged    how a localized update reaches the panel
visual beam on | off           staged copies wait for the scanout to pass
pat list                       the 26 static patterns, with exact RGB565 values
pat <name>                     render one pattern once and hold it
fbhash                         CRC-32 of the framebuffer; run it twice
signal                         pad, bus and pixel-clock parameters
pads drive 2|4|8|12            pad drive strength on the display pins
pads slew fast | slow          pad slew rate on the display pins
busprio high | default         scanout DMA bus priority
load on | off                  bus traffic competing with the scanout DMA
```

Everything from v0.0.2 still works, including `visual off` for the original
D01–D07 cycle.

`visual status` now separates the time spent **waiting** for vertical blanking,
the time spent **composing** off-screen, and the time the framebuffer was
actually **being written** — and says whether the worst write fits inside the
925 µs blanking interval. Round 1 reported a single 9,358 µs figure for all of
it, most of which turned out to be waiting; the number that matters was never
measured. Now it is.

---

## Assets in this release

| File | What it is |
|---|---|
| `lumen-m0.uf2` | **The firmware to flash** |
| `M0F_VISUAL_VALIDATION_2.md` | **Start here.** The round-2 guide, Windows 11 + PuTTY |
| `M0F_VISUAL_VALIDATION.md` | Round 1, with your results recorded |
| `M0_PHYSICAL_VALIDATION.md` | The original 18-test functional matrix |
| `SHA256SUMS.txt` | Checksums for every build artifact |
| `BUILD_METADATA.txt` | Full provenance |

---

## What to do

Read `M0F_VISUAL_VALIDATION_2.md`. About 50 minutes, in two halves.

**Part A, 20 minutes** — the blink. Switch between `visual path legacy` and
`visual path staged` in V07, then run the eight isolation workloads on both
paths and tell us the first one that misbehaves.

**Part B, 30 minutes** — the shimmer. This is the more valuable half, because
defect A we understand and defect B we do not. Two `fbhash` values, the 26
pattern ratings, and above all `vstripe1` against `hstripe1`.

---

## Known limitations

- **Every shimmer and brightness finding is a subjective physical observation.**
  No photometer, no oscilloscope, no logic analyser. None is claimed.
- **The shimmer may not be fixable in firmware.** If it turns out to be the
  panel or the board's wiring, the honest options are to live with it, to avoid
  the spatial frequencies that trigger it in the artwork, or to change hardware.
  The experiments are built so that even that answer arrives with evidence.
- **The ST7701S data sheet is not available to this project**, so the panel's
  required data setup time and the bit fields of its inversion register cannot
  be checked against a specification.
- **Running at the rated 150 MHz leaves roughly 11 ns of data setup**, against
  roughly 19 ns in Waveshare's own 240 MHz configuration, with twice the
  pixel-to-pixel variation. If that is the shimmer's cause, the remedies are pad
  drive, a deterministic data-to-clock phase in the PIO program, or a lower
  pixel clock — **not** overclocking, which stays excluded.
- **V05 and V06 now run the new update path by default.** They passed on the old
  one, so please give them a few seconds of attention again rather than assuming
  the earlier result carries over.
- **The staged path could introduce an artefact we have not predicted** — a seam
  between bands, a trail, a region that stops refreshing. Finding that is part
  of the point.
- **The M1 memory projection is now thin**: about 3.4 KiB over the 16 KiB
  reserve, down from 12 KiB, because this round spent 12.6 KiB on the staging
  band and the diagnostics. Two identified levers would return 6.8 KiB of it.
- **microSD read/write is still deferred.** `sd test` reports `DEFERRED`.
- **No display or board dimensions are documented.** The published figures
  belong to a different Waveshare product and were withdrawn.

See `docs/RISKS.md` — 20 risks, including the three added this round.

---

## Reporting results

1. `M0F_VISUAL_VALIDATION_2.md` with every table filled in
2. **The §8 pattern table**, and the `vstripe1` vs `hstripe1` answer
3. **The direction** answer from §10 — does more pad drive help or hurt?
4. Both `fbhash` values from §7
5. The `visual status` block from §6, including `worst write fits in blanking`
6. The PuTTY log
7. A video of `legacy` then `staged` in V07 if you can manage one
8. Your answer to §11's third question: if the shimmer could not be improved at
   all, would this still be acceptable to you?

That last one is a genuine decision and it is yours to make.
