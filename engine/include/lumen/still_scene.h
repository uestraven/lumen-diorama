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
#include "lumen/dirty.h"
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
//
// Three are used by the M0 diagnostic scene and by V07. The table holds ten,
// because M1-A needs a ten-character benchmark and the entities have to come
// from somewhere - the first three entries are byte-identical to what M0
// shipped, so every M0 behaviour and every existing test is unchanged.
//
// Entries 3..9 exist ONLY for the benchmark. They are engineering test data,
// not artwork: deliberately crude, reusing the four diagnostic tunic colours,
// and chosen to stress the renderer rather than to look like anything.
constexpr int kStillMoverCount = 10;
constexpr int kDiagnosticMoverCount = 3;

struct StillMover {
    int logical_y;   // top of the sprite
    int min_x;
    int max_x;
    int speed_8_8;   // logical pixels per reference tick, 8.8 fixed point
    int variant;     // sprite tunic colour
};
constexpr StillMover kStillMovers[kStillMoverCount] = {
    // --- The M0 diagnostic three, unchanged ---------------------------
    {112, 16, 200, 96, 0},
    {136, 32, 184, 64, 1},
    {160, 8, 208, 128, 2},

    // --- Benchmark-only, M1-A ----------------------------------------
    // Chosen to stress what the renderer finds expensive:
    //   * two pairs SHARE a row, so sprites genuinely overlap and the depth
    //     sort and sprite-over-sprite composition are exercised;
    //   * speeds vary by 6x, so dirty rectangles vary in size from frame to
    //     frame instead of all being the same;
    //   * two walk through the pond rows, so characters and animated
    //     environment overlap;
    //   * rows are spread so some merge into one region and some stay apart.
    {112, 100, 224, 192, 3},  // shares row 112 with mover 0 - they cross
    {160, 24, 160, 48, 0},    // shares row 160 with mover 2, much slower
    {64, 16, 208, 288, 1},    // fast, high up, large dirty rects
    {88, 40, 192, 160, 2},
    {184, 8, 216, 112, 3},    // in the pond rows
    {208, 32, 200, 224, 0},   // lowest row the sprite fits on (208 + 24 = 232)
    {40, 64, 176, 80, 2},     // above the fence, slow
};


// Sprite footprint, from the shared assets.
constexpr int kStillSpriteW = assets::kSpriteWidth;
constexpr int kStillSpriteH = assets::kSpriteHeight;

// Every character, including the benchmark-only ones, must fit inside the
// logical viewport in both axes. A sprite half off the bottom would still
// render - the primitives clip - but the dirty rectangle would be clipped too,
// which would quietly make the benchmark measure less work than it claims to.
constexpr bool all_movers_fit() {
    for (int i = 0; i < kStillMoverCount; ++i) {
        const StillMover& m = kStillMovers[i];
        if (m.logical_y < 0 || m.logical_y + kStillSpriteH > kLogicalHeight) {
            return false;
        }
        if (m.min_x < 0 || m.max_x + kStillSpriteW > kLogicalWidth) {
            return false;
        }
        if (m.max_x < m.min_x || m.speed_8_8 <= 0) {
            return false;
        }
    }
    return true;
}
static_assert(all_movers_fit(), "a character does not fit inside the logical viewport");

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

// The same two, for a chosen cottage.
//
// V07 always smokes cottage 0, whose chimney is at the top of the scene where
// no character ever walks - which means the default scene cannot exercise
// "environmental animation overlapping a character" for smoke at all. Cottage 2
// sits in the character rows, so a test can put the smoke where the characters
// are and check the interaction for real instead of vacuously.
Rect smoke_logical_rect_of(int cottage);
void draw_smoke_of(Surface& s, int cottage, std::uint32_t ticks_ms, const Palette& pal);

// Which smoke frame is showing. Exposed so an update can skip the smoke column
// entirely on the frames where it has not changed.
int smoke_step_for(std::uint32_t ticks_ms);

// --- Complete scene state and whole-region composition ------------------
//
// THIS IS THE M0-F DEFECT A FIX.
//
// The first localized implementation composed each dirty region as *background
// only*, then drew the sprites afterwards in a separate pass. That is wrong in a
// way host tests could not see and the panel could: between the two passes the
// framebuffer holds a region where a character has been erased and not yet
// redrawn, and the scanout engine is reading the framebuffer the whole time. On
// every water-phase change the pond restore - the largest single write in the
// update - landed between those passes, so the characters that walk through the
// pond were absent from the framebuffer for milliseconds, about three times a
// second. That is the blinking the owner saw in V07.
//
// The fix is structural, not a reordering: a dirty region is composed COMPLETE.
// One call produces the final pixels for that rectangle - terrain, water at the
// current phase, static overlays, smoke, and every character intersecting it in
// depth order. There is no intermediate state to expose, because the region is
// only ever written once, from a finished composition.
struct StillSceneState {
    std::uint32_t ticks_ms = 0;

    // How many characters are present, 0..kStillMoverCount.
    int mover_count = 0;

    // Put every character in the same row band so their paths cross. The
    // default paths are on separate rows and can never overlap, which means the
    // default scene cannot exercise sprite-over-sprite composition at all - so
    // the isolation experiments need this variant to test it.
    bool overlap_paths = false;

    bool animate_water = false;
    bool animate_smoke = false;

    // Which cottage's chimney smokes. kSmokingCottage for everything the owner
    // sees; a test may choose another to force the smoke over the characters.
    int smoke_cottage = kSmokingCottage;

    int water_phase() const { return animate_water ? water_phase_for(ticks_ms) : 0; }
    int smoke_step() const { return animate_smoke ? smoke_step_for(ticks_ms) : -1; }
};

// Logical rectangle of character `i` in this state. Honours overlap_paths.
Rect mover_rect_in(const StillSceneState& st, int i);

// Draw character `i` for this state, clipped by the surface.
void draw_mover_in(Surface& s, const StillSceneState& st, int i, const Palette& pal);

// Back-to-front draw order for the characters present in `st`.
//
// Writes `st.mover_count` indices into `out`, sorted by the bottom edge of each
// sprite ascending, ties broken by index so the result is deterministic. Exposed
// rather than buried so it can be tested directly - a depth sort that is only
// checked through rendered output passes even when it does nothing, because
// overlapping sprites of similar colour produce identical pixels either way.
void still_depth_order(const StillSceneState& st, int* out);

// Compose `logical_region` COMPLETE: every element of the scene that covers any
// part of it, in the right order, clipped to it. Nothing outside is touched.
//
// Composing the same region twice produces identical pixels, and composing a
// region produces the same pixels as the corresponding part of compose_scene().
// Both properties are asserted by the tests, and the second is what guarantees a
// localized update cannot drift away from a full redraw.
void compose_region(Surface& s, const Rect& logical_region, const StillSceneState& st);

// Compose the whole scene. The reference a localized update is compared against.
void compose_scene(Surface& s, const StillSceneState& st);

// Rectangles that must be recomposed to get from `prev` to `now`.
//
// Includes each character's old and new position, the pond when the water phase
// changed, and the smoke column when its frame changed. Overlapping rectangles
// are merged, so each pixel is written exactly once per update.
void collect_dirty(const StillSceneState& prev, const StillSceneState& now, DirtyList& out);

}  // namespace lumen

#endif  // LUMEN_STILL_SCENE_H
