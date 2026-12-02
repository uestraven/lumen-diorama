# LUMEN M0-F — Controlled Visual Diagnostics

**Pre-release. Diagnostic firmware only — this is not a LUMEN product build.**

Target hardware: **Waveshare RP2350-LCD-4, non-touch variant.**

This release exists because of your report after v0.0.1-m0: the panel lit up and
every functional test behaved, but the picture looked **dim and flashy rather
than a perfectly stationary image**. That was treated as a material visual
defect, investigated before anything was changed, and this firmware is the
instrument for checking the conclusion on glass.

---

## ⚠ No visual acceptance criterion has been passed

Nothing here has been seen on a panel. All eleven criteria (S1–S5, A1–A6) in
`M0F_VISUAL_VALIDATION.md` are **PENDING**, and only your eyes can change that.
Host tests and screenshots cannot establish physical display stability.

| Gate | Status |
|---|---|
| **M0 Gate A** — software ready for physical validation | **PASS** |
| **M0 Gate B** — physical validation complete | **PENDING** |
| **M0-F** — visual stability and brightness | **AWAITING PHYSICAL VALIDATION** |
| **M0** | **OPEN** |
| **M1** | **NOT STARTED** |

---

## What we found

Two confirmed causes, and the larger one is our own doing.

**1. A deliberate day/night brightness ramp.** D06 — the village scene you were
watching — scales every palette entry by a lighting value that ramps from
**16 % to 100 % and back every 40 seconds**. Multiplied by the 80 % backlight,
on-screen colour sat between **12.5 % and 80 %** of what the panel can produce,
averaging about 46 %. That accounts for the dimness *and* for a slow pulsing.

**2. Full-frame redraw while the panel is reading the framebuffer.** One pass of
D06 takes about **54 ms**; the panel scans a complete frame every **16.2 ms**.
So a redraw spans roughly **3.3 panel frames**, and because the terrain pass is
opaque and runs first, it erases the characters and does not put them back until
~36 ms later. The characters are genuinely absent from the framebuffer for part
of every cycle — that is the blinking. The vertical blanking interval is about
**925 µs**, which is **58× too short** to redraw a frame inside, so "just draw
during blanking" is not available for a full-screen pass.

Refuted along the way: inverted backlight polarity, PWM frequency, RGB565
conversion loss, and DMA faults. Still open as a hypothesis: the panel's own
ST7701S initialisation sequence, which we have deliberately **not** touched —
those are undocumented gamma and charge-pump values, and guessing at them is how
panels get damaged. **V02 is the test that tells us whether we need to go there
at all.**

Full reasoning, including the arithmetic and what it does *not* establish:
`docs/milestones/M0F_VISUAL_INVESTIGATION.md`.

---

## What this firmware adds

Seven **independently selectable** visual modes. Each one holds still until you
change it: no auto-cycling, no weather, no palette transitions, no brightness
ramp anywhere.

| Mode | What it shows | What it is for |
|---|---|---|
| **V01** | A detailed diorama composed **once**, then the framebuffer is never written again | The decisive test: is the panel itself stable? |
| **V02** | The same still image, with manual backlight steps | Is the panel bright enough with **no** software dimming? |
| **V03** | The same image, redrawn in full continuously with **identical content** | The experiment: if V03 flashes and V01 did not, writing during scanout is the cause |
| **V04** | Full-frame redraw plus one walking character | Reproduces the old behaviour |
| **V05** | The same character, same speed, but only the ~1.3 % of the screen that changed | The proposed fix |
| **V06** | Localized updates at a requested 10 / 15 / 20 FPS | Which rate looks calmest |
| **V07** | Three characters, a shimmering pond, chimney smoke; everything else frozen | The intended look |

New serial commands:

```
visual 1..7 | V01..V07 | off | status
visual vsync on | off
bl 0..100                 fixed backlight percentage
fps 0 | 10 | 15 | 20      requested update rate (0 = unpaced)
```

`visual off` restores the original D01–D07 cycle, so nothing from v0.0.1 is lost.

**V01 versus V03 is the single most valuable thing you can report.** The two
display a byte-identical picture; the only difference is whether we keep writing
it. If they look the same, our main hypothesis is wrong and we need to know.

---

## Artifact

| | |
|---|---|
| File | `lumen-m0.uf2` |
| Size | 192,000 bytes |
| **SHA-256** | `3bc5940528a4b2e350e782566c26306112373eb438ec6b470eb5a42e1d9374f4` |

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

The hash must match exactly. **This is a different hash from v0.0.1-m0** — a
different binary, as expected.

> If you rebuilt the firmware yourself and your hash differs, that is expected:
> the firmware embeds its own source commit so a diagnostic log can be traced to
> the code that produced it, so the binary legitimately changes whenever the
> commit does. Two clean builds *at the same commit* are byte-identical.

---

## Provenance

| | |
|---|---|
| Built from commit | `da9e2545a73ee8f2f0b5b9b7beb359c8417d66c6` |
| Commit read back from the ELF | `da9e2545a73e` ✓ matches |
| Working tree at build time | clean (excluding `dist/`, which is build output) |

The tag points one commit later than the build, because that later commit is the
one whose `dist/` metadata describes this artifact. A checksum manifest cannot
contain its own commit hash; `BUILD_METADATA.txt` explains the offset in place.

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
| Flash | 87,852 B (0.52% of 16 MB) |
| SRAM | 475,236 B of 512 KiB (90.64%), **49,052 B free** |
| — of which framebuffer | 460,800 B (450 KiB) |
| Host tests | **264/264 passing**, 3,423,622 assertions, clean under ASan + UBSan + LSan |
| Warnings | 0, with `-Werror` |

Still **one** framebuffer, still no PSRAM, still no overclocking. The localized
update path works inside the existing 450 KiB buffer; it does not need a second
one. The 16 KiB operational safety reserve is intact with 32,668 B to spare.

### Changes since v0.0.1-m0

- Host tests went from 224 to **264**. Forty of those are not new work: a test
  file (`tests/test_stats.cpp`) had never been listed in the test
  `CMakeLists.txt`, so roughly twenty tests had never been compiled for the
  whole of M0. They are built now, they pass, and `check_hygiene.sh` fails the
  build if any test file is ever missing from the build again.
- The generated memory report said core 0 had a 4 KiB stack and core 1 another
  4 KiB. Wrong for M0: core 1 is never started, so core 0's stack spans both
  non-striped banks — **8,192 bytes**. The firmware's own `memory` command had
  been right all along; the report now agrees with it.
- Flash grew by 9,704 B and static SRAM by 292 B, from the visual modes and the
  diagnostic diorama.

---

## Assets in this release

| File | What it is |
|---|---|
| `lumen-m0.uf2` | **The firmware to flash** |
| `M0F_VISUAL_VALIDATION.md` | **Start here.** The visual validation guide, written for Windows 11 + PuTTY |
| `M0_PHYSICAL_VALIDATION.md` | The original 18-test functional matrix, unchanged |
| `SHA256SUMS.txt` | Checksums for every build artifact |
| `BUILD_METADATA.txt` | Full provenance: commit, toolchain, SDK, host |

---

## What to do

Read `M0F_VISUAL_VALIDATION.md` and work through it — about 35 minutes. It
covers flashing from Windows 11, finding the COM port, PuTTY settings (including
turning on session logging *before* you start, which is how you send results
back), and each mode in turn with the specific questions to answer.

The three comparisons that decide the outcome:

| Compare | If they look the same | If they differ |
|---|---|---|
| **V01 vs V03** | Writing during scanout is not the problem — look elsewhere | Confirms the main hypothesis |
| **V04 vs V05** | Localized updates did not help | Confirms the fix works |
| **V01 vs V07** | The intended design is as stable as a frozen image — the goal | Tells us what still needs work |

Then fill in the comparison table in §11 of the guide. That single table is the
most useful artefact you can return.

---

## Known limitations

- **Brightness cannot be measured here, only observed.** Every brightness
  finding in this round is a subjective physical observation. There is no
  photometer in the loop, and none is claimed.
- **The ST7701S initialisation sequence is untouched.** If V02 still looks dim
  at `bl 100` with no software dimming anywhere, the remaining candidate is the
  panel's own configuration — and the next step is asking Waveshare, not editing
  undocumented voltage, charge-pump or gamma registers.
- **Backlight polarity remains unverified.** V02 settles it in about ten
  seconds: if the picture gets *darker* as the number rises, say so. One-line fix.
- **Zero DMA errors is not evidence of visual correctness.** The scanout engine
  reporting no faults tells us the transfers completed; it says nothing about
  what the glass looked like. These are separate questions and this release does
  not conflate them.
- **The artwork is deliberately crude.** It is a diagnostic pattern chosen to
  make instability visible — fences and chequerboards for edge crispness,
  saturated swatches for colour. Willowbrook's real art belongs to M1 and later.
- **microSD read/write is still deferred.** `sd test` reports `DEFERRED`.
- **No display or board dimensions are documented.** The figures published for
  this product belong to a different Waveshare panel and have been withdrawn.

See `docs/RISKS.md` for the full register.

---

## Reporting results

Please return:

1. `M0F_VISUAL_VALIDATION.md` with every answer filled in
2. **The §11 comparison table** — the single most useful item
3. The PuTTY session log
4. Photographs of V01, V02 at 25 % and 100 %, V05 and V07
5. **A video of V04 then V05** if you can manage one. The difference between
   them is the entire question and it is hard to catch in a still.
6. Your plain opinion. "V07 looks right but the pond is distracting" is worth
   more than any measurement here.

**If something is worse than before, say so.** Localized updates could introduce
an artefact we have not predicted — a seam, a trail, a region that stops
refreshing. Finding that now is exactly what this round is for.
