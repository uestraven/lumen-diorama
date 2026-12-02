// SPDX-License-Identifier: MIT
// Project LUMEN - static pattern suite for the M0-F residual shimmer
// investigation (Defect B).
//
// WHAT THIS IS FOR
//
// The owner reports a fine shimmer across detailed imagery that is:
//   * present on a completely static framebuffer (V01, which writes once),
//   * unaffected by backlight brightness,
//   * absent from solid white, red, green and blue.
//
// That combination rules out the renderer: in V01 nothing writes to the
// framebuffer after the first compose, so whatever is moving is not the
// contents. It also rules out backlight modulation. What remains is the path
// from framebuffer to glass - DMA, PIO, the data bus, and the panel itself - and
// those candidates make DIFFERENT predictions about which spatial patterns
// shimmer. This suite is built to tell them apart.
//
// THE PREDICTIONS, stated before the measurement
//
//  B1  Marginal RGB data setup/hold at the panel's inputs.
//      An error can only occur where the data lines CHANGE between adjacent
//      pixels of the same row, because that is the only time a sampling
//      marginality has anything to sample wrongly.
//      -> vertical stripes and chequerboards shimmer; horizontal stripes, which
//         hold the data lines constant along each row, do not; uniform fields do
//         not. Orientation-dependent.
//
//  B2  Pixel-clock slips from DMA/PIO FIFO starvation under bus contention.
//      A slip shifts a run of pixels horizontally. On a uniform field that is
//      invisible because every pixel is identical.
//      -> affects detailed content of any orientation, and gets worse with CPU
//         or bus load. Load-dependent, orientation-independent.
//
//  B3  Panel inversion artefact (ST7701S 0x21 / INVSEL 0xC2).
//      Inversion flicker is classically worst on uniform mid-tones, not on fine
//      detail, and is orientation-independent.
//      -> uniform grays shimmer. If the grays are clean and only fine detail
//         shimmers, inversion is not the explanation.
//
//  B4  Data lines that never reach the panel.
//      COLMOD selects 18-bit RGB666 while this board drives 16 lines, so two of
//      the panel's colour inputs are not driven by the firmware at all.
//      -> a field split into two halves differing by exactly one bit shows NO
//         boundary for an undriven bit, and a visible boundary for a driven one.
//         This measures the bus directly rather than inferring it.
//
// Every pattern is rendered ONCE in PHYSICAL pixels and then held. Physical, not
// logical: the question is whether the panel is being addressed and clocked
// cleanly pixel by pixel, and a 2x-scaled "one pixel checkerboard" would be a
// two-pixel checkerboard on the glass and would not ask that question.
#ifndef LUMEN_STILL_PATTERNS_H
#define LUMEN_STILL_PATTERNS_H

#include <cstdint>

#include "lumen/color.h"
#include "lumen/raster.h"

namespace lumen {

// Which candidate cause a pattern is primarily evidence about. Printed next to
// each pattern so the owner's result can be read against the prediction.
enum class ShimmerProbe : std::uint8_t {
    kBaseline,     // establishes that a uniform field is clean
    kHorizontal,   // data lines toggle along a row - probes B1
    kVertical,     // data lines constant along a row - distinguishes B1 from B2/B3
    kUniformTone,  // probes B3
    kBusWidth,     // probes B4
    kCommensurate, // stripe period against the 8-pixel pixel-clock jitter period
    kRealistic,    // representative content, for the subjective judgement
};

const char* shimmer_probe_name(ShimmerProbe p);

// Number of patterns in the suite.
int static_pattern_count();

// Short selector name, e.g. "checker1". Stable: the owner records results
// against these.
const char* static_pattern_name(int index);

// One line saying what the pattern is and what it would mean if it shimmers.
const char* static_pattern_purpose(int index);

ShimmerProbe static_pattern_probe(int index);

// The exact RGB565 values the pattern uses, so a result can be reproduced and
// quoted. `b` is unused for single-colour patterns and equals `a`.
void static_pattern_colors(int index, Rgb565* a, Rgb565* b);

// Feature size in PHYSICAL pixels (1, 2 or 4), or 0 where it does not apply.
int static_pattern_feature_px(int index);

// Find a pattern by name. Returns -1 if there is no such pattern.
int static_pattern_by_name(const char* name);

// Render pattern `index` over the whole surface. Writes every pixel of the
// surface exactly once; never reads it. Out-of-range indices draw nothing.
void draw_static_pattern(Surface& s, int index);

}  // namespace lumen

#endif  // LUMEN_STILL_PATTERNS_H
