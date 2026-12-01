// SPDX-License-Identifier: MIT
// Project LUMEN - Waveshare RP2350-LCD-4 pin and peripheral map.
//
// Single source of truth for board wiring. Every value here is traceable to a
// primary source; docs/hardware/HARDWARE_REFERENCE.md records which, and flags
// the ones that remain unverified.
//
// IMPORTANT: the published schematic is for the RP2350-Touch-LCD-4. Waveshare
// does not publish a separate schematic or wiki page for the non-touch
// RP2350-LCD-4 that LUMEN targets. The assignments below are therefore taken
// from the touch variant and assumed identical apart from the absence of the
// GT911 touch controller. This assumption is listed as an open risk.
#ifndef LUMEN_FW_BOARD_PINS_H
#define LUMEN_FW_BOARD_PINS_H

#include <cstdint>

namespace lumen {
namespace board {

// --- Display: ST7701S over a 16-bit parallel RGB interface ---------------
//
// Control signals. These four are contiguous and sit immediately below the data
// bus, which is what lets a single PIO GPIO window cover the whole interface.
constexpr unsigned kLcdDe = 20;
constexpr unsigned kLcdVsync = 21;
constexpr unsigned kLcdHsync = 22;
constexpr unsigned kLcdPclk = 23;

// Data bus: 16 consecutive GPIOs, LSB first.
//
//   GPIO24..28 -> LCD_B1..B5   (blue, 5 bits)
//   GPIO29..34 -> LCD_G0..G5   (green, 6 bits)
//   GPIO35..39 -> LCD_R1..R5   (red, 5 bits)
//
// The panel itself is configured for 18-bit RGB666 (COLMOD 0x60) but only 16
// of its 18 data inputs are wired; LCD_R0 and LCD_B0 are not routed to the
// MCU. The effective format is therefore exactly RGB565, and an RGB565
// half-word placed on GPIO24..39 lands on the right panel pins with no
// shuffling. See docs/hardware/HARDWARE_REFERENCE.md.
constexpr unsigned kLcdData0 = 24;
constexpr unsigned kLcdDataBits = 16;

// Configuration path: a 3-wire 9-bit SPI, bit-banged on GPIO because the first
// bit of each word is the data/command flag rather than part of a byte.
// NOTE: GPIO2/GPIO3 are shared with the XL2515 CAN controller's SPI bus
// (XL2515_SCLK / XL2515_MOSI). LUMEN does not use CAN, but firmware must not
// assume exclusive ownership of these pins.
constexpr unsigned kLcdCs = 18;
constexpr unsigned kLcdSck = 2;
constexpr unsigned kLcdSda = 3;
constexpr unsigned kLcdReset = 19;

// Backlight: PWM-driven through an AP3032 LED boost driver.
//
// POLARITY IS UNVERIFIED. Waveshare's driver computes the PWM compare level as
// `wrap/100 * (100 - percent)`, i.e. a higher requested brightness produces a
// LOWER duty cycle, which implies the control input is active low. We reproduce
// their formula exactly rather than deriving polarity from the schematic,
// because their factory firmware is known to work on this hardware and we
// cannot measure. If the polarity is in fact inverted the panel still lights -
// D07's brightness steps would simply run backwards - so this is a cosmetic
// risk, not a blank-screen risk. Physical test P15 resolves it.
constexpr unsigned kLcdBacklight = 40;

// --- Shared I2C1 sensor bus ---------------------------------------------
constexpr unsigned kI2cSda = 6;
constexpr unsigned kI2cScl = 7;
constexpr std::uint32_t kI2cBaudHz = 400000;  // PCF85063A and QMI8658 are both
                                              // rated for fast mode

constexpr std::uint8_t kRtcAddress = 0x51;   // PCF85063A
constexpr std::uint8_t kImuAddressL = 0x6A;  // QMI8658, SA0 low
constexpr std::uint8_t kImuAddressH = 0x6B;  // QMI8658, SA0 high
// GT911 touch controller, touch variant only. Listed so that a device found at
// this address on the owner's board can be reported as an unexpected finding.
constexpr std::uint8_t kTouchAddress = 0x5D;

constexpr unsigned kRtcInterrupt = 0;  // RTC_INT, not used by LUMEN

// --- microSD: 4-bit SDIO ------------------------------------------------
// There is NO card-detect pin on this board, so presence can only be inferred
// by attempting card initialisation.
constexpr unsigned kSdClk = 10;
constexpr unsigned kSdCmd = 11;
constexpr unsigned kSdD0 = 12;
constexpr unsigned kSdD1 = 13;
constexpr unsigned kSdD2 = 14;
constexpr unsigned kSdD3 = 15;

// --- Other on-board peripherals, recorded but unused by LUMEN -----------
constexpr unsigned kBuzzer = 1;
constexpr unsigned kCanMiso = 4;
constexpr unsigned kCanCs = 5;
constexpr unsigned kRs485Tx = 8;
constexpr unsigned kRs485Rx = 9;
constexpr unsigned kUart0Rx = 45;
constexpr unsigned kUart0Tx = 46;
// Second QSPI chip select, routed to the unpopulated PSRAM footprint U11.
//
// LUMEN does not use PSRAM. The pin is nonetheless driven HIGH (deselected) at
// boot as a defensive measure - see hal/psram_guard.* for the reasoning. In
// short: if a PSRAM chip IS fitted on the owner's board, an undriven chip
// select shares QSPI_SCLK and SD0-3 with the 16 MB flash the firmware executes
// from, and a spuriously asserted CS could contend on those data lines. Driving
// it high costs one GPIO and removes that path entirely; if no chip is fitted it
// drives an unconnected pad, which is harmless.
constexpr unsigned kQspiSs2 = 47;

// Touch-variant-only pins. Named so they can be explicitly left alone.
constexpr unsigned kTouchResetTouchVariantOnly = 16;
constexpr unsigned kTouchIntTouchVariantOnly = 17;

// --- Memory ------------------------------------------------------------
constexpr std::uint32_t kFlashBytes = 16u * 1024 * 1024;
// 520 KiB total: two word-striped 256 KiB regions (SRAM0-3 at 0x20000000 and
// SRAM4-7 at 0x20040000) that the linker presents as one 512 KiB RAM region,
// plus two non-striped 4 KiB banks (SRAM8 at 0x20080000 and SRAM9 at
// 0x20081000) that the SDK uses for the core 1 and core 0 stacks.
constexpr std::uint32_t kMainSramBytes = 512u * 1024;
constexpr std::uint32_t kScratchBankBytes = 4u * 1024;
constexpr std::uint32_t kTotalSramBytes = kMainSramBytes + 2 * kScratchBankBytes;
static_assert(kTotalSramBytes == 520u * 1024, "RP2350 has 520 KiB of SRAM");

}  // namespace board
}  // namespace lumen

#endif  // LUMEN_FW_BOARD_PINS_H
