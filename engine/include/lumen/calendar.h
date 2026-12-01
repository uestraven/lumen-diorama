// SPDX-License-Identifier: MIT
// Project LUMEN - calendar arithmetic and UTC timestamp parsing.
//
// LUMEN keeps time in UTC internally. Local time and daylight saving are a
// presentation concern handled above this layer, deliberately kept out of the
// hardware RTC driver so that the RTC always holds UTC and never has to be
// rewritten when a timezone rule changes.
#ifndef LUMEN_CALENDAR_H
#define LUMEN_CALENDAR_H

#include <cstdint>

namespace lumen {

// The PCF85063A stores a two-digit year. We map it onto 2000..2099, which is
// the convention used throughout LUMEN.
constexpr int kRtcEpochYear = 2000;
constexpr int kRtcMaxYear = 2099;

struct DateTime {
    int year = kRtcEpochYear;  // full year, e.g. 2026
    int month = 1;             // 1..12
    int day = 1;               // 1..31
    int hour = 0;              // 0..23
    int minute = 0;            // 0..59
    int second = 0;            // 0..59

    constexpr bool operator==(const DateTime& o) const {
        return year == o.year && month == o.month && day == o.day && hour == o.hour &&
               minute == o.minute && second == o.second;
    }
    constexpr bool operator!=(const DateTime& o) const { return !(*this == o); }
};

// Proleptic Gregorian leap year rule.
constexpr bool is_leap_year(int year) {
    return (year % 4 == 0) && ((year % 100 != 0) || (year % 400 == 0));
}

// Days in `month` (1..12) of `year`. Returns 0 for an out-of-range month.
int days_in_month(int year, int month);

// True when every field is in range AND the day exists in that month/year.
// This is what catches 2026-02-29 and 2026-04-31.
bool is_valid(const DateTime& dt);

// True when the date is additionally representable by the PCF85063A, i.e. the
// year is within 2000..2099.
bool is_rtc_representable(const DateTime& dt);

// Day of week, 0 = Sunday .. 6 = Saturday. Undefined for invalid dates.
int day_of_week(const DateTime& dt);

// Days since 1970-01-01. Negative for earlier dates. Used for ordering and for
// computing elapsed days without needing a 64-bit time_t.
std::int32_t days_from_civil(int year, int month, int day);

// Seconds since the Unix epoch. Undefined for invalid dates.
std::int64_t to_unix_seconds(const DateTime& dt);

// Inverse of to_unix_seconds.
DateTime from_unix_seconds(std::int64_t seconds);

// Parse the strict subset of ISO 8601 that the `rtc set` command accepts:
//
//     YYYY-MM-DDTHH:MM:SSZ
//
// Exactly 20 characters, fixed field widths, literal 'T' and trailing 'Z'. The
// trailing 'Z' is required so that a caller cannot accidentally set local time;
// lower-case 't'/'z' are accepted as a convenience. Returns false on any
// deviation, including a well-formed but non-existent date such as 2026-02-30.
bool parse_iso8601_utc(const char* text, DateTime* out);

// Format as YYYY-MM-DDTHH:MM:SSZ. `buf_len` must be at least 21 to include the
// NUL terminator. Returns the number of characters written, excluding the NUL,
// or 0 if the buffer is too small or the value is out of range.
int format_iso8601_utc(const DateTime& dt, char* buf, int buf_len);

}  // namespace lumen

#endif  // LUMEN_CALENDAR_H
