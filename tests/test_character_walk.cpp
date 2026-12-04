// SPDX-License-Identifier: MIT
// CH02 Traveler locomotion. The properties the owner's brief asks for, each
// asserted rather than described.
#include <cstdint>

#include "lumen/character_walk.h"
#include "lumen_test.h"

using namespace lumen;

namespace {

WalkConfig approved() {
    WalkConfig c;
    c.cycle_ms = 1200;                       // the approved cadence reference
    c.stride_px[0] = 14;                     // down
    c.stride_px[1] = 40;                     // left
    c.stride_px[2] = 40;                     // right
    c.stride_px[3] = 12;                     // up
    return c;
}

// One 30 FPS update.
constexpr std::uint32_t kTick = 33333;

constexpr std::int32_t fx_i(int px) { return px * kObjOne; }

}  // namespace

LUMEN_TEST(character_walk, the_atlas_geometry_matches_the_approved_delivery) {
    // Independently verified against the delivered frames: 4 columns in the
    // order down, left, right, up; 9 rows; row 0 is idle in every column.
    CHECK_EQ(kFacingCount, 4);
    CHECK_EQ(kRowsPerDirection, 9);
    CHECK_EQ(kWalkRows, 8);
    CHECK_EQ(kIdleRow, 0);
    CHECK_EQ(static_cast<int>(Facing::kDown), 0);
    CHECK_EQ(static_cast<int>(Facing::kLeft), 1);
    CHECK_EQ(static_cast<int>(Facing::kRight), 2);
    CHECK_EQ(static_cast<int>(Facing::kUp), 3);

    // The source rectangle for each cell of the 128x432 atlas.
    CHECK(character_src_rect(Facing::kDown, 0, 32, 48) == (Rect{0, 0, 32, 48}));
    CHECK(character_src_rect(Facing::kLeft, 0, 32, 48) == (Rect{32, 0, 32, 48}));
    CHECK(character_src_rect(Facing::kRight, 0, 32, 48) == (Rect{64, 0, 32, 48}));
    CHECK(character_src_rect(Facing::kUp, 0, 32, 48) == (Rect{96, 0, 32, 48}));
    // Last walk row of the last column must be the final cell of the atlas.
    const Rect last = character_src_rect(Facing::kUp, 8, 32, 48);
    CHECK(last == (Rect{96, 384, 32, 48}));
    CHECK_EQ(last.right(), 128);
    CHECK_EQ(last.bottom(), 432);
}

LUMEN_TEST(character_walk, every_one_of_the_36_frames_is_selectable_and_distinct) {
    // All 36 cells must be addressable, and no two facings or rows may resolve
    // to the same rectangle - a mapping bug that collapsed two frames would
    // otherwise be invisible.
    Rect seen[kFacingCount * kRowsPerDirection];
    int n = 0;
    for (int f = 0; f < kFacingCount; ++f) {
        for (int r = 0; r < kRowsPerDirection; ++r) {
            const Rect q = character_src_rect(static_cast<Facing>(f), r, 32, 48);
            CHECK(q.x >= 0 && q.right() <= 128);
            CHECK(q.y >= 0 && q.bottom() <= 432);
            for (int k = 0; k < n; ++k) {
                CHECK_FALSE(seen[k] == q);
            }
            seen[n++] = q;
        }
    }
    CHECK_EQ(n, 36);
}

LUMEN_TEST(character_walk, the_reference_speed_makes_the_cadence_correct) {
    CharacterWalk w;
    w.configure(approved());
    // 40 px per 1,200 ms = 33.33 px/s, which the motion study records as 100
    // steps/min at the approved stride.
    const std::int32_t right = w.reference_speed(Facing::kRight);
    CHECK_EQ(right, (40 * 256 * 1000) / 1200);
    CHECK_EQ(right >> 8, 33);
    // Vertical strides are shorter, so the SPEED is lower and the cadence is
    // the same. That is the whole reason the strides differ.
    CHECK_EQ(w.reference_speed(Facing::kDown), (14 * 256 * 1000) / 1200);
    CHECK_EQ(w.reference_speed(Facing::kUp), (12 * 256 * 1000) / 1200);
    CHECK(w.reference_speed(Facing::kDown) < right);
}

LUMEN_TEST(character_walk, one_cycle_of_walking_covers_exactly_one_stride) {
    // The cadence claim, checked end to end: walking at the reference speed for
    // cycle_ms must cover stride_px and return the gait to where it started.
    for (int f = 0; f < kFacingCount; ++f) {
        const Facing face = static_cast<Facing>(f);
        CharacterWalk w;
        w.configure(approved());
        w.reset(100 * kObjOne, 100 * kObjOne, face);
        w.set_speed_along(face, w.reference_speed(face));
        // 1,200 ms in 1 ms steps, so integration error cannot hide in one big
        // step.
        for (int i = 0; i < 1200; ++i) {
            w.advance(1000);
        }
        const int stride = approved().stride_px[f];
        const std::uint64_t want = static_cast<std::uint64_t>(stride) * kObjOne;
        const std::uint64_t got = w.distance_q8();
        // Within one 8.8 unit: 1/256 px over a whole cycle.
        CHECK(got + 1 >= want && got <= want + 1);
        // Eight rows advanced, so the phase is back at its start - OR one row
        // short, because the reference speed is not exactly representable in
        // 8.8 px/s. See the_reference_speed_is_not_exactly_representable.
        CHECK(w.walk_phase() == 0 || w.walk_phase() == kWalkRows - 1);
        CHECK(w.walking());
    }
}

LUMEN_TEST(character_walk, the_reference_speed_is_not_exactly_representable) {
    // 40 px per 1,200 ms is 33.333... px/s, and 8.8 fixed point cannot hold it:
    // 40 * 256 * 1000 / 1200 = 8533.33 truncates to 8533. So a character
    // walking at "the reference speed" for exactly one cycle covers 10,239 of
    // 10,240 units and the gait finishes ONE ROW SHORT of a whole cycle.
    //
    // Recorded rather than rounded away, because it is the kind of thing that
    // looks like a phase bug later. Quantified: a shortfall of 1 part in
    // 10,240 - 0.0098% - which is 0.35 s of cadence drift per hour of
    // continuous walking, and invisible at 5 px per row.
    //
    // It cannot be fixed by rounding the speed: 8534 would overshoot instead.
    // Fixing it properly would mean a wider fixed-point velocity, which is not
    // worth 0.0098% on a diorama.
    CharacterWalk w;
    w.configure(approved());
    const std::int32_t speed = w.reference_speed(Facing::kRight);
    CHECK_EQ(speed, 8533);
    // The exact value would be 8533.33...
    CHECK(static_cast<std::int64_t>(speed) * 1200 < 40LL * kObjOne * 1000);
    CHECK(static_cast<std::int64_t>(speed + 1) * 1200 > 40LL * kObjOne * 1000);

    w.reset(0, 0, Facing::kRight);
    w.set_speed_along(Facing::kRight, speed);
    for (int i = 0; i < 1200; ++i) {
        w.advance(1000);
    }
    // One unit short of a stride, so seven rows rather than eight.
    CHECK_EQ(w.distance_q8(), 40u * kObjOne - 1u);
    CHECK_EQ(w.walk_phase(), kWalkRows - 1);

    // Walking one unit further completes the cycle, which proves the phase
    // arithmetic itself is exact: 8 rows x (stride/8) == stride.
    w.set_speed_along(Facing::kRight, 1 * kObjOne);
    w.advance(4000);
    CHECK_EQ(w.walk_phase(), 0);
}

LUMEN_TEST(character_walk, the_phase_is_driven_by_DISTANCE_not_by_time) {
    // THE decision this encodes. Two characters walk for the same DURATION at
    // different speeds: the one that covered more ground must be further
    // through its gait. A time-driven cycle would put them in the same pose.
    CharacterWalk slow, fast;
    slow.configure(approved());
    fast.configure(approved());
    slow.reset(0, 0, Facing::kRight);
    fast.reset(0, 0, Facing::kRight);
    slow.set_speed_along(Facing::kRight, fast.reference_speed(Facing::kRight) / 4);
    fast.set_speed_along(Facing::kRight, fast.reference_speed(Facing::kRight));
    for (int i = 0; i < 300; ++i) {
        slow.advance(1000);
        fast.advance(1000);
    }
    CHECK(fast.distance_q8() > slow.distance_q8());
    CHECK(fast.walk_phase() != slow.walk_phase());
    // And the converse: equal DISTANCE gives equal phase, whatever the time
    // taken to cover it.
    CharacterWalk a, b;
    a.configure(approved());
    b.configure(approved());
    a.reset(0, 0, Facing::kRight);
    b.reset(0, 0, Facing::kRight);
    a.set_speed_along(Facing::kRight, 20 * kObjOne);
    b.set_speed_along(Facing::kRight, 40 * kObjOne);
    for (int i = 0; i < 200; ++i) {
        a.advance(2000);     // 400 ms total
    }
    for (int i = 0; i < 200; ++i) {
        b.advance(1000);     // 200 ms total, same distance
    }
    CHECK_EQ(a.distance_q8(), b.distance_q8());
    CHECK_EQ(a.walk_phase(), b.walk_phase());
}

LUMEN_TEST(character_walk, stopping_mid_stride_freezes_the_gait_and_resuming_continues_it) {
    CharacterWalk w;
    w.configure(approved());
    w.reset(0, 0, Facing::kRight);
    w.set_speed_along(Facing::kRight, w.reference_speed(Facing::kRight));
    for (int i = 0; i < 10; ++i) {
        w.advance(kTick);
    }
    const int mid = w.walk_phase();
    CHECK(w.walking());

    // Stop. The gait must NOT keep pedalling, and must not snap to idle
    // instantly either.
    w.set_velocity(0, 0);
    w.advance(1000);                      // 1 ms of stillness
    CHECK(w.walking());                   // still inside settle_ms
    CHECK_EQ(w.walk_phase(), mid);
    for (int i = 0; i < 20; ++i) {
        w.advance(kTick);                 // well past settle_ms
    }
    CHECK_FALSE(w.walking());
    CHECK_EQ(w.row(), kIdleRow);
    CHECK_EQ(w.walk_phase(), mid);        // RETAINED

    // Resume: the cycle continues from where it stopped.
    w.set_speed_along(Facing::kRight, w.reference_speed(Facing::kRight));
    w.advance(kTick);
    CHECK(w.walking());
    CHECK(w.row() != kIdleRow);
    CHECK(w.walk_phase() == mid || w.walk_phase() == (mid + 1) % kWalkRows);
}

LUMEN_TEST(character_walk, a_stationary_character_shows_idle_and_never_advances) {
    CharacterWalk w;
    w.configure(approved());
    w.reset(50 * kObjOne, 50 * kObjOne, Facing::kDown);
    CHECK_FALSE(w.walking());
    CHECK_EQ(w.row(), kIdleRow);
    for (int i = 0; i < 100; ++i) {
        w.advance(kTick);
    }
    CHECK_EQ(w.row(), kIdleRow);
    CHECK_EQ(w.distance_q8(), 0u);
    CHECK_EQ(w.phase_advances(), 0u);
    CHECK_EQ(w.px(), 50);
    CHECK_EQ(w.py(), 50);
}

LUMEN_TEST(character_walk, movement_is_independent_of_the_update_rate) {
    // The same elapsed time at 30 FPS, at 10 FPS and in one lump must land the
    // character in the same place. This is what "independent of display
    // refresh" means, and the remainder carry is what makes it true.
    const std::int32_t speed = 40 * kObjOne;   // 40 px/s
    CharacterWalk a, b, c;
    for (CharacterWalk* w : {&a, &b, &c}) {
        w->configure(approved());
        w->reset(0, 0, Facing::kRight);
        w->set_speed_along(Facing::kRight, speed);
    }
    for (int i = 0; i < 300; ++i) {
        a.advance(3333);     // ~300 FPS, 999.9 ms
    }
    for (int i = 0; i < 30; ++i) {
        b.advance(33333);    // 30 FPS, 999.99 ms
    }
    for (int i = 0; i < 10; ++i) {
        c.advance(100000);   // 10 FPS, 1000 ms
    }
    // All three covered ~1 s at 40 px/s, so ~40 px. Within a pixel of each
    // other, and of the exact answer.
    CHECK(a.px() >= 39 && a.px() <= 40);
    CHECK(b.px() >= 39 && b.px() <= 40);
    CHECK_EQ(c.px(), 40);
    CHECK(b.px() == c.px() || b.px() + 1 == c.px());
}

LUMEN_TEST(character_walk, subpixel_motion_accumulates_and_does_not_truncate_away) {
    // At 1 px/s with 33 ms updates each step is 0.033 px. A renderer that
    // truncated per update would never move at all.
    CharacterWalk w;
    w.configure(approved());
    w.reset(0, 0, Facing::kRight);
    w.set_speed_along(Facing::kRight, 1 * kObjOne);
    for (int i = 0; i < 30; ++i) {
        w.advance(kTick);
    }
    CHECK_EQ(w.px(), 0);                 // not a whole pixel yet
    CHECK(w.x() > 0);                    // but it HAS moved, sub-pixel
    for (int i = 0; i < 30; ++i) {
        w.advance(kTick);
    }
    CHECK_EQ(w.px(), 1);                 // ~2 s at 1 px/s
    CHECK(w.distance_q8() > 0u);
}

LUMEN_TEST(character_walk, direction_hysteresis_suppresses_a_flicker_and_allows_a_real_turn) {
    WalkConfig cfg = approved();
    cfg.hysteresis_q8 = 4 * kObjOne;     // 4 px of ground before turning
    CharacterWalk w;
    w.configure(cfg);
    w.reset(0, 0, Facing::kRight);

    // A brief sideways nudge: less ground than the threshold, so the facing
    // must NOT change.
    w.set_velocity(0, 20 * kObjOne);     // downward
    w.advance(50000);                    // 50 ms -> 1 px
    CHECK_EQ(static_cast<int>(w.facing()), static_cast<int>(Facing::kRight));
    CHECK(w.facing_suppressed() > 0u);
    CHECK_EQ(w.facing_changes(), 0u);

    // Back to the original direction: the pending accumulation must be
    // discarded, not banked.
    w.set_speed_along(Facing::kRight, 40 * kObjOne);
    w.advance(100000);
    CHECK_EQ(static_cast<int>(w.facing()), static_cast<int>(Facing::kRight));
    CHECK_EQ(w.facing_changes(), 0u);

    // A real turn: sustained movement past the threshold.
    w.set_velocity(0, 40 * kObjOne);
    for (int i = 0; i < 10; ++i) {
        w.advance(kTick);
    }
    CHECK_EQ(static_cast<int>(w.facing()), static_cast<int>(Facing::kDown));
    CHECK_EQ(w.facing_changes(), 1u);
}

LUMEN_TEST(character_walk, hysteresis_compares_ground_distance_not_elapsed_time) {
    // Two characters turn through the same ANGLE; one moves slowly and one
    // quickly. The threshold is a distance, so the fast one turns sooner in
    // time and both turn after the same travel. A time threshold would let a
    // slow drift turn the sprite after no real movement at all.
    WalkConfig cfg = approved();
    cfg.hysteresis_q8 = 5 * kObjOne;
    CharacterWalk slow, fast;
    slow.configure(cfg);
    fast.configure(cfg);
    slow.reset(0, 0, Facing::kRight);
    fast.reset(0, 0, Facing::kRight);
    slow.set_velocity(0, 5 * kObjOne);    // 5 px/s downward
    fast.set_velocity(0, 50 * kObjOne);   // 50 px/s downward

    // 200 ms: the fast one has covered 10 px and must have turned; the slow one
    // has covered 1 px and must not.
    for (int i = 0; i < 200; ++i) {
        slow.advance(1000);
        fast.advance(1000);
    }
    CHECK_EQ(static_cast<int>(fast.facing()), static_cast<int>(Facing::kDown));
    CHECK_EQ(static_cast<int>(slow.facing()), static_cast<int>(Facing::kRight));

    // Give the slow one the same DISTANCE and it turns too.
    for (int i = 0; i < 2000; ++i) {
        slow.advance(1000);
    }
    CHECK_EQ(static_cast<int>(slow.facing()), static_cast<int>(Facing::kDown));
}

LUMEN_TEST(character_walk, an_exactly_diagonal_path_does_not_oscillate) {
    CharacterWalk w;
    w.configure(approved());
    w.reset(0, 0, Facing::kRight);
    w.set_velocity(30 * kObjOne, 30 * kObjOne);   // perfect diagonal
    for (int i = 0; i < 60; ++i) {
        w.advance(kTick);
    }
    // Two seconds of exactly diagonal travel. The facing must have settled on
    // one of the two candidates and stayed there.
    CHECK_EQ(static_cast<int>(w.facing()), static_cast<int>(Facing::kRight));
    CHECK_EQ(w.facing_changes(), 0u);
}

LUMEN_TEST(character_walk, turning_a_corner_keeps_the_cadence_rather_than_the_speed) {
    // The strides differ per direction so the CADENCE does not. Walking one
    // cycle's worth of time in each direction at that direction's reference
    // speed must advance the gait by the same eight rows, despite covering
    // 40 px one way and 14 px the other.
    CharacterWalk w;
    w.configure(approved());
    w.reset(200 * kObjOne, 200 * kObjOne, Facing::kRight);

    w.set_speed_along(Facing::kRight, w.reference_speed(Facing::kRight));
    for (int i = 0; i < 1200; ++i) {
        w.advance(1000);
    }
    const int phase_after_h = w.walk_phase();
    CHECK(phase_after_h == 0 || phase_after_h == kWalkRows - 1);
    const std::uint64_t after_h = w.distance_q8();

    w.set_speed_along(Facing::kDown, w.reference_speed(Facing::kDown));
    for (int i = 0; i < 1200; ++i) {
        w.advance(1000);
    }
    // Another whole cycle: the phase returns to where the first one left it,
    // give or take the one-row representability shortfall.
    const int phase_after_v = w.walk_phase();
    CHECK(phase_after_v == phase_after_h ||
          phase_after_v == (phase_after_h + kWalkRows - 1) % kWalkRows);
    const std::uint64_t vertical = w.distance_q8() - after_h;
    // Same cadence, less ground.
    CHECK(vertical < after_h);
    CHECK(vertical >= 13u * kObjOne && vertical <= 15u * kObjOne);
}

LUMEN_TEST(character_walk, foot_slide_is_bounded_reported_and_not_claimed_to_be_zero) {
    CharacterWalk w;
    w.configure(approved());
    // One frame's dwell covers stride/8 of ground, and a planted foot is drawn
    // at a fixed pixel for that dwell. 40/8 = 5.0 px; 14/8 = 1.75; 12/8 = 1.5.
    CHECK_EQ(w.max_slide_q8(Facing::kRight), (40 * kObjOne) / 8);
    CHECK_EQ(w.max_slide_q8(Facing::kRight) >> 8, 5);
    CHECK_EQ(w.max_slide_q8(Facing::kLeft) >> 8, 5);
    CHECK_EQ(w.max_slide_q8(Facing::kDown), (14 * kObjOne) / 8);
    CHECK_EQ(w.max_slide_q8(Facing::kUp), (12 * kObjOne) / 8);
    // It is NOT zero, and a shorter stride reduces it - the calibration lever
    // the diagnostic exposes.
    CHECK(w.max_slide_q8(Facing::kRight) > 0);
    WalkConfig shorter = approved();
    shorter.stride_px[2] = 24;
    CharacterWalk s;
    s.configure(shorter);
    CHECK(s.max_slide_q8(Facing::kRight) < w.max_slide_q8(Facing::kRight));
    CHECK_EQ(s.max_slide_q8(Facing::kRight) >> 8, 3);
}

LUMEN_TEST(character_walk, a_large_update_skips_poses_and_counts_them) {
    // At 10 FPS and the reference speed a 100 ms update covers 3.3 px against
    // 5 px per row, so no skip. Quadruple the speed and poses are passed over -
    // a stutter the average rate would hide, so it is counted.
    CharacterWalk w;
    w.configure(approved());
    w.reset(0, 0, Facing::kRight);
    w.set_speed_along(Facing::kRight, 4 * w.reference_speed(Facing::kRight));
    for (int i = 0; i < 10; ++i) {
        w.advance(100000);     // 100 ms steps: 13.3 px each, 5 px per row
    }
    CHECK(w.skipped_poses() > 0u);
    CHECK(w.phase_advances() > 0u);

    // At the reference speed and 30 FPS, nothing is skipped.
    CharacterWalk n;
    n.configure(approved());
    n.reset(0, 0, Facing::kRight);
    n.set_speed_along(Facing::kRight, n.reference_speed(Facing::kRight));
    for (int i = 0; i < 120; ++i) {
        n.advance(kTick);
    }
    CHECK_EQ(n.skipped_poses(), 0u);
    CHECK(n.phase_advances() > 0u);
}

LUMEN_TEST(character_walk, reset_clears_motion_but_a_bare_reset_keeps_the_facing) {
    CharacterWalk w;
    w.configure(approved());
    w.reset(0, 0, Facing::kLeft);
    w.set_speed_along(Facing::kLeft, 40 * kObjOne);
    for (int i = 0; i < 30; ++i) {
        w.advance(kTick);
    }
    CHECK(w.distance_q8() > 0u);
    // A reset must not spin the sprite round - a route restart should not look
    // like a turn.
    w.reset(10 * kObjOne, 20 * kObjOne);
    CHECK_EQ(static_cast<int>(w.facing()), static_cast<int>(Facing::kLeft));
    CHECK_EQ(w.px(), 10);
    CHECK_EQ(w.py(), 20);
    CHECK_EQ(w.distance_q8(), 0u);
    CHECK_EQ(w.walk_phase(), 0);
    CHECK_FALSE(w.walking());
    CHECK_EQ(w.phase_advances(), 0u);
    CHECK_EQ(w.skipped_poses(), 0u);
    CHECK_EQ(w.facing_changes(), 0u);
}

LUMEN_TEST(character_walk, a_rejected_configuration_leaves_the_previous_one_intact) {
    CharacterWalk w;
    w.configure(approved());
    const std::int32_t before = w.reference_speed(Facing::kRight);

    WalkConfig bad = approved();
    bad.cycle_ms = 0;                 // would divide by zero
    w.configure(bad);
    CHECK_EQ(w.reference_speed(Facing::kRight), before);

    WalkConfig bad2 = approved();
    bad2.stride_px[1] = 0;            // would divide by zero in the phase
    w.configure(bad2);
    CHECK_EQ(w.reference_speed(Facing::kRight), before);

    // And it still runs.
    w.reset(0, 0, Facing::kRight);
    w.set_speed_along(Facing::kRight, w.reference_speed(Facing::kRight));
    for (int i = 0; i < 40; ++i) {
        w.advance(kTick);
    }
    CHECK(w.walking());
}

LUMEN_TEST(character_walk, a_four_segment_route_walks_every_direction_deterministically) {
    // The pilot's shape, in miniature: four segments, one per direction, with
    // a stop between each. Deterministic, so a re-run is identical.
    CharacterWalk w;
    w.configure(approved());
    w.reset(240 * kObjOne, 300 * kObjOne, Facing::kDown);

    const Facing order[4] = {Facing::kRight, Facing::kDown, Facing::kLeft, Facing::kUp};
    bool seen[4] = {false, false, false, false};
    for (int seg = 0; seg < 4; ++seg) {
        w.set_speed_along(order[seg], w.reference_speed(order[seg]));
        for (int i = 0; i < 60; ++i) {
            w.advance(kTick);
        }
        seen[static_cast<int>(w.facing())] = true;
        CHECK(w.walking());
        // Stop and settle to idle between segments.
        w.set_velocity(0, 0);
        for (int i = 0; i < 20; ++i) {
            w.advance(kTick);
        }
        CHECK_FALSE(w.walking());
        CHECK_EQ(w.row(), kIdleRow);
    }
    for (int f = 0; f < 4; ++f) {
        CHECK(seen[f]);
    }

    // Re-running the identical sequence must reproduce the identical state.
    CharacterWalk again;
    again.configure(approved());
    again.reset(240 * kObjOne, 300 * kObjOne, Facing::kDown);
    for (int seg = 0; seg < 4; ++seg) {
        again.set_speed_along(order[seg], again.reference_speed(order[seg]));
        for (int i = 0; i < 60; ++i) {
            again.advance(kTick);
        }
        again.set_velocity(0, 0);
        for (int i = 0; i < 20; ++i) {
            again.advance(kTick);
        }
    }
    CHECK_EQ(again.x(), w.x());
    CHECK_EQ(again.y(), w.y());
    CHECK_EQ(again.walk_phase(), w.walk_phase());
    CHECK_EQ(static_cast<int>(again.facing()), static_cast<int>(w.facing()));
    CHECK_EQ(again.distance_q8(), w.distance_q8());
}

// --- CH02-P2: perspective-aware locomotion ------------------------------

LUMEN_TEST(character_walk, the_perspective_scale_is_applied_ONCE_so_the_cadence_holds) {
    // THE requirement of §9: apply the local scale to apparent screen speed,
    // to the projected stride and to the distance-driven phase - and do not
    // double-apply. The test of "once" is that the CADENCE is invariant while
    // the SCREEN DISTANCE scales.
    const std::int32_t half = kObjOne / 2;      // 50%
    CharacterWalk full, small;
    full.configure(approved());
    small.configure(approved());
    full.reset(0, 0, Facing::kRight);
    small.reset(0, 0, Facing::kRight);
    small.set_perspective_scale(half);
    full.set_speed_along(Facing::kRight, full.reference_speed(Facing::kRight));
    small.set_speed_along(Facing::kRight, small.reference_speed(Facing::kRight));

    for (int i = 0; i < 1200; ++i) {
        full.advance(1000);
        small.advance(1000);
    }
    // Half the screen distance...
    const std::uint64_t fd = full.distance_q8();
    const std::uint64_t sd = small.distance_q8();
    CHECK(sd * 2 >= fd - 4 && sd * 2 <= fd + 4);
    // ...and the SAME number of gait advances. That is the whole point.
    CHECK_EQ(small.walk_phase(), full.walk_phase());
    CHECK_EQ(small.phase_advances(), full.phase_advances());
    CHECK_EQ(small.skipped_poses(), full.skipped_poses());
}

LUMEN_TEST(character_walk, a_unity_scale_is_bit_identical_to_no_perspective) {
    // "Preserve the existing unscaled locomotion behaviour when perspective is
    // disabled." Asserted at the bit level, because a multiply-and-divide that
    // merely rounds to the same answer most of the time is not the same thing.
    CharacterWalk a, b;
    a.configure(approved());
    b.configure(approved());
    a.reset(fx_i(100), fx_i(200), Facing::kRight);
    b.reset(fx_i(100), fx_i(200), Facing::kRight);
    b.set_perspective_scale(kObjOne);
    CHECK_EQ(b.perspective_scale(), kObjOne);

    const Facing order[4] = {Facing::kRight, Facing::kDown, Facing::kLeft, Facing::kUp};
    for (int seg = 0; seg < 4; ++seg) {
        a.set_speed_along(order[seg], a.reference_speed(order[seg]));
        b.set_speed_along(order[seg], b.reference_speed(order[seg]));
        for (int i = 0; i < 97; ++i) {
            a.advance(kTick);
            b.advance(kTick);
        }
        a.set_velocity(0, 0);
        b.set_velocity(0, 0);
        for (int i = 0; i < 11; ++i) {
            a.advance(kTick);
            b.advance(kTick);
        }
    }
    CHECK_EQ(a.x(), b.x());
    CHECK_EQ(a.y(), b.y());
    CHECK_EQ(a.distance_q8(), b.distance_q8());
    CHECK_EQ(a.walk_phase(), b.walk_phase());
    CHECK_EQ(a.phase_advances(), b.phase_advances());
    CHECK_EQ(a.skipped_poses(), b.skipped_poses());
    CHECK_EQ(a.facing_changes(), b.facing_changes());
    CHECK_EQ(static_cast<int>(a.facing()), static_cast<int>(b.facing()));
}

LUMEN_TEST(character_walk, directional_stride_calibration_survives_perspective) {
    // "Retain independent directional stride calibration." The per-direction
    // ratios must be preserved under scaling, not flattened by it.
    WalkConfig cfg = approved();
    cfg.stride_px[2] = 35;            // the 35 px sideways candidate
    CharacterWalk w;
    w.configure(cfg);
    const std::int32_t r100 = w.reference_speed(Facing::kRight);
    const std::int32_t d100 = w.reference_speed(Facing::kDown);
    CHECK_EQ(r100, (35 * 256 * 1000) / 1200);
    // The reference speed is a property of the stride and cycle, NOT of the
    // perspective scale - the scale is applied when the velocity is
    // integrated, so the calibration figures stay readable.
    w.set_perspective_scale(kObjOne / 2);
    CHECK_EQ(w.reference_speed(Facing::kRight), r100);
    CHECK_EQ(w.reference_speed(Facing::kDown), d100);
    CHECK(r100 > d100);               // 35 px vs 14 px per cycle
}

LUMEN_TEST(character_walk, a_rejected_perspective_scale_leaves_the_previous_one) {
    CharacterWalk w;
    w.configure(approved());
    w.set_perspective_scale(kObjOne / 2);
    w.set_perspective_scale(0);       // would stop the character dead
    CHECK_EQ(w.perspective_scale(), kObjOne / 2);
    w.set_perspective_scale(-100);
    CHECK_EQ(w.perspective_scale(), kObjOne / 2);
    // And it still walks.
    w.reset(0, 0, Facing::kRight);
    w.set_speed_along(Facing::kRight, w.reference_speed(Facing::kRight));
    for (int i = 0; i < 60; ++i) {
        w.advance(kTick);
    }
    CHECK(w.walking());
    CHECK(w.distance_q8() > 0u);
}
