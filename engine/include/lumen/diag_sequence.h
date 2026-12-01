// SPDX-License-Identifier: MIT
// Project LUMEN - the diagnostic test sequencer.
//
// Separated from the drawing code so the state transitions can be driven with
// synthetic time steps in host tests. The sequencer owns *which* test and phase
// should be on screen; firmware/diagnostics decides what that looks like.
#ifndef LUMEN_DIAG_SEQUENCE_H
#define LUMEN_DIAG_SEQUENCE_H

#include <cstdint>

namespace lumen {

enum class TestId : int {
    kD01SolidColors = 1,
    kD02Gradients = 2,
    kD03PixelAccuracy = 3,
    kD04IntegerScaling = 4,
    kD05Motion = 5,
    kD06Workload = 6,
    kD07Backlight = 7,
};

constexpr int kFirstTestId = 1;
constexpr int kLastTestId = 7;
constexpr int kTestCount = kLastTestId - kFirstTestId + 1;

struct TestInfo {
    int id;
    int phase_count;
    std::uint32_t phase_ms;  // how long each phase is displayed when cycling
    bool animated;           // true if the phase must be redrawn every frame
    const char* name;
};

// Table lookup. Returns nullptr for an unknown id.
const TestInfo* test_info(int id);

enum class SequencerMode {
    kCycle,  // advance automatically through every test and phase
    kHold,   // stay on the selected test, still cycling its phases
    kPaused, // freeze on the current test and phase
};

// What the caller must do after a tick().
struct TickResult {
    bool redraw = false;       // the framebuffer content must be regenerated
    bool test_changed = false;  // current test id changed during this tick
    bool phase_changed = false; // current phase changed during this tick
    bool wrapped = false;       // a full cycle through all tests completed
};

class Sequencer {
  public:
    Sequencer();

    // Advance by `dt_ms`. Calling with dt_ms == 0 is valid and only reports a
    // redraw if the current test is animated.
    TickResult tick(std::uint32_t dt_ms);

    // Jump straight to a test. Returns false (and changes nothing) for an
    // unknown id. Sets the mode to kHold so the selected test stays on screen.
    bool select(int test_id);

    // Resume automatic cycling from the current position.
    void cycle();
    void pause();

    int test_id() const { return test_id_; }
    int phase() const { return phase_; }
    SequencerMode mode() const { return mode_; }
    std::uint32_t phase_elapsed_ms() const { return phase_elapsed_ms_; }

    // Monotonic counter of animation ticks, used to drive sprite motion so that
    // animation is a pure function of the sequencer state.
    std::uint32_t anim_ticks() const { return anim_ticks_; }

    // Total completed cycles through the whole test list.
    std::uint32_t cycles_completed() const { return cycles_; }

    const TestInfo& info() const;

  private:
    void enter_test(int id, bool* wrapped);

    int test_id_ = kFirstTestId;
    int phase_ = 0;
    SequencerMode mode_ = SequencerMode::kCycle;
    std::uint32_t phase_elapsed_ms_ = 0;
    std::uint32_t anim_ticks_ = 0;
    std::uint32_t cycles_ = 0;
};

}  // namespace lumen

#endif  // LUMEN_DIAG_SEQUENCE_H
