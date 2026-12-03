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

// --- E03: eight elements, default and experimental combined periods -------

namespace {

struct Spec { const char* id; std::uint32_t period_ms; int frames; };

// The eight approved elements, in renderer order.
constexpr Spec kEight[] = {
    {"e01",   150, 16},  {"e02a",  120,  8},  {"e02b",  160, 10},
    {"e03a1", 200,  8},  {"e03a2", 200,  8},  {"e03a3", 200,  8},
    {"e03b",  300,  8},  {"e03c",  600,  8},
};
constexpr int kEightCount = 8;

std::uint64_t gcd64(std::uint64_t a, std::uint64_t b) {
    while (b != 0) {
        const std::uint64_t t = a % b;
        a = b;
        b = t;
    }
    return a;
}

std::uint64_t combined_period(std::uint32_t current_ms) {
    std::uint64_t acc = 1;
    for (int i = 0; i < kEightCount; ++i) {
        // The three directional currents are retimed together.
        const bool is_current = i == 3 || i == 4 || i == 5;
        const std::uint64_t loop =
            static_cast<std::uint64_t>(is_current ? current_ms : kEight[i].period_ms) *
            static_cast<std::uint64_t>(kEight[i].frames);
        acc = acc / gcd64(acc, loop) * loop;
    }
    return acc;
}

}  // namespace

LUMEN_TEST(anim_phase, the_eight_approved_loops_are_the_approved_lengths) {
    const std::uint32_t expect[] = {2400, 960, 1600, 1600, 1600, 1600, 2400, 4800};
    for (int i = 0; i < kEightCount; ++i) {
        const AnimPhase a{kEight[i].period_ms, kEight[i].frames};
        CHECK_EQ(static_cast<int>(a.loop_ms()), static_cast<int>(expect[i]));
    }
    // 74 frames across the eight elements.
    int frames = 0;
    for (int i = 0; i < kEightCount; ++i) {
        frames += kEight[i].frames;
    }
    CHECK_EQ(frames, 74);
}

LUMEN_TEST(anim_phase, the_default_combined_period_is_4800ms) {
    CHECK_EQ(static_cast<int>(combined_period(200)), 4800);
}

LUMEN_TEST(anim_phase, the_experimental_current_timing_extends_the_period_to_33600ms) {
    // 280 ms gives the currents a 2,240 ms loop, which introduces a factor of 7
    // that no other loop has. This is the whole point of the experiment: the
    // scene stops repeating on a rhythm the eye can learn in under five seconds.
    CHECK_EQ(static_cast<int>(combined_period(280)), 33600);
    CHECK_EQ(static_cast<int>(combined_period(280) / combined_period(200)), 7);
}

LUMEN_TEST(anim_phase, the_default_period_is_minimal_and_so_is_the_experimental_one) {
    // Both must be the SMALLEST period of the combined pattern, not merely one
    // of its multiples - otherwise the figure quoted to the owner overstates how
    // long the scene takes to repeat.
    for (std::uint32_t current : {200u, 280u}) {
        const std::uint64_t full = combined_period(current);
        // Any proper divisor of `full` must fail to be a period for at least one
        // element - which it does iff it is not a multiple of that element's loop.
        for (std::uint64_t p = 1; p < full; ++p) {
            if (full % p != 0) {
                continue;  // only divisors can be candidate periods here
            }
            bool all_repeat = true;
            for (int i = 0; i < kEightCount && all_repeat; ++i) {
                const bool is_current = i == 3 || i == 4 || i == 5;
                const std::uint64_t loop =
                    static_cast<std::uint64_t>(is_current ? current
                                                          : kEight[i].period_ms) *
                    static_cast<std::uint64_t>(kEight[i].frames);
                if (p % loop != 0) {
                    all_repeat = false;
                }
            }
            CHECK_FALSE(all_repeat);
        }
    }
}

LUMEN_TEST(anim_phase, eight_elements_never_skip_a_phase_at_30_fps) {
    // The shortest phase is E02-A's 120 ms against a 33 ms update, so no element
    // should ever have a phase pass undrawn.
    PhaseTracker t[kEightCount];
    for (int i = 0; i < kEightCount; ++i) {
        t[i].configure(AnimPhase{kEight[i].period_ms, kEight[i].frames});
    }
    for (std::uint64_t ms = 0; ms < 60000; ms += 33) {
        for (int i = 0; i < kEightCount; ++i) {
            t[i].advance(ms);
        }
    }
    for (int i = 0; i < kEightCount; ++i) {
        CHECK_EQ(static_cast<int>(t[i].skips()), 0);
        CHECK_LT(0u, t[i].changes());
    }
}

LUMEN_TEST(anim_phase, simultaneous_changes_across_eight_elements_are_measured) {
    PhaseTracker t[kEightCount];
    for (int i = 0; i < kEightCount; ++i) {
        t[i].configure(AnimPhase{kEight[i].period_ms, kEight[i].frames});
    }
    int updates = 0, drew = 0, multi = 0, most = 0;
    int hist[kEightCount + 1] = {};
    for (std::uint64_t ms = 0; ms < 4800 * 10; ms += 33) {
        ++updates;
        int n = 0;
        for (int i = 0; i < kEightCount; ++i) {
            if (t[i].advance(ms)) {
                ++n;
            }
        }
        ++hist[n];
        if (n > 0) {
            ++drew;
        }
        if (n >= 2) {
            ++multi;
        }
        if (n > most) {
            most = n;
        }
    }
    // MEASURED for the approved timings. These are the figures the firmware's
    // own instrumentation should agree with on hardware.
    CHECK_EQ(updates, 1455);
    CHECK_EQ(drew, 902);
    CHECK_EQ(multi, 436);

    // THE FINDING THIS TEST EXISTS FOR, and it is not what was expected.
    //
    // ALL EIGHT elements change phase in the SAME update, 19 times in ten
    // combined cycles - about once every 2.4 seconds. So the 28,391-pixel
    // worst case, 12.32% of the panel, is not a rare pathological alignment:
    // it is a regular event.
    //
    // The cause is arithmetic, not chance. EVERY approved phase duration
    // divides 2,400 ms - 150, 120, 160, 200, 300 and 600 all do - so every
    // 2,400 ms all eight cross a phase boundary together. The next test shows
    // what the 280 ms experiment does to that.
    CHECK_EQ(most, kEightCount);
    CHECK_EQ(hist[kEightCount], 19);
    for (const Spec& sp : kEight) {
        CHECK_EQ(static_cast<int>(2400u % sp.period_ms), 0);
    }
}

LUMEN_TEST(anim_phase, the_280ms_experiment_makes_the_worst_case_nine_times_rarer) {
    // The 280 ms experiment is presented as an artistic one, but it has a
    // measurable engineering effect: 280 does NOT divide 2,400, so the
    // all-eight alignment stops being regular.
    CHECK_NE(static_cast<int>(2400u % 280u), 0);

    for (std::uint32_t current : {200u, 280u}) {
        PhaseTracker t[kEightCount];
        for (int i = 0; i < kEightCount; ++i) {
            const bool is_current = i == 3 || i == 4 || i == 5;
            t[i].configure(AnimPhase{is_current ? current : kEight[i].period_ms,
                                     kEight[i].frames});
        }
        int all_eight = 0;
        for (std::uint64_t ms = 0; ms < 67200; ms += 33) {
            int n = 0;
            for (int i = 0; i < kEightCount; ++i) {
                if (t[i].advance(ms)) {
                    ++n;
                }
            }
            if (n == kEightCount) {
                ++all_eight;
            }
        }
        // 27 times in 67.2 s at the approved timings - every ~2.5 s.
        // 3 times with the experiment - every ~22.4 s. Nine times rarer.
        CHECK_EQ(all_eight, current == 200u ? 27 : 3);
    }
}

LUMEN_TEST(anim_phase, retiming_the_currents_keeps_their_frames_and_does_not_restart_them) {
    // `env currents 280` must not restart the currents in step with each other,
    // which would be a visible simultaneous jump in three places.
    PhaseTracker a, b, c;
    a.configure(AnimPhase{200, 8});
    b.configure(AnimPhase{200, 8});
    c.configure(AnimPhase{200, 8});
    // Offset them by advancing to different times.
    a.advance(1000);  // frame 5
    b.advance(1400);  // frame 7
    c.advance(600);   // frame 3
    CHECK_EQ(a.frame(), 5);
    CHECK_EQ(b.frame(), 7);
    CHECK_EQ(c.frame(), 3);

    a.configure(AnimPhase{280, 8});
    b.configure(AnimPhase{280, 8});
    c.configure(AnimPhase{280, 8});
    // Frames preserved, so nothing jumps at the moment of retiming.
    CHECK_EQ(a.frame(), 5);
    CHECK_EQ(b.frame(), 7);
    CHECK_EQ(c.frame(), 3);
    CHECK_EQ(static_cast<int>(a.anim().loop_ms()), 2240);
}

// --- E04: nine elements, and the combined period that did NOT change ------

LUMEN_TEST(anim_phase, e04_smoke_timing_leaves_the_combined_period_at_4800ms) {
    // E04's 200 ms x 8 frames is a 1,600 ms loop, and 1,600 already divides
    // 4,800 - so the combined pattern is UNCHANGED at 4,800 ms.
    //
    // The E04 contract recommended 220 ms precisely because it would have
    // stretched the pattern to 52.8 s. The owner approved 200 ms and directed
    // that approved timings not be changed merely to extend the mathematical
    // repetition period. That decision is recorded here as a test so the figure
    // cannot later be quoted as 52.8 s by mistake.
    const std::uint32_t loops[] = {2400, 960, 1600, 1600, 1600, 1600,
                                   2400, 4800, 1600};
    std::uint64_t acc = 1;
    for (std::uint32_t l : loops) {
        std::uint64_t a = acc, b = l;
        while (b != 0) {
            const std::uint64_t t = a % b;
            a = b;
            b = t;
        }
        acc = acc / a * l;
    }
    CHECK_EQ(static_cast<int>(acc), 4800);

    // And E04's period divides 2,400, so it joins the all-elements alignment
    // rather than breaking it. Recorded as a fact, not a complaint: the owner
    // looked for the resulting artefact in the eight-element build and did not
    // see it.
    CHECK_EQ(static_cast<int>(2400u % 200u), 0);
}

LUMEN_TEST(anim_phase, nine_elements_never_skip_a_phase_at_30_fps) {
    const Spec nine[] = {
        {"e01", 150, 16}, {"e02a", 120, 8}, {"e02b", 160, 10},
        {"e03a1", 200, 8}, {"e03a2", 200, 8}, {"e03a3", 200, 8},
        {"e03b", 300, 8}, {"e03c", 600, 8}, {"e04", 200, 8},
    };
    PhaseTracker t[9];
    for (int i = 0; i < 9; ++i) {
        t[i].configure(AnimPhase{nine[i].period_ms, nine[i].frames});
    }
    int most = 0;
    for (std::uint64_t ms = 0; ms < 60000; ms += 33) {
        int n = 0;
        for (int i = 0; i < 9; ++i) {
            if (t[i].advance(ms)) {
                ++n;
            }
        }
        if (n > most) {
            most = n;
        }
    }
    for (int i = 0; i < 9; ++i) {
        CHECK_EQ(static_cast<int>(t[i].skips()), 0);
        CHECK_LT(0u, t[i].changes());
    }
    // All nine do coincide, as the 2,400 ms arithmetic predicts.
    CHECK_EQ(most, 9);
}

LUMEN_TEST(anim_phase, smoke_runs_on_its_own_clock_not_the_wheels) {
    // E04 and E03-A1/A2/A3 all use 200 ms, but they are separate trackers with
    // separate state - so pausing one must not affect another. The activation
    // seam M4 will use switches one element, and this is the property that
    // makes that safe.
    PhaseTracker smoke(AnimPhase{200, 8});
    PhaseTracker current(AnimPhase{200, 8});
    smoke.advance(1000);
    current.advance(1000);
    CHECK_EQ(smoke.frame(), current.frame());

    smoke.pause();
    for (std::uint64_t ms = 1000; ms < 3000; ms += 33) {
        smoke.advance(ms);
        current.advance(ms);
    }
    CHECK_EQ(smoke.frame(), 5);
    CHECK_EQ(current.frame(), phase_at(AnimPhase{200, 8}, 2968));
    CHECK_NE(smoke.frame(), current.frame());
}
