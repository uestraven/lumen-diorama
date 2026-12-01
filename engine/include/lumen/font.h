// SPDX-License-Identifier: MIT
// Project LUMEN - minimal 5x7 bitmap font for on-screen diagnostic labels.
//
// Only the glyphs the diagnostics actually print are included (upper-case
// letters, digits and a handful of punctuation). Lower-case input is folded to
// upper case; anything unmapped renders as a hollow box so a missing glyph is
// visible rather than silent.
#ifndef LUMEN_FONT_H
#define LUMEN_FONT_H

#include <cstdint>

#include "lumen/color.h"
#include "lumen/raster.h"

namespace lumen {

constexpr int kGlyphWidth = 5;
constexpr int kGlyphHeight = 7;
constexpr int kGlyphAdvance = 6;  // one column of spacing

// Returns 7 rows of 5 bits each, bit 4 = leftmost column.
const std::uint8_t* glyph_rows(char c);

// Draw text in LOGICAL coordinates, expanded by kScale. Returns the logical
// width consumed. Pass `bg` == `fg` to draw without a background.
int draw_text_logical(Surface& s, int lx, int ly, const char* text, Rgb565 fg, Rgb565 bg);

// Same, but in physical coordinates and at 1:1 scale, for dense text such as
// the pixel-addressing ruler in D03.
int draw_text_physical(Surface& s, int px, int py, const char* text, Rgb565 fg, Rgb565 bg);

// Logical width that `text` would occupy via draw_text_logical.
int text_logical_width(const char* text);

}  // namespace lumen

#endif  // LUMEN_FONT_H
