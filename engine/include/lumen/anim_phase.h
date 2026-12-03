// SPDX-License-Identifier: MIT
// Project LUMEN - elapsed-time animation phase, without cumulative drift.
//
// THE PROBLEM THIS SOLVES
//
// An animation whose phase advances by counting render updates runs at the
// render rate, not at its own rate. At 30 FPS a 150 ms phase is 4.5 updates,
// so "advance every 5 updates" gives 166.7 ms and "every 4" gives 133.3 ms -
// and whichever is chosen, the wheel's 2,400 ms loop becomes 2,667 ms or
// 2,133 ms. Worse, the error accumulates: over a minute the two disagree by
// several seconds, and the approved 3.125 RPM is not what the owner sees.
//
// Accumulating a remainder fixes the average and not the drift. `acc += dt;
// while (acc >= period) { acc -= period; ++phase; }` is correct in exact
// arithmetic, but every dt carries the rounding error of however the caller
// measured it, and those errors are systematic rather than random - a timer
// read that is consistently 40 us late biases every interval the same way.
//
// So the phase is DERIVED from absolute elapsed time instead of accumulated:
//
//     phase = (elapsed_ms / period_ms) % frames
//
// There is no state to drift. The phase at any instant is a pure function of
// the clock, so an update that arrives late shows the frame it should show, a
// skipped update skips a frame rather than delaying every later one, and the
// loop period is exact for as long as the clock is.
//
// The cost is that a long enough elapsed time overflows the division. At
// 150 ms per phase a 32-bit millisecond count reaches its limit after about 49
// days; `phase_at()` takes 64-bit milliseconds so the question does not arise,
// and the firmware already uses time_us_64() for everything cumulative because
// time_us_32() wraps every 71.6 minutes.
#ifndef LUMEN_ANIM_PHASE_H
#define LUMEN_ANIM_PHASE_H

#include <cstdint>

namespace lumen {

// An animated element's timing. `period_ms` is how long one phase is shown,
// `frames` how many phases the loop has.
struct AnimPhase {
    std::uint32_t period_ms = 0;
    int frames = 1;

    constexpr bool valid() const { return period_ms > 0 && frames > 0; }

    // The loop's total duration. 16 frames at 150 ms is 2,400 ms.
    constexpr std::uint64_t loop_ms() const {
        return static_cast<std::uint64_t>(period_ms) *
               static_cast<std::uint64_t>(frames > 0 ? frames : 0);
    }
};

// The frame to show at `elapsed_ms`. Always in [0, frames), including for an
// invalid AnimPhase, so a caller that forgot to configure one draws frame 0
// rather than reading past its atlas.
int phase_at(const AnimPhase& a, std::uint64_t elapsed_ms);

// How long until the phase next changes, from `elapsed_ms`. Never 0 and never
// more than `period_ms`, so a scheduler can sleep on it without spinning.
std::uint32_t phase_remaining_ms(const AnimPhase& a, std::uint64_t elapsed_ms);

// A phase tracker that reports only when the frame actually changes.
//
// The renderer must not mark a dirty region when nothing moved: a 150 ms phase
// at 30 FPS changes on roughly one update in 4.5, and recomposing the wheel on
// the other 3.5 would cost its full footprint for an identical result. So
// `advance()` returns true only on the updates where the frame differs.
class PhaseTracker {
  public:
    PhaseTracker() = default;
    explicit PhaseTracker(const AnimPhase& a) : anim_(a) {}

    void configure(const AnimPhase& a) {
        anim_ = a;
        // Keep the current frame if it is still in range, so changing speed
        // does not jump the wheel. phase_at() is absolute, so the next
        // advance() resyncs to the clock on its own.
        if (frame_ >= anim_.frames) {
            frame_ = 0;
        }
    }

    const AnimPhase& anim() const { return anim_; }
    int frame() const { return frame_; }
    bool paused() const { return paused_; }
    std::uint32_t changes() const { return changes_; }

    // Phases the clock passed through without being drawn, because advance()
    // was not called in time. Counted because it is the one symptom of the
    // renderer falling behind that is otherwise invisible: the wheel still
    // turns at the right average rate, it just skips poses, and a skipped pose
    // reads as a stutter rather than as a slow frame rate.
    std::uint32_t skips() const { return skips_; }

    // Hold the current frame. The clock keeps running; resume() picks up
    // wherever it has reached, which is what makes pause a diagnostic rather
    // than a second time base.
    void pause() { paused_ = true; }
    void resume() { paused_ = false; }

    // Show one specific frame and hold it. Out-of-range requests are clamped
    // into the atlas rather than refused, because a diagnostic command that
    // silently does nothing is worse than one that does the nearest thing.
    bool hold(int frame) {
        if (!anim_.valid()) {
            return false;
        }
        const int clamped = frame < 0 ? 0
                          : (frame >= anim_.frames ? anim_.frames - 1 : frame);
        const bool moved = clamped != frame_;
        frame_ = clamped;
        paused_ = true;
        if (moved) {
            ++changes_;
        }
        return moved;
    }

    // Recompute the frame from the clock. Returns true when it changed, which
    // is the renderer's signal to mark the region dirty.
    bool advance(std::uint64_t elapsed_ms) {
        if (!anim_.valid()) {
            return false;
        }
        if (paused_) {
            // A forced redraw still happens while paused: switching the
            // element on at a held frame must compose it once.
            const bool forced = force_;
            force_ = false;
            return forced;
        }
        const int next = phase_at(anim_, elapsed_ms);
        if (next == frame_ && !force_) {
            return false;
        }
        force_ = false;
        const bool moved = next != frame_;
        if (moved) {
            // Modulo-aware: 15 -> 0 is one step, not fifteen skipped.
            const int step = (next - frame_ + anim_.frames) % anim_.frames;
            if (step > 1) {
                skips_ += static_cast<std::uint32_t>(step - 1);
            }
            ++changes_;
        }
        frame_ = next;
        return true;
    }

    // Make the next advance() report a change without moving the frame, so an
    // element switched on composes once even if the clock has not crossed a
    // phase boundary. Deliberately NOT done by poisoning frame_ with a
    // sentinel: frame() is used to index an atlas, and a -1 reachable by any
    // caller between two calls is a bug waiting for whoever adds the third.
    void force_redraw() { force_ = true; }

  private:
    AnimPhase anim_{};
    int frame_ = 0;
    bool paused_ = false;
    bool force_ = false;
    std::uint32_t changes_ = 0;
    std::uint32_t skips_ = 0;
};

}  // namespace lumen

#endif  // LUMEN_ANIM_PHASE_H
