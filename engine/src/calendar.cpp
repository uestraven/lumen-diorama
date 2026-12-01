// SPDX-License-Identifier: MIT
#include "lumen/calendar.h"

namespace lumen {
namespace {

constexpr int kMonthLengths[13] = {0, 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};

bool read_digits(const char* p, int count, int* out) {
    int v = 0;
    for (int i = 0; i < count; ++i) {
        const char c = p[i];
        if (c < '0' || c > '9') {
            return false;
        }
        v = v * 10 + (c - '0');
    }
    *out = v;
    return true;
}

void write_digits(char* p, int count, int value) {
    for (int i = count - 1; i >= 0; --i) {
        p[i] = static_cast<char>('0' + (value % 10));
        value /= 10;
    }
}

}  // namespace

int days_in_month(int year, int month) {
    if (month < 1 || month > 12) {
        return 0;
    }
    if (month == 2 && is_leap_year(year)) {
        return 29;
    }
    return kMonthLengths[month];
}

bool is_valid(const DateTime& dt) {
    if (dt.month < 1 || dt.month > 12) {
        return false;
    }
    if (dt.hour < 0 || dt.hour > 23) {
        return false;
    }
    if (dt.minute < 0 || dt.minute > 59) {
        return false;
    }
    // Leap seconds are not representable by the PCF85063A, so 60 is rejected.
    if (dt.second < 0 || dt.second > 59) {
        return false;
    }
    const int dim = days_in_month(dt.year, dt.month);
    if (dim == 0 || dt.day < 1 || dt.day > dim) {
        return false;
    }
    return true;
}

bool is_rtc_representable(const DateTime& dt) {
    return is_valid(dt) && dt.year >= kRtcEpochYear && dt.year <= kRtcMaxYear;
}

// Howard Hinnant's days_from_civil, which is exact for the whole int32 range
// and avoids any loop over years.
std::int32_t days_from_civil(int year, int month, int day) {
    int y = year;
    y -= month <= 2 ? 1 : 0;
    const int era = (y >= 0 ? y : y - 399) / 400;
    const unsigned yoe = static_cast<unsigned>(y - era * 400);              // [0, 399]
    const unsigned mp = static_cast<unsigned>((month + 9) % 12);            // [0, 11]
    const unsigned doy = (153u * mp + 2u) / 5u + static_cast<unsigned>(day) - 1u;
    const unsigned doe = yoe * 365u + yoe / 4u - yoe / 100u + doy;          // [0, 146096]
    return static_cast<std::int32_t>(era) * 146097 + static_cast<std::int32_t>(doe) - 719468;
}

int day_of_week(const DateTime& dt) {
    // 1970-01-01 was a Thursday (4).
    const std::int32_t days = days_from_civil(dt.year, dt.month, dt.day);
    int dow = (days + 4) % 7;
    if (dow < 0) {
        dow += 7;
    }
    return dow;
}

std::int64_t to_unix_seconds(const DateTime& dt) {
    const std::int64_t days = days_from_civil(dt.year, dt.month, dt.day);
    return days * 86400 + static_cast<std::int64_t>(dt.hour) * 3600 +
           static_cast<std::int64_t>(dt.minute) * 60 + dt.second;
}

DateTime from_unix_seconds(std::int64_t seconds) {
    std::int64_t days = seconds / 86400;
    std::int64_t rem = seconds % 86400;
    if (rem < 0) {
        rem += 86400;
        --days;
    }

    // Inverse of days_from_civil.
    std::int64_t z = days + 719468;
    const std::int64_t era = (z >= 0 ? z : z - 146096) / 146097;
    const unsigned doe = static_cast<unsigned>(z - era * 146097);
    const unsigned yoe = (doe - doe / 1460u + doe / 36524u - doe / 146096u) / 365u;
    const std::int64_t y = static_cast<std::int64_t>(yoe) + era * 400;
    const unsigned doy = doe - (365u * yoe + yoe / 4u - yoe / 100u);
    const unsigned mp = (5u * doy + 2u) / 153u;
    const unsigned d = doy - (153u * mp + 2u) / 5u + 1u;
    const unsigned m = mp < 10u ? mp + 3u : mp - 9u;

    DateTime dt;
    dt.year = static_cast<int>(y + (m <= 2u ? 1 : 0));
    dt.month = static_cast<int>(m);
    dt.day = static_cast<int>(d);
    dt.hour = static_cast<int>(rem / 3600);
    dt.minute = static_cast<int>((rem % 3600) / 60);
    dt.second = static_cast<int>(rem % 60);
    return dt;
}

bool parse_iso8601_utc(const char* text, DateTime* out) {
    if (text == nullptr || out == nullptr) {
        return false;
    }
    // Require exactly the fixed-width form; anything shorter or longer is a
    // user error we want to report rather than guess at.
    int len = 0;
    while (text[len] != '\0') {
        if (++len > 20) {
            return false;
        }
    }
    if (len != 20) {
        return false;
    }
    if (text[4] != '-' || text[7] != '-') {
        return false;
    }
    if (text[10] != 'T' && text[10] != 't') {
        return false;
    }
    if (text[13] != ':' || text[16] != ':') {
        return false;
    }
    if (text[19] != 'Z' && text[19] != 'z') {
        return false;
    }

    DateTime dt;
    if (!read_digits(text + 0, 4, &dt.year)) return false;
    if (!read_digits(text + 5, 2, &dt.month)) return false;
    if (!read_digits(text + 8, 2, &dt.day)) return false;
    if (!read_digits(text + 11, 2, &dt.hour)) return false;
    if (!read_digits(text + 14, 2, &dt.minute)) return false;
    if (!read_digits(text + 17, 2, &dt.second)) return false;

    if (!is_valid(dt)) {
        return false;
    }
    *out = dt;
    return true;
}

int format_iso8601_utc(const DateTime& dt, char* buf, int buf_len) {
    if (buf == nullptr || buf_len < 21) {
        return 0;
    }
    if (dt.year < 0 || dt.year > 9999 || !is_valid(dt)) {
        return 0;
    }
    write_digits(buf + 0, 4, dt.year);
    buf[4] = '-';
    write_digits(buf + 5, 2, dt.month);
    buf[7] = '-';
    write_digits(buf + 8, 2, dt.day);
    buf[10] = 'T';
    write_digits(buf + 11, 2, dt.hour);
    buf[13] = ':';
    write_digits(buf + 14, 2, dt.minute);
    buf[16] = ':';
    write_digits(buf + 17, 2, dt.second);
    buf[19] = 'Z';
    buf[20] = '\0';
    return 20;
}

}  // namespace lumen
