// SPDX-License-Identifier: MIT
// Project LUMEN - SYNTHETIC DIAGNOSTIC SPRITES. NOT ARTWORK.
//
// THESE ARE NOT BUTTERFLIES, AND THEY ARE NOT CANDIDATES FOR ANYTHING.
//
// They are engineering test patterns shaped to the dimensions the moving-object
// renderer has to handle, drawn in colours no Willowbrook palette contains, so
// that nobody - including a future reader of a photograph - can mistake one for
// proposed art. Production butterfly artwork and autonomous wildlife behaviour
// are explicitly NOT authorised during this task; what is authorised is proving
// the rendering path, and that needs something sprite-shaped to move.
//
// The same rule already applies to engine/src/still_scene.cpp and diag_assets.h:
// diagnostic imagery exists to make defects visible, and is never presented as a
// candidate.
//
// WHY THEY LOOK THE WAY THEY DO
//
// Every property is chosen to make a rendering defect obvious rather than to
// look like anything:
//
//   A HARD ONE-PIXEL EDGE all the way round the drawn shape, so a clipping
//   error off by one pixel is visible as a nick in a straight line rather than
//   as a slightly different blur.
//
//   A TRANSPARENT KEY COVERING THE CORNERS, so the tile's rectangle is NOT the
//   drawn shape. A sprite drawn opaquely over its whole tile would hide exactly
//   the transparency bug this is meant to catch, and would make a stale-pixel
//   trail invisible - the trail would be covered by the next frame's tile.
//
//   A PER-FRAME COLOUR AND A PER-FRAME MARKER PIXEL, so which frame is on the
//   panel can be read off a photograph. If the frame index and the displayed
//   frame disagree, that is visible without instrumentation.
//
//   A DIAGONAL HATCH whose phase advances with the frame, so motion within a
//   stationary sprite is unmistakable - that is scenario F, where nothing moves
//   and only the frame changes.
//
// TWO SIZES, BOTH MEASURED RATHER THAN CHOSEN
//
//   14 x 12 - the butterfly-scale tile derived in M1A_E06B_CONTRACT.md §1. A
//     realistic 7 cm wingspan at the scene's 28 px/m is 2.0 px and unusable; the
//     scene's own small objects (violet flower heads, 12x9 median and 16x18
//     largest) set the believable range, and 14x12 sits inside it. The
//     deliberate ~6x stylisation is the art agent's problem later, not this
//     task's.
//
//   32 x 48 - the inhabitant-scale tile from M1A_CHARACTER_CONTRACT.md. Present
//     because scenario L must establish that the shared path holds at the
//     PROJECTED workload, not merely at butterfly sizes: a character sprite is
//     9.1x the area, and dirty-region cost does not scale linearly with it.
//
// Both are indexed 8-bit with palette entry 0 as the key, which is what
// production sprites will be, so the renderer path exercised here is the one
// that will carry real artwork.
#ifndef LUMEN_FW_DIAG_SPRITES_H
#define LUMEN_FW_DIAG_SPRITES_H

#include <cstdint>

#include "lumen/asset_image.h"

namespace lumen {
namespace diag {

// Butterfly-scale: 14 x 12, four frames.
constexpr int kDiagSmallW = 14;
constexpr int kDiagSmallH = 12;
constexpr int kDiagSmallFrames = 4;

// Inhabitant-scale: 32 x 48, eight frames.
constexpr int kDiagLargeW = 32;
constexpr int kDiagLargeH = 48;
constexpr int kDiagLargeFrames = 8;

// The pivot for each: the visual anchor, which the object's position places.
//
// For the small sprite the pivot is the CENTRE of the body - a hovering sprite
// pivots about itself, and a wing-root pivot is what a real butterfly would
// want. For the large one it is the bottom centre, the ground-contact point,
// matching the character contract's fixed anchor.
//
// DEPTH is a separate number. See MovingObject::depth_row: for the character
// the two coincide (both are the lowest drawn row) and for the flyer they do
// not, which is the whole reason moving_object.h holds them apart.
constexpr int kDiagSmallPivotX = kDiagSmallW / 2;   // 7
constexpr int kDiagSmallPivotY = kDiagSmallH / 2;   // 6
constexpr int kDiagSmallDepthRow = kDiagSmallH - 1; // 11
constexpr int kDiagLargePivotX = kDiagLargeW / 2;   // 16
constexpr int kDiagLargePivotY = kDiagLargeH - 1;   // 47
constexpr int kDiagLargeDepthRow = kDiagLargeH - 1; // 47

// Palette. Entry 0 is the transparency key; the rest are deliberately garish,
// fully-saturated RGB565 values that no Willowbrook palette contains.
constexpr int kDiagPaletteSize = 8;

// The sprite sheets, frames stacked vertically - the layout draw_asset_frame()
// expects and the layout every production atlas uses.
const AssetImage& diag_small_sprite();
const AssetImage& diag_large_sprite();

// Flash cost, for the memory report. Measured from the arrays, not written down.
std::uint32_t diag_sprite_flash_bytes();

}  // namespace diag
}  // namespace lumen

#endif  // LUMEN_FW_DIAG_SPRITES_H
