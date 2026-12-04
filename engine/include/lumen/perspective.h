// SPDX-License-Identifier: MIT
// Project LUMEN - 2.5D character depth perspective. No SDK headers; host-tested.
//
// WHAT THIS IS
//
// A mapping from a character's GROUND-CONTACT Y to the height, in whole screen
// pixels, at which its sprite is drawn. Nothing more. There is no camera, no
// projection matrix, no 3D anything - the background is a fixed painting and the
// only thing that changes is how many pixels tall one sprite is.
//
// THE ONE MEASURED CALIBRATION POINT
//
// The cottage door in the approved background is 28 px wide and about 54 px
// tall from the arch crown to its threshold, and its threshold sits at
// **y = 243**. A cottage door of 1.9 m therefore gives **28.4 px/m** at that
// depth - and the project's character scale, derived independently from a 48 px
// sprite at 1.7 m, is **28.2 px/m**. They agree within 1%.
//
// So `anchor_y` is MEASURED: a character standing at the cottage door is drawn
// at exactly its authored size, 100%, 32 x 48.
//
// WHAT IS NOT MEASURED, AND MUST NOT BE PRESENTED AS IF IT WERE
//
// The GRADIENT. Calibrating a perspective curve needs two human-scale
// references at different depths, and this artwork offers one. Three attempts
// at a second failed and are recorded in docs/art/M1A_CH02_PERSPECTIVE.md: the
// river's apparent width is dominated by its meander rather than by depth, the
// only door-like features a detector finds are a few pixels across, and the
// garden fence is consistent with the door only if you assume its height.
//
// The gradient here is therefore the owner's provisional +-12.5% over the
// walkable depth span, every parameter adjustable at run time, and the slope is
// a PROVISIONAL CALIBRATION TARGET rather than a measurement. The anchor is
// measured; the slope is proposed.
//
// WHY DESTINATION HEIGHT IN WHOLE PIXELS, AND NOT A SCALE FACTOR
//
// Because that is what the panel can actually show. A scale factor has to be
// quantised to a whole number of destination rows before anything is drawn, so
// quantising first makes the quantisation the thing that is controlled,
// hysteresed and tested - rather than a rounding step hidden at the end.
//
// It also answers the brief's question directly: one-pixel height increments
// give 13 distinct sizes across the walkable span (about 19 rows of ground per
// step) where five discrete tiers would give 49. Finer is strictly better for
// "no conspicuous size jumps", and with runtime sampling it costs nothing.
#ifndef LUMEN_PERSPECTIVE_H
#define LUMEN_PERSPECTIVE_H

#include <cstdint>

namespace lumen {

// The sprite's authored size. Scaling is defined relative to this.
constexpr int kCharSrcWidth = 32;
constexpr int kCharSrcHeight = 48;

// The MEASURED depth at which a character is drawn at its authored size: the
// cottage door's threshold. See the header comment.
constexpr int kMeasuredUnityY = 243;

// The walkable depth span, from tools/ch02_survey.py: the rows over which the
// anchor can actually stand.
constexpr int kWalkableFarY = 193;
constexpr int kWalkableNearY = 436;

struct PerspectiveConfig {
    bool enabled = false;

    // Ground rows mapped to the extremes. `far_y` is the smaller (further
    // away); `near_y` the larger (closer to the viewer).
    int far_y = kWalkableFarY;
    int near_y = kWalkableNearY;

    // Destination sprite HEIGHT in whole pixels at those extremes. The owner's
    // provisional range is 87.5%..112.5% of 48, which is 42..54.
    int min_height = 42;
    int max_height = 54;

    // The depth at which the sprite is drawn at its authored height. MEASURED
    // from the cottage door; see the header comment.
    int unity_y = kMeasuredUnityY;

    // Ground rows the anchor must move PAST a height boundary before the
    // displayed height changes. Stops a character loitering on a boundary from
    // oscillating between two sizes.
    //
    // Zero disables it. The default is deliberately small: the brief forbids
    // significant temporal lag between position and scale, and at ~19 rows per
    // height step a 2-row margin is about 10% of a step.
    int hysteresis_rows = 2;

    constexpr bool valid() const {
        return near_y > far_y && min_height > 0 && max_height >= min_height
               && hysteresis_rows >= 0;
    }
};

// The destination width for a destination height, preserving the authored
// aspect ratio. Rounded half-up, and the SAME rule is used everywhere - the
// anchor's invariance depends on there being exactly one rounding convention.
constexpr int perspective_width_for(int dest_height) {
    return (dest_height * kCharSrcWidth + kCharSrcHeight / 2) / kCharSrcHeight;
}

// Where the scaled anchor sits inside the scaled sprite.
//
// THIS IS THE WHOLE OF ANCHOR PRESERVATION. The sprite's top-left is placed at
// (anchor_screen - scaled_anchor), so the ground-contact pixel lands on the
// same screen pixel whatever the height. Get this rounding wrong and the
// character bobs vertically as it walks - "unintended movement caused by
// scaling alone", which the brief forbids.
constexpr int perspective_anchor_x_for(int dest_width, int src_anchor_x) {
    return (src_anchor_x * dest_width + kCharSrcWidth / 2) / kCharSrcWidth;
}
constexpr int perspective_anchor_y_for(int dest_height, int src_anchor_y) {
    return (src_anchor_y * dest_height + kCharSrcHeight / 2) / kCharSrcHeight;
}

// The depth-to-height mapping, with hysteresis state.
//
// One instance per character: the hysteresis needs to remember what is
// currently displayed, and two characters at the same depth may legitimately
// show different heights if they arrived from opposite directions.
class Perspective {
  public:
    void configure(const PerspectiveConfig& cfg);
    const PerspectiveConfig& config() const { return cfg_; }

    void set_enabled(bool on);
    bool enabled() const { return cfg_.enabled; }

    // Clear the hysteresis state, so the next query adopts its ideal height
    // outright rather than easing towards it.
    void reset();

    // The height this ground row maps to, ignoring hysteresis. Linear in y
    // between the two extremes, clamped outside them, and passing through the
    // authored height at `unity_y`.
    //
    // Two segments rather than one, because `unity_y` is a MEASURED point and a
    // single line from min to max would not pass through it. Far..unity maps to
    // min..48 and unity..near maps to 48..max, so the measured anchor is
    // honoured exactly and both ends still reach their limits.
    int ideal_height(int ground_y) const;

    // The height to DISPLAY: `ideal_height` filtered by hysteresis. Call once
    // per update; it advances the internal state.
    int displayed_height(int ground_y);

    // The last height returned by displayed_height(), without advancing.
    int current_height() const { return current_h_; }

    // Scale as a percentage of the authored height, for reporting only.
    int percent_of_authored(int dest_height) const {
        return (dest_height * 100 + kCharSrcHeight / 2) / kCharSrcHeight;
    }

    // How many distinct heights this configuration can produce, and how many
    // ground rows one height step covers on average. The figures that say
    // whether size changes will be conspicuous.
    int height_steps() const { return cfg_.max_height - cfg_.min_height + 1; }
    int rows_per_step() const;

    std::uint32_t height_changes() const { return changes_; }
    std::uint32_t changes_suppressed() const { return suppressed_; }

  private:
    PerspectiveConfig cfg_{};
    int current_h_ = kCharSrcHeight;
    bool seeded_ = false;
    std::uint32_t changes_ = 0;
    std::uint32_t suppressed_ = 0;
};

}  // namespace lumen

#endif  // LUMEN_PERSPECTIVE_H
