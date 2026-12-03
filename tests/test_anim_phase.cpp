// SPDX-License-Identifier: MIT
// M1-A E01: animation phase timing, derived from the clock rather than
// accumulated.
//
// The defect this file exists to prevent is not a crash. It is a waterwheel
// that turns at the wrong speed, or that slowly falls out of step with the
// clock over hours - both of which look like artwork or like "the firmware
// feels slow", and neither of which is visible in a thirty-second look at the
// panel. So the properties are asserted here, exhaustively where feasible.
#include <cstdint>

#include "lumen/anim_phase.h"
#include "lumen_test.h"

using namespace lumen;

namespace {

// The owner-approved waterwheel configuration.
constexpr std::uint32_t kPeriodMs = 150;
constexpr int kFrames = 16;
constexpr std::uint64_t kLoopMs = 2400;

AnimPhase wheel() { return AnimPhase{kPeriodMs, kFrames}; }

}  // namespace

LUMEN_TEST(anim_phase, the_approved_configuration_has_the_approved_loop_length) {
    // 16 frames x 150 ms = 2,400 ms, and the owner's 3.125 RPM follows from the
    // wheel's eightfold symmetry: eight 45-degree loops per revolution is
    // 8 x 2.4 s = 19.2 s, which is 60 / 19.2 = 3.125 RPM. If any of these
    // numbers changes, the approved rotation speed changes with it.
    CHECK_EQ(static_cast<int>(wheel().loop_ms()), static_cast<int>(kLoopMs));
    CHECK(wheel().valid());
    CHECK_EQ(static_cast<int>(kLoopMs * 8), 19200);
}

LUMEN_TEST(anim_phase, phase_advances_once_per_period) {
    for (int f = 0; f < kFrames; ++f) {
        const std::uint64_t t = static_cast<std::uint64_t>(f) * kPeriodMs;
        CHECK_EQ(phase_at(wheel(), t), f);
        CHECK_EQ(phase_at(wheel(), t + kPeriodMs - 1), f);
    }
}

LUMEN_TEST(anim_phase, the_loop_rolls_over_exactly) {
    CHECK_EQ(phase_at(wheel(), kLoopMs - 1), kFrames - 1);
    CHECK_EQ(phase_at(wheel(), kLoopMs), 0);
    CHECK_EQ(phase_at(wheel(), kLoopMs + 1), 0);
}

LUMEN_TEST(anim_phase, phase_is_in_range_for_every_millisecond_of_ten_loops) {
    // Exhaustive over 24,000 ms. The guard that matters is the upper bound: an
    // out-of-range phase indexes past the atlas, which on the board reads
    // whatever flash follows it.
    for (std::uint64_t t = 0; t < kLoopMs * 10; ++t) {
        const int p = phase_at(wheel(), t);
        CHECK_LE(0, p);
        CHECK_LT(p, kFrames);
    }
}

LUMEN_TEST(anim_phase, there_is_no_cumulative_drift_over_a_simulated_week) {
    // A week is 4,032,000 ms and 1,680 complete loops. Because the phase is
    // derived from absolute time, the frame at the start of loop n is frame 0
    // for every n - exactly, with no accumulated error. An implementation that
    // accumulated a remainder would be off by the sum of its rounding by here.
    constexpr std::uint64_t kWeekMs = 7ull * 24 * 60 * 60 * 1000;  // 252,000 loops
    CHECK_EQ(static_cast<int>(kWeekMs / kLoopMs), 252000);
    for (std::uint64_t loop = 0; loop < kWeekMs / kLoopMs; ++loop) {
        const std::uint64_t t = loop * kLoopMs;
        CHECK_EQ(phase_at(wheel(), t), 0);
        CHECK_EQ(phase_at(wheel(), t + kLoopMs - 1), kFrames - 1);
    }
}

LUMEN_TEST(anim_phase, remaining_time_is_bounded_and_never_zero) {
    // A scheduler that waits on this must not be handed 0, which would spin.
    for (std::uint64_t t = 0; t < kLoopMs * 2; ++t) {
        const std::uint32_t r = phase_remaining_ms(wheel(), t);
        CHECK_LT(0u, r);
        CHECK_LE(r, kPeriodMs);
    }
    CHECK_EQ(static_cast<int>(phase_remaining_ms(wheel(), 0)),
             static_cast<int>(kPeriodMs));
    CHECK_EQ(static_cast<int>(phase_remaining_ms(wheel(), kPeriodMs - 1)), 1);
}

LUMEN_TEST(anim_phase, an_unconfigured_phase_is_frame_zero_rather_than_undefined) {
    const AnimPhase none{};
    CHECK_FALSE(none.valid());
    CHECK_EQ(phase_at(none, 0), 0);
    CHECK_EQ(phase_at(none, 123456), 0);
    CHECK_EQ(static_cast<int>(phase_remaining_ms(none, 999)), 0);
    CHECK_EQ(static_cast<int>(AnimPhase{150, 0}.loop_ms()), 0);
    CHECK_EQ(phase_at(AnimPhase{150, 0}, 500), 0);
    CHECK_EQ(phase_at(AnimPhase{0, 16}, 500), 0);
}

LUMEN_TEST(anim_phase, a_single_frame_animation_never_changes) {
    const AnimPhase one{150, 1};
    for (std::uint64_t t = 0; t < 2000; t += 37) {
        CHECK_EQ(phase_at(one, t), 0);
    }
}

// --- PhaseTracker ---------------------------------------------------------

LUMEN_TEST(anim_phase, the_tracker_reports_a_change_only_when_the_frame_moves) {
    // The property the renderer depends on: at 30 FPS a 150 ms phase changes on
    // about one update in 4.5, and marking the region dirty on the other 3.5
    // would recompose the wheel for an identical result.
    PhaseTracker t(wheel());
    int changes = 0;
    int updates = 0;
    // 33 ms per update, two loops.
    for (std::uint64_t ms = 0; ms < kLoopMs * 2; ms += 33) {
        ++updates;
        if (t.advance(ms)) {
            ++changes;
        }
    }
    CHECK_EQ(updates, 146);
    // Two loops of 16 frames, minus the first frame which is already current.
    CHECK_EQ(changes, 31);
    CHECK_LT(changes, updates);
}

LUMEN_TEST(anim_phase, the_tracker_follows_the_clock_not_the_update_count) {
    // Stepping irregularly - a renderer that misses updates under load - must
    // not change which frame is shown at a given time.
    PhaseTracker steady(wheel());
    PhaseTracker lumpy(wheel());
    const std::uint64_t steps[] = {1, 7, 200, 13, 400, 2, 950, 31, 150, 600};
    std::uint64_t ms = 0;
    std::size_t i = 0;
    while (ms < kLoopMs * 3) {
        ms += steps[i % 10];
        ++i;
        lumpy.advance(ms);
        steady.advance(ms);
        CHECK_EQ(lumpy.frame(), phase_at(wheel(), ms));
        CHECK_EQ(steady.frame(), lumpy.frame());
    }
}

LUMEN_TEST(anim_phase, a_skipped_update_skips_a_frame_rather_than_delaying_all_of_them) {
    PhaseTracker t(wheel());
    CHECK(t.advance(150));
    CHECK_EQ(t.frame(), 1);
    // Nothing runs for half a second. The wheel must be where the clock says,
    // not three frames behind.
    CHECK(t.advance(650));
    CHECK_EQ(t.frame(), 4);
    CHECK_EQ(t.frame(), phase_at(wheel(), 650));
}

LUMEN_TEST(anim_phase, pause_holds_the_frame_and_resume_rejoins_the_clock) {
    PhaseTracker t(wheel());
    t.advance(450);
    CHECK_EQ(t.frame(), 3);

    t.pause();
    CHECK(t.paused());
    for (std::uint64_t ms = 450; ms < 2000; ms += 33) {
        CHECK_FALSE(t.advance(ms));
        CHECK_EQ(t.frame(), 3);
    }

    t.resume();
    CHECK_FALSE(t.paused());
    // Rejoins where the clock has reached, rather than resuming from frame 3.
    CHECK(t.advance(2000));
    CHECK_EQ(t.frame(), phase_at(wheel(), 2000));
    CHECK_EQ(t.frame(), 13);
}

LUMEN_TEST(anim_phase, holding_a_frame_clamps_rather_than_reading_past_the_atlas) {
    PhaseTracker t(wheel());
    CHECK(t.hold(7));
    CHECK_EQ(t.frame(), 7);
    CHECK(t.paused());

    CHECK(t.hold(99));
    CHECK_EQ(t.frame(), kFrames - 1);
    CHECK(t.hold(-5));
    CHECK_EQ(t.frame(), 0);
    // Holding the frame already held is not a change.
    CHECK_FALSE(t.hold(0));
}

LUMEN_TEST(anim_phase, a_forced_redraw_reports_once_without_moving_the_frame) {
    // Switching the element on must compose it even mid-phase.
    PhaseTracker t(wheel());
    t.advance(0);
    CHECK_FALSE(t.advance(10));
    t.force_redraw();
    CHECK(t.advance(10));
    CHECK_EQ(t.frame(), 0);
    CHECK_FALSE(t.advance(11));

    // And it works while paused, which is how a held frame gets drawn.
    t.hold(5);
    CHECK_FALSE(t.advance(12));
    t.force_redraw();
    CHECK(t.advance(12));
    CHECK_EQ(t.frame(), 5);
}

LUMEN_TEST(anim_phase, changing_speed_keeps_the_current_frame) {
    // Slow, moderate and fast are the same sixteen frames at different periods.
    // Switching must not jump the wheel to frame 0, which would be a visible
    // lurch at the moment of the change.
    PhaseTracker t(wheel());
    t.advance(1200);
    const int before = t.frame();
    CHECK_EQ(before, 8);

    t.configure(AnimPhase{250, kFrames});  // slow, 1.875 RPM
    CHECK_EQ(t.frame(), before);
    CHECK_EQ(static_cast<int>(t.anim().period_ms), 250);
    CHECK_EQ(static_cast<int>(t.anim().loop_ms()), 4000);

    t.configure(AnimPhase{100, kFrames});  // fast, 4.6875 RPM
    CHECK_EQ(t.frame(), before);
    CHECK_EQ(static_cast<int>(t.anim().loop_ms()), 1600);
}

LUMEN_TEST(anim_phase, the_three_approved_speeds_give_the_approved_rotation_rates) {
    // slow 1.875, moderate 3.125, fast 4.6875 RPM, from the art agent's
    // package. Each is eight loops per revolution; expressed in milli-RPM to
    // stay in integers.
    struct Case { std::uint32_t period_ms; int milli_rpm; };
    // 250 ms, not 240: a 240 ms phase gives 1.953 RPM, and this check is how
    // that slip was found. 250 x 16 x 8 = 32,000 ms per revolution = 1.875 RPM.
    const Case cases[] = {{250, 1875}, {150, 3125}, {100, 4687}};
    for (const Case& c : cases) {
        const AnimPhase a{c.period_ms, kFrames};
        const std::uint64_t revolution_ms = a.loop_ms() * 8;
        // 60,000 ms per minute, x1000 for milli-RPM.
        const int milli_rpm = static_cast<int>(60000ull * 1000ull / revolution_ms);
        CHECK_EQ(milli_rpm, c.milli_rpm);
    }
}

LUMEN_TEST(anim_phase, configure_clamps_a_frame_that_the_new_atlas_does_not_have) {
    PhaseTracker t(wheel());
    t.hold(15);
    CHECK_EQ(t.frame(), 15);
    t.configure(AnimPhase{150, 8});
    CHECK_EQ(t.frame(), 0);
    CHECK_LT(t.frame(), 8);
}

LUMEN_TEST(anim_phase, the_change_counter_counts_frames_not_calls) {
    PhaseTracker t(wheel());
    CHECK_EQ(static_cast<int>(t.changes()), 0);
    for (std::uint64_t ms = 0; ms < kLoopMs; ms += 10) {
        t.advance(ms);
    }
    // One loop: fifteen transitions after the initial frame 0.
    CHECK_EQ(static_cast<int>(t.changes()), 15);
}

// --- skipped phases, and the three-element combined cycle ----------------

LUMEN_TEST(anim_phase, a_skipped_phase_is_counted_and_rollover_is_not) {
    PhaseTracker t(wheel());
    t.advance(0);
    CHECK_EQ(static_cast<int>(t.skips()), 0);

    // One step: no skip.
    t.advance(150);
    CHECK_EQ(t.frame(), 1);
    CHECK_EQ(static_cast<int>(t.skips()), 0);

    // Three frames in one call: two phases were never drawn.
    t.advance(600);
    CHECK_EQ(t.frame(), 4);
    CHECK_EQ(static_cast<int>(t.skips()), 2);

    // Rollover 15 -> 0 is ONE step, not fifteen skips. This is the assertion
    // that a naive `next - frame_` would fail on every loop. Stepped one phase
    // at a time, so the only transition under test is the wrap itself.
    PhaseTracker r(wheel());
    for (int f = 0; f <= 15; ++f) {
        r.advance(static_cast<std::uint64_t>(f) * 150);
    }
    CHECK_EQ(r.frame(), 15);
    CHECK_EQ(static_cast<int>(r.skips()), 0);
    r.advance(16 * 150);
    CHECK_EQ(r.frame(), 0);
    CHECK_EQ(static_cast<int>(r.skips()), 0);
}

LUMEN_TEST(anim_phase, stepping_every_33ms_never_skips_any_of_the_three_elements) {
    // The property that matters at 30 FPS: the shortest phase is the wake's
    // 160 ms and the tailrace's 120 ms, both comfortably longer than a 33 ms
    // update, so no phase should ever go undrawn.
    const AnimPhase els[] = {{150, 16}, {120, 8}, {160, 10}};
    for (const AnimPhase& a : els) {
        PhaseTracker t(a);
        for (std::uint64_t ms = 0; ms < 20000; ms += 33) {
            t.advance(ms);
        }
        CHECK_EQ(static_cast<int>(t.skips()), 0);
    }
}

LUMEN_TEST(anim_phase, the_three_approved_elements_realign_every_4800ms) {
    // E01 2,400 ms, E02-A 960 ms, E02-B 1,600 ms. LCM = 4,800, so the combined
    // pattern repeats twice a E01 loop - which is why the elements must NOT be
    // artificially synchronised: a shared clock would make them repeat as one.
    const AnimPhase e01{150, 16};
    const AnimPhase e02a{120, 8};
    const AnimPhase e02b{160, 10};
    CHECK_EQ(static_cast<int>(e01.loop_ms()), 2400);
    CHECK_EQ(static_cast<int>(e02a.loop_ms()), 960);
    CHECK_EQ(static_cast<int>(e02b.loop_ms()), 1600);

    // The right property is that the PHASE TRIPLE repeats with period 4,800 -
    // not that all three read phase 0 at some instant, which is true for the
    // whole of [0, 120) and so says nothing.
    for (std::uint64_t t = 0; t < 4800 * 3; t += 7) {
        CHECK_EQ(phase_at(e01, t), phase_at(e01, t + 4800));
        CHECK_EQ(phase_at(e02a, t), phase_at(e02a, t + 4800));
        CHECK_EQ(phase_at(e02b, t), phase_at(e02b, t + 4800));
    }

    // 2,400 ms realigns E01 ALONE. 960 does not divide 2,400 (2,400/960 = 2.5),
    // so the two shorter loops do not fit inside the long one - which is the
    // intuitive and wrong model of how these line up.
    CHECK_EQ(phase_at(e01, 2400), 0);
    CHECK_EQ(phase_at(e02a, 2400), 4);
    CHECK_EQ(phase_at(e02b, 2400), 5);

    // And 4,800 is the SMALLEST period of the combined pattern: every shorter
    // candidate must fail for at least one instant.
    for (std::uint64_t p = 1; p < 4800; ++p) {
        bool repeats = true;
        for (std::uint64_t t = 0; t < 4800 && repeats; ++t) {
            if (phase_at(e01, t) != phase_at(e01, t + p) ||
                phase_at(e02a, t) != phase_at(e02a, t + p) ||
                phase_at(e02b, t) != phase_at(e02b, t + p)) {
                repeats = false;
            }
        }
        CHECK_FALSE(repeats);
    }
}

LUMEN_TEST(anim_phase, simultaneous_phase_changes_are_as_rare_as_the_timing_implies) {
    // How often do two or three change in the same 33 ms update? This is the
    // figure the per-update cost spikes with, and the unequal periods are
    // chosen to keep it low.
    PhaseTracker a(AnimPhase{150, 16});
    PhaseTracker b(AnimPhase{120, 8});
    PhaseTracker c(AnimPhase{160, 10});
    int updates = 0, two_or_more = 0, all_three = 0;
    for (std::uint64_t ms = 0; ms < 4800 * 5; ms += 33) {
        ++updates;
        const int n = (a.advance(ms) ? 1 : 0) + (b.advance(ms) ? 1 : 0) +
                      (c.advance(ms) ? 1 : 0);
        if (n >= 2) {
            ++two_or_more;
        }
        if (n == 3) {
            ++all_three;
        }
    }
    CHECK_EQ(updates, 728);
    // MEASURED, not guessed: over five combined cycles at a 33 ms update,
    // two or more elements change on 104 updates of 728 (14.3%) and all three
    // on 11 (1.5%). So the 11,113-pixel worst case - 4.82% of the panel - is
    // reached about one update in 66, and the typical update redraws one
    // element. These are the numbers the firmware's own instrumentation should
    // agree with on hardware.
    CHECK_EQ(two_or_more, 104);
    CHECK_EQ(all_three, 11);
    CHECK_LT(all_three, updates / 50);
}
