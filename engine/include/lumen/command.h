// SPDX-License-Identifier: MIT
// Project LUMEN - bounded USB-serial command line parsing.
//
// The constraint that shapes this file is "avoid unbounded input buffers": the
// line buffer is a fixed-size array, overlong input is dropped with an explicit
// error rather than truncated silently (truncation could turn a mistyped
// command into a different valid command), and the token array is fixed too.
#ifndef LUMEN_COMMAND_H
#define LUMEN_COMMAND_H

#include <cstddef>

namespace lumen {

// Longest accepted command line, excluding the terminator. `rtc set
// 2026-01-02T03:04:05Z` is 33 characters, so 95 leaves generous room without
// making the buffer a meaningful fraction of our SRAM budget.
constexpr int kMaxCommandLine = 95;
constexpr int kMaxTokens = 8;

enum class LineStatus {
    kIncomplete,  // no terminator seen yet; keep feeding characters
    kReady,       // a complete line is available via line()
    kEmpty,       // terminator seen but the line held nothing
    kOverflow,    // input exceeded kMaxCommandLine; the line was discarded
};

// Accumulates characters into a line. Accepts both CR and LF as terminators and
// collapses a CRLF pair, so it behaves the same under screen(1), minicom and
// the Arduino serial monitor.
class LineReader {
  public:
    LineStatus push(char c);
    void reset();

    const char* line() const { return buf_; }
    int length() const { return len_; }

  private:
    char buf_[kMaxCommandLine + 1] = {};
    int len_ = 0;
    bool overflowed_ = false;
    bool last_was_cr_ = false;
};

// A parsed command line: pointers into a caller-owned, mutable copy of the
// line, which this splits in place.
struct Tokens {
    const char* argv[kMaxTokens] = {};
    int argc = 0;
    bool too_many = false;  // more than kMaxTokens whitespace-separated words

    const char* arg(int i) const {
        // The explicit kMaxTokens bound is redundant given argc's invariant, but
        // it is what lets the compiler prove the subscript is in range.
        if (i < 0 || i >= argc || i >= kMaxTokens) {
            return nullptr;
        }
        return argv[i];
    }
};

// Split `mutable_line` on spaces and tabs, writing NULs over the separators.
// Leading and trailing whitespace is ignored and runs of whitespace collapse.
// `mutable_line` must remain alive and unmodified while the result is used.
Tokens tokenize(char* mutable_line);

// Case-insensitive comparison for command keywords, so `HELP` works as well as
// `help`. Returns true when equal.
bool iequals(const char* a, const char* b);

// Parse a non-negative decimal integer. Returns false on empty input, any
// non-digit, or a value above `max`. Deliberately rejects leading '+'/'-' and
// does not skip whitespace: callers have already tokenized.
bool parse_uint(const char* text, int max, int* out);

// Parse a display-test identifier of the form D01..D99 (case-insensitive).
// Returns the numeric part, or -1 if the text is not a valid identifier.
int parse_test_id(const char* text);

}  // namespace lumen

#endif  // LUMEN_COMMAND_H
