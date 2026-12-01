// SPDX-License-Identifier: MIT
// Project LUMEN - PCF85063A real-time clock.
//
// This is a thin shim over engine/pcf85063_codec: all register packing, range
// checking and oscillator-stop interpretation lives there and is host-tested.
// What remains here is moving bytes over I2C.
//
// Policy, from the M0 brief:
//   * UTC is stored, always. Timezone and daylight saving are handled above
//     this layer so that a rule change never requires rewriting the RTC.
//   * A valid existing clock is NEVER overwritten at boot. If the chip already
//     holds a plausible time with the oscillator-stop flag clear, we leave it
//     alone; the owner's clock survives a reflash.
//   * Retention across a power cut cannot be claimed. There is a battery
//     footprint (BAT1, with a 1N5819 and a 100K series resistor) but no
//     assumption that a cell is fitted. See docs/hardware/HARDWARE_REFERENCE.md.
#ifndef LUMEN_FW_RTC_H
#define LUMEN_FW_RTC_H

#include <cstdint>

#include "lumen/calendar.h"
#include "lumen/pcf85063_codec.h"

namespace lumen {
namespace hal {

enum class RtcState {
    kAbsent,            // no device answered at 0x51
    kOscillatorStopped, // present, but the chip says the time is not trustworthy
    kInvalidRegisters,  // present, but the registers do not decode to a real date
    kValid,
};

const char* rtc_state_name(RtcState s);

struct RtcStatus {
    RtcState state = RtcState::kAbsent;
    DateTime time{};
    std::uint8_t control1 = 0;
    std::uint8_t raw_seconds = 0;
    // Set once rtc_set() has succeeded in this power cycle. Until then a valid
    // reading has come from whatever the chip was already holding, which the
    // report must say rather than implying we know it is correct.
    bool set_this_session = false;
};

// Probe the chip and read the clock. Does not modify anything, so it is safe to
// call at boot and from `rtc get`.
RtcStatus rtc_probe();

// Read the current time. Returns the full status so the caller can distinguish
// "no RTC" from "RTC says 2000-01-01 and its oscillator stopped".
RtcStatus rtc_read();

// Set the clock to `utc` and verify by reading back.
//
// `out_readback` receives what the chip reported afterwards. Returns true only
// if the read-back decodes to a time within `tolerance_seconds` of what was
// written and the oscillator-stop flag is clear. A tolerance is needed because
// the seconds register advances between the write and the read.
bool rtc_set(const DateTime& utc, DateTime* out_readback, int tolerance_seconds = 2);

// Ensure the chip is in the configuration the driver assumes: running (STOP
// clear) and in 24-hour mode. Called once at boot. Returns false if the chip
// did not accept the write.
//
// This deliberately does NOT touch the time registers.
bool rtc_configure();

// True if a backup cell could be present. There is no way to detect one, so
// this always returns false and exists to make the "unverified" answer explicit
// at the call site rather than implied by its absence.
constexpr bool rtc_backup_battery_detectable() { return false; }

}  // namespace hal
}  // namespace lumen

#endif  // LUMEN_FW_RTC_H
