// SPDX-License-Identifier: MIT
// Serial command parsing, including malformed and oversized input.
#include <cstring>
#include <string>

#include "lumen/command.h"
#include "lumen_test.h"

using namespace lumen;

namespace {

// Feed a whole string plus a newline and return the final status.
LineStatus feed(LineReader& r, const std::string& text, char terminator = '\n') {
    for (char c : text) {
        r.push(c);
    }
    return r.push(terminator);
}

}  // namespace

LUMEN_TEST(line_reader, simple_line) {
    LineReader r;
    CHECK(feed(r, "help") == LineStatus::kReady);
    CHECK_STREQ(r.line(), "help");
    CHECK_EQ(r.length(), 4);
}

LUMEN_TEST(line_reader, empty_line_reported_separately) {
    LineReader r;
    CHECK(r.push('\n') == LineStatus::kEmpty);
    CHECK_EQ(r.length(), 0);
}

LUMEN_TEST(line_reader, accepts_cr_and_crlf) {
    LineReader r;
    CHECK(feed(r, "info", '\r') == LineStatus::kReady);
    CHECK_STREQ(r.line(), "info");
    // The LF of a CRLF pair must not produce a second, empty line.
    CHECK(r.push('\n') == LineStatus::kIncomplete);
    r.reset();
    CHECK(feed(r, "status", '\r') == LineStatus::kReady);
    CHECK(r.push('\n') == LineStatus::kIncomplete);
}

LUMEN_TEST(line_reader, lone_lf_after_text_is_a_terminator) {
    LineReader r;
    CHECK(r.push('a') == LineStatus::kIncomplete);
    CHECK(r.push('\n') == LineStatus::kReady);
    CHECK_STREQ(r.line(), "a");
}

LUMEN_TEST(line_reader, backspace_edits) {
    LineReader r;
    for (char c : std::string("helq")) {
        r.push(c);
    }
    r.push('\b');
    r.push('p');
    CHECK(r.push('\n') == LineStatus::kReady);
    CHECK_STREQ(r.line(), "help");
}

LUMEN_TEST(line_reader, delete_also_edits_and_cannot_underflow) {
    LineReader r;
    for (int i = 0; i < 10; ++i) {
        r.push(0x7F);
    }
    CHECK_EQ(r.length(), 0);
    r.push('x');
    r.push(0x7F);
    r.push(0x7F);
    CHECK_EQ(r.length(), 0);
    CHECK(r.push('\n') == LineStatus::kEmpty);
}

LUMEN_TEST(line_reader, control_characters_are_dropped) {
    LineReader r;
    r.push('a');
    r.push(0x1B);  // ESC
    r.push('[');
    r.push('A');  // a cursor-up escape sequence
    r.push('b');
    CHECK(r.push('\n') == LineStatus::kReady);
    // The printable parts of the escape sequence still arrive as characters;
    // what matters is that the non-printable ESC does not.
    CHECK_STREQ(r.line(), "a[Ab");
}

LUMEN_TEST(line_reader, high_bytes_are_dropped) {
    LineReader r;
    r.push('a');
    r.push(static_cast<char>(0x80));
    r.push(static_cast<char>(0xFF));
    r.push('b');
    CHECK(r.push('\n') == LineStatus::kReady);
    CHECK_STREQ(r.line(), "ab");
}

LUMEN_TEST(line_reader, exactly_at_capacity_is_accepted) {
    LineReader r;
    const std::string s(kMaxCommandLine, 'x');
    CHECK(feed(r, s) == LineStatus::kReady);
    CHECK_EQ(r.length(), kMaxCommandLine);
}

LUMEN_TEST(line_reader, overflow_discards_the_line) {
    LineReader r;
    const std::string s(kMaxCommandLine + 1, 'x');
    CHECK(feed(r, s) == LineStatus::kOverflow);
    // The line is discarded rather than truncated: a truncated command could
    // silently mean something else.
    CHECK_EQ(r.length(), 0);
    // The reader must be usable again straight away.
    CHECK(feed(r, "help") == LineStatus::kReady);
    CHECK_STREQ(r.line(), "help");
}

LUMEN_TEST(line_reader, very_long_input_never_overflows_the_buffer) {
    // Under AddressSanitizer this is the real test: 100 000 characters into a
    // 96-byte buffer must not write out of bounds.
    LineReader r;
    for (int i = 0; i < 100000; ++i) {
        r.push(static_cast<char>('a' + (i % 26)));
    }
    CHECK(r.push('\n') == LineStatus::kOverflow);
    CHECK_EQ(r.length(), 0);
}

LUMEN_TEST(line_reader, reset_clears_state) {
    LineReader r;
    r.push('a');
    r.push('b');
    r.reset();
    CHECK_EQ(r.length(), 0);
    CHECK_STREQ(r.line(), "");
}

// --- Tokenizing -----------------------------------------------------------

LUMEN_TEST(tokenize, splits_on_spaces) {
    char buf[] = "rtc set 2026-12-01T09:30:15Z";
    const Tokens t = tokenize(buf);
    CHECK_EQ(t.argc, 3);
    CHECK_STREQ(t.arg(0), "rtc");
    CHECK_STREQ(t.arg(1), "set");
    CHECK_STREQ(t.arg(2), "2026-12-01T09:30:15Z");
    CHECK_FALSE(t.too_many);
}

LUMEN_TEST(tokenize, collapses_runs_and_trims) {
    char buf[] = "   display    cycle \t ";
    const Tokens t = tokenize(buf);
    CHECK_EQ(t.argc, 2);
    CHECK_STREQ(t.arg(0), "display");
    CHECK_STREQ(t.arg(1), "cycle");
}

LUMEN_TEST(tokenize, tabs_are_separators) {
    char buf[] = "a\tb\tc";
    const Tokens t = tokenize(buf);
    CHECK_EQ(t.argc, 3);
    CHECK_STREQ(t.arg(2), "c");
}

LUMEN_TEST(tokenize, empty_and_whitespace_only) {
    char empty[] = "";
    CHECK_EQ(tokenize(empty).argc, 0);
    char spaces[] = "    \t  ";
    CHECK_EQ(tokenize(spaces).argc, 0);
    CHECK_EQ(tokenize(nullptr).argc, 0);
}

LUMEN_TEST(tokenize, too_many_tokens_is_flagged_not_overflowed) {
    char buf[] = "a b c d e f g h i j k l";
    const Tokens t = tokenize(buf);
    CHECK_EQ(t.argc, kMaxTokens);
    CHECK(t.too_many);
    // Reading beyond argc returns null rather than garbage.
    CHECK(t.arg(kMaxTokens) == nullptr);
    CHECK(t.arg(-1) == nullptr);
}

LUMEN_TEST(tokenize, single_token) {
    char buf[] = "uptime";
    const Tokens t = tokenize(buf);
    CHECK_EQ(t.argc, 1);
    CHECK_STREQ(t.arg(0), "uptime");
}

// --- Keyword comparison ---------------------------------------------------

LUMEN_TEST(iequals, case_insensitive) {
    CHECK(iequals("help", "help"));
    CHECK(iequals("HELP", "help"));
    CHECK(iequals("Help", "hELP"));
    CHECK_FALSE(iequals("help", "helps"));
    CHECK_FALSE(iequals("helps", "help"));
    CHECK_FALSE(iequals("help", ""));
    CHECK(iequals("", ""));
    CHECK_FALSE(iequals(nullptr, "help"));
    CHECK_FALSE(iequals("help", nullptr));
}

// --- Numeric and test-id parsing -----------------------------------------

LUMEN_TEST(parse_uint, accepts_plain_decimals) {
    int v = -1;
    CHECK(parse_uint("0", 100, &v));
    CHECK_EQ(v, 0);
    CHECK(parse_uint("42", 100, &v));
    CHECK_EQ(v, 42);
    CHECK(parse_uint("100", 100, &v));
    CHECK_EQ(v, 100);
    CHECK(parse_uint("007", 100, &v));
    CHECK_EQ(v, 7);
}

LUMEN_TEST(parse_uint, rejects_malformed_and_out_of_range) {
    int v = -1;
    CHECK_FALSE(parse_uint("", 100, &v));
    CHECK_FALSE(parse_uint("abc", 100, &v));
    CHECK_FALSE(parse_uint("12a", 100, &v));
    CHECK_FALSE(parse_uint("a12", 100, &v));
    CHECK_FALSE(parse_uint("-5", 100, &v));
    CHECK_FALSE(parse_uint("+5", 100, &v));
    CHECK_FALSE(parse_uint(" 5", 100, &v));
    CHECK_FALSE(parse_uint("101", 100, &v));
    CHECK_FALSE(parse_uint("99999999999", 100, &v));
    CHECK_FALSE(parse_uint(nullptr, 100, &v));
    CHECK_FALSE(parse_uint("5", 100, nullptr));
    CHECK_EQ(v, -1);  // untouched on every failure
}

LUMEN_TEST(parse_test_id, accepts_two_digit_form) {
    CHECK_EQ(parse_test_id("D01"), 1);
    CHECK_EQ(parse_test_id("d07"), 7);
    CHECK_EQ(parse_test_id("D99"), 99);
    CHECK_EQ(parse_test_id("D00"), 0);
}

LUMEN_TEST(parse_test_id, rejects_other_forms) {
    CHECK_EQ(parse_test_id("D1"), -1);
    CHECK_EQ(parse_test_id("D001"), -1);
    CHECK_EQ(parse_test_id("01"), -1);
    CHECK_EQ(parse_test_id("E01"), -1);
    CHECK_EQ(parse_test_id("DAB"), -1);
    CHECK_EQ(parse_test_id("D0"), -1);
    CHECK_EQ(parse_test_id(""), -1);
    CHECK_EQ(parse_test_id("D01 "), -1);
    CHECK_EQ(parse_test_id(nullptr), -1);
}
