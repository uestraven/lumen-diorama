// SPDX-License-Identifier: MIT
#include "firmware/hal/i2c_bus.h"

#include "hardware/gpio.h"
#include "hardware/i2c.h"

#include "firmware/hal/board_pins.h"

namespace lumen {
namespace hal {
namespace {

// I2C1, per the board wiring. The instance is fixed by the pin mux: GPIO6/7 are
// I2C1 SDA/SCL on RP2350.
i2c_inst_t* const kBus = i2c1;

bool g_ready = false;

// Generous relative to a 400 kHz transfer of a handful of bytes (which takes
// well under 1 ms), but short enough that a stuck bus costs a few milliseconds
// per attempt rather than blocking the display loop.
constexpr unsigned kTimeoutUs = 10000;

}  // namespace

void i2c_bus_init() {
    i2c_init(kBus, board::kI2cBaudHz);
    gpio_set_function(board::kI2cSda, GPIO_FUNC_I2C);
    gpio_set_function(board::kI2cScl, GPIO_FUNC_I2C);
    // The board already fits bus pull-ups; enabling the internal ones in
    // parallel is what the vendor driver does and only strengthens the pull.
    gpio_pull_up(board::kI2cSda);
    gpio_pull_up(board::kI2cScl);
    g_ready = true;
}

bool i2c_bus_ready() { return g_ready; }

bool i2c_write_regs(std::uint8_t addr, std::uint8_t reg, const std::uint8_t* data,
                    std::size_t len) {
    if (!g_ready || len > 32) {
        return false;
    }
    // Register address and payload must go in one transaction, with no stop in
    // between, or the device will treat the payload as a new register pointer.
    std::uint8_t buf[33];
    buf[0] = reg;
    for (std::size_t i = 0; i < len; ++i) {
        buf[i + 1] = data[i];
    }
    const int written = i2c_write_timeout_us(kBus, addr, buf, len + 1, false, kTimeoutUs);
    return written == static_cast<int>(len + 1);
}

bool i2c_read_regs(std::uint8_t addr, std::uint8_t reg, std::uint8_t* data,
                   std::size_t len) {
    if (!g_ready || data == nullptr || len == 0) {
        return false;
    }
    // Write the register pointer with no stop, then read: the repeated start is
    // what makes this atomic against another bus master. There is no other
    // master on this board, but the pattern costs nothing.
    const int written = i2c_write_timeout_us(kBus, addr, &reg, 1, true, kTimeoutUs);
    if (written != 1) {
        return false;
    }
    const int read = i2c_read_timeout_us(kBus, addr, data, len, false, kTimeoutUs);
    return read == static_cast<int>(len);
}

bool i2c_device_present(std::uint8_t addr) {
    if (!g_ready) {
        return false;
    }
    std::uint8_t dummy = 0;
    // A one-byte read is a more reliable probe than a zero-length write on the
    // RP2350 I2C block, which does not emit address-only transfers.
    return i2c_read_timeout_us(kBus, addr, &dummy, 1, false, kTimeoutUs) == 1;
}

int i2c_scan(std::uint8_t* out, int out_capacity) {
    if (!g_ready || out == nullptr || out_capacity <= 0) {
        return 0;
    }
    int found = 0;
    // 0x00..0x07 and 0x78..0x7F are reserved by the I2C specification.
    for (std::uint8_t addr = 0x08; addr < 0x78; ++addr) {
        if (i2c_device_present(addr)) {
            if (found < out_capacity) {
                out[found] = addr;
            }
            ++found;
        }
    }
    return found;
}

}  // namespace hal
}  // namespace lumen
