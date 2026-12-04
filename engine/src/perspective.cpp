// SPDX-License-Identifier: MIT
#include "lumen/perspective.h"

namespace lumen {
namespace {

int clampi(int v, int lo, int hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}

// Linear interpolation with round-half-up, on integers only.
int lerp_round(int a, int b, int num, int den) {
    if (den == 0) {
        return a;
    }
    const int span = b - a;
    const int half = den / 2;
    if (span >= 0) {
        return a + (span * num + half) / den;
    }
    return a - ((-span) * num + half) / den;
}

}  // namespace

void Perspective::configure(const PerspectiveConfig& cfg) {
    if (!cfg.valid()) {
        return;   // keep the previous configuration rather than divide by zero
    }
    cfg_ = cfg;
    reset();
}

void Perspective::set_enabled(bool on) {
    cfg_.enabled = on;
    reset();
}

void Perspective::reset() {
    seeded_ = false;
    current_h_ = kCharSrcHeight;
    changes_ = 0;
    suppressed_ = 0;
}

int Perspective::rows_per_step() const {
    const int steps = height_steps();
    if (steps <= 1) {
        return cfg_.near_y - cfg_.far_y;
    }
    return (cfg_.near_y - cfg_.far_y) / (steps - 1);
}

int Perspective::ideal_height(int ground_y) const {
    // Disabled means the authored size, exactly. "Preserve the existing
    // unscaled behaviour when perspective is disabled" is a requirement, and
    // the cheapest way to honour it is to return the same constant the
    // unscaled path uses rather than a scale that happens to round to it.
    if (!cfg_.enabled) {
        return kCharSrcHeight;
    }

    const int y = clampi(ground_y, cfg_.far_y, cfg_.near_y);
    const int u = clampi(cfg_.unity_y, cfg_.far_y, cfg_.near_y);

    // TWO SEGMENTS, hinged on the measured unity depth.
    //
    // A single line from min_height at far_y to max_height at near_y would
    // NOT pass through the authored height at the door's threshold unless the
    // door happened to sit exactly at the midpoint - and it does not: y=243 is
    // 50 rows below far_y=193 and 193 rows above near_y=436, so a single line
    // would put the character at about 44 px at the door instead of 48. The
    // one figure here that is measured would be the one the curve missed.
    if (y <= u) {
        if (u == cfg_.far_y) {
            return clampi(kCharSrcHeight, cfg_.min_height, cfg_.max_height);
        }
        return clampi(lerp_round(cfg_.min_height, kCharSrcHeight,
                                 y - cfg_.far_y, u - cfg_.far_y),
                      cfg_.min_height, cfg_.max_height);
    }
    if (cfg_.near_y == u) {
        return clampi(kCharSrcHeight, cfg_.min_height, cfg_.max_height);
    }
    return clampi(lerp_round(kCharSrcHeight, cfg_.max_height,
                             y - u, cfg_.near_y - u),
                  cfg_.min_height, cfg_.max_height);
}

int Perspective::displayed_height(int ground_y) {
    const int want = ideal_height(ground_y);

    if (!cfg_.enabled) {
        // Not just a shortcut: while disabled the hysteresis must not
        // accumulate state, or re-enabling it would start from a stale height.
        current_h_ = want;
        seeded_ = true;
        return current_h_;
    }

    if (!seeded_) {
        current_h_ = want;
        seeded_ = true;
        return current_h_;
    }
    if (want == current_h_) {
        return current_h_;
    }

    // HYSTERESIS, in ground rows rather than in heights.
    //
    // The question is not "is the ideal height different" - it will be,
    // repeatedly, for a character standing on a boundary - but "has the
    // character moved far enough to justify a different size". So: find how far
    // past the boundary into the new height's band the character now is, and
    // require that to exceed the margin.
    //
    // Measured in ROWS because that is what the owner sees. A character
    // drifting one pixel back and forth across a boundary would otherwise
    // flicker between 47 and 48 px every update, which is exactly the
    // oscillation the brief forbids.
    if (cfg_.hysteresis_rows > 0) {
        const int dir = (want > current_h_) ? 1 : -1;
        // Walk back from the character's position towards the previous band;
        // if the ideal height is still the new one `hysteresis_rows` away, the
        // move is real rather than a jitter on the boundary.
        const int probe = ground_y - dir * cfg_.hysteresis_rows;
        if (ideal_height(probe) == current_h_) {
            ++suppressed_;
            return current_h_;
        }
    }

    // Move ONE step at a time, never jumping several heights in one update.
    // A teleport - a reset, or a scenario change - is the caller's business to
    // follow with reset(), and a walking character never covers more than one
    // height band per update at any plausible speed.
    current_h_ += (want > current_h_) ? 1 : -1;
    ++changes_;
    return current_h_;
}

}  // namespace lumen
