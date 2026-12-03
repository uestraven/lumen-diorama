# Hardware Reference — Waveshare RP2350-LCD-4

**Status:** M0-B board audit, complete to the limit of published documentation.
**Target variant:** RP2350-LCD-4 (**non-touch**).
**Last updated:** 2026-12-01.

Every statement below is tagged:

- **[FACT]** — stated in a primary source (datasheet, schematic, manufacturer
  driver source). The source is named.
- **[DERIVED]** — computed from facts. The computation is shown.
- **[INFERENCE]** — reasoned from indirect evidence. Flagged as such.
- **[UNVERIFIED]** — cannot be established without the physical board.

Sources, download dates and checksums: `docs/hardware/SOURCES.md`.

---

## 1. Board identification

| Item | Value | Basis |
|---|---|---|
| Product | Waveshare RP2350-LCD-4 | **[FACT]** product page |
| Touch sibling | RP2350-Touch-LCD-4 | **[FACT]** wiki covers both |
| Schematic title | `RP2350-Touch-LCD-4`, Altium, dated 2025-10-14 | **[FACT]** PDF metadata |
| Known revisions | None published | **[FACT]** no revision list exists |
| SKUs | 32700 and 32701 on `waveshare.com/rp2350-lcd-4.htm` | **[FACT]** product page links |

### Discrepancy D1 — no schematic for the non-touch variant

Waveshare publishes **one** wiki page and **one** schematic, both titled
`RP2350-Touch-LCD-4`. `https://www.waveshare.com/wiki/RP2350-LCD-4` and
`https://files.waveshare.com/wiki/RP2350-LCD-4/RP2350-LCD-4.pdf` both return
HTTP 404 (verified 2026-12-01).

Every pin assignment in this document therefore comes from the **touch**
variant's schematic and driver package. The non-touch board is assumed identical
apart from the absence of the GT911 controller and its two signals (GPIO16
TP_RST, GPIO17 TP_INT).

**This is an assumption, not a fact.** It is the single largest documentation
risk in M0 (see `docs/RISKS.md`, R1).

The firmware scans I2C1 and reports every device found, including whether a
GT911 is unexpectedly present. **That is a hint about one bus, not proof of
pinout equivalence** — it establishes only that GPIO6 and GPIO7 work as I2C with
the expected devices, and says nothing about the other 23 pins the firmware
configures. An earlier revision of this document claimed a differing board would
"announce itself on the first boot"; that over-claimed and has been corrected.

The actual evidence for the display pinout is physical tests P03–P07. A focused
electrical-safety analysis of every configured pin is in
`docs/hardware/GPIO_SAFETY_AUDIT.md`, which concludes that no path to damage can
be constructed from the available documentation.

---

## 2. RP2350 variant

| Property | Value | Basis |
|---|---|---|
| Part | RP2350B | **[FACT]** schematic U12 label |
| Package | QFN-80, 10 × 10 mm | **[FACT]** RP2350 datasheet §1.2, Table 1 |
| GPIOs | 48 (GPIO0–47) | **[FACT]** datasheet: "GPIOs 30 through 47 are QFN-80 only" |
| ADC inputs | 8, on GPIO40–47 | **[FACT]** datasheet §1.2.1.2 |
| Internal flash | None (RP2350B has no on-die flash) | **[FACT]** datasheet Table 1 |
| Cores | 2 × Cortex-M33 and 2 × Hazard3 RISC-V, switchable | **[FACT]** datasheet §1 |
| Max system clock | 150 MHz | **[FACT]** datasheet §1: "Dual Cortex-M33 or Hazard3 processors at 150 MHz" |
| PIO blocks | 3 (PIO0, PIO1, PIO2), 4 state machines each = 12 | **[FACT]** `platform_defs.h`: `NUM_PIOS 3`, `NUM_PIO_STATE_MACHINES 4` |
| DMA channels | 16 | **[FACT]** `platform_defs.h`: `NUM_DMA_CHANNELS 16` |
| PIO FIFO depth | 4 entries per direction, 8 when joined | **[FACT]** datasheet §11.2: "each state machine possesses a 4-entry FIFO in each direction... SHIFTCTRL_FJOIN can merge the two 4-entry FIFOs into a single 8-entry" |
| HSTX | GPIO12–19 only, output only | **[FACT]** datasheet §12.11: "On RP2350, GPIOs 12 through 19 are HSTX-capable" |
| Silicon revision | Reported at runtime from `SYSINFO.CHIP_ID` | **[UNVERIFIED]** needs the board |

### HSTX cannot drive this display — [DERIVED]

The RP2350's High-Speed Serial Transmit block is the obvious candidate for a
parallel display interface and is what the Pico 2 DVI demos use. **It is unusable
here.** HSTX is wired to GPIO12–19. On this board those pins carry microSD SDIO
(GPIO12–15), the touch controller's reset and interrupt (GPIO16–17), and the
LCD's SPI chip-select and reset (GPIO18–19). The LCD *data* bus is GPIO24–39,
which HSTX cannot reach. There is no pin-mux option that changes this.

Consequence: the RGB interface must be synthesised with PIO. That is what both
Waveshare's driver and ours do.

---

## 3. Memory

### SRAM organisation — [FACT], RP2350 datasheet §2.2

> "There is a total of 520 kB of on-chip SRAM... physically partitioned into 10
> independent banks."

| Region | Address | Size | Striping |
|---|---|---|---|
| SRAM0–3 | `0x20000000` | 256 KiB | word-striped on address bits [3:2] across 4 banks |
| SRAM4–7 | `0x20040000` | 256 KiB | word-striped on address bits [3:2] across 4 banks |
| SRAM8 | `0x20080000` | 4 KiB | not striped |
| SRAM9 | `0x20081000` | 4 KiB | not striped |

The SDK's linker script presents SRAM0–7 as one contiguous 512 KiB `RAM` region,
and maps SRAM8 to `SCRATCH_X` (core 1 stack) and SRAM9 to `SCRATCH_Y` (core 0
stack). Verified in
`pico-sdk/src/rp2_common/pico_standard_link/script_include/sections_stack.incl`:

> "by default we put core 0 stack at the end of scratch Y, so that if core 1
> stack is not used then all of SCRATCH_X is free."

**Why this matters:** the 450 KiB framebuffer must live in the 512 KiB striped
region. The two 4 KiB banks cannot hold it and are not available for it — but
equally, the stacks do **not** compete with it. See
`docs/architecture/MEMORY_BUDGET.md`.

Striping is also helpful: because consecutive words of the framebuffer live in
different banks, scanout DMA reads and CPU accesses are spread across four AHB
ports rather than contending on one.

### Flash — [FACT], schematic U9

| Property | Value |
|---|---|
| Part | W25Q128JVSIQ |
| Capacity | 16 MB (128 Mbit) |
| Interface | QSPI, chip select `QSPI_SS` |
| Boot stage 2 | `PICO_BOOT_STAGE2_CHOOSE_W25Q080` |
| Mapping | XIP at `0x10000000` |

### PSRAM — [FACT] footprint, [UNVERIFIED] population

The schematic shows a **second** 8-pin QSPI device footprint, **U11**, with its
chip select on net `QSPI_SS2` = **GPIO47**. This is the PSRAM expansion the
product page refers to as "a reserved PSRAM interface".

- The footprint exists. **[FACT]**
- Whether a chip is fitted on the owner's board cannot be determined from
  documentation. **[UNVERIFIED]**
- Waveshare's driver has an `enabled_psram` mode, which implies at least some
  board configurations have it. **[INFERENCE]**

Per the engineering constraints, **LUMEN must not require PSRAM**, and the
selected architecture does not. GPIO47 is left unconfigured.

---

## 4. Display

### Panel and controller — [FACT], wiki specifications table

| Property | Value |
|---|---|
| Controller | ST7701S |
| Panel | 4", IPS |
| Resolution | 480(H) RGB × 480(V) |
| Interface | 16-bit parallel RGB (DE mode), plus 3-wire 9-bit SPI for configuration |
| Pixel pitch | 0.111 mm × 0.111 mm |
| Colours | 65 K (RGB565) |

### Discrepancy D2 — the display geometry rows belong to a different product

**CORRECTED 2026-12-01.** An earlier revision of this document resolved this
discrepancy by deriving a 53.28 mm × 53.28 mm square active area from the stated
pixel pitch. **That conclusion was wrong and the derived dimension has been
withdrawn.** It was a fabricated measurement, and the reasoning that produced it
is worth recording so the mistake is not repeated.

The wiki's specification table gives:

| Row | Value |
|---|---|
| Display Size | **Φ53.28mm** |
| Pixel Pitch | **0.111mm × 0.111mm** |

"Φ" denotes a *diameter*. The original reasoning assumed a square panel, noted
that 0.111 × 480 = 53.28, and concluded the figure must be the side length with
the Φ a typo. Both halves of that were wrong.

**What the evidence actually shows.** The specification table on the
**RP2350-Touch-LCD-2.1** wiki page is **byte-identical** for these rows: same
`Φ53.28mm`, same `0.111mm × 0.111mm`. The 2.1-inch product is a **round**
480 × 480 panel, and 2.1 inch = 53.34 mm — so `Φ53.28mm` is that panel's
*diameter*, and 0.111 mm is genuinely its pitch (53.28 / 480 = 0.111 exactly).

**Both geometry rows on the 4-inch page are copy-pasted from the 2.1-inch
product and do not describe this board.** Independent corroboration of
copy-pasting on the same page: its C/C++ build instructions read
`cd RP2350-Touch-LCD-2.1-Demo/C`.

**The arithmetic also refutes the original conclusion on its own.** A 53.28 mm
square has a diagonal of 53.28 × √2 = **75.35 mm = 2.97 inches**, which
contradicts the advertised four-inch designation. A genuine 4-inch square
480 × 480 panel would be about 71.8 mm on a side with a ~0.150 mm pitch — but
that is a calculation from a marketing size, not a documented measurement, and
**is deliberately not recorded here as a dimension either.**

**Resolution: NO display or board dimension is recorded in this document.** The
4-inch designation and the 480 × 480 resolution are independently corroborated
(the product feature list, the schematic, and `0xC0` LNESET in the init sequence
which configures 480 lines). The physical geometry is **[UNVERIFIED]** and
requires physical measurement.

**Not a blocker for display firmware validation** — the firmware addresses the
panel in pixels, and 480 × 480 is corroborated. It **is** a blocker for the M6
enclosure (risk R7).

**What this says about the rest of the table.** Everything else in it is
independently corroborated by the schematic or the vendor driver — ST7701
controller, RGB interface, 480 × 480, IPS, QMI8658, GT911. Only the two geometry
rows are uncorroborated, and only those two are discarded.

### Colour format — [FACT] with a consequence worth stating

The initialisation sequence programs `0x3A` (COLMOD) = **`0x60`**, which selects
**18-bit RGB666** input. But only **16** of the panel's 18 data inputs are
routed to the MCU: the schematic has nets `LCD_R0` and `LCD_B0` that do not
appear on any GPIO.

The 16 wired lines are:

| GPIO | Panel pin | RGB565 bit |
|---|---|---|
| 24–28 | LCD_B1–B5 | 0–4 (blue) |
| 29–34 | LCD_G0–G5 | 5–10 (green) |
| 35–39 | LCD_R1–R5 | 11–15 (red) |

So an RGB565 half-word placed on GPIO24–39 in ascending bit order lands on
exactly the right panel pins, with the red and blue least-significant bits
unconnected. **The effective format is RGB565 and no byte, bit or channel
shuffling is required anywhere in the renderer.** **[DERIVED]**

This is asserted in `tests/test_color.cpp::color.bit_layout_matches_panel_wiring`.

### Discrepancy D3 — panel porch registers disagree with the generated timing

The init sequence writes `0xC1` (PORCTRL) = `{0x0D, 0x02}`, i.e. the panel's own
VBP = 13 and VFP = 2 lines. The PIO programs generate VBP = **18** and
VFP = **8**.

**Resolution:** the interface is driven in **DE mode**, where the controller
derives the active window from the DE signal and its internal porch registers
are only used in HV-sync mode. The mismatch is therefore benign.

**[INFERENCE]**, not fact: register `0xC3`, which selects DE versus HV mode, is
never written, so the panel is using its reset default. The ST7701S datasheet's
default is DE mode, and the vendor driver does drive DE, so DE mode is strongly
indicated. We have left the sequence exactly as the vendor ships it rather than
"correcting" the porch values blind. Physical test **P05** confirms the active
window is correct.

### Display timing — [DERIVED] from the PIO programs

The timing is produced by counting loops in `firmware/hal/rgb_scanout.pio`, so
these numbers *are* the timing, not a specification being honoured. A
`set x, T` / `jmp x--` loop runs **T+1** times.

| Parameter | T value | Clocks/lines | Basis |
|---|---|---|---|
| H front porch | 9 | 10 pclk | `.define HSYNC_FRONT_PORCH_T 9` |
| H sync width | 7 | 8 pclk | `.define HSYNC_PULSE_T 7` |
| H back porch | 9 | 10 pclk | `.define HSYNC_BACK_PORCH_T 9` |
| H active | — | 480 pclk | primed from `width - 1` |
| **H total** | — | **508 pclk** | 10 + 8 + 10 + 480 |
| V front porch | 7 | 8 lines | `.define VSYNC_FRONT_PORCH_T 7` |
| V sync width | 2 | 3 lines | `.define VSYNC_PULSE_T 2` |
| V back porch | 17 | 18 lines | `.define VSYNC_BACK_PORCH_T 17` |
| V active | — | 480 lines | primed from `height - 1` |
| **V total** | — | **509 lines** | 8 + 3 + 18 + 480 |

Pixel clock: **16 MHz** (`BSP_LCD_PCLK_FREQ` in the vendor driver).

The hsync state machine produces one pixel clock period per two of its own
cycles, so it runs at 32 MHz. Its per-line instruction count is **not** simply
2 × 508: five single-cycle instructions (`set x` × 3, `irq set`, `mov x, y`) sit
between the porch loops.

```
line = 2 × 508 + 5 = 1021 state-machine cycles
line period = 1021 / 32 MHz = 31.906 µs
frame = 509 × 31.906 µs = 16.240 ms
refresh = 61.57 Hz
```

Ignoring those five cycles gives 61.88 Hz — 0.5% optimistic. The code counts
them (`firmware/hal/display_timing.h`, `kHsyncExtraSmCycles`).

**Vertical blanking: 29 lines = 925 µs.** This figure is the reason the whole
scanout architecture works; see `DISPLAY_ARCHITECTURE.md` §6.

**[UNVERIFIED]:** whether this panel actually locks to a 16 MHz pixel clock with
these porches. It is the vendor's own configuration on the vendor's own board,
which is the strongest evidence obtainable without hardware. Physical tests
P03–P07.

### Clock divider exactness — [DERIVED]

PIO clock dividers are 16.8 fixed point, so a divider is exact only if its
fractional part is a multiple of 1/256.

```
150 MHz / 32 MHz = 4.6875 = 4 + 176/256     → exact
```

176 is an integer, so at 150 MHz the pixel clock is exactly 16 MHz with no
long-term drift. This is asserted at compile time in `display_timing.h`; the
build fails if it ever stops being true. (At Waveshare's 240 MHz the divider is
7.5 = 7 + 128/256, also exact — so the overclock buys nothing here.)

### Backlight — [FACT] pins, [UNVERIFIED] polarity

| Property | Value |
|---|---|
| Pin | GPIO40 (`LCD_BL`) |
| Driver | AP3032KTR-G1 LED boost converter |
| Control | PWM, 5 kHz carrier, wrap 1000 (1% granularity) |

Waveshare's driver computes the compare level as `wrap/100 × (100 − percent)`,
so **100% brightness is a duty cycle of 0**. That implies an active-low control
input. We reproduce their formula exactly rather than deriving polarity from the
schematic, because their factory firmware demonstrably works and we cannot
measure.

If the polarity is in fact inverted, the panel still lights — D07's brightness
steps simply run backwards. Cosmetic risk, not a blank-screen risk. Physical
test **P15**.

---

## 5. Complete GPIO map — [FACT]

Extracted from the schematic by geometric text extraction (each net label paired
with the GPIO label on the same row of the interface table), then cross-checked
against the vendor BSP headers. Both sources agree on every LCD, I2C and SD pin.

| GPIO | Net | Function | Used by LUMEN |
|---|---|---|---|
| 0 | RTC_INT | PCF85063A interrupt | No |
| 1 | BUZZER | Piezo buzzer | No |
| 2 | LCD_SCK / XL2515_SCLK | LCD config clock, **shared with CAN SPI** | Yes (init only) |
| 3 | LCD_SDA / XL2515_MOSI | LCD config data, **shared with CAN SPI** | Yes (init only) |
| 4 | XL2515_MISO | CAN controller | No |
| 5 | XL2515_CS | CAN chip select | No |
| 6 | SDA | **I2C1 SDA** — RTC, IMU, touch | Yes |
| 7 | SCL | **I2C1 SCL** | Yes |
| 8 | TXD1 | RS485 transmit | No |
| 9 | RXD1 | RS485 receive | No |
| 10 | SDIO_SCK | microSD clock (SPI: SCK) | Yes (SD) |
| 11 | SDIO_CMD | microSD command (SPI: MOSI) | Yes (SD) |
| 12 | SDIO_D0 | microSD data 0 (SPI: MISO) | Yes (SD) |
| 13 | SDIO_D1 | microSD data 1 | No (SPI mode) |
| 14 | SDIO_D2 | microSD data 2 | No (SPI mode) |
| 15 | SDIO_D3 | microSD data 3 (SPI: CS) | Yes (SD) |
| 16 | TP_RST | Touch reset — **touch variant only** | **No** |
| 17 | TP_INT | Touch interrupt — **touch variant only** | **No** |
| 18 | LCD_CS | LCD config chip select | Yes (init only) |
| 19 | LCD_RST | LCD reset | Yes |
| 20 | LCD_DE | **RGB data enable** | Yes |
| 21 | LCD_VSYNC | **RGB vertical sync** | Yes |
| 22 | LCD_HSYNC | **RGB horizontal sync** | Yes |
| 23 | LCD_PCLK | **RGB pixel clock** | Yes |
| 24 | LCD_B1 | RGB data bit 0 | Yes |
| 25 | LCD_B2 | RGB data bit 1 | Yes |
| 26 | LCD_B3 | RGB data bit 2 | Yes |
| 27 | LCD_B4 | RGB data bit 3 | Yes |
| 28 | LCD_B5 | RGB data bit 4 | Yes |
| 29 | LCD_G0 | RGB data bit 5 | Yes |
| 30 | LCD_G1 | RGB data bit 6 | Yes |
| 31 | LCD_G2 | RGB data bit 7 | Yes |
| 32 | LCD_G3 | RGB data bit 8 | Yes |
| 33 | LCD_G4 | RGB data bit 9 | Yes |
| 34 | LCD_G5 | RGB data bit 10 | Yes |
| 35 | LCD_R1 | RGB data bit 11 | Yes |
| 36 | LCD_R2 | RGB data bit 12 | Yes |
| 37 | LCD_R3 | RGB data bit 13 | Yes |
| 38 | LCD_R4 | RGB data bit 14 | Yes |
| 39 | LCD_R5 | RGB data bit 15 | Yes |
| 40 | LCD_BL | **Backlight PWM** (ADC0 capable) | Yes |
| 41 | IMU_INT1 ⚠ | IMU interrupt 1 (ADC1 capable) | No |
| 42 | IMU_INT2 / CHRG ⚠ | IMU interrupt 2 or charge status (ADC2) | No |
| 43 | DONE | Charge-complete status (ADC3) | No |
| 44 | XL2515_INT | CAN interrupt (ADC4) | No |
| 45 | RXD0 | UART0 receive (ADC5) | No |
| 46 | TXD0 | UART0 transmit (ADC6) | No |
| 47 | QSPI_SS2 | **Second QSPI chip select — PSRAM footprint** (ADC7) | No |

Not GPIOs: `SWCLK` (package pin 33) and `SWDIO` (pin 34) are dedicated debug
pins; `RUN` (pin 35) is the reset input.

### Discrepancy D4 — GPIO41/42 battery monitoring ⚠

`libraries/bsp/bsp_battery.h` in the vendor package declares:

```c
#define BSP_BAT_ADC_PIN     41
#define BSP_BAT_CHRG_PIN    42
#define BSP_BAT_DONE_PIN    43
```

The schematic's interface table labels GPIO41 as `IMU_INT1` and GPIO42 as both
`IMU_INT2` and `CHRG`. GPIO43 as `DONE` is consistent.

**Unresolved.** The most likely explanation is that `bsp_battery.h` was copied
from a sibling board without updating the ADC pin. **[INFERENCE]**

LUMEN runs on USB power and does not monitor the battery, so this does not
affect the project. It is recorded because anyone adding battery support must
resolve it against the physical board first, and because it is a concrete
example of why the vendor headers are not treated as authoritative on their own.

---

## 6. Peripheral resource allocation

### PIO — [FACT] for the constraint, design decision for the allocation

Both display PIO blocks must address GPIO20–39. A PIO block can only see a
32-pin window starting at 0 or 16, so the base must be **16** (covering 16–47).
That makes GPIO0–15 unreachable from any PIO block the display uses.

| Block | GPIO base | SM0 | SM1 | SM2 | SM3 | Instructions |
|---|---|---|---|---|---|---|
| PIO0 | — | **free** | **free** | **free** | **free** | 0 / 32 |
| PIO1 | 16 | `hsync` | `vsync` | free¹ | free¹ | 20 / 32 |
| PIO2 | 16 | `rgb_de` | `rgb` | free¹ | free¹ | 20 / 32 |

¹ Free but constrained to GPIO16–47 by the block's base.

**PIO0 is deliberately left entirely unused.** The microSD interface is on
GPIO10–15, outside the display's window, so an SDIO driver has no choice but to
use PIO0. Spending a PIO1/PIO2 state machine on something else now would make SD
support impossible later for no benefit.

### DMA

| Channel | Owner | Configuration |
|---|---|---|
| 0 (claimed dynamically) | RGB scanout | 230 400 × 16-bit, read-increment, DREQ from `rgb` SM TX |
| 1–15 | free | |

| Property | Value |
|---|---|
| IRQ used | `DMA_IRQ_1` (DMA_IRQ_0 left for a future SD driver) |
| Handler | `__no_inline_not_in_flash_func`, RAM-resident |
| Transfers per frame | 230 400 |
| Interrupts per second | ≈ 61.6 (one per frame, in vertical blanking) |

### Other peripherals

| Peripheral | Instance | Pins | Owner |
|---|---|---|---|
| I2C | I2C1 @ 400 kHz | 6, 7 | RTC (and IMU, unused) |
| SPI | SPI1 @ 400 kHz → 12.5 MHz | 10, 11, 12 (+ 15 as software CS) | microSD |
| PWM | slice from GPIO40 | 40 | Backlight |
| UART | UART0, **not enabled** | 45, 46 | — |
| USB | device, CDC | — | Diagnostic console |
| ADC | unused | — | — |

### Shared-bus conflicts

| Conflict | Pins | Severity | Handling |
|---|---|---|---|
| LCD config SPI shares SCK/MOSI with the XL2515 CAN controller | 2, 3 | Low | LCD config is bit-banged once at boot, then the pins are idle. CAN is never used. If CAN is ever added, the two chip selects (GPIO18 vs GPIO5) keep them separate, but access must be serialised. |
| I2C1 shared by RTC, IMU and (touch variant) GT911 | 6, 7 | None | Distinct addresses: 0x51, 0x6A/0x6B, 0x5D. |
| GPIO16/17 are touch signals on the sibling board | 16, 17 | None on our variant | Left unconfigured; named `*TouchVariantOnly` in `board_pins.h` so no code can accidentally use them. |
| GPIO23 is LCD_PCLK but the vendor board header declares it `PICO_SMPS_MODE_PIN` | 23 | **High if inherited** | Our board header omits `PICO_SMPS_MODE_PIN` entirely, with the reason recorded in the file. |

### Reserved — must not be repurposed

GPIO2, 3, 18, 19 (LCD config), 20–23 (RGB control), 24–39 (RGB data), 40
(backlight), 6, 7 (I2C1), 10–15 (microSD), plus the QSPI pins and SWCLK/SWDIO.

That leaves GPIO0, 1, 4, 5, 8, 9, 16, 17, 41–47 genuinely free: 15 pins.

---

## 7. Real-time clock

| Property | Value | Basis |
|---|---|---|
| Part | PCF85063ATL | **[FACT]** schematic U2 |
| Interface | I2C1, address **0x51** | **[FACT]** schematic + `bsp_pcf85063.h` |
| Crystal | 32.768 kHz, Y1 (2012 package) | **[FACT]** schematic |
| Interrupt | GPIO0 (`RTC_INT`), unused | **[FACT]** schematic |
| Backup | `BAT1`, an SH1.0 2-pin connector, through a 1N5819 diode and a 100 K resistor | **[FACT]** schematic |

### Register map used — [FACT], PCF85063A datasheet

| Address | Register | Notes |
|---|---|---|
| 0x00 | Control_1 | bit 5 STOP, bit 4 software reset, bit 1 12/24-hour, bit 0 crystal load select |
| 0x04 | Seconds | **bit 7 = OS, the oscillator-stop flag** |
| 0x05 | Minutes | BCD |
| 0x06 | Hours | BCD, 24-hour when Control_1 bit 1 is clear |
| 0x07 | Days | BCD |
| 0x08 | Weekdays | 0 = Sunday |
| 0x09 | Months | BCD |
| 0x0A | Years | BCD, 00–99 → 2000–2099 |

The oscillator-stop flag is the important one. The chip sets it when the
oscillator has been interrupted and never clears it itself. A chip that lost
power and then resumed counting reports a **plausible but wrong** time with this
flag set — which is exactly the case the owner must not trust. The firmware
reports it as a distinct state (`OSCILLATOR_STOPPED`) rather than folding it
into "valid".

### Backup power retention — [UNVERIFIED], and cannot be otherwise

There is a connector footprint but **no way to detect whether a cell is
fitted**, and no way to test retention without physically removing USB power
with a cell installed.

`hal::rtc_backup_battery_detectable()` returns `false` as a compile-time
constant, so the impossibility is explicit at every call site rather than
implied by its absence.

**RTC time retention across a power cut is recorded as UNVERIFIED and will stay
that way unless physically tested with an appropriate backup power
arrangement.** Physical test P16 (optional).

Policy consequence: the firmware **never overwrites a valid clock at boot**. If
the chip already holds a plausible time with the OS flag clear, it is left
alone, so the owner's clock survives a reflash.

---

## 8. microSD

| Property | Value | Basis |
|---|---|---|
| **Card installed** | **32 GB, fitted by the owner** | **[FACT]** owner confirmation, 2026-12-03 |
| Socket | `SD1`, push-pull type | **[FACT]** schematic |
| Native interface | 4-bit SDIO | **[FACT]** schematic nets `SDIO_*` |
| SPI-mode aliases | `SD_CS`, `SD_MOSI`, `SD_MISO` present on the same pins through 0 Ω links | **[FACT]** schematic R16/R19/R21 |
| Card detect | **NONE** | **[FACT]** no CD net exists |
| Vendor driver | `no-OS-FatFS-SD-SDIO-SPI-RPi-Pico`, PIO SDIO at 20.83 MHz | **[FACT]** vendor `bsp_sd_card.c` |

### Pin mapping

| SDIO name | GPIO | SPI-mode role |
|---|---|---|
| SDIO_SCK | 10 | SCK (SPI1 SCK function) |
| SDIO_CMD | 11 | MOSI (SPI1 TX function) |
| SDIO_D0 | 12 | MISO (SPI1 RX function) |
| SDIO_D3 | 15 | CS (plain GPIO; GPIO15 is not an SPI1 CSn pin) |

**No card-detect pin** means card presence can only be established by attempting
initialisation. The firmware does that and reports the attempt's result rather
than claiming to "detect" anything.

LUMEN's M0 firmware implements **read-only, block-level** SD support (card
identification, CSD capacity decode, single-block read, read-only MBR/BPB
inspection) over SPI mode. Filesystem write is deferred — see
`firmware/storage/sd_card.h` for the full rationale and `docs/milestones/M0.md`
sub-milestone M0-F.

### A 32 GB card is now installed — and nothing has read it

The owner confirmed on 2026-12-03 that a 32 GB microSD card is fitted, and that
it was installed during the M1-A static comparison and the ten-character
benchmark. **No firmware has read it.** No `sd status` result from a fitted card has been
reported, so the card's type, capacity, filesystem and performance are all
**unmeasured**. Capacity figures below for a 32 GB card are nominal, not read
from its CSD register.

**The accepted M0 firmware has never run with a card fitted** — P13 passed every
round with an empty socket. That result is unaffected, and the reason is in the
source rather than in a measurement: `main.cpp` deliberately does **not** bring
up the microSD bus at boot, and `sd::init_card()` is called lazily by
`sd status` and `sd test` only. GPIO10–15 stay unconfigured unless one of those
commands is typed, so no code path can be affected by a card being present.

That argument covers software, not electrical coupling: a fitted card holds
those six pins at different potentials than an empty socket does. **[FACT —
owner-reported physical validation, 2026-12-03]** that this does not perturb the
panel: the card was installed throughout the M1-A static comparison of
candidates A, B and C **and** the ten-character benchmark, and all three
backgrounds were perfectly stable with the benchmark smooth and stable. No
`sd` command was run during those tests, so the bus was never brought up and
GPIO10–15 stayed unconfigured — the established claim is therefore that **a
fitted, un-initialised card does not disturb a live scanout.** Evidence level 0a
in `docs/architecture/STORAGE_ARCHITECTURE.md` §9d.

**Still [UNVERIFIED]:** initialisation, filesystem access, read performance and
concurrent SD/scanout operation. Nothing has clocked the bus.

Architecture: `docs/architecture/STORAGE_ARCHITECTURE.md`. The card is
**storage, not working memory** — unlike XIP flash it is not memory-mapped, so
an SD-resident asset must be copied into SRAM before it can be composed, while a
flash-resident asset costs zero SRAM.

---

## 9. USB, boot and debug

| Item | Value | Basis |
|---|---|---|
| Connector | USB-C (`Type_C1`) | **[FACT]** schematic |
| Role | Device (and host capable per the product page) | **[FACT]** |
| Programming | UF2 mass storage over USB | **[FACT]** wiki |
| BOOTSEL | Button `K1` or `K2`, pulling `USB_BOOT` → `QSPI_SS` low through R50 | **[FACT]** schematic |
| RESET | Button pulling `RUN` (package pin 35) low, with R51 | **[FACT]** schematic |
| Debug | SWD on dedicated pins 33 (SWCLK) and 34 (SWDIO) | **[FACT]** schematic |
| SWD connector | **[UNVERIFIED]** — nets exist; whether there is a usable header or only test pads cannot be told from the PDF |

### BOOTSEL procedure — [FACT], Waveshare wiki

The wiki gives two procedures and is explicit that RP2350 boards differ from the
Pico:

> "How to download the firmware library for RP2040/RP2350 in windows: After
> connecting to the computer, press the BOOT key and the RESET key at the same
> time, release the RESET key first and then release the BOOT key, a removable
> disk will appear on the computer"

and, in the C/C++ section:

> "Press and hold the BOOT button on the board, connect the board to the USB
> port of the computer through the Type-C cable, then release the BOOT button."

**Both are documented by the manufacturer.** The physical validation guide gives
the hold-BOOT-while-connecting method first because it needs only one button,
and the two-button sequence as the fallback.

**[UNVERIFIED]:** which physical button is BOOT and which is RESET, and where
they sit on the board. The schematic has two switch footprints (`K1`, `K2`) but
the PDF does not give their silkscreen labels or positions. The validation guide
therefore tells the owner to read the silkscreen rather than guessing, and
provides a discovery procedure.

### Test points

`TP1`–`TP6` exist on the board. Their nets are not labelled in the extracted
schematic text. **[UNVERIFIED]**

---

## 10. Other on-board peripherals

| Peripheral | Part | Interface | LUMEN use |
|---|---|---|---|
| IMU | QMI8658 | I2C1 0x6A/0x6B, INT on GPIO41/42 | None. Probed and reported only. |
| CAN | XL2515 (MCP2515 clone) + SIT65HVD230 | SPI on GPIO2/3/4/5, INT GPIO44 | None |
| RS485 | SP3485EN | UART1 on GPIO8/9 | None |
| Buzzer | piezo, `B1` | GPIO1 | None. A silent ornament is the point. |
| Battery charger | CS8501 | — | None. Constraint 6 forbids touching it. |
| Regulator | SY8293FCC buck | — | — |
| 3.3 V LDO | SGM2212-3.3 | — | — |

The IMU is interesting for a future milestone — a diorama that notices being
picked up could react — but it is out of scope for M0 and is not initialised.

---

## 11. Mechanical — [UNVERIFIED]

| Item | Status |
|---|---|
| Board outline dimensions | **Not published as text.** The wiki has a dimensions *image* (`700px-RP2350-Touch-LCD-4-details-size.jpg`); no DXF, STEP or dimensioned drawing is available. |
| Mounting hole positions | **Not published.** |
| Board thickness | **Not published.** |
| Display active area | **[UNVERIFIED]** — see discrepancy D2. The published figures belong to the 2.1-inch product and have been withdrawn. No dimension is asserted. |
| Connector positions | **Not published.** |

**No board or display dimensions are recorded in this document, because
guessing them would produce an enclosure that does not fit.** The enclosure
milestone (M6) must begin with physical measurement of the owner's board, or
with a mechanical drawing obtained from Waveshare support.

The published pixel pitch cannot be used as a shortcut: it belongs to a
different product (discrepancy D2), and the 4-inch designation is a marketing
size rather than a measurement.

This is tracked as risk R7.

---

## 12. Open hardware questions

| # | Question | Blocks | Resolution path |
|---|---|---|---|
| Q1 | Is the non-touch board's pinout identical to the touch variant's? | Nothing yet; everything if wrong | P01–P07. The I2C scan in `info` reports whether a GT911 is present. |
| Q2 | Is PSRAM fitted on this board? | Nothing (architecture does not need it) | Visual inspection of U11, or a QSPI_SS2 probe in a later milestone |
| Q3 | Does the panel lock at 150 MHz system clock? | M1 architecture approval | **P03–P08** |
| Q4 | Is the backlight control active low? | Cosmetic only | **P15** |
| Q5 | Is a RTC backup cell fitted, and does time survive power loss? | Nothing in M0 | P16 (optional, needs a cell) |
| Q6 | Which button is BOOT and which is RESET? | First flash | Owner reads the silkscreen (P01) |
| Q7 | Board outline and mounting holes? | M6 enclosure | Physical measurement |
| Q8 | What are TP1–TP6 connected to? | Nothing | Continuity test, if ever needed |
| Q9 | Is the battery ADC on GPIO41 or elsewhere? | Nothing (unused) | Physical measurement, if battery support is ever added |
| Q10 | Silicon revision of the owner's RP2350? | Erratum applicability | Reported by `info` on first boot |

---

## 13. Errata

### RP2350-E9 — Bank 0 GPIO pull-down latching — [FACT], datasheet §13

> "Latching behaviour on Bank 0 GPIO pull-down resistors... When all of the
> above conditions are met, the pad level is at around 2.1 to 2.2 V (for IOVDD
> of 3.3 V) rather than being pulled to ground."

Conditions: pull-down enabled, pull-up disabled, input buffer enabled, output
buffer disabled, isolation clear, and the pad driven high then released.

**Affects LUMEN:** no. Every pin the firmware configures is either an output
(LCD, backlight), an open-drain bus with external pull-ups (I2C), or a pull-*up*
input (SD MISO). The firmware enables no pull-downs.

Noted because the Waveshare wiki's only FAQ entry is about this erratum, so it
is clearly something owners of this board encounter. It is also why
`sd_card.cpp` pulls MISO **up** rather than relying on a pull-down to read an
empty socket as idle.

---

## 14. Vendor driver observations

Findings from reading `libraries/bsp/` in the vendor demo package, recorded
because each one informed a decision:

| Observation | Consequence for LUMEN |
|---|---|
| The RGB interface is synthesised by 4 PIO state machines across pio1 + pio2 | Adopted; it is the only option (HSTX cannot reach the data bus) |
| `pio_set_gpio_base(pio, 16)` on both blocks | Adopted; required, and it is why PIO0 must stay free for SD |
| The framebuffer is `malloc`'d, and the driver `printf`s and returns if it fails | **Changed** to a static allocation: a 450 KiB allocation failure on a 520 KiB part is plausible, and the vendor's response leaves the driver half-initialised |
| `transfer_size = width × 240`, so the DMA is re-armed **mid-frame** | **Changed** to a whole-frame transfer: the mid-frame deadline is ~500 ns, the vblank deadline is ~925 µs. See `DISPLAY_ARCHITECTURE.md` §6 |
| The `rgb` state machine does not join its FIFOs | **Changed** to `PIO_FIFO_JOIN_TX`, doubling DMA slack from 4 to 8 pixels at no cost |
| `set_sys_clock_khz(240000)` in every example | **Not adopted.** Constraint 3 forbids it, and §7 of `DISPLAY_ARCHITECTURE.md` shows 150 MHz divides exactly |
| `lcd_flush_rgb` example uses `LCD_HEIGHT 240` on a 480-line panel | Ignored. The ST7701S has no scaler, so this example drives only half the panel. The LVGL port (480×480) is the correct reference |
| The LCD config SPI is bit-banged at ~5 kHz (100 µs half-period) | Kept identical. It runs once at boot, costs ~0.3 s, and the ST7701S has no documented minimum clock — slowing down is the safe direction |
| The init sequence's gamma and charge-pump tables are panel-module-specific | Copied **verbatim**. Not derivable from the ST7701S datasheet, and not testable without hardware |
| `bsp_display.h` defines `set_window`, `flush`, `get_rotation` etc. that are never implemented | Not reproduced. LUMEN's scanout interface exposes only what exists |
| `bsp_dma_channel_irq.c` dispatches a shared DMA IRQ1 across up to 13 callbacks | Simplified to a single channel; the indirection buys nothing with one user and costs interrupt latency in the tightest path we have |
