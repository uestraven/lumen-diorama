# Source Inventory

Every external document, archive and dependency consulted during M0, with the
URL, the date it was retrieved, its SHA-256, and what was actually taken from
it.

The point of the checksums is not ceremony: Waveshare republishes files at the
same URL without changing the filename, and the ST7701S initialisation sequence
and GPIO map in this project are copied from these exact bytes. If one of these
checksums stops matching, the pin map and the display driver need re-checking
before the next build is trusted.

**All files were retrieved on 2026-12-01 (UTC).**

---

## 1. Manufacturer documentation

### Product and wiki pages

| Source | URL | SHA-256 |
|---|---|---|
| Product page (non-touch, the target board) | `https://www.waveshare.com/product/raspberry-pi/boards-kits/rp2350-lcd-4.htm` | `540970a3cb622f717af5de4ab974480b14c4d1b8b78c9c904f3b7f35d7c09619` |
| Development wiki (covers both variants) | `https://www.waveshare.com/wiki/RP2350-Touch-LCD-4` | revision `oldid=109663` |

**Taken from these:** the specifications table (ST7701 controller, 480×480, IPS,
0.111 mm pixel pitch, QMI8658 IMU, GT911 touch on the sibling), the feature list
(RP2350B, 520 KB SRAM, 16 MB flash, reserved PSRAM interface, 12 PIO state
machines), the BOOTSEL procedures, and the links to everything below.

**Confirmed absent:** there is no separate wiki page or schematic for the
non-touch RP2350-LCD-4. Both
`https://www.waveshare.com/wiki/RP2350-LCD-4` and
`https://files.waveshare.com/wiki/RP2350-LCD-4/RP2350-LCD-4.pdf` return
**HTTP 404**. This is the basis of discrepancy D1 in
`HARDWARE_REFERENCE.md`.

### Schematic

| Item | Value |
|---|---|
| URL | `https://files.waveshare.com/wiki/RP2350-Touch-LCD-4/RP2350-Touch-LCD-4.pdf` |
| SHA-256 | `53c26f5a41a513012da02e00d4de67a2408a75f13474008c53e4cfbe45564453` |
| Size | 1 142 227 bytes, 1 page |
| Producer | Altium Designer, `CreationDate 2025-10-14` |
| Licence | Not stated. Treated as reference-only; not redistributed in this repository. |

**Taken from this:** the complete GPIO map (§5 of `HARDWARE_REFERENCE.md`), the
RGB565 bit-to-pin correspondence, the microSD SPI-mode pin aliases, the PSRAM
footprint on `QSPI_SS2`/GPIO47, the BOOTSEL and RESET circuits, the RTC backup
connector, and the identification of U9 (W25Q128JVSIQ) and U12 (RP2350B).

**Extraction method, for reproducibility:** the PDF has no embedded netlist, so
net names were paired with GPIO labels geometrically — `pdftotext -bbox` to get
every word's bounding box, then for each `GPIOnn` label in the interface-table
column (centre x ≈ 130) all words on the same text row (|Δy| < 1.3 pt) were
collected. Altium emits each net label as a `NL<netname>` object adjacent to the
net name, which makes the pairing unambiguous. The result was then cross-checked
against the vendor BSP headers; the two sources agree on every LCD, I2C and
microSD pin.

### Reference firmware and demo code

| Item | Value |
|---|---|
| URL | `https://files.waveshare.com/wiki/RP2350-Touch-LCD-4/RP2350-Touch-LCD-4.zip` |
| SHA-256 | `59b6d9eaf8da90daddc9ee86e7e6b83d671b21cfba4de653b440c580814d84a5` |
| Size | 30 863 195 bytes |
| Licence | Mixed. BSD-3-Clause headers on the files derived from Raspberry Pi SDK examples (including `pio_rgb.pio`); LVGL is MIT; the `no-OS-FatFS` library is Apache-2.0. See `THIRD_PARTY_LICENSES.md`. |

Checksums of the individual files this project actually derives from:

| File | SHA-256 | Used for |
|---|---|---|
| `libraries/bsp/pio_rgb.pio` | `cc9a40bbf81a48dc2856def2535e6dc89e9bead3d562f25c9c9fac2d4e6c49a2` | The four PIO programs in `firmware/hal/rgb_scanout.pio`, and all the display timing constants |
| `libraries/bsp/pio_rgb.c` | `bfce85121112ea033be32dd176c674283a4c3f0f2b1b9f2b7139e41c9f18ef84` | State-machine and DMA configuration; the framebuffer model |
| `libraries/bsp/bsp_st7701.c` | `ee7613c8490e5925f6ef56b80beac5d5b8acedb1f129f446e00dcbfd9666cda6` | The ST7701S initialisation sequence, copied verbatim; the backlight PWM formula |
| `libraries/bsp/bsp_st7701.h` | `07d5406a7a406b8c435c382cffb7eeacbc2e1ba6fd9f0ce90504a2e349ae078b` | Display pin assignments; `BSP_LCD_PCLK_FREQ` = 16 MHz |
| `boards/waveshare_rp2350_touch_lcd_4.h` | `f8a141756790f2fe102bd41d7efe52b8efeb5833d1203049bf92136f1afc9aa8` | Basis for `firmware/boards/lumen_rp2350_lcd_4.h`, with the corrections listed in that file |
| `examples/lvgl/lv_port/lv_port_disp.c` | `a87c937bde0cda6bf8740db8ebf9c5b0ca8b428865ae070251bc4d4a5a18214a` | The authoritative 480×480 configuration: full native framebuffer, `malloc`'d, single-buffered |

The archive also contains **prebuilt UF2 images** in `firmware/`, which are
useful as an independent check: if `lcd_image.uf2` or `lvgl_factory.uf2` displays
correctly on the owner's board but LUMEN's firmware does not, the fault is ours
rather than the hardware's. This is referenced from the physical validation
guide as a fallback diagnostic.

### Component datasheets

| Component | URL | SHA-256 | Used for |
|---|---|---|---|
| ST7701S v1.4 | `https://files.waveshare.com/wiki/common/ST7701S_SPEC_V1.4.pdf` | `ef682eda3c4f226470f8d71e936000b477f1c0908ac1a16a416f43e4165433d2` | Command semantics: `0xC0` LNESET, `0xC1` PORCTRL, `0x3A` COLMOD, `0x11` Sleep Out, `0x29` Display On |
| PCF85063ATL | `https://files.waveshare.com/wiki/common/Pcf85063atl1118-NdPQpTGE-loeW7GbZ7.pdf` | `93b384873539e770305b8982bcfa6387eac695650063b6a11279beae7a20602a` | Register map, BCD encoding, the OS oscillator-stop flag, Control_1 bit meanings |
| QMI8658C rev 0.9 | `https://files.waveshare.com/wiki/common/QMI8658C_datasheet_rev_0.9.pdf` | `1b0fcdfcce6ee4cc1c4e46a242d4d29c5df5d77156cc6f9840393df37ac7d8dc` | I2C addresses only. The IMU is not used in M0. |
| GT911 | `https://files.waveshare.com/wiki/common/GT911_EN_Datasheet.pdf` | `227d240eb4344a643237ffcbff0da08d4765dd75f6d335382c283a77fc26c8ab` | Its I2C address (0x5D) only, so the firmware can report whether a touch controller is unexpectedly present |

---

## 2. Raspberry Pi documentation

| Document | URL | SHA-256 | Used for |
|---|---|---|---|
| RP2350 datasheet | `https://files.waveshare.com/wiki/common/Rp2350-datasheet.pdf` | `1862ade90d7bf51d5764cd58655023591f22e4d4a707467c5e0991c7d58c9fe7` | SRAM bank organisation and striping, the 150 MHz maximum, PIO/DMA counts, PIO FIFO depth, HSTX GPIO range, QFN-80 pinout, erratum RP2350-E9 |
| Hardware design with RP2350 | `https://files.waveshare.com/wiki/common/Hardware-design-with-rp2350.pdf` | `6c85405de48d02c0486ad5e10ffd1434aee948f6cdcd3e78af9eab3070bd4e96` | Reference-design context for the board's power and QSPI arrangement |

These were taken from Waveshare's mirror rather than `raspberrypi.com` so that
the checksums refer to exactly the bytes consulted. The canonical sources are
`https://datasheets.raspberrypi.com/rp2350/rp2350-datasheet.pdf` and
`https://datasheets.raspberrypi.com/rp2350/hardware-design-with-rp2350.pdf`.

Also consulted online, without archiving:
`https://www.raspberrypi.com/documentation/microcontrollers/` and the Pico SDK's
own Doxygen comments (quoted inline where they settled a question — notably
`hardware/pio.h` on how `sm_config_set_*_pins` interacts with `GPIOBASE` on
RP2350B).

---

## 3. Build dependencies

### Raspberry Pi Pico SDK

| Item | Value |
|---|---|
| Repository | `https://github.com/raspberrypi/pico-sdk.git` |
| Pinned tag | **2.3.1** |
| Commit | `079c6f39023649b154152db30f1d781e884879bc` |
| Commit date | 2026-09-04 |
| Licence | BSD-3-Clause |

Required submodule:

| Submodule | Commit | Licence |
|---|---|---|
| `lib/tinyusb` | `86ad6e56c1700e85f1c5678607a762cfe3aa2f47` | MIT |

Pinned in `scripts/lumen_env.sh` as `LUMEN_PICO_SDK_TAG`.

SDK 2.1.0 is the minimum (enforced in `CMakeLists.txt`) because earlier versions
lack the RP2350B `GPIOBASE` handling that the display driver depends on.

**TinyUSB is not optional.** Without it the SDK emits only a configure-time
warning and produces firmware with no USB serial console at all —
`scripts/build_firmware.sh` refuses to build in that state rather than let it
pass silently.

### Arm GNU Toolchain

| Item | Value |
|---|---|
| Version | 14.2.Rel1 (build arm-14.52) |
| GCC | 14.2.1 20241119 |
| binutils | 2.43.1.20241119 |
| Archive | `arm-gnu-toolchain-14.2.rel1-x86_64-arm-none-eabi.tar.xz` |
| URL | `https://developer.arm.com/-/media/Files/downloads/gnu/14.2.rel1/binrel/arm-gnu-toolchain-14.2.rel1-x86_64-arm-none-eabi.tar.xz` |
| Size | 149 739 784 bytes |
| SHA-256 | `62a63b981fe391a9cbad7ef51b17e49aeaa3e7b0d029b36ca1e9c3b2a9b78823` |
| Licence | GPL-3.0 with the GCC Runtime Library Exception; newlib is BSD-like |

Pinned and verified in `scripts/setup_toolchain.sh`, which refuses to install on
a checksum mismatch.

### Host tools used for this build

Recorded because they are what produced the artifacts in `dist/`:

| Tool | Version | Source |
|---|---|---|
| CMake | 4.5.1 | Homebrew |
| Ninja | 1.13.2 | Homebrew |
| GCC (host, for the native tests) | 16.2.0 | Homebrew `gcc-16` |
| Python | 3.15.2 | Homebrew |
| Git | 2.47.3 | system |
| poppler (`pdftotext`) | 26.11.0 | Homebrew, for schematic extraction only |
| patchelf | from Homebrew | host workaround, see below |

**Host note:** this build ran on Amazon Linux 2, whose glibc is 2.26. The
published Arm toolchain binaries require glibc 2.27 or newer, so
`scripts/setup_toolchain.sh` detects the mismatch and retargets the toolchain's
host binaries at a newer glibc via `scripts/patch_toolchain_glibc.sh`. This
affects only which loader the *host* compiler runs under; the generated ARM code
is unaffected, and `scripts/verify_reproducible.sh` confirms the output is
byte-identical across clean builds.

---

## 4. Third-party project resources consulted

Listed for completeness; nothing was taken from them.

| Resource | URL |
|---|---|
| Dr Jon EA, "Testing the Waveshare RP2350 Touch LCD 4" | `https://www.youtube.com/watch?v=rVc4AB276D8` |
| `jondurrant/RP2350Touch4-Exp` | `https://github.com/jondurrant/RP2350Touch4-Exp` |
| `carlk3/no-OS-FatFS-SD-SDIO-SPI-RPi-Pico` | referenced by the vendor SD driver |

---

## 5. Not obtained

Recorded so that future work does not re-search for them:

| Item | Status |
|---|---|
| Schematic for the **non-touch** RP2350-LCD-4 | Does not exist publicly. HTTP 404. |
| Mechanical drawing (DXF / STEP / dimensioned PDF) | Not published. The wiki has a dimensions *image* only. Blocks M6; needs physical measurement or a support request. |
| Board outline, thickness, mounting-hole coordinates | Not published. |
| Panel module datasheet (as opposed to the ST7701S controller datasheet) | Not published. The panel-specific gamma and charge-pump values in the init sequence are therefore unexplainable, which is why they are copied verbatim. |
| ST7701S register `0xC3` default (DE vs HV mode) | Present in the ST7701S datasheet but not quoted here; the vendor driver never writes it, so the reset default applies. Confirmed by P05 rather than by document. |
| Bill of materials | Not published. Component identification came from the schematic's part labels. |
| Which switch footprint (`K1`, `K2`) is BOOT and which is RESET | Not determinable from the schematic PDF. The owner reads the silkscreen (P01). |
