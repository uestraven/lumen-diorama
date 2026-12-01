// SPDX-License-Identifier: MIT
// PCF85063A register encoding, including the oscillator-stop indicator.
#include "lumen/pcf85063_codec.h"
#include "lumen_test.h"

using namespace lumen;
using namespace lumen::pcf85063;

namespace {
DateTime dt(int y, int mo, int d, int h, int mi, int s) {
    DateTime v;
    v.year = y;
    v.month = mo;
    v.day = d;
    v.hour = h;
    v.minute = mi;
    v.second = s;
    return v;
}
}  // namespace

LUMEN_TEST(rtc_codec, bcd_helpers) {
    CHECK_EQ(from_bcd(0x00), 0);
    CHECK_EQ(from_bcd(0x09), 9);
    CHECK_EQ(from_bcd(0x10), 10);
    CHECK_EQ(from_bcd(0x59), 59);
    CHECK_EQ(from_bcd(0x99), 99);
    CHECK_EQ(static_cast<int>(to_bcd(0)), 0x00);
    CHECK_EQ(static_cast<int>(to_bcd(9)), 0x09);
    CHECK_EQ(static_cast<int>(to_bcd(10)), 0x10);
    CHECK_EQ(static_cast<int>(to_bcd(59)), 0x59);
    CHECK_EQ(static_cast<int>(to_bcd(99)), 0x99);
    for (int v = 0; v <= 99; ++v) {
        CHECK_EQ(from_bcd(to_bcd(v)), v);
        CHECK(is_bcd(to_bcd(v)));
    }
}

LUMEN_TEST(rtc_codec, is_bcd_rejects_invalid_nibbles) {
    CHECK_FALSE(is_bcd(0x0A));
    CHECK_FALSE(is_bcd(0xA0));
    CHECK_FALSE(is_bcd(0xFF));
    CHECK_FALSE(is_bcd(0x1F));
    CHECK(is_bcd(0x59));
}

LUMEN_TEST(rtc_codec, address_and_register_numbers) {
    // These are hardware facts from the data sheet, not internal choices.
    CHECK_EQ(static_cast<int>(kI2cAddress), 0x51);
    CHECK_EQ(static_cast<int>(kSeconds), 0x04);
    CHECK_EQ(static_cast<int>(kMinutes), 0x05);
    CHECK_EQ(static_cast<int>(kHours), 0x06);
    CHECK_EQ(static_cast<int>(kDays), 0x07);
    CHECK_EQ(static_cast<int>(kWeekdays), 0x08);
    CHECK_EQ(static_cast<int>(kMonths), 0x09);
    CHECK_EQ(static_cast<int>(kYears), 0x0A);
    CHECK_EQ(kTimeRegCount, 7);
    CHECK_EQ(static_cast<int>(kSecondsOscStop), 0x80);
}

LUMEN_TEST(rtc_codec, decode_known_registers) {
    // 2026-12-01T09:30:15Z, Tuesday.
    const std::uint8_t regs[7] = {0x15, 0x30, 0x09, 0x01, 0x02, 0x12, 0x26};
    const DecodeResult r = decode_time(regs);
    CHECK(r.ok);
    CHECK_FALSE(r.oscillator_stopped);
    CHECK(r.time == dt(2026, 12, 1, 9, 30, 15));
}

LUMEN_TEST(rtc_codec, decode_reports_oscillator_stop) {
    std::uint8_t regs[7] = {0x15 | kSecondsOscStop, 0x30, 0x09, 0x01, 0x02, 0x12, 0x26};
    const DecodeResult r = decode_time(regs);
    // Registers are well-formed, so ok is true, but the value is not
    // trustworthy and the caller must act on oscillator_stopped.
    CHECK(r.ok);
    CHECK(r.oscillator_stopped);
    CHECK_EQ(r.time.second, 15);
}

LUMEN_TEST(rtc_codec, decode_masks_unused_high_bits) {
    // The chip leaves some high bits undefined or reserved; they must not leak
    // into the decoded digits.
    const std::uint8_t regs[7] = {0x15, 0x80 | 0x30, 0xC0 | 0x09, 0xC0 | 0x01,
                                  0xF8 | 0x02, 0xE0 | 0x12, 0x26};
    const DecodeResult r = decode_time(regs);
    CHECK(r.ok);
    CHECK(r.time == dt(2026, 12, 1, 9, 30, 15));
}

LUMEN_TEST(rtc_codec, decode_rejects_non_bcd) {
    std::uint8_t regs[7] = {0x15, 0x30, 0x09, 0x01, 0x02, 0x12, 0x26};
    regs[0] = 0x1A;  // seconds low nibble out of range
    CHECK_FALSE(decode_time(regs).ok);
    regs[0] = 0x15;
    regs[1] = 0x6A;
    CHECK_FALSE(decode_time(regs).ok);
    regs[1] = 0x30;
    regs[6] = 0xAB;  // year
    CHECK_FALSE(decode_time(regs).ok);
}

LUMEN_TEST(rtc_codec, decode_rejects_out_of_range_values) {
    // A blank or corrupt chip commonly reads as all zeroes, which is month 0 /
    // day 0 and must be rejected rather than reported as a valid date.
    const std::uint8_t zeroes[7] = {0, 0, 0, 0, 0, 0, 0};
    CHECK_FALSE(decode_time(zeroes).ok);

    std::uint8_t regs[7] = {0x15, 0x30, 0x09, 0x01, 0x02, 0x12, 0x26};
    regs[0] = 0x60;  // 60 seconds
    CHECK_FALSE(decode_time(regs).ok);
    regs[0] = 0x15;
    regs[2] = 0x24;  // 24 hours
    CHECK_FALSE(decode_time(regs).ok);
    regs[2] = 0x09;
    regs[5] = 0x13;  // month 13
    CHECK_FALSE(decode_time(regs).ok);
    regs[5] = 0x02;
    regs[3] = 0x30;  // 2026-02-30 does not exist
    CHECK_FALSE(decode_time(regs).ok);
}

LUMEN_TEST(rtc_codec, decode_rejects_null) { CHECK_FALSE(decode_time(nullptr).ok); }

LUMEN_TEST(rtc_codec, encode_known_time) {
    std::uint8_t regs[7] = {};
    CHECK(encode_time(dt(2026, 12, 1, 9, 30, 15), regs));
    CHECK_EQ(static_cast<int>(regs[0]), 0x15);
    CHECK_EQ(static_cast<int>(regs[1]), 0x30);
    CHECK_EQ(static_cast<int>(regs[2]), 0x09);
    CHECK_EQ(static_cast<int>(regs[3]), 0x01);
    CHECK_EQ(static_cast<int>(regs[5]), 0x12);
    CHECK_EQ(static_cast<int>(regs[6]), 0x26);
    // Encoding always clears the oscillator-stop flag: writing a new time is
    // the operation that makes the clock trustworthy again.
    CHECK_EQ(static_cast<int>(regs[0] & kSecondsOscStop), 0);
}

LUMEN_TEST(rtc_codec, encode_rejects_unrepresentable) {
    std::uint8_t regs[7] = {0xEE, 0xEE, 0xEE, 0xEE, 0xEE, 0xEE, 0xEE};
    CHECK_FALSE(encode_time(dt(1999, 12, 31, 0, 0, 0), regs));
    CHECK_FALSE(encode_time(dt(2100, 1, 1, 0, 0, 0), regs));
    CHECK_FALSE(encode_time(dt(2026, 2, 30, 0, 0, 0), regs));
    CHECK_FALSE(encode_time(dt(2026, 1, 1, 0, 0, 0), nullptr));
    // Nothing was written on rejection.
    for (std::uint8_t b : regs) {
        CHECK_EQ(static_cast<int>(b), 0xEE);
    }
}

LUMEN_TEST(rtc_codec, encode_decode_round_trip_sweep) {
    // Read-back verification is a required diagnostic, so the codec must be
    // exactly invertible across the whole representable range.
    std::uint8_t regs[7] = {};
    int checked = 0;
    for (int y = 2000; y <= 2099; y += 7) {
        for (int m = 1; m <= 12; ++m) {
            for (int d = 1; d <= days_in_month(y, m); d += 9) {
                for (int h = 0; h < 24; h += 7) {
                    const DateTime a = dt(y, m, d, h, 59, 58);
                    CHECK(encode_time(a, regs));
                    const DecodeResult r = decode_time(regs);
                    CHECK(r.ok);
                    CHECK_FALSE(r.oscillator_stopped);
                    CHECK(r.time == a);
                    ++checked;
                }
            }
        }
    }
    CHECK_GT(checked, 500);
}

LUMEN_TEST(rtc_codec, weekday_byte_matches_calendar) {
    CHECK_EQ(static_cast<int>(weekday_byte(dt(2000, 1, 1, 0, 0, 0))), 6);
    CHECK_EQ(static_cast<int>(weekday_byte(dt(2024, 2, 29, 0, 0, 0))), 4);
    for (int d = 1; d <= 28; ++d) {
        const DateTime v = dt(2026, 6, d, 0, 0, 0);
        CHECK_EQ(static_cast<int>(weekday_byte(v)), day_of_week(v));
        CHECK_LE(static_cast<int>(weekday_byte(v)), 6);
    }
}

LUMEN_TEST(rtc_codec, leap_day_survives_the_codec) {
    std::uint8_t regs[7] = {};
    CHECK(encode_time(dt(2024, 2, 29, 12, 0, 0), regs));
    CHECK_EQ(static_cast<int>(regs[3]), 0x29);
    CHECK_EQ(static_cast<int>(regs[5]), 0x02);
    CHECK_EQ(static_cast<int>(regs[6]), 0x24);
    CHECK(decode_time(regs).time == dt(2024, 2, 29, 12, 0, 0));

    // The same register pattern in a non-leap year must be rejected.
    regs[6] = to_bcd(26);
    CHECK_FALSE(decode_time(regs).ok);
}
