// SPDX-License-Identifier: MIT
// Project LUMEN - reusable character locomotion. No SDK headers; host-tested.
//
// WHAT THIS IS AND IS NOT
//
// It is the mechanism that turns "this character is moving in the world" into
// "this atlas row, facing this way, at this sub-pixel position". It is NOT
// behaviour: nothing here decides where to go, when to stop or what to do on
// arrival. A deterministic diagnostic route drives it today and a villager
// simulation will drive it later, and neither belongs in the renderer.
//
// FIVE THINGS THE PROJECT ALREADY DECIDED, ENCODED HERE
//
// 1. THE ANIMATION PHASE IS DRIVEN BY GROUND DISTANCE, NOT BY TIME. A walk
//    cycle advances because the character covered a stride, so a character that
//    stops mid-stride freezes mid-stride instead of continuing to pedal. A
//    time-driven cycle skates whenever speed and cadence disagree.
//    M1A_MOTION_STUDY_04.md S4b.
//
// 2. PHASE IS ADJUSTED, POSITION NEVER IS. Nonuniform position steps would make
//    a character surge and hesitate eight times a cycle. The world moves
//    smoothly; the pose is sampled from it. M1A_MOTION_STUDY_04.md S4.
//
// 3. THE SIMULATION MOVES IN GROUND SPACE AND HYSTERESIS COMPARES GROUND
//    DELTAS. Comparing screen deltas would make facing depend on the
//    projection, which is risk R37.
//
// 4. THE ANCHOR IS THE GROUND PLANE, NOT THE LOWEST DRAWN ROW. No frame may
//    draw below it; lifted feet above it are correct anatomy. The delivered
//    artwork satisfies this: 18 of 36 frames reach row 46 and none goes below.
//    M1A_CHARACTER_CONTRACT.md S4, risk R36.
//
// 5. REPEATED RASTER POSES ARE PERMITTED AND REPORTED, NEVER TREATED AS
//    DEFECTS. At 5 px per frame on a 40 px stride, two consecutive updates can
//    land on one row, and that is the artwork's cadence rather than a fault.
//
// FOOT SLIDING IS BOUNDED, NOT ELIMINATED
//
// With discrete native-resolution frames the character translates continuously
// while a planted foot is drawn at a fixed pixel, so within one frame's dwell
// the foot slides by `stride / walk_frames` pixels - 5.0 px at the approved 40
// px stride. `max_slide_px()` reports it. Distance phasing REDUCES slide to one
// phase interval; it does not remove it, and nothing here claims otherwise.
#ifndef LUMEN_CHARACTER_WALK_H
#define LUMEN_CHARACTER_WALK_H

#include <cstdint>

#include "lumen/moving_object.h"

namespace lumen {

// Atlas column order, fixed by the approved artwork and by the importer's
// DIRECTIONS tuple. Independently verified against the delivered frames: column
// 0 is down, 1 left, 2 right, 3 up, and row 0 is idle in all four.
enum class Facing : std::uint8_t {
    kDown = 0,
    kLeft = 1,
    kRight = 2,
    kUp = 3,
};

constexpr int kFacingCount = 4;

// Rows per direction in the approved atlas: one idle plus eight walk frames.
constexpr int kIdleRow = 0;
constexpr int kWalkRows = 8;
constexpr int kRowsPerDirection = 1 + kWalkRows;

struct WalkConfig {
    // The approved cadence reference: one complete walk cycle per 1,200 ms at
    // the reference stride. An INITIAL ARTISTIC PROJECTION, not a physically
    // approved speed.
    std::uint32_t cycle_ms = 1200;

    // Ground distance covered by one full cycle, per facing, in whole pixels.
    // Vertical strides are shorter because vertical movement is foreshortened -
    // the cadence stays 1,200 ms and the SPEED differs, which is what keeps the
    // leg cycle looking the same in every direction.
    //
    // Initial projections: down 14, left 40, right 40, up 12.
    int stride_px[kFacingCount] = {14, 40, 40, 12};

    // Ground distance, in 8.8 px, that must accumulate in a new direction
    // before the facing changes. Without it a diagonal path flips the sprite
    // between two columns every few updates.
    std::int32_t hysteresis_q8 = 3 * 256;

    // How long the character must be stationary before it returns to idle.
    // Immediate return makes a brief pause look like a glitch; too long leaves
    // it mid-stride after it has plainly stopped.
    std::uint32_t settle_ms = 120;

    constexpr bool valid() const {
        if (cycle_ms == 0) {
            return false;
        }
        for (int i = 0; i < kFacingCount; ++i) {
            if (stride_px[i] <= 0) {
                return false;
            }
        }
        return hysteresis_q8 >= 0;
    }
};

// The locomotion state of one character.
//
// Position is 8.8 fixed point in GROUND pixels, which for this project equals
// screen pixels: there is no dynamic perspective scaling, by owner decision.
// The separation is kept anyway, because the phase accumulates ground distance
// and a future projection must not silently change what a stride means.
class CharacterWalk {
  public:
    void configure(const WalkConfig& cfg);
    const WalkConfig& config() const { return cfg_; }

    // Place the character and clear all motion state. Facing is preserved
    // unless `face` is given, so a reset does not spin the sprite round.
    void reset(std::int32_t x88, std::int32_t y88);
    void reset(std::int32_t x88, std::int32_t y88, Facing face);

    // The commanded ground velocity, 8.8 px per second. Zero means stop.
    // Behaviour sets this; locomotion decides what it looks like.
    void set_velocity(std::int32_t vx88_per_s, std::int32_t vy88_per_s);

    // Command a speed along the current facing, in 8.8 px/s. Convenience for a
    // route that walks in straight axis-aligned segments.
    void set_speed_along(Facing face, std::int32_t speed88_per_s);

    // The speed, in 8.8 px/s, at which `face` completes one cycle in cycle_ms.
    // This is the speed that makes the cadence correct for that direction.
    std::int32_t reference_speed(Facing face) const;

    // THE LOCAL PERSPECTIVE SCALE, 8.8 fixed point; kObjOne means 100%.
    //
    // APPLIED ONCE, TO TWO THINGS AT THE SAME TIME, which is what stops it
    // being double-applied:
    //
    //   the SCREEN velocity is multiplied by it - a character further away
    //   covers fewer screen pixels per second for the same walk;
    //
    //   the stride the gait phase is measured against is multiplied by it too -
    //   so the phase advances per unit of WORLD distance, not screen distance.
    //
    // The two cancel in the cadence: screen_speed / (stride * scale) ==
    // reference_speed / stride. A character walking away therefore slows down
    // on screen and keeps the same number of steps per second, which is what
    // perspective looks like. Scaling only one of them would either make
    // distant characters mince or make them glide.
    //
    // At exactly kObjOne the unscaled code paths are taken verbatim, so
    // behaviour with perspective disabled is bit-identical to before this
    // existed - asserted by the tests rather than assumed.
    void set_perspective_scale(std::int32_t scale_q8);
    std::int32_t perspective_scale() const { return scale_q8_; }

    // Advance the simulation by a real elapsed interval.
    //
    // PACED INDEPENDENTLY OF THE DISPLAY. The caller passes the measured
    // interval, so movement speed is the same whatever rate the loop achieves -
    // the same rule every animation in this project follows.
    void advance(std::uint32_t dt_us);

    std::int32_t x() const { return x_; }
    std::int32_t y() const { return y_; }
    int px() const { return x_ >> kObjShift; }
    int py() const { return y_ >> kObjShift; }

    Facing facing() const { return facing_; }
    bool walking() const { return walking_; }

    // The atlas row to display: 0 for idle, 1..8 for the walk cycle.
    int row() const;

    // The walk cycle's position, 0..kWalkRows-1. Meaningful only while walking;
    // it is RETAINED when the character stops, so resuming continues the gait
    // instead of restarting it.
    int walk_phase() const { return phase_; }

    // Ground distance travelled since the last reset, in 8.8 px. Cumulative and
    // monotonic - the figure the phase is derived from.
    std::uint64_t distance_q8() const { return distance_q8_; }

    // --- reporting, for the diagnostic console and the tests -------------

    // Worst-case foot slide for `face`, in 8.8 px: the ground distance covered
    // during one frame's dwell. NOT zero and not claimed to be.
    std::int32_t max_slide_q8(Facing face) const;

    // Phase advances since the last reset, and how many of them skipped a row
    // because the update interval covered more than one frame's worth of
    // distance. A skipped pose is a stutter an average rate hides.
    std::uint32_t phase_advances() const { return advances_; }
    std::uint32_t skipped_poses() const { return skipped_; }

    // Facing changes, and changes suppressed by hysteresis. The second figure
    // is the one that says whether the threshold is doing anything.
    std::uint32_t facing_changes() const { return facing_changes_; }
    std::uint32_t facing_suppressed() const { return facing_suppressed_; }

    // Fill a MovingObject's position from this state. The pivot, depth row and
    // layer stay the caller's business: locomotion does not own them.
    std::int32_t pool_x() const { return x_; }
    std::int32_t pool_y() const { return y_; }

  private:
    void update_facing(std::int32_t dx88, std::int32_t dy88);
    void accumulate_phase(std::uint64_t moved_q8);

    WalkConfig cfg_{};
    std::int32_t x_ = 0;
    std::int32_t y_ = 0;
    std::int32_t vx_ = 0;   // 8.8 px per second
    std::int32_t vy_ = 0;
    // Sub-microsecond remainder of the position integration, so a long run of
    // short updates does not lose distance to truncation.
    std::int64_t xr_ = 0;
    std::int64_t yr_ = 0;

    Facing facing_ = Facing::kDown;
    bool walking_ = false;
    int phase_ = 0;
    std::uint64_t distance_q8_ = 0;
    std::uint64_t phase_carry_q8_ = 0;   // distance not yet spent on a phase
    std::uint32_t still_us_ = 0;         // how long the velocity has been zero

    // Ground distance accumulated towards a facing change, per candidate.
    std::int32_t pending_q8_[kFacingCount] = {0, 0, 0, 0};

    std::uint32_t advances_ = 0;
    std::uint32_t skipped_ = 0;
    std::uint32_t facing_changes_ = 0;
    std::uint32_t facing_suppressed_ = 0;
    std::int32_t scale_q8_ = kObjOne;
};

// The atlas row/column for a facing and row index, as a frame index into a
// directions-across / frames-down sheet.
//
// `draw_asset_frame()` takes a source RECTANGLE, so this returns the rectangle
// rather than an index: the sheet is 4 columns wide and a frame is not the
// nth tile in reading order.
constexpr Rect character_src_rect(Facing face, int row, int frame_w, int frame_h) {
    return Rect{static_cast<int>(face) * frame_w, row * frame_h, frame_w, frame_h};
}

}  // namespace lumen

#endif  // LUMEN_CHARACTER_WALK_H
