// SPDX-License-Identifier: MIT
// Project LUMEN - rasterisation onto a plain RGB565 surface.
//
// Everything here operates on a caller-supplied Surface, so the exact same code
// paths run on the RP2350 framebuffer and against malloc'd buffers in the
// host-native tests. Nothing in this header knows about the Pico SDK.
#ifndef LUMEN_RASTER_H
#define LUMEN_RASTER_H

#include <cstddef>
#include <cstdint>

#include "lumen/color.h"
#include "lumen/geometry.h"

namespace lumen {

// A mutable row-major RGB565 surface. `stride` is in pixels, not bytes, and may
// exceed `w` so that sub-surfaces can share a parent's storage.
struct Surface {
    Rgb565* pixels = nullptr;
    int w = 0;
    int h = 0;
    int stride = 0;

    // Scene coordinate of this surface's top-left pixel.
    //
    // Zero for the framebuffer, which IS the scene. Non-zero for a staging
    // surface: a small buffer that stands in for one window of the framebuffer
    // while a region is composed off-screen. Every primitive works in scene
    // coordinates and the surface maps them, so the identical composition code
    // can target the framebuffer directly or a staging window, and the two
    // produce the same pixels.
    //
    // This is what makes an atomic region update possible. Composing straight
    // into the framebuffer necessarily exposes intermediate states - background
    // restored but sprites not yet redrawn - to a scanout engine that is reading
    // continuously. Composing into staging and copying the finished window in
    // one pass never exposes a state in which something has been erased and not
    // yet replaced.
    int origin_x = 0;
    int origin_y = 0;

    // Optional clip rectangle in PHYSICAL pixels. An empty clip (the default)
    // means the whole surface.
    //
    // This is what makes localized dirty-region composition possible: the same
    // scene-drawing code that composes a full frame can be pointed at one small
    // rectangle and will touch nothing outside it. Without it, redrawing part of
    // the background means either duplicating the composition logic with
    // different bounds, or writing the whole frame - and writing the whole frame
    // while the panel is scanning it out is the cause of the visible flashing
    // this investigation is about.
    Rect clip_rect{};

    constexpr bool valid() const { return pixels != nullptr && w > 0 && h > 0 && stride >= w; }

    // Bounds in SCENE coordinates, so clipping works for a staging window
    // without the caller translating anything.
    constexpr Rect bounds() const { return Rect{origin_x, origin_y, w, h}; }

    // The rectangle drawing is actually confined to.
    Rect active_clip() const {
        return clip_rect.empty() ? bounds() : lumen::clip(clip_rect, bounds());
    }

    // Confine subsequent drawing to `r` (physical pixels). Returns the previous
    // clip so a caller can restore it.
    Rect set_clip(const Rect& r) {
        const Rect old = clip_rect;
        clip_rect = r;
        return old;
    }

    // Address of scene pixel (x, y). The caller must have established that the
    // coordinate is inside bounds() - every primitive in this header clips
    // first.
    //
    // There is deliberately no row(y) accessor returning a base to index with a
    // scene x: for a staging surface that base would be a pointer outside the
    // buffer, which is undefined behaviour even when the subsequent index lands
    // back inside it. Computing the whole address at once cannot be misused that
    // way, and it is why the sanitizer builds stay clean.
    Rgb565* at(int x, int y) {
        return pixels + static_cast<std::ptrdiff_t>(y - origin_y) * stride + (x - origin_x);
    }
    const Rgb565* at(int x, int y) const {
        return pixels + static_cast<std::ptrdiff_t>(y - origin_y) * stride + (x - origin_x);
    }
};

// --- Physical-space primitives -------------------------------------------
// All of these clip against the surface and are safe to call with rectangles
// that lie wholly or partly outside it.

void fill(Surface& s, Rgb565 c);
void fill_rect(Surface& s, const Rect& r, Rgb565 c);

// One-pixel outline, drawn inside `r`.
void draw_rect_outline(Surface& s, const Rect& r, Rgb565 c);

// Horizontal / vertical runs. `len` may be negative or run off the surface.
void draw_hline(Surface& s, int x, int y, int len, Rgb565 c);
void draw_vline(Surface& s, int x, int y, int len, Rgb565 c);

void put_pixel(Surface& s, int x, int y, Rgb565 c);
Rgb565 get_pixel(const Surface& s, int x, int y, Rgb565 fallback = 0);

// --- Logical-space primitives --------------------------------------------
// These take 240 x 240 logical coordinates and expand by exactly kScale in each
// axis, so one logical pixel always becomes a kScale x kScale physical block.

void put_logical_pixel(Surface& s, int lx, int ly, Rgb565 c);
void fill_logical_rect(Surface& s, const Rect& logical_rect, Rgb565 c);

// Expand one row of `logical_w` logical pixels into the kScale physical rows
// starting at physical row `ly * kScale`. `src` is indexed 0..logical_w-1 and
// written at physical x offset `lx0 * kScale`.
//
// This is the hot path for the "expand a logical scanline" rendering style and
// is kept separate so it can be unit-tested and, later, hand-optimised.
void expand_logical_row(Surface& s, int lx0, int ly, const Rgb565* src, int logical_w);

// --- Indexed-colour sources ----------------------------------------------
// LUMEN's artwork is authored as 8-bit indexed tiles with a 256-entry palette,
// which keeps assets in flash and lets lighting be applied by swapping the
// palette rather than rewriting pixels.

struct Palette {
    const Rgb565* entries = nullptr;
    int count = 0;

    constexpr bool valid() const { return entries != nullptr && count > 0; }
    // Out-of-range indices resolve to entry 0 rather than reading out of
    // bounds. Entry 0 is the magenta transparency key, so a corrupt asset shows
    // up as glaring magenta rather than as a crash or as plausible-looking
    // black that could be mistaken for intended artwork.
    Rgb565 at(std::uint8_t index) const {
        if (!valid()) {
            return Rgb565{0};
        }
        return (index < count) ? entries[index] : entries[0];
    }
};

// An indexed bitmap in logical pixels. `transparent_index` is the palette slot
// treated as "do not draw"; set it to kNoTransparency for an opaque bitmap.
constexpr int kNoTransparency = -1;

struct IndexedBitmap {
    const std::uint8_t* pixels = nullptr;
    int w = 0;
    int h = 0;
    int frame_count = 1;  // frames are stacked vertically, each `h` rows tall
    int transparent_index = kNoTransparency;

    constexpr bool valid() const {
        return pixels != nullptr && w > 0 && h > 0 && frame_count >= 1;
    }
    // Index of the first pixel of `frame`, which must be in [0, frame_count).
    constexpr std::size_t frame_offset(int frame) const {
        return uz(frame) * uz(w) * uz(h);
    }
};

// Select the frame to display for a looping animation.
// `frame_count` must be >= 1; `ticks` may be negative. The result is always in
// [0, frame_count), which is what makes this worth testing directly: a naive
// `ticks / divisor % frame_count` returns a negative index for negative ticks.
int animation_frame(int ticks, int ticks_per_frame, int frame_count);

// Draw an indexed bitmap at logical position (lx, ly), expanded by kScale.
// Returns the physical rectangle actually touched (empty if fully clipped).
Rect draw_indexed(Surface& s, const IndexedBitmap& bmp, int frame, int lx, int ly,
                  const Palette& pal);

// --- Tilemaps -------------------------------------------------------------

// A tilemap of `cols` x `rows` tiles, each `tile_size` logical pixels square.
struct Tilemap {
    const std::uint8_t* tiles = nullptr;  // row-major tile indices
    int cols = 0;
    int rows = 0;
    int tile_size = 0;

    constexpr bool valid() const {
        return tiles != nullptr && cols > 0 && rows > 0 && tile_size > 0;
    }
    constexpr bool in_bounds(int tx, int ty) const {
        return tx >= 0 && ty >= 0 && tx < cols && ty < rows;
    }
    // Out-of-bounds reads return 0 instead of touching memory.
    std::uint8_t tile_at(int tx, int ty) const {
        return in_bounds(tx, ty) ? tiles[uz(ty) * uz(cols) + uz(tx)] : std::uint8_t{0};
    }
    constexpr int logical_width() const { return cols * tile_size; }
    constexpr int logical_height() const { return rows * tile_size; }
};

// Convert a logical coordinate to the tile that contains it. Returns false and
// leaves the outputs untouched when the coordinate is outside the map.
bool logical_to_tile(const Tilemap& map, int lx, int ly, int* tx, int* ty);

}  // namespace lumen

#endif  // LUMEN_RASTER_H
