// SPDX-License-Identifier: MIT
#include "lumen/command.h"

namespace lumen {
namespace {

constexpr bool is_space(char c) { return c == ' ' || c == '\t'; }

constexpr char lower(char c) {
    return (c >= 'A' && c <= 'Z') ? static_cast<char>(c - 'A' + 'a') : c;
}

}  // namespace

void LineReader::reset() {
    len_ = 0;
    buf_[0] = '\0';
    overflowed_ = false;
    last_was_cr_ = false;
}

LineStatus LineReader::push(char c) {
    // Swallow the LF of a CRLF pair so a terminal that sends both does not
    // produce a spurious empty line between commands.
    if (c == '\n' && last_was_cr_) {
        last_was_cr_ = false;
        return LineStatus::kIncomplete;
    }
    last_was_cr_ = (c == '\r');

    if (c == '\r' || c == '\n') {
        const bool was_overflow = overflowed_;
        const int n = len_;
        buf_[len_ < kMaxCommandLine ? len_ : kMaxCommandLine] = '\0';
        if (was_overflow) {
            // Discard the whole line: a truncated command could silently mean
            // something different from what the operator typed.
            len_ = 0;
            buf_[0] = '\0';
            overflowed_ = false;
            return LineStatus::kOverflow;
        }
        if (n == 0) {
            return LineStatus::kEmpty;
        }
        return LineStatus::kReady;
    }

    // Backspace / delete, so typos are correctable over a raw serial link.
    if (c == '\b' || c == 0x7F) {
        if (len_ > 0 && !overflowed_) {
            --len_;
            buf_[len_] = '\0';
        }
        return LineStatus::kIncomplete;
    }

    // Drop other control characters rather than storing them, so that terminal
    // escape sequences cannot be mistaken for command text.
    if (static_cast<unsigned char>(c) < 0x20 || static_cast<unsigned char>(c) > 0x7E) {
        return LineStatus::kIncomplete;
    }

    if (len_ >= kMaxCommandLine) {
        overflowed_ = true;
        return LineStatus::kIncomplete;
    }
    buf_[len_++] = c;
    buf_[len_] = '\0';
    return LineStatus::kIncomplete;
}

Tokens tokenize(char* mutable_line) {
    Tokens t;
    if (mutable_line == nullptr) {
        return t;
    }
    char* p = mutable_line;
    while (*p != '\0') {
        while (*p != '\0' && is_space(*p)) {
            ++p;
        }
        if (*p == '\0') {
            break;
        }
        char* start = p;
        while (*p != '\0' && !is_space(*p)) {
            ++p;
        }
        const bool at_end = (*p == '\0');
        if (!at_end) {
            *p = '\0';
            ++p;
        }
        if (t.argc < kMaxTokens) {
            t.argv[t.argc++] = start;
        } else {
            t.too_many = true;
            break;
        }
    }
    return t;
}

bool iequals(const char* a, const char* b) {
    if (a == nullptr || b == nullptr) {
        return false;
    }
    while (*a != '\0' && *b != '\0') {
        if (lower(*a) != lower(*b)) {
            return false;
        }
        ++a;
        ++b;
    }
    return *a == *b;
}

bool parse_uint(const char* text, int max, int* out) {
    if (text == nullptr || out == nullptr || *text == '\0' || max < 0) {
        return false;
    }
    int v = 0;
    for (const char* p = text; *p != '\0'; ++p) {
        if (*p < '0' || *p > '9') {
            return false;
        }
        v = v * 10 + (*p - '0');
        if (v > max) {
            return false;
        }
    }
    *out = v;
    return true;
}

int parse_test_id(const char* text) {
    if (text == nullptr) {
        return -1;
    }
    if (lower(text[0]) != 'd') {
        return -1;
    }
    // Exactly two digits, so "D1" and "D001" are rejected and the operator gets
    // an error instead of an unexpected test.
    if (text[1] < '0' || text[1] > '9' || text[2] < '0' || text[2] > '9' || text[3] != '\0') {
        return -1;
    }
    return (text[1] - '0') * 10 + (text[2] - '0');
}

}  // namespace lumen
