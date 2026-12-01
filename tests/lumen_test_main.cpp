// SPDX-License-Identifier: MIT
#include "lumen_test.h"

#include <algorithm>

namespace lumen_test {

int run_all() {
    auto& tests = registry();
    // Stable, name-ordered execution so a failure is reproducible regardless of
    // static-initialisation order across translation units.
    std::stable_sort(tests.begin(), tests.end(), [](const TestCase& a, const TestCase& b) {
        const int g = std::strcmp(a.group, b.group);
        return g != 0 ? g < 0 : std::strcmp(a.name, b.name) < 0;
    });

    int passed = 0;
    int failed = 0;
    const char* last_group = nullptr;

    for (const TestCase& t : tests) {
        if (last_group == nullptr || std::strcmp(last_group, t.group) != 0) {
            std::printf("\n[%s]\n", t.group);
            last_group = t.group;
        }
        current_failures().clear();
        t.fn();
        if (current_failures().empty()) {
            ++passed;
            std::printf("  PASS  %s\n", t.name);
        } else {
            ++failed;
            std::printf("  FAIL  %s\n", t.name);
            for (const Failure& f : current_failures()) {
                std::printf("          %s:%d: %s\n", f.file, f.line, f.message.c_str());
            }
        }
    }

    std::printf("\n====================================================\n");
    std::printf("tests: %d   passed: %d   failed: %d   assertions: %d\n",
                static_cast<int>(tests.size()), passed, failed, assertion_count());
    std::printf("====================================================\n");
    return failed == 0 ? 0 : 1;
}

}  // namespace lumen_test

int main() { return lumen_test::run_all(); }
