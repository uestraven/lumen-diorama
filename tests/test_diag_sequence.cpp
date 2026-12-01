// SPDX-License-Identifier: MIT
// Diagnostic sequencer state transitions.
#include "lumen/diag_sequence.h"
#include "lumen_test.h"

using namespace lumen;

LUMEN_TEST(sequencer, test_table_is_complete_and_consistent) {
    CHECK_EQ(kTestCount, 7);
    for (int id = kFirstTestId; id <= kLastTestId; ++id) {
        const TestInfo* t = test_info(id);
        CHECK(t != nullptr);
        if (t == nullptr) {
            continue;
        }
        CHECK_EQ(t->id, id);
        CHECK_GE(t->phase_count, 1);
        CHECK_GT(t->phase_ms, 0u);
        CHECK(t->name != nullptr);
    }
    CHECK(test_info(0) == nullptr);
    CHECK(test_info(8) == nullptr);
    CHECK(test_info(-1) == nullptr);
    CHECK(test_info(99) == nullptr);
}

LUMEN_TEST(sequencer, d05_and_d06_are_animated_others_are_not) {
    // Static patterns must not be redrawn every frame; that would make the
    // benchmark measure the wrong thing and waste bus bandwidth.
    CHECK_FALSE(test_info(1)->animated);
    CHECK_FALSE(test_info(2)->animated);
    CHECK_FALSE(test_info(3)->animated);
    CHECK_FALSE(test_info(4)->animated);
    CHECK(test_info(5)->animated);
    CHECK(test_info(6)->animated);
    CHECK_FALSE(test_info(7)->animated);
}

LUMEN_TEST(sequencer, starts_at_first_test_phase_zero) {
    Sequencer q;
    CHECK_EQ(q.test_id(), kFirstTestId);
    CHECK_EQ(q.phase(), 0);
    CHECK(q.mode() == SequencerMode::kCycle);
    CHECK_EQ(q.phase_elapsed_ms(), 0u);
    CHECK_EQ(q.cycles_completed(), 0u);
}

LUMEN_TEST(sequencer, zero_dt_is_a_no_op_for_static_tests) {
    Sequencer q;
    const TickResult r = q.tick(0);
    CHECK_FALSE(r.redraw);
    CHECK_FALSE(r.phase_changed);
    CHECK_FALSE(r.test_changed);
    CHECK_EQ(q.phase_elapsed_ms(), 0u);
}

LUMEN_TEST(sequencer, advances_phases_then_tests) {
    Sequencer q;
    const std::uint32_t d01_ms = test_info(1)->phase_ms;
    // D01 has 5 phases.
    for (int p = 1; p < 5; ++p) {
        const TickResult r = q.tick(d01_ms);
        CHECK(r.phase_changed);
        CHECK(r.redraw);
        CHECK_FALSE(r.test_changed);
        CHECK_EQ(q.phase(), p);
        CHECK_EQ(q.test_id(), 1);
    }
    // One more phase duration rolls over into D02.
    const TickResult r = q.tick(d01_ms);
    CHECK(r.test_changed);
    CHECK_EQ(q.test_id(), 2);
    CHECK_EQ(q.phase(), 0);
}

LUMEN_TEST(sequencer, does_not_advance_before_the_phase_expires) {
    Sequencer q;
    const std::uint32_t d01_ms = test_info(1)->phase_ms;
    const TickResult r = q.tick(d01_ms - 1);
    CHECK_FALSE(r.phase_changed);
    CHECK_EQ(q.phase(), 0);
    CHECK_EQ(q.phase_elapsed_ms(), d01_ms - 1);
    const TickResult r2 = q.tick(1);
    CHECK(r2.phase_changed);
    CHECK_EQ(q.phase(), 1);
}

LUMEN_TEST(sequencer, carries_the_remainder_forward) {
    // A slow frame must not stretch the schedule: overshoot is credited to the
    // next phase.
    Sequencer q;
    const std::uint32_t d01_ms = test_info(1)->phase_ms;
    q.tick(d01_ms + 400);
    CHECK_EQ(q.phase(), 1);
    CHECK_EQ(q.phase_elapsed_ms(), 400u);
}

LUMEN_TEST(sequencer, full_cycle_wraps_and_counts) {
    Sequencer q;
    bool saw_wrap = false;
    // Step in 10 ms increments until the cycle wraps, with a generous bound so
    // a stuck sequencer fails the test rather than hanging it.
    for (int i = 0; i < 100000; ++i) {
        const TickResult r = q.tick(10);
        if (r.wrapped) {
            saw_wrap = true;
            break;
        }
    }
    CHECK(saw_wrap);
    CHECK_EQ(q.test_id(), kFirstTestId);
    CHECK_EQ(q.phase(), 0);
    CHECK_EQ(q.cycles_completed(), 1u);
}

LUMEN_TEST(sequencer, visits_every_test_in_order_during_one_cycle) {
    Sequencer q;
    int expected = kFirstTestId;
    int seen = 1;  // already on the first test
    for (int i = 0; i < 100000 && seen < kTestCount; ++i) {
        const TickResult r = q.tick(10);
        if (r.test_changed && !r.wrapped) {
            ++expected;
            CHECK_EQ(q.test_id(), expected);
            ++seen;
        }
    }
    CHECK_EQ(seen, kTestCount);
    CHECK_EQ(expected, kLastTestId);
}

LUMEN_TEST(sequencer, cycle_duration_is_the_sum_of_all_phases) {
    std::uint32_t total = 0;
    for (int id = kFirstTestId; id <= kLastTestId; ++id) {
        const TestInfo* t = test_info(id);
        total += t->phase_ms * static_cast<std::uint32_t>(t->phase_count);
    }
    Sequencer q;
    std::uint32_t elapsed = 0;
    while (elapsed < total * 2) {
        const TickResult r = q.tick(1);
        ++elapsed;
        if (r.wrapped) {
            break;
        }
    }
    CHECK_EQ(elapsed, total);
    // A full automatic cycle should be long enough to photograph but short
    // enough to repeat many times in a 30-minute soak.
    CHECK_GE(total, 30000u);
    CHECK_LE(total, 180000u);
}

LUMEN_TEST(sequencer, select_jumps_and_holds) {
    Sequencer q;
    CHECK(q.select(4));
    CHECK_EQ(q.test_id(), 4);
    CHECK_EQ(q.phase(), 0);
    CHECK(q.mode() == SequencerMode::kHold);

    // In hold mode phases still advance but the test never changes.
    const std::uint32_t ms = test_info(4)->phase_ms;
    for (int i = 0; i < 20; ++i) {
        const TickResult r = q.tick(ms);
        CHECK_FALSE(r.test_changed);
        CHECK_EQ(q.test_id(), 4);
        CHECK(r.phase_changed);
        CHECK_GE(q.phase(), 0);
        CHECK_LT(q.phase(), test_info(4)->phase_count);
    }
}

LUMEN_TEST(sequencer, select_rejects_unknown_ids_without_changing_state) {
    Sequencer q;
    q.select(3);
    CHECK_FALSE(q.select(0));
    CHECK_FALSE(q.select(8));
    CHECK_FALSE(q.select(-5));
    CHECK_FALSE(q.select(1000));
    CHECK_EQ(q.test_id(), 3);
    CHECK(q.mode() == SequencerMode::kHold);
}

LUMEN_TEST(sequencer, cycle_resumes_from_the_held_test) {
    Sequencer q;
    q.select(6);
    q.cycle();
    CHECK(q.mode() == SequencerMode::kCycle);
    const std::uint32_t ms = test_info(6)->phase_ms;
    const TickResult r = q.tick(ms);
    CHECK(r.test_changed);
    CHECK_EQ(q.test_id(), 7);
}

LUMEN_TEST(sequencer, cycling_from_the_last_test_wraps) {
    Sequencer q;
    q.select(kLastTestId);
    q.cycle();
    const TestInfo* t = test_info(kLastTestId);
    bool wrapped = false;
    for (int p = 0; p < t->phase_count + 1; ++p) {
        const TickResult r = q.tick(t->phase_ms);
        if (r.wrapped) {
            wrapped = true;
            break;
        }
    }
    CHECK(wrapped);
    CHECK_EQ(q.test_id(), kFirstTestId);
    CHECK_EQ(q.cycles_completed(), 1u);
}

LUMEN_TEST(sequencer, pause_freezes_test_and_phase) {
    Sequencer q;
    q.select(2);
    q.pause();
    CHECK(q.mode() == SequencerMode::kPaused);
    const std::uint32_t ms = test_info(2)->phase_ms;
    for (int i = 0; i < 10; ++i) {
        const TickResult r = q.tick(ms * 3);
        CHECK_FALSE(r.phase_changed);
        CHECK_FALSE(r.test_changed);
    }
    CHECK_EQ(q.test_id(), 2);
    CHECK_EQ(q.phase(), 0);
    CHECK_EQ(q.phase_elapsed_ms(), 0u);
}

LUMEN_TEST(sequencer, animated_tests_redraw_every_tick_even_when_paused) {
    Sequencer q;
    q.select(5);  // D05 is animated
    q.pause();
    const TickResult r = q.tick(16);
    CHECK(r.redraw);
    CHECK_FALSE(r.phase_changed);
    // Animation time still advances, so motion is visible while paused.
    CHECK_EQ(q.anim_ticks(), 16u);
    q.tick(16);
    CHECK_EQ(q.anim_ticks(), 32u);
}

LUMEN_TEST(sequencer, static_tests_do_not_accumulate_anim_ticks) {
    Sequencer q;
    q.select(1);
    q.tick(100);
    q.tick(100);
    CHECK_EQ(q.anim_ticks(), 0u);
}

LUMEN_TEST(sequencer, phase_is_always_within_the_tests_phase_count) {
    // Long randomised walk: whatever the tick pattern, phase must stay a legal
    // index, because callers use it to index pattern tables.
    Sequencer q;
    std::uint32_t seed = 12345;
    for (int i = 0; i < 200000; ++i) {
        seed = seed * 1103515245u + 12345u;
        const std::uint32_t dt = (seed >> 16) % 400u;
        switch ((seed >> 8) & 63u) {
            case 1: q.select(static_cast<int>(1 + (seed % 7u))); break;
            case 2: q.cycle(); break;
            case 3: q.pause(); break;
            default: break;
        }
        q.tick(dt);
        CHECK_GE(q.test_id(), kFirstTestId);
        CHECK_LE(q.test_id(), kLastTestId);
        CHECK_GE(q.phase(), 0);
        CHECK_LT(q.phase(), test_info(q.test_id())->phase_count);
    }
}

LUMEN_TEST(sequencer, info_matches_the_current_test) {
    Sequencer q;
    for (int id = kFirstTestId; id <= kLastTestId; ++id) {
        q.select(id);
        CHECK_EQ(q.info().id, id);
        CHECK_EQ(q.info().phase_count, test_info(id)->phase_count);
    }
}
