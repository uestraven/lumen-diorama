/*
 * Project LUMEN - Pico SDK board definition for the Waveshare RP2350-LCD-4.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 *
 * Derived from the board header shipped in Waveshare's RP2350-Touch-LCD-4 demo
 * package (boards/waveshare_rp2350_touch_lcd_4.h, BSD-3-Clause), with the
 * corrections described below. The Pico SDK does not ship a header for this
 * board - see docs/hardware/SOURCES.md.
 *
 * -----------------------------------------------------------------------------
 * NOTE: THIS HEADER IS ALSO INCLUDED BY THE ASSEMBLER, SO IT MUST CONTAIN ONLY
 *       PREPROCESSOR DIRECTIVES.
 * -----------------------------------------------------------------------------
 *
 * Corrections relative to the vendor header, each with its justification:
 *
 *   1. PICO_SMPS_MODE_PIN is NOT defined.
 *      The vendor header inherits `#define PICO_SMPS_MODE_PIN 23` from the
 *      Raspberry Pi Pico boilerplate. On this board GPIO23 is LCD_PCLK (see the
 *      schematic, net LCD_PCLK on GPIO23). Leaving the definition in place would
 *      invite SDK or application code to drive the pixel clock pin as an SMPS
 *      mode control, which would corrupt every frame. The board's regulator is
 *      an external SY8293FCC, not the RP2040-style on-board SMPS this define
 *      refers to.
 *
 *   2. PICO_DEFAULT_LED_PIN is not defined, because the board has no
 *      general-purpose user LED on a GPIO. The only LED is the power indicator.
 *
 *   3. Touch controller pins are recorded as comments only. The target board is
 *      the NON-TOUCH RP2350-LCD-4; GPIO16/GPIO17 carry TP_RST/TP_INT on the
 *      touch variant and are left unconfigured here so that no code can come to
 *      depend on them.
 */

#ifndef _BOARDS_LUMEN_RP2350_LCD_4_H
#define _BOARDS_LUMEN_RP2350_LCD_4_H

pico_board_cmake_set(PICO_PLATFORM, rp2350)

/* For board detection in application code. */
#define LUMEN_RP2350_LCD_4

/* --- RP2350 variant ----------------------------------------------------- */
/* RP2350B, QFN-80: 48 GPIOs, 8 ADC inputs on GPIO40..47. PICO_RP2350A == 0
 * selects the B variant in the SDK. */
#define PICO_RP2350A 0

/* --- UART --------------------------------------------------------------- */
/* UART0 is broken out on GPIO46 (TX) / GPIO45 (RX). The diagnostic firmware
 * uses USB CDC for its console, so this is only a fallback. */
#ifndef PICO_DEFAULT_UART
#define PICO_DEFAULT_UART 0
#endif
#ifndef PICO_DEFAULT_UART_TX_PIN
#define PICO_DEFAULT_UART_TX_PIN 46
#endif
#ifndef PICO_DEFAULT_UART_RX_PIN
#define PICO_DEFAULT_UART_RX_PIN 45
#endif

/* --- I2C ---------------------------------------------------------------- */
/* I2C1 is the shared sensor bus: PCF85063A RTC (0x51), QMI8658 IMU (0x6A/0x6B)
 * and, on the touch variant only, the GT911 touch controller (0x5D). */
#ifndef PICO_DEFAULT_I2C
#define PICO_DEFAULT_I2C 1
#endif
#ifndef PICO_DEFAULT_I2C_SDA_PIN
#define PICO_DEFAULT_I2C_SDA_PIN 6
#endif
#ifndef PICO_DEFAULT_I2C_SCL_PIN
#define PICO_DEFAULT_I2C_SCL_PIN 7
#endif

/* --- Flash -------------------------------------------------------------- */
/* W25Q128JVSIQ, 16 MB, on the QSPI bus with QSPI_SS as chip select.
 * A second QSPI chip select (QSPI_SS2, GPIO47) is routed to an unpopulated
 * footprint intended for PSRAM. LUMEN must not require it. */
#define PICO_BOOT_STAGE2_CHOOSE_W25Q080 1

#ifndef PICO_FLASH_SPI_CLKDIV
#define PICO_FLASH_SPI_CLKDIV 2
#endif

pico_board_cmake_set_default(PICO_FLASH_SIZE_BYTES, (16 * 1024 * 1024))
#ifndef PICO_FLASH_SIZE_BYTES
#define PICO_FLASH_SIZE_BYTES (16 * 1024 * 1024)
#endif

/* --- Silicon revision --------------------------------------------------- */
pico_board_cmake_set_default(PICO_RP2350_A2_SUPPORTED, 1)
#ifndef PICO_RP2350_A2_SUPPORTED
#define PICO_RP2350_A2_SUPPORTED 1
#endif

#endif
