# Third-Party Licences

Project LUMEN's own code is MIT (`LICENSE`). This file records every
third-party component, what licence it carries, and — where code was derived
rather than merely linked — exactly which files are affected.

Nothing third-party is committed to this repository. Dependencies are fetched
by `scripts/setup_toolchain.sh` at pinned versions; manufacturer reference
material is listed in `docs/hardware/SOURCES.md` with checksums but not
redistributed.

---

## 1. Derived source — code in this repository

### Waveshare RP2350-Touch-LCD-4 demo package · BSD-3-Clause

The shipped demo archive carries BSD-3-Clause headers on the files derived from
Raspberry Pi SDK examples, including `libraries/bsp/pio_rgb.pio`:

> Copyright (c) 2020 Raspberry Pi (Trading) Ltd.
> SPDX-License-Identifier: BSD-3-Clause

Two files in this repository are derived from that package and carry
`SPDX-License-Identifier: BSD-3-Clause` accordingly:

| LUMEN file | Derived from | Nature of derivation |
|---|---|---|
| `firmware/hal/rgb_scanout.pio` | `libraries/bsp/pio_rgb.pio` | The four PIO programs, with comments translated and expanded and the timing constants renamed. **No functional change** to the instruction sequences — deliberately, since this is the one part of the system that cannot be tested without hardware. |
| `firmware/boards/lumen_rp2350_lcd_4.h` | `boards/waveshare_rp2350_touch_lcd_4.h` | Board definition, with three documented corrections — most importantly the removal of `PICO_SMPS_MODE_PIN 23`, which collides with LCD_PCLK on this board. |

In addition, the ST7701S initialisation sequence in
`firmware/hal/st7701.cpp` reproduces the register values from
`libraries/bsp/bsp_st7701.c` verbatim. Those values are panel-module-specific
gamma, charge-pump and gate-timing settings that are not derivable from the
ST7701S datasheet; the file records why they are copied rather than re-derived.
The surrounding code is LUMEN's own and is MIT-licensed; the data is
attributable to Waveshare.

**BSD-3-Clause requires** retention of the copyright notice, the conditions and
the disclaimer in source redistributions. The notices are present at the top of
each affected file.

---

## 2. Build dependencies — fetched, not committed

| Component | Version | Licence | Role |
|---|---|---|---|
| Raspberry Pi Pico SDK | 2.3.1 (`079c6f39`) | BSD-3-Clause | Linked into the firmware |
| TinyUSB | `86ad6e56` | MIT | USB CDC, via the SDK |
| newlib | shipped with the toolchain | BSD-like, various | C library |
| Arm GNU Toolchain (GCC, binutils) | 14.2.Rel1 | GPL-3.0-or-later **with the GCC Runtime Library Exception** | Compiler |
| picotool | fetched by the SDK at build time | BSD-3-Clause | UF2 generation |

**On the GPL and the toolchain:** the GCC Runtime Library Exception is what
makes this unproblematic. Compiling a program with GCC does not place the
program under the GPL, and the runtime library pieces linked into the firmware
(`libgcc`) are covered by the exception. LUMEN's firmware is MIT-licensed and
stays that way.

---

## 3. Host tools — not linked, not distributed

Used to build and inspect, never part of any artifact:

| Tool | Licence | Used for |
|---|---|---|
| CMake | BSD-3-Clause | Build system |
| Ninja | Apache-2.0 | Build driver |
| Python 3 | PSF | `check_memory.py`, pioasm's helpers |
| Git | GPL-2.0 | Version control |
| poppler (`pdftotext`) | GPL-2.0 | Schematic text extraction during the hardware audit only |
| patchelf | GPL-3.0 | The glibc host workaround (`docs/TOOLCHAIN.md` §6) |

---

## 4. Not used

Recorded so that a reader does not assume otherwise:

| Component | Why not |
|---|---|
| **LVGL** (MIT) | Ships in the vendor demo package and drives their factory firmware. LUMEN does not use it: a widget toolkit is the wrong tool for a pixel-art diorama with no interaction, and it would compete for the SRAM the framebuffer needs. |
| **`no-OS-FatFS-SD-SDIO-SPI-RPi-Pico`** (Apache-2.0) | The vendor's SD driver. Not vendored — M0 implements read-only block-level SD support directly. A candidate for sub-milestone M0-F. |
| **GoogleTest / Catch2** | The test harness is ~150 lines in `tests/lumen_test.h`. Vendoring tens of thousands of lines, or fetching at configure time, would be disproportionate and would break the requirement for a build that needs no network. |
| **FreeRTOS** | Single-core cooperative scheduling is sufficient and uses no RAM for task stacks. |

---

## 5. Reference material — consulted, not redistributed

Datasheets, schematics and demo archives are **not** included in this
repository. `docs/hardware/SOURCES.md` records each one's URL, retrieval date
and SHA-256, so the exact bytes consulted can be re-obtained and verified.

Their licensing is generally unstated by the publishers; they are treated as
reference-only material. Redistributing them here would be both legally
uncertain and unnecessary.
