// SPDX-License-Identifier: MIT
#include "lumen/pcf85063_codec.h"

namespace lumen {
namespace pcf85063 {

DecodeResult decode_time(const std::uint8_t* regs) {
    DecodeResult r;
    if (regs == nullptr) {
        return r;
    }

    const std::uint8_t sec_raw = regs[0];
    r.oscillator_stopped = (sec_raw & kSecondsOscStop) != 0;

    const std::uint8_t sec = static_cast<std::uint8_t>(sec_raw & 0x7Fu);
    const std::uint8_t min = static_cast<std::uint8_t>(regs[1] & 0x7Fu);
    const std::uint8_t hour = static_cast<std::uint8_t>(regs[2] & 0x3Fu);
    const std::uint8_t day = static_cast<std::uint8_t>(regs[3] & 0x3Fu);
    const std::uint8_t month = static_cast<std::uint8_t>(regs[5] & 0x1Fu);
    const std::uint8_t year = regs[6];

    if (!is_bcd(sec) || !is_bcd(min) || !is_bcd(hour) || !is_bcd(day) || !is_bcd(month) ||
        !is_bcd(year)) {
        return r;
    }

    DateTime dt;
    dt.second = from_bcd(sec);
    dt.minute = from_bcd(min);
    dt.hour = from_bcd(hour);
    dt.day = from_bcd(day);
    dt.month = from_bcd(month);
    dt.year = kRtcEpochYear + from_bcd(year);

    if (!is_rtc_representable(dt)) {
        return r;
    }

    r.time = dt;
    r.ok = true;
    return r;
}

bool encode_time(const DateTime& dt, std::uint8_t* regs) {
    if (regs == nullptr || !is_rtc_representable(dt)) {
        return false;
    }
    regs[0] = to_bcd(dt.second);  // OS flag left clear
    regs[1] = to_bcd(dt.minute);
    regs[2] = to_bcd(dt.hour);  // 24-hour mode assumed (Control_1 bit 1 == 0)
    regs[3] = to_bcd(dt.day);
    regs[4] = weekday_byte(dt);
    regs[5] = to_bcd(dt.month);
    regs[6] = to_bcd(dt.year - kRtcEpochYear);
    return true;
}

std::uint8_t weekday_byte(const DateTime& dt) {
    return static_cast<std::uint8_t>(day_of_week(dt) & 0x07);
}

}  // namespace pcf85063
}  // namespace lumen
