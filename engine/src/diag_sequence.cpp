// SPDX-License-Identifier: MIT
#include "lumen/diag_sequence.h"

namespace lumen {
namespace {

// Phase durations are chosen so a full automatic cycle takes about 70 seconds:
// long enough for the owner to photograph each pattern, short enough that the
// 30-minute soak test covers ~25 complete cycles.
constexpr TestInfo kTests[kTestCount] = {
    {1, 5, 1500, false, "D01 solid colours"},
    {2, 3, 2500, false, "D02 gradients and colour bars"},
    {3, 3, 2500, false, "D03 pixel addressing"},
    {4, 2, 3000, false, "D04 2x integer scaling"},
    {5, 1, 8000, true, "D05 motion and tearing"},
    {6, 1, 15000, true, "D06 representative workload"},
    {7, 5, 1200, false, "D07 backlight control"},
};

}  // namespace

const TestInfo* test_info(int id) {
    if (id < kFirstTestId || id > kLastTestId) {
        return nullptr;
    }
    return &kTests[id - kFirstTestId];
}

Sequencer::Sequencer() = default;

const TestInfo& Sequencer::info() const {
    const TestInfo* t = test_info(test_id_);
    // test_id_ is always kept in range by enter_test/select, so this is only a
    // belt-and-braces fallback.
    return t != nullptr ? *t : kTests[0];
}

void Sequencer::enter_test(int id, bool* wrapped) {
    if (id > kLastTestId) {
        id = kFirstTestId;
        ++cycles_;
        if (wrapped != nullptr) {
            *wrapped = true;
        }
    }
    test_id_ = id;
    phase_ = 0;
    phase_elapsed_ms_ = 0;
}

bool Sequencer::select(int test_id) {
    if (test_info(test_id) == nullptr) {
        return false;
    }
    test_id_ = test_id;
    phase_ = 0;
    phase_elapsed_ms_ = 0;
    mode_ = SequencerMode::kHold;
    return true;
}

void Sequencer::cycle() { mode_ = SequencerMode::kCycle; }

void Sequencer::pause() { mode_ = SequencerMode::kPaused; }

TickResult Sequencer::tick(std::uint32_t dt_ms) {
    TickResult r;
    const TestInfo& t = info();

    if (t.animated) {
        // Animated tests redraw every tick regardless of mode, so that a paused
        // motion test still shows live motion. Pausing freezes the *test*
        // selection, not the animation.
        r.redraw = true;
        anim_ticks_ += dt_ms;
    }

    if (mode_ == SequencerMode::kPaused || dt_ms == 0) {
        return r;
    }

    phase_elapsed_ms_ += dt_ms;
    if (phase_elapsed_ms_ < t.phase_ms) {
        return r;
    }

    // Carry the remainder forward rather than resetting to zero, so slow ticks
    // do not stretch the schedule.
    phase_elapsed_ms_ -= t.phase_ms;

    if (phase_ + 1 < t.phase_count) {
        ++phase_;
        r.phase_changed = true;
        r.redraw = true;
        return r;
    }

    // Finished the last phase of this test.
    if (mode_ == SequencerMode::kHold) {
        phase_ = 0;
        r.phase_changed = true;
        r.redraw = true;
        return r;
    }

    bool wrapped = false;
    enter_test(test_id_ + 1, &wrapped);
    r.wrapped = wrapped;
    r.test_changed = true;
    r.phase_changed = true;
    r.redraw = true;
    return r;
}

}  // namespace lumen
