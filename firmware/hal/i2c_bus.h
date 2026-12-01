// SPDX-License-Identifier: MIT
// Project LUMEN - shared I2C1 sensor bus.
#ifndef LUMEN_FW_I2C_BUS_H
#define LUMEN_FW_I2C_BUS_H

#include <cstddef>
#include <cstdint>

namespace lumen {
namespace hal {

void i2c_bus_init();
bool i2c_bus_ready();

// Returns true on a complete transfer. All calls have a bounded timeout, so a
// held-low SDA (which is what a missing or faulty device can look like) cannot
// hang the diagnostic loop.
bool i2c_write_regs(std::uint8_t addr, std::uint8_t reg, const std::uint8_t* data,
                    std::size_t len);
bool i2c_read_regs(std::uint8_t addr, std::uint8_t reg, std::uint8_t* data, std::size_t len);

// Probe for a device by attempting a zero-length-payload addressed read.
bool i2c_device_present(std::uint8_t addr);

// Scan the whole 7-bit address space, writing the addresses found into `out`.
// Returns the number found. Used by the `info` report so that an unexpected
// device - or a missing RTC - is visible to the owner.
int i2c_scan(std::uint8_t* out, int out_capacity);

}  // namespace hal
}  // namespace lumen

#endif  // LUMEN_FW_I2C_BUS_H
