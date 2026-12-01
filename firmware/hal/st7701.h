// SPDX-License-Identifier: MIT
// Project LUMEN - ST7701S panel configuration over 3-wire 9-bit SPI.
//
// The ST7701S has two interfaces: a slow serial one for register setup, and the
// parallel RGB one that carries pixels. This file owns the first; rgb_scanout
// owns the second. Setup runs once at boot and then the SPI pins are idle.
#ifndef LUMEN_FW_ST7701_H
#define LUMEN_FW_ST7701_H

#include <cstddef>
#include <cstdint>

namespace lumen {
namespace hal {

// Drive the reset line through its documented low pulse. Safe to call before
// st7701_configure().
void st7701_reset();

// Send the full initialisation sequence. Must be called before scanout starts:
// the panel ignores RGB data until it has been brought out of sleep and had
// Display On issued.
//
// Returns the number of register writes sent, purely so the `info` report can
// show that the sequence ran to completion.
int st7701_configure();

// Number of commands in the initialisation sequence, for reporting.
int st7701_command_count();

// The COLMOD value the sequence programs. 0x60 selects 18-bit RGB666 input.
// Only 16 of the panel's 18 data inputs are wired on this board (LCD_R0 and
// LCD_B0 are unconnected), so the effective format is RGB565. Exposed so the
// serial report can state this rather than leaving it as a surprise.
constexpr std::uint8_t kColmod = 0x60;

}  // namespace hal
}  // namespace lumen

#endif  // LUMEN_FW_ST7701_H
