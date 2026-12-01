// SPDX-License-Identifier: MIT
// Project LUMEN - the D01..D05 and D07 diagnostic test patterns.
//
// These render onto a plain Surface, so the host tests draw them into malloc'd
// buffers and assert on individual pixels. That is how D03's "every pixel of
// the 480 x 480 area is addressable" and D04's "one logical pixel is exactly
// four physical pixels" claims are checked without hardware.
#ifndef LUMEN_PATTERNS_H
#define LUMEN_PATTERNS_H

#include <cstdint>

#include "lumen/color.h"
#include "lumen/raster.h"

namespace lumen {
namespace patterns {

// D01 - solid colours. 5 phases: black, white, red, green, blue.
// Returns the colour used, so the serial log can state what should be on screen.
Rgb565 solid_colour(int phase);
void draw_d01(Surface& s, int phase);

// D02 - gradients and colour bars.
//   phase 0: per-channel RGB565 ramps, one band per channel plus a grey ramp.
//   phase 1: eight full-height colour bars.
//   phase 2: a reference row and its byte-swapped twin, so a byte-order fault
//            shows up as the two halves disagreeing.
void draw_d02(Surface& s, int phase);

// D03 - pixel addressing.
//   phase 0: one-pixel border, corner markers, orientation labels.
//   phase 1: alternating one-pixel lines (horizontal top half, vertical bottom).
//   phase 2: one-pixel checkerboard.
void draw_d03(Surface& s, int phase);

// D04 - 2x integer scaling, rendered through the 240 x 240 logical coordinate
// system only.
//   phase 0: logical checkerboard plus corner blocks and a label.
//   phase 1: a logical diagonal and a logical ruler.
void draw_d04(Surface& s, int phase);

// D05 - motion. `tick_ms` is monotonic elapsed time; the sprite positions are a
// pure function of it, so the same tick always produces the same frame.
// Sprites deliberately overrun the viewport edges to exercise clipping.
void draw_d05(Surface& s, std::uint32_t tick_ms);

// D07 - backlight step indicator. `percent` is the brightness the firmware has
// just applied; the pattern shows a reference grey wedge so the owner can see
// whether the step changed anything.
void draw_d07(Surface& s, int phase, int percent);

// Brightness level applied for each D07 phase.
int d07_brightness_percent(int phase);
constexpr int kD07PhaseCount = 5;

// The brightness D07 restores when it finishes, and the value the firmware uses
// at boot.
constexpr int kOperatingBrightnessPercent = 80;

}  // namespace patterns
}  // namespace lumen

#endif  // LUMEN_PATTERNS_H
