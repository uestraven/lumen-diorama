// SPDX-License-Identifier: MIT
#include "lumen/anim_phase.h"

namespace lumen {

int phase_at(const AnimPhase& a, std::uint64_t elapsed_ms) {
    if (!a.valid()) {
        return 0;
    }
    // Derived, never accumulated - see the header for why. The modulo is taken
    // after the division so the result is the phase index rather than a
    // position within the loop.
    const std::uint64_t ticks = elapsed_ms / static_cast<std::uint64_t>(a.period_ms);
    return static_cast<int>(ticks % static_cast<std::uint64_t>(a.frames));
}

std::uint32_t phase_remaining_ms(const AnimPhase& a, std::uint64_t elapsed_ms) {
    if (!a.valid()) {
        return 0;
    }
    const std::uint64_t into = elapsed_ms % static_cast<std::uint64_t>(a.period_ms);
    return a.period_ms - static_cast<std::uint32_t>(into);
}

}  // namespace lumen
