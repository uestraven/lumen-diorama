// SPDX-License-Identifier: MIT
// Project LUMEN - PCF85063A register encoding, with no I2C dependency.
//
// All of the fiddly parts of talking to the RTC (BCD packing, which bits are
// flags rather than digits, the oscillator-stop indicator) live here so they can
// be unit-tested on the host. firmware/hal/pcf85063.cpp is then a thin shim that
// only moves bytes over I2C.
//
// Register map per NXP PCF85063A data sheet (see docs/hardware/SOURCES.md for
// the exact document and checksum).
#ifndef LUMEN_PCF85063_CODEC_H
#define LUMEN_PCF85063_CODEC_H

#include <cstdint>

#include "lumen/calendar.h"

namespace lumen {
namespace pcf85063 {

constexpr std::uint8_t kI2cAddress = 0x51;

enum Reg : std::uint8_t {
    kControl1 = 0x00,
    kControl2 = 0x01,
    kOffset = 0x02,
    kRamByte = 0x03,
    kSeconds = 0x04,
    kMinutes = 0x05,
    kHours = 0x06,
    kDays = 0x07,
    kWeekdays = 0x08,
    kMonths = 0x09,
    kYears = 0x0A,
};

// Control_1 bits we use.
constexpr std::uint8_t kCtrl1Ext_Test = 0x80;
constexpr std::uint8_t kCtrl1Stop = 0x20;      // 1 = RTC clock stopped
constexpr std::uint8_t kCtrl1SoftReset = 0x10;  // write 0x58 pattern to reset
constexpr std::uint8_t kCtrl1Mode12h = 0x02;    // 0 = 24-hour mode
constexpr std::uint8_t kCtrl1CapSel = 0x01;     // 1 = 12.5 pF crystal load

// Seconds register bit 7 is the oscillator-stop flag: the chip sets it when the
// oscillator has been interrupted, which means the time it is reporting cannot
// be trusted. It is never cleared by the chip; software must clear it after
// setting a known-good time.
constexpr std::uint8_t kSecondsOscStop = 0x80;

// A 7-byte burst read starting at kSeconds covers the whole clock.
constexpr int kTimeRegCount = 7;

constexpr bool is_bcd(std::uint8_t v) { return (v & 0x0Fu) <= 9u && ((v >> 4) & 0x0Fu) <= 9u; }

constexpr int from_bcd(std::uint8_t v) {
    return static_cast<int>((v >> 4) & 0x0Fu) * 10 + static_cast<int>(v & 0x0Fu);
}

constexpr std::uint8_t to_bcd(int v) {
    return static_cast<std::uint8_t>(((v / 10) << 4) | (v % 10));
}

// Result of decoding a time read.
struct DecodeResult {
    bool ok = false;              // registers were well-formed BCD and in range
    bool oscillator_stopped = false;  // OS flag was set: time is not trustworthy
    DateTime time{};
};

// Decode `kTimeRegCount` bytes read from kSeconds onwards.
// `ok` is false if any field is not valid BCD or is out of range, or if the
// resulting date does not exist. `oscillator_stopped` is reported independently
// of `ok`, because the registers can be perfectly well-formed and still stale.
DecodeResult decode_time(const std::uint8_t* regs);

// Encode a DateTime into `kTimeRegCount` bytes to be written from kSeconds.
// The OS flag is written as 0, which is how the flag gets cleared. Returns false
// (and writes nothing) if the time is not representable by this chip.
bool encode_time(const DateTime& dt, std::uint8_t* regs);

// Weekday byte the chip expects for a date, 0 = Sunday.
std::uint8_t weekday_byte(const DateTime& dt);

}  // namespace pcf85063
}  // namespace lumen

#endif  // LUMEN_PCF85063_CODEC_H
