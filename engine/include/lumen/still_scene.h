// SPDX-License-Identifier: MIT
// Project LUMEN - the deterministic diagnostic diorama for M0-F visual tests.
//
// WHY THIS EXISTS, AND HOW IT DIFFERS FROM Scene (D06)
//
// Scene is a BENCHMARK: it animates everything at once, redraws the whole frame
// every pass, and ramps a global lighting multiplier, because its job is to cost
// as much per frame as the eventual product. Those are exactly the properties
// that make it useless for diagnosing visual instability - it cannot tell you
// whether the panel is stable, because nothing in it ever holds still.
//
// StillScene is the opposite. It is:
//
//   * DETERMINISTIC      the same background pixels for the same inputs, always
//   * STATIC BY DEFAULT  nothing moves unless a mode explicitly animates it
//   * UNLIT              no global palette multiplier; colours are the palette's
//                        own values, so "dim" cannot be a software artefact
//   * REGION-ADDRESSABLE any rectangle of the background can be recomposed on
//                        its own, which is what localized updates require
//
// The last property is the important one. compose_background() and
// compose_background_region() share one implementation, so a restored region is
// bit-identical to what a full compose would have put there. If they could
// drift, localized updates would leave seams - and a seam is indistinguishable
// from the artefact we are hunting.
#ifndef LUMEN_STILL_SCENE_H
#define LUMEN_STILL_SCENE_H

#include <cstdint>

#include "lumen/color.h"
#include "lumen/diag_assets.h"
#include "lumen/geometry.h"
#include "lumen/raster.h"

namespace lumen {

// --- Geometry, fixed at compile time ------------------------------------
// Every element's position is a constant so that background restoration is a
// pure function of position. Nothing here is random at run time.

// Fixed-point shift for mover positions, so sub-pixel movement is smooth
// without floating point.
constexpr int kFixedShiftStill = 8;

constexpr int kStillTileCols = 15;
constexpr int kStillTileRows = 15;
constexpr int kStillTile = assets::kTileSize;  // 16 logical pixels

// The pond. Water is animated locally in V07 by cycling tile phase WITHIN this
// rectangle only - never by rotating the global palette.
constexpr Rect kPondTiles{9, 9, 5, 4};  // tile coordinates

// Three cottages: {tile x, tile y, width in tiles}. Walls sit on the row below
// the roof. Chimney is at the left edge of each roof.
struct Cottage {
    int tx;
    int ty;  // roof row
    int tw;
};
constexpr Cottage kCottages[3] = {
    {1, 3, 3},
    {10, 3, 3},
    {5, 11, 4},
};
constexpr int kCottageCount = 3;

// The cottage whose chimney smokes in V07, and the smoke column's logical
// origin (just above the roof).
constexpr int kSmokingCottage = 0;

// Characters. Deterministic paths: each walks a horizontal line, bouncing.
constexpr int kStillMoverCount = 3;

struct StillMover {
    int logical_y;   // top of the sprite
    int min_x;
    int max_x;
    int speed_8_8;   // logical pixels per reference tick, 8.8 fixed point
    int variant;     // sprite tunic colour
};
constexpr StillMover kStillMovers[kStillMoverCount] = {
    {112, 16, 200, 96, 0},
    {136, 32, 184, 64, 1},
    {160, 8, 208, 128, 2},
};

// Sprite footprint, from the shared assets.
constexpr int kStillSpriteW = assets::kSpriteWidth;
constexpr int kStillSpriteH = assets::kSpriteHeight;

// Smoke: a short column of puffs above the smoking chimney.
constexpr int kSmokePuffs = 4;

// --- Palette ------------------------------------------------------------
// The base palette with NO lighting multiplier. This is the single most
// important difference from Scene for the dimness investigation: if the display
// looks dim with this palette, the cause is physical (backlight or panel), not
// software colour scaling.
Palette still_palette();

// --- Background ---------------------------------------------------------

// Compose the whole static background. Call once for V01/V02, or per frame for
// V03/V04 (which is the behaviour under test, not a recommendation).
//
// `water_phase` animates the pond only; pass 0 for a completely static image.
void compose_background(Surface& s, int water_phase = 0);

// Compose only the part of the background covering `logical_region`.
//
// Pixels outside the region are not touched. Used to restore the background
// where a sprite used to be. Produces bit-identical output to the corresponding
// part of compose_background() with the same water_phase.
void compose_background_region(Surface& s, const Rect& logical_region, int water_phase = 0);

// --- Movers -------------------------------------------------------------

// Logical position of mover `i` at animation time `ticks_ms`. Deterministic.
// Movement is a triangle wave, so there is no accumulated state to drift.
int mover_logical_x(int i, std::uint32_t ticks_ms);

// Animation frame for mover `i` at `ticks_ms`.
int mover_frame(int i, std::uint32_t ticks_ms);

// Logical bounding rectangle of mover `i` at `ticks_ms`.
Rect mover_rect(int i, std::uint32_t ticks_ms);

// Draw mover `i`. Honours the surface clip, so it can be drawn into a dirty
// region.
void draw_mover(Surface& s, int i, std::uint32_t ticks_ms, const Palette& pal);

// --- Localized animated details ----------------------------------------

// Logical rectangle of the pond, for localized water updates.
constexpr Rect pond_logical_rect() {
    return Rect{kPondTiles.x * kStillTile, kPondTiles.y * kStillTile,
                kPondTiles.w * kStillTile, kPondTiles.h * kStillTile};
}

// Water phase for a given animation time. Changes about three times a second.
int water_phase_for(std::uint32_t ticks_ms);

// Chimney smoke. Logical rectangle covering the whole smoke column, and a
// draw call that paints the puffs for a given time.
Rect smoke_logical_rect();
void draw_smoke(Surface& s, std::uint32_t ticks_ms, const Palette& pal);

}  // namespace lumen

#endif  // LUMEN_STILL_SCENE_H
