// SPDX-License-Identifier: MIT
// Project LUMEN - drawing from a flash-resident image.
//
// M1-A. The three artistic candidates differ in exactly one respect that
// reaches the renderer: where a band's background pixels come from.
//
//   Candidate A   240 x 240 indexed 8bpp, expanded 2x
//   Candidate B   480 x 480 raw RGB565, 1:1
//   Candidate C   480 x 480 raw RGB565, 1:1
//
// One function covers all three, because the difference is data, not control
// flow. It lives in the engine so the addressing arithmetic - the part that
// silently produces a shifted or sheared image when it is wrong - is
// host-tested against synthetic images rather than inspected on a panel.
//
// Nothing here allocates or copies an image. `data` points into flash and is
// read a region at a time, straight into the staging band.
#ifndef LUMEN_ASSET_IMAGE_H
#define LUMEN_ASSET_IMAGE_H

#include <cstdint>

#include "lumen/color.h"
#include "lumen/geometry.h"
#include "lumen/raster.h"

namespace lumen {

enum class AssetFormat : std::uint8_t {
    kRgb565,    // two bytes per pixel, little-endian, as the panel consumes it
    kIndexed8,  // one byte per pixel, an index into `palette`
};

// A flash-resident image. All fields describe the AUTHORED image; `scale` is
// how many physical pixels each authored pixel covers on the panel.
struct AssetImage {
    const std::uint8_t* data = nullptr;
    int width = 0;   // authored, not physical
    int height = 0;  // authored, not physical
    AssetFormat format = AssetFormat::kRgb565;

    // Indexed images only. `palette_size` guards the lookup: an out-of-range
    // index resolves to entry 0 rather than reading past the table, which is
    // the same rule Palette::at() follows and for the same reason - a corrupt
    // asset should look obviously wrong, not read someone else's memory.
    const Rgb565* palette = nullptr;
    int palette_size = 0;

    int scale = 1;  // 1 for native, 2 for logical-resolution artwork

    constexpr bool valid() const {
        return data != nullptr && width > 0 && height > 0 && scale > 0 &&
               (format == AssetFormat::kRgb565 ||
                (palette != nullptr && palette_size > 0));
    }

    // Size on the panel, in physical pixels.
    constexpr int physical_width() const { return width * scale; }
    constexpr int physical_height() const { return height * scale; }
    constexpr Rect physical_bounds() const {
        return Rect{0, 0, physical_width(), physical_height()};
    }

    // Bytes the image occupies in flash.
    constexpr std::uint32_t byte_count() const {
        const std::uint32_t pixels =
            static_cast<std::uint32_t>(width) * static_cast<std::uint32_t>(height);
        return format == AssetFormat::kRgb565 ? pixels * 2u : pixels;
    }

    // The colour of one AUTHORED pixel. Out-of-range coordinates return
    // `fallback` rather than reading out of bounds.
    Rgb565 authored_pixel(int x, int y, Rgb565 fallback = 0) const;
};

// Draw the part of `img` covering `physical_region` into `dst`.
//
// `dst` may be the framebuffer or a staging window - it is addressed in scene
// coordinates either way, so the caller does not translate anything. The region
// is clipped against the surface, its clip rectangle and the image's own
// bounds, so a region partly off the image draws the overlap and leaves the
// rest untouched.
//
// Returns the physical rectangle actually written, empty if nothing was.
Rect draw_asset_region(Surface& dst, const AssetImage& img, const Rect& physical_region);

// Draw the whole image at the origin. Convenience for a full-screen background.
Rect draw_asset(Surface& dst, const AssetImage& img);

}  // namespace lumen

#endif  // LUMEN_ASSET_IMAGE_H
