// SPDX-License-Identifier: MIT
#include "lumen/anim_phase.h"

namespace lumen {

int phase_at(const AnimPhase& a, std::uint64_t elapsed_ms) {
    if (!a.valid()) {
        return 0;
    }
    const int steps = a.logical_steps();
    if (steps <= 0) {
        return 0;
    }
    const std::uint64_t cycle = a.loop_ms();
    if (cycle == 0) {
        return 0;
    }
    // Derived, never accumulated - see the header for why. The offset is added
    // BEFORE the modulo, so it shifts the cycle without introducing any state
    // that could drift.
    const std::uint64_t into =
        (elapsed_ms + static_cast<std::uint64_t>(a.offset_ms)) % cycle;
    const std::uint64_t gust = a.gust_ms();
    if (into >= gust) {
        // Inside the resting hold: the last logical phase stays displayed. The
        // hold is a remainder of the cycle and need not be a whole number of
        // phases - the canopy's 3,100 ms hold at a 220 ms phase is 14.09 of
        // them, and rounding it would change an approved timing.
        return steps - 1;
    }
    return static_cast<int>(into / static_cast<std::uint64_t>(a.period_ms));
}

int frame_at(const AnimPhase& a, std::uint64_t elapsed_ms) {
    return a.frame_of(phase_at(a, elapsed_ms));
}

std::uint32_t phase_remaining_ms(const AnimPhase& a, std::uint64_t elapsed_ms) {
    if (!a.valid()) {
        return 0;
    }
    const std::uint64_t cycle = a.loop_ms();
    if (cycle == 0) {
        return 0;
    }
    const std::uint64_t into =
        (elapsed_ms + static_cast<std::uint64_t>(a.offset_ms)) % cycle;
    const std::uint64_t gust = a.gust_ms();
    if (into >= gust) {
        // The cycle's last phase is held to its end, so the next logical
        // transition is the wrap.
        return static_cast<std::uint32_t>(cycle - into);
    }
    const std::uint64_t within = into % static_cast<std::uint64_t>(a.period_ms);
    const std::uint32_t to_next = a.period_ms - static_cast<std::uint32_t>(within);
    if (a.rest_hold_ms != 0 &&
        into + static_cast<std::uint64_t>(to_next) >= gust) {
        // The step we are in is the last one, and it runs on into the hold.
        return static_cast<std::uint32_t>(cycle - into);
    }
    return to_next;
}

}  // namespace lumen
