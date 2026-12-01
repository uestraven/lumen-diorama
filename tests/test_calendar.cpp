// SPDX-License-Identifier: MIT
// Calendar validation, leap years, month boundaries and ISO 8601 parsing.
#include "lumen/calendar.h"
#include "lumen_test.h"

using namespace lumen;

namespace {
DateTime dt(int y, int mo, int d, int h = 0, int mi = 0, int s = 0) {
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

LUMEN_TEST(calendar, leap_year_rule) {
    CHECK(is_leap_year(2024));
    CHECK(is_leap_year(2028));
    CHECK_FALSE(is_leap_year(2025));
    CHECK_FALSE(is_leap_year(2026));
    CHECK_FALSE(is_leap_year(2027));
    // Century rule: divisible by 100 is not a leap year ...
    CHECK_FALSE(is_leap_year(1900));
    CHECK_FALSE(is_leap_year(2100));
    CHECK_FALSE(is_leap_year(2200));
    // ... unless also divisible by 400.
    CHECK(is_leap_year(2000));
    CHECK(is_leap_year(2400));
    CHECK(is_leap_year(1600));
}

LUMEN_TEST(calendar, days_in_month_all_months) {
    const int expect_common[13] = {0, 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    for (int m = 1; m <= 12; ++m) {
        CHECK_EQ(days_in_month(2026, m), expect_common[m]);
    }
    CHECK_EQ(days_in_month(2024, 2), 29);
    CHECK_EQ(days_in_month(2000, 2), 29);
    CHECK_EQ(days_in_month(2100, 2), 28);
    // Out-of-range months report 0 rather than indexing off the table.
    CHECK_EQ(days_in_month(2026, 0), 0);
    CHECK_EQ(days_in_month(2026, 13), 0);
    CHECK_EQ(days_in_month(2026, -1), 0);
}

LUMEN_TEST(calendar, validation_accepts_real_dates) {
    CHECK(is_valid(dt(2026, 1, 1, 0, 0, 0)));
    CHECK(is_valid(dt(2026, 12, 31, 23, 59, 59)));
    CHECK(is_valid(dt(2024, 2, 29)));
    CHECK(is_valid(dt(2000, 2, 29)));
}

LUMEN_TEST(calendar, validation_rejects_month_boundary_violations) {
    CHECK_FALSE(is_valid(dt(2026, 2, 29)));   // 2026 is not a leap year
    CHECK_FALSE(is_valid(dt(2100, 2, 29)));   // century non-leap
    CHECK_FALSE(is_valid(dt(2026, 4, 31)));   // April has 30 days
    CHECK_FALSE(is_valid(dt(2026, 6, 31)));
    CHECK_FALSE(is_valid(dt(2026, 9, 31)));
    CHECK_FALSE(is_valid(dt(2026, 11, 31)));
    CHECK_FALSE(is_valid(dt(2026, 1, 32)));
    CHECK_FALSE(is_valid(dt(2026, 1, 0)));
    CHECK_FALSE(is_valid(dt(2026, 0, 1)));
    CHECK_FALSE(is_valid(dt(2026, 13, 1)));
}

LUMEN_TEST(calendar, validation_rejects_out_of_range_time) {
    CHECK_FALSE(is_valid(dt(2026, 1, 1, 24, 0, 0)));
    CHECK_FALSE(is_valid(dt(2026, 1, 1, -1, 0, 0)));
    CHECK_FALSE(is_valid(dt(2026, 1, 1, 0, 60, 0)));
    CHECK_FALSE(is_valid(dt(2026, 1, 1, 0, 0, 60)));  // no leap seconds in the RTC
    CHECK_FALSE(is_valid(dt(2026, 1, 1, 0, 0, -1)));
}

LUMEN_TEST(calendar, every_day_of_every_month_2000_to_2099) {
    // Exhaustive sweep over the whole range the PCF85063A can represent.
    int valid_days = 0;
    for (int y = 2000; y <= 2099; ++y) {
        for (int m = 1; m <= 12; ++m) {
            for (int d = 1; d <= 31; ++d) {
                const bool expect = d <= days_in_month(y, m);
                CHECK_EQ(is_valid(dt(y, m, d)), expect);
                if (expect) {
                    ++valid_days;
                }
            }
        }
    }
    // 100 years with 25 leap years (2000 is a leap year, 2100 is out of range).
    CHECK_EQ(valid_days, 100 * 365 + 25);
}

LUMEN_TEST(calendar, rtc_representable_range) {
    CHECK(is_rtc_representable(dt(2000, 1, 1)));
    CHECK(is_rtc_representable(dt(2099, 12, 31)));
    CHECK_FALSE(is_rtc_representable(dt(1999, 12, 31)));
    CHECK_FALSE(is_rtc_representable(dt(2100, 1, 1)));
    CHECK_FALSE(is_rtc_representable(dt(2026, 2, 30)));
}

LUMEN_TEST(calendar, day_of_week_known_dates) {
    CHECK_EQ(day_of_week(dt(1970, 1, 1)), 4);   // Thursday
    CHECK_EQ(day_of_week(dt(2000, 1, 1)), 6);   // Saturday
    CHECK_EQ(day_of_week(dt(2024, 2, 29)), 4);  // Thursday
    CHECK_EQ(day_of_week(dt(2026, 12, 1)), 2);  // Tuesday
    CHECK_EQ(day_of_week(dt(2026, 1, 1)), 4);   // Thursday
}

LUMEN_TEST(calendar, day_of_week_advances_by_one_per_day) {
    DateTime d = dt(2026, 1, 1);
    int expect = day_of_week(d);
    for (int i = 0; i < 400; ++i) {
        CHECK_EQ(day_of_week(d), expect);
        // Step one day.
        d = from_unix_seconds(to_unix_seconds(d) + 86400);
        expect = (expect + 1) % 7;
    }
}

LUMEN_TEST(calendar, unix_seconds_known_values) {
    CHECK_EQ(to_unix_seconds(dt(1970, 1, 1, 0, 0, 0)), 0LL);
    CHECK_EQ(to_unix_seconds(dt(1970, 1, 1, 0, 0, 1)), 1LL);
    CHECK_EQ(to_unix_seconds(dt(2000, 1, 1, 0, 0, 0)), 946684800LL);
    CHECK_EQ(to_unix_seconds(dt(2026, 12, 1, 0, 0, 0)), 1796083200LL);
}

LUMEN_TEST(calendar, unix_seconds_round_trip) {
    // Round-trip every date in the RTC range at a few times of day.
    const int hours[4] = {0, 5, 13, 23};
    for (int y = 2000; y <= 2099; y += 7) {
        for (int m = 1; m <= 12; ++m) {
            const int dmax = days_in_month(y, m);
            for (int d = 1; d <= dmax; d += 5) {
                for (int h : hours) {
                    const DateTime a = dt(y, m, d, h, 34, 56);
                    const DateTime b = from_unix_seconds(to_unix_seconds(a));
                    CHECK(a == b);
                }
            }
        }
    }
}

LUMEN_TEST(calendar, unix_seconds_handles_negative) {
    const DateTime a = dt(1969, 12, 31, 23, 59, 59);
    CHECK_EQ(to_unix_seconds(a), -1LL);
    CHECK(from_unix_seconds(-1) == a);
    const DateTime b = dt(1900, 3, 1, 12, 0, 0);
    CHECK(from_unix_seconds(to_unix_seconds(b)) == b);
}

LUMEN_TEST(calendar, days_from_civil_is_monotonic) {
    std::int32_t prev = days_from_civil(2000, 1, 1) - 1;
    for (int y = 2000; y <= 2010; ++y) {
        for (int m = 1; m <= 12; ++m) {
            for (int d = 1; d <= days_in_month(y, m); ++d) {
                const std::int32_t v = days_from_civil(y, m, d);
                CHECK_EQ(v, prev + 1);
                prev = v;
            }
        }
    }
}

// --- ISO 8601 parsing -----------------------------------------------------

LUMEN_TEST(iso8601, accepts_canonical_form) {
    DateTime out;
    CHECK(parse_iso8601_utc("2026-12-01T09:30:15Z", &out));
    CHECK_EQ(out.year, 2026);
    CHECK_EQ(out.month, 12);
    CHECK_EQ(out.day, 1);
    CHECK_EQ(out.hour, 9);
    CHECK_EQ(out.minute, 30);
    CHECK_EQ(out.second, 15);
}

LUMEN_TEST(iso8601, accepts_lowercase_separators) {
    DateTime out;
    CHECK(parse_iso8601_utc("2026-12-01t09:30:15z", &out));
    CHECK_EQ(out.hour, 9);
}

LUMEN_TEST(iso8601, rejects_wrong_length) {
    DateTime out;
    CHECK_FALSE(parse_iso8601_utc("", &out));
    CHECK_FALSE(parse_iso8601_utc("2026-12-01T09:30:15", &out));      // no Z
    CHECK_FALSE(parse_iso8601_utc("2026-12-01T09:30:15Z ", &out));    // trailing space
    CHECK_FALSE(parse_iso8601_utc("2026-12-01T09:30:15.5Z", &out));   // fractional
    CHECK_FALSE(parse_iso8601_utc("26-12-01T09:30:15Z", &out));       // 2-digit year
    CHECK_FALSE(parse_iso8601_utc("2026-12-01T09:30:15+00:00", &out));
}

LUMEN_TEST(iso8601, rejects_bad_separators) {
    DateTime out;
    CHECK_FALSE(parse_iso8601_utc("2026/12/01T09:30:15Z", &out));
    CHECK_FALSE(parse_iso8601_utc("2026-12-01 09:30:15Z", &out));
    CHECK_FALSE(parse_iso8601_utc("2026-12-01T09-30-15Z", &out));
    CHECK_FALSE(parse_iso8601_utc("2026-12-01T09:30:15Y", &out));
}

LUMEN_TEST(iso8601, rejects_non_digits) {
    DateTime out;
    CHECK_FALSE(parse_iso8601_utc("20x6-12-01T09:30:15Z", &out));
    CHECK_FALSE(parse_iso8601_utc("2026-1a-01T09:30:15Z", &out));
    CHECK_FALSE(parse_iso8601_utc("2026-12-01T0 :30:15Z", &out));
    CHECK_FALSE(parse_iso8601_utc("2026-12-01T09:3-:15Z", &out));
}

LUMEN_TEST(iso8601, rejects_impossible_dates) {
    DateTime out;
    CHECK_FALSE(parse_iso8601_utc("2026-02-30T00:00:00Z", &out));
    CHECK_FALSE(parse_iso8601_utc("2026-02-29T00:00:00Z", &out));
    CHECK(parse_iso8601_utc("2024-02-29T00:00:00Z", &out));
    CHECK_FALSE(parse_iso8601_utc("2026-13-01T00:00:00Z", &out));
    CHECK_FALSE(parse_iso8601_utc("2026-00-01T00:00:00Z", &out));
    CHECK_FALSE(parse_iso8601_utc("2026-01-00T00:00:00Z", &out));
    CHECK_FALSE(parse_iso8601_utc("2026-01-01T24:00:00Z", &out));
    CHECK_FALSE(parse_iso8601_utc("2026-01-01T00:60:00Z", &out));
    CHECK_FALSE(parse_iso8601_utc("2026-01-01T00:00:60Z", &out));
}

LUMEN_TEST(iso8601, rejects_null_arguments) {
    DateTime out;
    CHECK_FALSE(parse_iso8601_utc(nullptr, &out));
    CHECK_FALSE(parse_iso8601_utc("2026-12-01T09:30:15Z", nullptr));
}

LUMEN_TEST(iso8601, output_does_not_mutate_on_failure) {
    DateTime out = dt(2001, 2, 3, 4, 5, 6);
    CHECK_FALSE(parse_iso8601_utc("2026-02-30T00:00:00Z", &out));
    CHECK(out == dt(2001, 2, 3, 4, 5, 6));
}

LUMEN_TEST(iso8601, format_round_trips) {
    char buf[32];
    const DateTime a = dt(2026, 12, 1, 9, 30, 15);
    CHECK_EQ(format_iso8601_utc(a, buf, sizeof buf), 20);
    CHECK_STREQ(buf, "2026-12-01T09:30:15Z");
    DateTime b;
    CHECK(parse_iso8601_utc(buf, &b));
    CHECK(a == b);
}

LUMEN_TEST(iso8601, format_zero_pads) {
    char buf[32];
    CHECK_EQ(format_iso8601_utc(dt(2001, 2, 3, 4, 5, 6), buf, sizeof buf), 20);
    CHECK_STREQ(buf, "2001-02-03T04:05:06Z");
}

LUMEN_TEST(iso8601, format_rejects_small_buffer_and_bad_input) {
    char small[20];
    CHECK_EQ(format_iso8601_utc(dt(2026, 1, 1), small, sizeof small), 0);
    char buf[32];
    CHECK_EQ(format_iso8601_utc(dt(2026, 2, 30), buf, sizeof buf), 0);
    CHECK_EQ(format_iso8601_utc(dt(2026, 1, 1), nullptr, 32), 0);
}

LUMEN_TEST(iso8601, format_parse_round_trip_sweep) {
    char buf[32];
    for (int y = 2000; y <= 2099; y += 3) {
        for (int m = 1; m <= 12; ++m) {
            const DateTime a = dt(y, m, days_in_month(y, m), 23, 59, 59);
            CHECK_EQ(format_iso8601_utc(a, buf, sizeof buf), 20);
            DateTime b;
            CHECK(parse_iso8601_utc(buf, &b));
            CHECK(a == b);
        }
    }
}
