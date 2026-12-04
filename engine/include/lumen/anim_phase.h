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

// FIVE THINGS THAT USED TO BE ONE
//
// E01-E04 conflate five quantities that vegetation forces apart, because water
// and smoke never rest and every one of their frames is distinct:
//
//   logical phase      which step of the authored cycle we are in
//   phase duration     how long one step lasts
//   runtime frame      which image in the (deduplicated) atlas that step shows
//   resting hold       extra time the cycle dwells on its last step
//   displayed frame    what is actually on the panel right now
//
// For the waterwheel all five collapse: phase 7 of 16 lasts 150 ms, shows atlas
// frame 7, and there is no hold. For a willow, logical phases 0, 1, 2, 10, 12
// and 13 ALL show atlas frame 0 - the resting pose - and the cycle then dwells
// on that pose for a further 2,200 ms.
//
// WHY THAT DISTINCTION IS NOT COSMETIC
//
// A dirty region must be marked when the DISPLAYED FRAME changes, not when the
// logical phase changes. Expressing rest as repeated atlas frames and comparing
// phase indices means the element redraws its whole rectangle on every step of
// a rest it is supposed to be spending still: measured on the approved artwork,
// 2.50x the redraws for the willow, 2.80x for the flowers and 4.01x for the
// canopy. Rest becomes the most expensive state in the scene while looking like
// the cheapest, and nothing on the panel shows it.
//
// And for the canopy it is not merely wasteful, it is inexpressible: its cycle
// is 6,180 ms at a 220 ms phase, which is 28.09 steps. A uniform-period atlas
// CANNOT hold a 3,100 ms rest at a 220 ms phase without rounding the owner's
// approved timing. `rest_hold_ms` carries it exactly.
//
// So `sequence` maps logical phase -> runtime frame, `rest_hold_ms` extends the
// last step, and the tracker compares runtime frames. Repetition in the
// sequence costs no flash, because the atlas holds one copy of each distinct
// image; the importer derives the mapping from the pixels rather than trusting
// a hand-written list, so it cannot disagree with the artwork.
//
// An animated element's timing. `period_ms` is how long one logical phase is
// shown, `frames` how many distinct images the atlas holds.
struct AnimPhase {
    std::uint32_t period_ms = 0;
    int frames = 1;

    // Optional: logical phase -> runtime frame. Null means the identity
    // mapping, which is what E01-E04 use and why they need no table.
    const std::uint8_t* sequence = nullptr;
    int steps = 0;  // logical phases in the cycle; ignored when sequence is null

    // Extra time the LAST logical phase is held, beyond its own period_ms.
    // The importer proves the last step shows the resting frame, so "hold the
    // last step" and "hold the resting pose" are the same thing - and holding
    // the last step needs no extra state.
    std::uint32_t rest_hold_ms = 0;

    // Shifts this element's cycle so two elements sharing a period do not move
    // in lockstep. Added before the modulo, so it cannot drift.
    std::uint32_t offset_ms = 0;

    constexpr bool valid() const { return period_ms > 0 && frames > 0; }

    // Logical phases in one cycle.
    constexpr int logical_steps() const {
        return (sequence != nullptr && steps > 0) ? steps : (frames > 0 ? frames : 0);
    }

    // The part of the cycle advancing one phase per period_ms.
    constexpr std::uint64_t gust_ms() const {
        return static_cast<std::uint64_t>(period_ms) *
               static_cast<std::uint64_t>(logical_steps());
    }

    // The cycle's total duration. 16 frames at 150 ms is 2,400 ms; 14 steps at
    // 200 ms plus a 2,200 ms hold is 5,000 ms.
    constexpr std::uint64_t loop_ms() const { return gust_ms() + rest_hold_ms; }

    // The runtime frame a logical phase shows. Clamped at both ends, so a
    // malformed table cannot index past an atlas.
    constexpr int frame_of(int phase) const {
        const int n = logical_steps();
        if (n <= 0 || frames <= 0) {
            return 0;
        }
        const int p = phase < 0 ? 0 : (phase >= n ? n - 1 : phase);
        if (sequence == nullptr || steps <= 0) {
            return p < frames ? p : frames - 1;
        }
        const int f = static_cast<int>(sequence[p]);
        return f < 0 ? 0 : (f >= frames ? frames - 1 : f);
    }
};

// The LOGICAL PHASE at `elapsed_ms`. Always in [0, logical_steps()), including
// for an invalid AnimPhase, so a caller that forgot to configure one draws
// phase 0 rather than reading past its atlas.
//
// With no sequence and no hold this is exactly what it always was:
// (elapsed / period) % frames.
int phase_at(const AnimPhase& a, std::uint64_t elapsed_ms);

// The RUNTIME FRAME at `elapsed_ms` - the thing that indexes the atlas, and the
// thing whose change means a dirty region. Always in [0, frames).
int frame_at(const AnimPhase& a, std::uint64_t elapsed_ms);

// How long until the LOGICAL PHASE next changes, from `elapsed_ms`. Never 0,
// and never more than `period_ms + rest_hold_ms`, so a scheduler can sleep on
// it without spinning. During the resting hold this is the time left in the
// whole cycle, which is the point: there is nothing to do until then.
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
        if (phase_ >= anim_.logical_steps()) {
            phase_ = 0;
        }
        synced_ = false;
    }

    const AnimPhase& anim() const { return anim_; }

    // The runtime frame - what indexes the atlas, and what is on the panel.
    int frame() const { return frame_; }

    // The logical phase. Equal to frame() for every element without a
    // sequence, which is all of E01-E04. Reported separately because for
    // vegetation they genuinely differ, and a diagnostic that showed only one
    // of them could not distinguish "resting" from "stuck".
    int phase() const { return phase_; }

    bool paused() const { return paused_; }
    std::uint32_t changes() const { return changes_; }

    // Logical phase transitions that resolved to the frame already displayed,
    // so no dirty region was marked. This is the sequence mechanism's whole
    // return, counted rather than claimed.
    std::uint32_t avoided() const { return avoided_; }

    // Draws caused by a command - enable, resume, hold, force_redraw - against
    // draws caused by the clock crossing a phase boundary. changes() counts
    // only the latter plus forced draws that also moved the frame, so these two
    // are reported separately rather than derived.
    std::uint32_t forced_draws() const { return forced_; }
    std::uint32_t natural_draws() const { return natural_; }

    // Poses the clock passed through without being drawn, because advance()
    // was not called in time.
    //
    // Counted only while RUNNING. The first advance() after configure(),
    // resume() or hold() synchronises to the clock without charging skips: an
    // element enabled mid-cycle has not dropped anything, it was not running.
    // That matters because this is one of the three headline telemetry figures
    // and the acceptance gate requires it to be zero - a count inflated by
    // switching an element on would read as the renderer falling behind. Counted because it is the one symptom of the
    // renderer falling behind that is otherwise invisible: the wheel still
    // turns at the right average rate, it just skips poses, and a skipped pose
    // reads as a stutter rather than as a slow frame rate.
    std::uint32_t skips() const { return skips_; }

    // Hold the current frame. The clock keeps running; resume() picks up
    // wherever it has reached, which is what makes pause a diagnostic rather
    // than a second time base.
    void pause() { paused_ = true; }
    void resume() {
        paused_ = false;
        // A deliberate pause is not the renderer falling behind, so rejoining
        // the clock must not be charged as dropped poses. See skips().
        synced_ = false;
    }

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
        synced_ = false;
        if (moved) {
            ++changes_;
        }
        return moved;
    }

    // Why a draw happened, so the statistics can tell a command apart from a
    // phase boundary - risk R45's accounting half.
    //
    // `env on` calls force_redraw() on every element, so the next update draws
    // all of them regardless of their phases and produces exactly the same
    // dirty-area figure a natural all-element alignment would. The one
    // observation of the predicted worst case at twelve elements could not be
    // attributed for precisely that reason. These are different events and the
    // renderer now records them separately.
    enum class Advance : std::uint8_t {
        kNone = 0,   // nothing to draw
        kNatural,    // the CLOCK crossed a phase boundary and the frame changed
        kForced,     // a command caused the compose: enable, resume, hold, or
                     // force_redraw() with no frame change
    };

    // Recompute the frame from the clock. Returns true when a draw is needed,
    // which is the renderer's signal to mark the region dirty.
    bool advance(std::uint64_t elapsed_ms) {
        return advance_reason(elapsed_ms) != Advance::kNone;
    }

    // As advance(), and says WHY. See Advance.
    Advance advance_reason(std::uint64_t elapsed_ms) {
        if (!anim_.valid()) {
            return Advance::kNone;
        }
        if (paused_) {
            // A forced redraw still happens while paused: switching the
            // element on at a held frame must compose it once.
            const bool forced = force_;
            force_ = false;
            return forced ? Advance::kForced : Advance::kNone;
        }
        const int next_phase = phase_at(anim_, elapsed_ms);
        if (!synced_) {
            // First advance after being configured, resumed or held: adopt the
            // clock's phase WITHOUT counting skips. Nothing was dropped - the
            // element was not running. Otherwise everything else is as usual,
            // so a tracker that starts where the clock already is still reports
            // no change and composes nothing.
            synced_ = true;
            const int synced_frame = anim_.frame_of(next_phase);
            const bool moved = synced_frame != frame_;
            phase_ = next_phase;
            const bool forced = force_;
            force_ = false;
            if (moved) {
                frame_ = synced_frame;
                ++changes_;
                ++forced_;
                // FORCED, not natural: the element was just enabled, resumed or
                // held. The clock did not cause this draw, a command did - and
                // attributing it to the clock is what made the twelve-element
                // worst-case observation unattributable.
                return Advance::kForced;
            }
            if (forced) {
                ++forced_;
                return Advance::kForced;
            }
            return Advance::kNone;
        }
        if (next_phase == phase_ && !force_) {
            return Advance::kNone;
        }
        const int next_frame = anim_.frame_of(next_phase);

        if (next_phase != phase_) {
            // Count DISPLAYED poses the clock passed over, not logical phases.
            // Three logical phases that all map to the resting frame are not
            // three dropped poses, they are one pose nobody missed - and with a
            // sequence the two counts differ by a factor of two or more.
            //
            // Modulo-aware: 13 -> 0 is one step, not thirteen skipped.
            const int n = anim_.logical_steps();
            const int walk = (next_phase - phase_ + n) % n;
            int prev = frame_;
            for (int i = 1; i < walk; ++i) {
                const int f = anim_.frame_of((phase_ + i) % n);
                if (f != prev) {
                    ++skips_;
                    prev = f;
                }
            }
            phase_ = next_phase;
        }

        if (next_frame == frame_) {
            // The logical phase moved and the image did not. This is the rest
            // interval, and it must cost nothing: no dirty region, no staging
            // compose, no framebuffer write.
            if (force_) {
                force_ = false;
                ++forced_;
                return Advance::kForced;
            }
            ++avoided_;
            return Advance::kNone;
        }
        force_ = false;
        frame_ = next_frame;
        ++changes_;
        ++natural_;
        return Advance::kNatural;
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
    int phase_ = 0;
    bool paused_ = false;
    bool force_ = false;
    std::uint32_t changes_ = 0;
    std::uint32_t skips_ = 0;
    std::uint32_t avoided_ = 0;
    std::uint32_t forced_ = 0;
    std::uint32_t natural_ = 0;
    bool synced_ = false;
};

}  // namespace lumen

#endif  // LUMEN_ANIM_PHASE_H
