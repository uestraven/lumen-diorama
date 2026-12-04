// SPDX-License-Identifier: MIT
#include "lumen/character_walk.h"

namespace lumen {
namespace {

// Integer square root of a 64-bit value, for the ground distance of a step.
// No floating point anywhere in the render or simulation path.
std::uint64_t isqrt64(std::uint64_t v) {
    if (v == 0) {
        return 0;
    }
    std::uint64_t x = v;
    std::uint64_t y = (x + 1) / 2;
    while (y < x) {
        x = y;
        y = (x + v / x) / 2;
    }
    return x;
}

std::uint64_t u64abs(std::int64_t v) {
    return v < 0 ? static_cast<std::uint64_t>(-v) : static_cast<std::uint64_t>(v);
}

}  // namespace

void CharacterWalk::configure(const WalkConfig& cfg) {
    if (!cfg.valid()) {
        return;   // keep the previous configuration rather than divide by zero
    }
    cfg_ = cfg;
    phase_carry_q8_ = 0;
}

void CharacterWalk::reset(std::int32_t x88, std::int32_t y88) {
    reset(x88, y88, facing_);
}

void CharacterWalk::reset(std::int32_t x88, std::int32_t y88, Facing face) {
    x_ = x88;
    y_ = y88;
    vx_ = 0;
    vy_ = 0;
    xr_ = 0;
    yr_ = 0;
    facing_ = face;
    walking_ = false;
    phase_ = 0;
    distance_q8_ = 0;
    phase_carry_q8_ = 0;
    still_us_ = 0;
    for (int i = 0; i < kFacingCount; ++i) {
        pending_q8_[i] = 0;
    }
    advances_ = 0;
    skipped_ = 0;
    facing_changes_ = 0;
    facing_suppressed_ = 0;
}

void CharacterWalk::set_velocity(std::int32_t vx88_per_s, std::int32_t vy88_per_s) {
    vx_ = vx88_per_s;
    vy_ = vy88_per_s;
}

std::int32_t CharacterWalk::reference_speed(Facing face) const {
    // stride px per cycle_ms, expressed as 8.8 px per second.
    const std::int64_t stride_q8 =
        static_cast<std::int64_t>(cfg_.stride_px[static_cast<int>(face)]) * kObjOne;
    return static_cast<std::int32_t>((stride_q8 * 1000) / cfg_.cycle_ms);
}

void CharacterWalk::set_speed_along(Facing face, std::int32_t speed88_per_s) {
    switch (face) {
        case Facing::kDown:  set_velocity(0, speed88_per_s); break;
        case Facing::kUp:    set_velocity(0, -speed88_per_s); break;
        case Facing::kRight: set_velocity(speed88_per_s, 0); break;
        case Facing::kLeft:  set_velocity(-speed88_per_s, 0); break;
    }
}

std::int32_t CharacterWalk::max_slide_q8(Facing face) const {
    // One frame's dwell covers stride / walk_rows pixels of ground. A planted
    // foot is drawn at a fixed pixel for that whole dwell, so that distance is
    // the slide. Exact, and deliberately not rounded down to a comforting zero.
    const std::int64_t stride_q8 =
        static_cast<std::int64_t>(cfg_.stride_px[static_cast<int>(face)]) * kObjOne;
    return static_cast<std::int32_t>(stride_q8 / kWalkRows);
}

int CharacterWalk::row() const {
    // Idle is row 0; the walk cycle occupies rows 1..8. A stopped character
    // shows idle, and its retained phase_ is what lets it resume mid-gait.
    return walking_ ? (1 + phase_) : kIdleRow;
}

void CharacterWalk::update_facing(std::int32_t dx88, std::int32_t dy88) {
    // GROUND deltas, never screen deltas - risk R37. With no perspective
    // scaling the two are equal today, and this must not start depending on
    // that.
    //
    // The dominant axis wins, so a diagonal path picks one facing rather than
    // alternating. Ties keep the current facing: a character walking exactly
    // diagonally should not flicker between two columns at the tie point.
    const std::int32_t adx = dx88 < 0 ? -dx88 : dx88;
    const std::int32_t ady = dy88 < 0 ? -dy88 : dy88;
    if (adx == 0 && ady == 0) {
        return;
    }
    Facing want = facing_;
    if (adx > ady) {
        want = dx88 > 0 ? Facing::kRight : Facing::kLeft;
    } else if (ady > adx) {
        want = dy88 > 0 ? Facing::kDown : Facing::kUp;
    } else {
        // Exactly diagonal. Keep the current facing if it is one of the two
        // candidates, so a 45-degree path does not oscillate.
        const bool cur_is_h = facing_ == Facing::kLeft || facing_ == Facing::kRight;
        const bool cur_is_v = facing_ == Facing::kDown || facing_ == Facing::kUp;
        if (cur_is_h) {
            want = dx88 > 0 ? Facing::kRight : Facing::kLeft;
        } else if (cur_is_v) {
            want = dy88 > 0 ? Facing::kDown : Facing::kUp;
        }
    }
    if (want == facing_) {
        for (int i = 0; i < kFacingCount; ++i) {
            pending_q8_[i] = 0;
        }
        return;
    }

    // HYSTERESIS. The character must accumulate real ground distance in the new
    // direction before the sprite turns. Distance rather than time, so a fast
    // flick and a slow drift are judged by the same yardstick.
    const int wi = static_cast<int>(want);
    const std::int32_t step = (adx > ady) ? adx : ady;
    pending_q8_[wi] += step;
    for (int i = 0; i < kFacingCount; ++i) {
        if (i != wi) {
            pending_q8_[i] = 0;
        }
    }
    if (pending_q8_[wi] >= cfg_.hysteresis_q8) {
        facing_ = want;
        ++facing_changes_;
        for (int i = 0; i < kFacingCount; ++i) {
            pending_q8_[i] = 0;
        }
    } else {
        ++facing_suppressed_;
    }
}

void CharacterWalk::set_perspective_scale(std::int32_t scale_q8) {
    // A zero or negative scale would stop the character dead and divide by zero
    // in the phase. Refused; the previous scale stands.
    if (scale_q8 <= 0) {
        return;
    }
    scale_q8_ = scale_q8;
}

void CharacterWalk::accumulate_phase(std::uint64_t moved_q8) {
    // DISTANCE-DRIVEN. One walk row per (stride / kWalkRows) of ground, using
    // the stride of the CURRENT facing, so turning a corner does not jump the
    // gait: the per-direction strides differ precisely so that the cadence does
    // not.
    std::uint64_t per_row =
        (static_cast<std::uint64_t>(cfg_.stride_px[static_cast<int>(facing_)]) * kObjOne)
        / kWalkRows;
    if (scale_q8_ != kObjOne) {
        // The stride in SCREEN pixels shrinks with distance exactly as the
        // sprite does, so the phase still advances once per world stride.
        per_row = (per_row * static_cast<std::uint64_t>(scale_q8_)) / kObjOne;
    }
    if (per_row == 0) {
        return;
    }
    phase_carry_q8_ += moved_q8;
    int steps = 0;
    while (phase_carry_q8_ >= per_row) {
        phase_carry_q8_ -= per_row;
        ++steps;
    }
    if (steps == 0) {
        return;
    }
    ++advances_;
    if (steps > 1) {
        // The update covered more than one frame's worth of distance, so poses
        // between the old and new row were never displayed. Counted, not
        // smoothed away - repeated and skipped poses are both reported rather
        // than treated as defects.
        skipped_ += static_cast<std::uint32_t>(steps - 1);
    }
    phase_ = (phase_ + steps) % kWalkRows;
}

void CharacterWalk::advance(std::uint32_t dt_us) {
    if (dt_us == 0 || !cfg_.valid()) {
        return;
    }

    const bool commanded = (vx_ != 0 || vy_ != 0);

    // Position integration, in 8.8 px, from 8.8 px/s and microseconds.
    // The remainder is carried, so a thousand 33 ms updates cover exactly the
    // distance one 33 s update would - truncating each step would lose up to a
    // pixel per second at this scale.
    if (scale_q8_ == kObjOne) {
        xr_ += static_cast<std::int64_t>(vx_) * dt_us;
        yr_ += static_cast<std::int64_t>(vy_) * dt_us;
    } else {
        // Scaled SCREEN velocity. The remainder carry is applied after the
        // scaling, so a distant character's sub-pixel motion is not lost to
        // truncation either.
        xr_ += (static_cast<std::int64_t>(vx_) * scale_q8_ / kObjOne) * dt_us;
        yr_ += (static_cast<std::int64_t>(vy_) * scale_q8_ / kObjOne) * dt_us;
    }
    const std::int64_t kUsPerS = 1000000;
    std::int64_t dx = xr_ / kUsPerS;
    std::int64_t dy = yr_ / kUsPerS;
    xr_ -= dx * kUsPerS;
    yr_ -= dy * kUsPerS;

    if (dx != 0 || dy != 0) {
        x_ += static_cast<std::int32_t>(dx);
        y_ += static_cast<std::int32_t>(dy);
        update_facing(static_cast<std::int32_t>(dx), static_cast<std::int32_t>(dy));
        // Euclidean ground distance. For an axis-aligned route this is just
        // |dx| or |dy|; the general form is here because a route that curves
        // must not accumulate phase faster than it travels.
        const std::uint64_t adx = u64abs(dx);
        const std::uint64_t ady = u64abs(dy);
        std::uint64_t moved;
        if (adx == 0) {
            moved = ady;
        } else if (ady == 0) {
            moved = adx;
        } else {
            moved = isqrt64(adx * adx + ady * ady);
        }
        distance_q8_ += moved;
        if (commanded) {
            walking_ = true;
            still_us_ = 0;
            accumulate_phase(moved);
        }
    }

    if (!commanded) {
        // NATURAL STOP. The gait is not abandoned the instant the velocity
        // reaches zero: a brief pause between route segments should not blink
        // through idle. After settle_ms the character returns to idle, and
        // phase_ is RETAINED so resuming continues the cycle rather than
        // restarting it at the same foot every time.
        if (still_us_ > 0xFFFFFFFFu - dt_us) {
            still_us_ = 0xFFFFFFFFu;
        } else {
            still_us_ += dt_us;
        }
        if (walking_ && still_us_ >= cfg_.settle_ms * 1000u) {
            walking_ = false;
        }
        phase_carry_q8_ = 0;
    }
}

}  // namespace lumen
