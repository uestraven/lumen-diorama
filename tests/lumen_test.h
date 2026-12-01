// SPDX-License-Identifier: MIT
// Project LUMEN - minimal host test harness.
//
// Deliberately dependency-free. Pulling in GoogleTest or Catch2 would mean
// either vendoring tens of thousands of lines into third_party/ or fetching at
// configure time, and the brief requires a reproducible build without network
// access at build time. 150 lines of header covers everything these tests need.
//
// Usage:
//     LUMEN_TEST(group, name) { CHECK_EQ(2 + 2, 4); }
//     int main() { return lumen_test::run_all(); }
#ifndef LUMEN_TEST_H
#define LUMEN_TEST_H

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

namespace lumen_test {

struct Failure {
    const char* file;
    int line;
    std::string message;
};

struct TestCase {
    const char* group;
    const char* name;
    void (*fn)();
};

inline std::vector<TestCase>& registry() {
    static std::vector<TestCase> r;
    return r;
}

inline std::vector<Failure>& current_failures() {
    static std::vector<Failure> f;
    return f;
}

inline int& assertion_count() {
    static int n = 0;
    return n;
}

struct Registrar {
    Registrar(const char* group, const char* name, void (*fn)()) {
        registry().push_back(TestCase{group, name, fn});
    }
};

inline void record(const char* file, int line, std::string message) {
    current_failures().push_back(Failure{file, line, std::move(message)});
}

// Stringify helpers. Only the types the tests actually compare are supported,
// which keeps this free of <sstream>.
inline std::string to_str(bool v) { return v ? "true" : "false"; }
inline std::string to_str(char v) {
    char buf[8];
    std::snprintf(buf, sizeof buf, "'%c'", v);
    return buf;
}
inline std::string to_str(long long v) {
    char buf[32];
    std::snprintf(buf, sizeof buf, "%lld", v);
    return buf;
}
inline std::string to_str(unsigned long long v) {
    char buf[32];
    std::snprintf(buf, sizeof buf, "%llu", v);
    return buf;
}
inline std::string to_str(int v) { return to_str(static_cast<long long>(v)); }
inline std::string to_str(long v) { return to_str(static_cast<long long>(v)); }
inline std::string to_str(unsigned int v) { return to_str(static_cast<unsigned long long>(v)); }
inline std::string to_str(unsigned long v) { return to_str(static_cast<unsigned long long>(v)); }
inline std::string to_str(short v) { return to_str(static_cast<long long>(v)); }
inline std::string to_str(unsigned short v) {
    return to_str(static_cast<unsigned long long>(v));
}
inline std::string to_str(signed char v) { return to_str(static_cast<long long>(v)); }
inline std::string to_str(unsigned char v) {
    return to_str(static_cast<unsigned long long>(v));
}
inline std::string to_str(double v) {
    char buf[40];
    std::snprintf(buf, sizeof buf, "%g", v);
    return buf;
}
inline std::string to_str(const char* v) { return v ? std::string("\"") + v + "\"" : "(null)"; }
inline std::string to_str(const std::string& v) { return "\"" + v + "\""; }
inline std::string to_str(std::nullptr_t) { return "nullptr"; }

template <typename T>
std::string to_str(T* v) {
    char buf[32];
    std::snprintf(buf, sizeof buf, "%p", static_cast<const void*>(v));
    return buf;
}

int run_all();

}  // namespace lumen_test

#define LUMEN_TEST(group_, name_)                                                          \
    static void lumen_test_fn_##group_##_##name_();                                        \
    static ::lumen_test::Registrar lumen_test_reg_##group_##_##name_(                      \
        #group_, #name_, &lumen_test_fn_##group_##_##name_);                                \
    static void lumen_test_fn_##group_##_##name_()

#define CHECK(expr)                                                                        \
    do {                                                                                   \
        ++::lumen_test::assertion_count();                                                 \
        if (!(expr)) {                                                                     \
            ::lumen_test::record(__FILE__, __LINE__, "CHECK(" #expr ") is false");          \
        }                                                                                  \
    } while (0)

#define CHECK_FALSE(expr)                                                                  \
    do {                                                                                   \
        ++::lumen_test::assertion_count();                                                 \
        if ((expr)) {                                                                      \
            ::lumen_test::record(__FILE__, __LINE__, "CHECK_FALSE(" #expr ") is true");     \
        }                                                                                  \
    } while (0)

#define LUMEN_CMP(a, b, op, label)                                                         \
    do {                                                                                   \
        ++::lumen_test::assertion_count();                                                 \
        const auto lumen_a_ = (a);                                                         \
        const auto lumen_b_ = (b);                                                         \
        if (!(lumen_a_ op lumen_b_)) {                                                     \
            ::lumen_test::record(__FILE__, __LINE__,                                       \
                                 std::string(label "(" #a ", " #b ") failed: ") +           \
                                     ::lumen_test::to_str(lumen_a_) + " vs " +              \
                                     ::lumen_test::to_str(lumen_b_));                       \
        }                                                                                  \
    } while (0)

#define CHECK_EQ(a, b) LUMEN_CMP(a, b, ==, "CHECK_EQ")
#define CHECK_NE(a, b) LUMEN_CMP(a, b, !=, "CHECK_NE")
#define CHECK_LT(a, b) LUMEN_CMP(a, b, <, "CHECK_LT")
#define CHECK_LE(a, b) LUMEN_CMP(a, b, <=, "CHECK_LE")
#define CHECK_GT(a, b) LUMEN_CMP(a, b, >, "CHECK_GT")
#define CHECK_GE(a, b) LUMEN_CMP(a, b, >=, "CHECK_GE")

#define CHECK_STREQ(a, b)                                                                  \
    do {                                                                                   \
        ++::lumen_test::assertion_count();                                                 \
        const char* lumen_sa_ = (a);                                                       \
        const char* lumen_sb_ = (b);                                                       \
        const bool lumen_ok_ = (lumen_sa_ != nullptr && lumen_sb_ != nullptr &&             \
                                std::strcmp(lumen_sa_, lumen_sb_) == 0);                    \
        if (!lumen_ok_) {                                                                  \
            ::lumen_test::record(__FILE__, __LINE__,                                       \
                                 std::string("CHECK_STREQ(" #a ", " #b ") failed: ") +      \
                                     ::lumen_test::to_str(lumen_sa_) + " vs " +              \
                                     ::lumen_test::to_str(lumen_sb_));                       \
        }                                                                                  \
    } while (0)

#endif  // LUMEN_TEST_H
