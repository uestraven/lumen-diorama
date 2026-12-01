# Non-Touch GPIO Safety Audit

**Produced for the M0 pre-physical-validation review.**
**Question answered: can installing this firmware on the non-touch
RP2350-LCD-4 cause electrical harm, given that the pinout is inherited from the
touch variant?**

**Conclusion: no material electrical conflict can be constructed from the
available documentation. NOT A BLOCKER for physical installation.** The reasoning
and its residual uncertainty are below.

---

## 1. Why this audit was needed

Waveshare publish no schematic for the non-touch RP2350-LCD-4 (both the wiki page
and the PDF return HTTP 404). Every pin assignment in this firmware is inherited
from the RP2350-**Touch**-LCD-4 schematic. If that inheritance is wrong, the
firmware drives 24 pins to functions they do not have.

The relevant question is not "will the display work" — a non-functional display
is a recoverable disappointment. It is **"can we damage the board"**, which
requires one of our outputs to fight another active output or a supply rail.

## 2. What the firmware actually touches

Established by auditing every GPIO-touching call in the firmware
(`gpio_init`, `gpio_set_dir`, `gpio_set_function`, `gpio_put`, `gpio_pull_*`,
`pio_gpio_init`, `pio_sm_set_consecutive_pindirs`, `spi_init`, `i2c_init`,
`pwm_set_enabled`), not from the pin table.

**24 of 48 GPIOs are configured. The other 24 are never touched.**

| GPIO | Function | Direction / mode | Initial state | Source | Non-touch confidence | Conflict risk | Consequence if the assumption is wrong |
|---|---|---|---|---|---|---|---|
| 2 | LCD_SCK (config SPI) | GPIO output, bit-banged | low | `bsp_st7701.h` + schematic | **High** — two independent sources agree | Net shared with `XL2515_SCLK`; the CAN controller is a slave and never driven by us. No output-output contention on the touch board. | Panel never receives its init sequence → dark display. We would toggle an unknown pin at ~5 kHz for ~0.3 s at boot. |
| 3 | LCD_SDA (config SPI) | GPIO output | data | as above | **High** | Shared with `XL2515_MOSI`, same reasoning | As above |
| 6 | I2C1 SDA | Alt-func I2C, open-drain, ext. 4.7 kΩ pull-up + internal | released high | `bsp_i2c.h` + schematic | **High** | Open-drain: can only pull low, never source current | RTC reported ABSENT. Driving an unknown pin open-drain is close to the most benign possible error. |
| 7 | I2C1 SCL | as above | released high | as above | **High** | as above | As above |
| 10 | SD SCK | Alt-func SPI1, **lazy** | — | schematic `SDIO_SCK` + `bsp_sd_card.c` | **Medium-high** | Only configured when `sd status`/`sd test` is run, not at boot | SD identification fails. P13 (works without a card) is unaffected. |
| 11 | SD MOSI | Alt-func SPI1, **lazy** | — | as above | **Medium-high** | as above | As above |
| 12 | SD MISO | Alt-func SPI1 + internal pull-up, **lazy** | pulled high | as above | **Medium-high** | Input; pull-up only | As above |
| 15 | SD CS | GPIO output, **lazy** | high (deselected) | as above | **Medium-high** | as above | As above |
| 18 | LCD_CS | GPIO output | high (idle) | `bsp_st7701.h` + schematic | **High** | None on the touch board | Init sequence not accepted → dark display |
| 19 | LCD_RST | GPIO output | high, after a 20 ms low pulse | as above | **High** | None | Panel not reset → unreliable init |
| 20 | LCD_DE | PIO2 output | driven by SM | as above | **High** | None — goes only to the LCD flex connector | Display blank or scrambled |
| 21 | LCD_VSYNC | PIO1 output | driven by SM | as above | **High** | None | As above |
| 22 | LCD_HSYNC | PIO1 output | driven by SM | as above | **High** | None | As above |
| 23 | LCD_PCLK | PIO1 output, 16 MHz | driven by SM | as above | **High** | **See §4** — the vendor board header wrongly calls this `PICO_SMPS_MODE_PIN` | As above |
| 24–39 | LCD data, 16 bits | PIO2 outputs, 16 MHz | driven by SM | as above | **High** | None — all 16 go only to the LCD flex connector | Display blank or wrong colours |
| 40 | Backlight | PWM output | **starts at 0 % (off)** | as above | **High** | None | Panel unlit, or brightness steps inverted (P15) |
| 47 | QSPI_SS2 (PSRAM footprint) | GPIO output | **high (deselected)** | schematic U11 | **High** | **Deliberately driven — see §5** | None; this is a defensive measure |

### Never configured — 24 GPIOs

`0` (RTC_INT), `1` (BUZZER), `4` `5` (CAN MISO/CS), `8` `9` (RS485),
`13` `14` (SDIO D1/D2, unused in SPI mode), **`16` `17` (touch RST/INT)**,
`41` `42` `43` (IMU INT / charge status — **see §6**), `44` (CAN INT),
`45` `46` (UART0).

These come out of reset with their input buffers **disabled** — the RP2350-E9
erratum text confirms "the input enable field is initially clear" — so they are
fully isolated, not floating inputs. No pull-up or pull-down is enabled on any
of them. Nothing in the firmware can assert them.

GPIO16 and GPIO17 are additionally named `kTouchResetTouchVariantOnly` and
`kTouchIntTouchVariantOnly` in `board_pins.h`, so no future code can use them
without reading why they are reserved.

## 3. Can an electrical conflict be excluded?

Damage requires one of our outputs to oppose another driver. Working through it:

**The 20 display pins (20–39).** On the touch schematic these connect to
**exactly one thing each**: the 40-pin LCD flex connector J2. Nothing else on the
board drives them. For the non-touch board to create contention, Waveshare would
have had to re-route the entire 20-bit RGB bus to different pins *and* leave
something else driving the old ones. That means a different PCB layout for a
product that is explicitly the same board minus a touch controller, sharing one
wiki page, one demo package and one display module. **Not credible, and in any
case the most likely wrong outcome is "the pins still go to the LCD connector",
which is a dark display, not damage.**

**The two config-SPI pins (2, 3).** Shared with the XL2515 CAN controller, which
is an SPI *slave*: it drives only MISO (GPIO4), which we never configure. Its
chip select (GPIO5) is never asserted by us, so it will not drive anything.
**No contention.**

**The I2C pins (6, 7).** Open-drain by construction. An I2C driver can only pull
a line low against a pull-up; it cannot source current into another driver.
**Benign even if completely wrong.**

**The SD pins (10–12, 15).** Now configured lazily, only when the owner runs an
`sd` command — so a board that differs here cannot be affected during the
automatic display diagnostics at all.

**The backlight (40).** Starts at 0 % duty. The panel is unlit until scanout is
confirmed running.

**Conclusion: no path to electrical damage can be constructed from the
documentation available.** The realistic failure mode across every category is a
non-functional display with a diagnostic serial log, which is exactly what the
physical validation guide is written to capture.

### Residual uncertainty, stated plainly

This is an argument from the absence of a contradicting schematic, not a
measurement. It cannot be upgraded to certainty without either the non-touch
schematic or continuity testing of the owner's board. What it does establish is
that **no specific conflict has been identified**, which is the question the
review asked.

## 4. The `PICO_SMPS_MODE_PIN` hazard — found and removed

The vendor board header inherits `#define PICO_SMPS_MODE_PIN 23` from the
Raspberry Pi Pico boilerplate. **On this board GPIO23 is LCD_PCLK.**

The Pico SDK's runtime startup drives `PICO_SMPS_MODE_PIN` high when it is
defined. Had we inherited that definition, the SDK would have driven the pixel
clock line high at boot and then handed the pin to PIO — and worse, invited any
future code to treat it as a power-supply mode control.

`firmware/boards/lumen_rp2350_lcd_4.h` **omits the definition entirely**, with
the reason recorded in the file. This is the one case in this audit where
inheriting the touch variant's header uncritically would have been actively
wrong, and it was wrong for the *touch* board too.

## 5. GPIO47 / the PSRAM footprint — defensive change made

The schematic shows an unpopulated 8-pin QSPI footprint (U11) whose chip select
is `QSPI_SS2` = GPIO47. Whether a chip is fitted cannot be determined from
documentation.

The hazard is the shared bus, not the PSRAM: U11 sits on the same `QSPI_SCLK`
and `QSPI_SD0..3` lines as U9, the 16 MB flash the firmware **executes from via
XIP**. GPIO47 comes out of reset as an isolated input, so if a chip is fitted its
chip select is undriven. A chip select that drifts or couples low could let the
PSRAM respond on data lines the flash is using — producing corrupted instruction
fetches: an intermittent crash with no obvious cause and nothing useful in a
serial log.

**`hal::psram_guard_deselect()` now drives GPIO47 high before anything else
touches the QSPI bus.** If no chip is fitted this drives an unconnected pad and
does nothing. This is the deliberate exception to "do not configure peripherals
the firmware does not use": the purpose is not to use the device but to
guarantee it stays silent.

## 6. GPIO41 — discrepancy unresolved, and deliberately irrelevant

`bsp_battery.h` declares the battery ADC on GPIO41; the schematic's interface
table labels GPIO41 as `IMU_INT1`. The two disagree and the documentation cannot
settle it.

**The firmware never configures GPIO41, 42 or 43.** LUMEN runs on USB power and
does not monitor the battery (engineering constraint 6 also forbids touching the
charging circuitry). The discrepancy therefore has **no effect on this
firmware** and is recorded only so that anyone adding battery support resolves
it against hardware first.

## 7. Peripheral power-control signals — there are none

The review asked about these specifically. **No GPIO on this board controls power
to any peripheral.**

Evidence: the vendor header contains `// #define BSP_LCD_EN_PIN 18` — commented
out, and GPIO18 is LCD_CS. The backlight boost converter (AP3032) takes its
control from `LCD_BL` (GPIO40) only. There is no panel power-enable, no sensor
power gate, and no SD card power switch.

**Consequence, which matters for error recovery:** the panel cannot be
power-cycled in software. If the ST7701S ends up in a bad state, the only
remedies are its reset pin (GPIO19, which the firmware does drive) and a USB
power cycle by the owner (physical test P18).

## 8. On the I2C scan — what it does and does not prove

The firmware scans I2C1 and reports every device found, including whether a GT911
touch controller is unexpectedly present.

**This is not evidence of pinout equivalence, and must not be presented as
such.** A successful scan proves exactly one thing: that GPIO6 and GPIO7 are a
working I2C bus with the expected devices on it. It says nothing whatsoever about
the 20 display pins, the 4 SD pins, or the backlight — which is 24 of the 25 pins
the firmware configures.

Earlier drafts of `HARDWARE_REFERENCE.md` and `RISKS.md` said a differing board
would "announce itself on the first boot". That over-claimed and has been
corrected: the scan is a useful *hint* about one bus, and the display tests
P03–P07 are the actual evidence for the display pinout.

## 9. Changes made as a result of this audit

| Change | Reason |
|---|---|
| GPIO47 driven high at boot (`hal/psram_guard.*`) | Removes a potential XIP-corruption path if PSRAM is fitted (§5) |
| microSD bus init made lazy (removed from `main()`) | The automatic display diagnostics no longer configure SPI1 or drive 4 pins at all |
| Backlight starts at 0 % and is enabled only after scanout starts | The panel is never lit without a valid pixel stream; and on scanout failure it is lit anyway so the owner can distinguish "backlight dead" from "scanout dead" |
| Corrected the I2C-scan over-claim in the documentation | §8 |
| Vendor's `gpio_pull_up()` on the 16 LCD data pins **not** reproduced | Pull-ups have no effect on actively driven outputs; omitting them reduces unnecessary pad configuration. Verified harmless: the pads are driven by the PIO either way. |
