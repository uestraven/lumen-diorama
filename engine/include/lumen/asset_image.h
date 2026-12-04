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

    // Indexed images only: the palette slot treated as "do not draw", or
    // kNoTransparency for an opaque image. The importer guarantees entry 0 is
    // the magenta key, so sprites and masked overlays set this to 0 and
    // backgrounds and opaque tiles leave it alone.
    //
    // Raw RGB565 images are always opaque: there is no key channel, and the
    // importer refuses a non-opaque rgb565 overlay for exactly that reason.
    int transparent_index = kNoTransparency;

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

// Draw ONE FRAME of a multi-frame asset.
//
// `src` is a rectangle in AUTHORED image coordinates - for a vertical atlas of
// `frames` frames each `fh` tall, frame f is {0, f * fh, fw, fh}; for a
// character sheet with directions across, frame (dir, f) is
// {dir * fw, f * fh, fw, fh}. One function therefore serves both layouts, and
// the difference between an environmental overlay and a character sprite is
// arithmetic in the caller rather than a second blitter.
//
// `dst_x`, `dst_y` are PHYSICAL coordinates in `dst`'s scene space: where the
// frame's top-left lands on the panel. The frame is drawn at `img.scale`, so a
// 2x asset covers 2*src.w by 2*src.h physical pixels.
//
// `mirror` reverses the source horizontally, for a 3-direction character sheet
// whose left column is the mirror of its right. Unused by the character set,
// which authors all four directions, and retained so the capability is not
// lost.
//
// NOTHING IS COPIED. Source pixels are read straight from flash, one at a
// time, into whatever surface `dst` wraps - so a 212,544-byte atlas costs no
// SRAM at all and only the frame's own footprint is touched.
//
// Clipped three ways, like draw_asset_region(): against `src`'s intersection
// with the image, against the surface, and against its clip rectangle. Returns
// the physical rectangle actually written, empty if nothing was.
Rect draw_asset_frame(Surface& dst, const AssetImage& img, const Rect& src,
                      int dst_x, int dst_y, bool mirror = false);

// Draw `src` of `img` into the destination RECTANGLE, nearest-neighbour.
//
// APPROACH A for character perspective: the source stays the single approved
// atlas in flash and the destination size is chosen per draw. Nothing is
// pre-scaled, nothing is allocated, and a clipped region samples only the part
// it needs - which is what makes this usable inside a 480x12 staging band.
//
// NEAREST NEIGHBOUR, DELIBERATELY. Bilinear filtering and partial alpha are
// both forbidden for character artwork: the sprite is indexed with a
// transparency key, so a blended pixel would either invent a colour that is not
// in the palette or blend the magenta key into the character's edge. Point
// sampling keeps every output pixel a pixel the artist chose.
//
// `dest` may be any size; the mapping is src_x = dx * src_w / dest_w. Equal
// sizes produce exactly the unscaled result, which is asserted by the tests
// rather than assumed.
Rect draw_asset_frame_scaled(Surface& dst, const AssetImage& img, const Rect& src,
                             const Rect& dest, bool mirror = false);

}  // namespace lumen

#endif  // LUMEN_ASSET_IMAGE_H
