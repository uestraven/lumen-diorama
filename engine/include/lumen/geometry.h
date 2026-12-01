// SPDX-License-Identifier: MIT
// Project LUMEN - coordinate systems, rectangles and integer scaling.
//
// LUMEN has two coordinate systems:
//
//   * logical  - 240 x 240, the resolution artwork is authored at.
//   * physical - 480 x 480, the native panel resolution that the RGB scanout
//                engine reads from the framebuffer.
//
// The mapping is a fixed 2x nearest-neighbour expansion: logical pixel (lx, ly)
// covers exactly the four physical pixels (2lx, 2ly), (2lx+1, 2ly),
// (2lx, 2ly+1) and (2lx+1, 2ly+1). The scale factor is a compile-time constant
// so that the expansion reduces to shifts, and so that D04 can assert the
// four-physical-pixels-per-logical-pixel property exactly.
#ifndef LUMEN_GEOMETRY_H
#define LUMEN_GEOMETRY_H

#include <cstddef>
#include <cstdint>

namespace lumen {

// Explicit, documented widening of an int to a size_t for array indexing.
//
// The project builds with -Wsign-conversion, which is valuable because it
// catches accidental mixing of signed extents with unsigned sizes. Indexing
// genuinely does need the conversion, so rather than scattering static_casts
// (which hide intent) or disabling the warning (which hides mistakes), every
// deliberate index conversion goes through this one named function. Callers
// must have already established that the value is non-negative.
constexpr std::size_t uz(int v) { return static_cast<std::size_t>(v); }

constexpr int kLogicalWidth = 240;
constexpr int kLogicalHeight = 240;
constexpr int kScale = 2;
constexpr int kPhysicalWidth = kLogicalWidth * kScale;   // 480
constexpr int kPhysicalHeight = kLogicalHeight * kScale;  // 480

static_assert(kPhysicalWidth == 480, "panel is 480 px wide");
static_assert(kPhysicalHeight == 480, "panel is 480 px tall");

// Half-open rectangle: x in [x, x + w), y in [y, y + h).
// A rectangle with w <= 0 or h <= 0 is empty.
struct Rect {
    int x = 0;
    int y = 0;
    int w = 0;
    int h = 0;

    constexpr bool empty() const { return w <= 0 || h <= 0; }
    constexpr int right() const { return x + w; }
    constexpr int bottom() const { return y + h; }
    constexpr int area() const { return empty() ? 0 : w * h; }

    constexpr bool operator==(const Rect& o) const {
        // All empty rectangles compare equal, so that clip() results can be
        // compared without the caller having to normalise them first.
        if (empty() && o.empty()) {
            return true;
        }
        return x == o.x && y == o.y && w == o.w && h == o.h;
    }
    constexpr bool operator!=(const Rect& o) const { return !(*this == o); }
};

// Intersection of two rectangles. Returns an empty rectangle (w == h == 0) when
// they do not overlap; the x/y of an empty result are not meaningful.
Rect clip(const Rect& a, const Rect& b);

// Smallest rectangle containing both inputs. An empty input is ignored.
Rect unite(const Rect& a, const Rect& b);

constexpr bool contains(const Rect& r, int px, int py) {
    return !r.empty() && px >= r.x && px < r.right() && py >= r.y && py < r.bottom();
}

// The full logical and physical viewports.
constexpr Rect logical_viewport() { return Rect{0, 0, kLogicalWidth, kLogicalHeight}; }
constexpr Rect physical_viewport() { return Rect{0, 0, kPhysicalWidth, kPhysicalHeight}; }

// Map a logical rectangle to the physical rectangle it covers.
constexpr Rect to_physical(const Rect& r) {
    return Rect{r.x * kScale, r.y * kScale, r.w * kScale, r.h * kScale};
}

// Map a physical coordinate back to the logical pixel that owns it.
constexpr int to_logical_coord(int physical) { return physical / kScale; }

// Index of logical pixel (lx, ly) in a row-major 240 x 240 buffer.
constexpr int logical_index(int lx, int ly) { return ly * kLogicalWidth + lx; }

// Index of physical pixel (px, py) in a row-major 480 x 480 framebuffer.
constexpr int physical_index(int px, int py) { return py * kPhysicalWidth + px; }

// Index of the top-left physical pixel of logical pixel (lx, ly).
constexpr int physical_index_of_logical(int lx, int ly) {
    return physical_index(lx * kScale, ly * kScale);
}

}  // namespace lumen

#endif  // LUMEN_GEOMETRY_H
