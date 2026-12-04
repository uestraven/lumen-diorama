// SPDX-License-Identifier: MIT
#include "lumen/asset_image.h"

#include <cstdint>

namespace lumen {
namespace {

// Little-endian, matching what tools/asset_import.py writes with struct "<H"
// and what the panel consumes. Read byte-wise rather than through a uint16_t*
// because the blob is a byte array in flash and nothing guarantees the entry is
// two-byte aligned - an unaligned half-word load is a fault on some cores and a
// silent penalty on others.
inline Rgb565 read_le16(const std::uint8_t* p) {
    return static_cast<Rgb565>(static_cast<std::uint16_t>(p[0]) |
                               (static_cast<std::uint16_t>(p[1]) << 8));
}

}  // namespace

Rgb565 AssetImage::authored_pixel(int x, int y, Rgb565 fallback) const {
    if (!valid() || x < 0 || y < 0 || x >= width || y >= height) {
        return fallback;
    }
    const std::size_t i = uz(y) * uz(width) + uz(x);
    if (format == AssetFormat::kRgb565) {
        return read_le16(data + i * 2u);
    }
    const std::uint8_t index = data[i];
    return index < palette_size ? palette[index] : palette[0];
}

Rect draw_asset_region(Surface& dst, const AssetImage& img, const Rect& physical_region) {
    if (!dst.valid() || !img.valid()) {
        return Rect{};
    }

    // Three-way clip: the requested region, what the surface allows, and what
    // the image actually covers. The last one matters for an image smaller than
    // the panel - without it a 240x240 asset at 1x would read past its own data
    // for the rest of the screen.
    const Rect area = clip(clip(physical_region, dst.active_clip()), img.physical_bounds());
    if (area.empty()) {
        return Rect{};
    }

    const int scale = img.scale;

    if (img.format == AssetFormat::kRgb565 && scale == 1) {
        // The common case for a native background: one authored pixel per
        // physical pixel, so each row is a straight run.
        for (int y = area.y; y < area.bottom(); ++y) {
            const std::uint8_t* src = img.data + (uz(y) * uz(img.width) + uz(area.x)) * 2u;
            Rgb565* out = dst.at(area.x, y);
            for (int i = 0; i < area.w; ++i) {
                out[i] = read_le16(src + uz(i) * 2u);
            }
        }
        return area;
    }

    // Scaled or indexed. Walk physical pixels and divide, rather than walking
    // authored pixels and multiplying: dividing handles a region whose edges
    // fall part-way through an authored pixel, which is exactly what happens
    // when a 12-row band is cut from a 2x image at an odd offset.
    for (int y = area.y; y < area.bottom(); ++y) {
        const int sy = y / scale;
        const std::size_t row = uz(sy) * uz(img.width);
        Rgb565* out = dst.at(area.x, y);
        for (int i = 0; i < area.w; ++i) {
            const int sx = (area.x + i) / scale;
            const std::size_t idx = row + uz(sx);
            if (img.format == AssetFormat::kRgb565) {
                out[i] = read_le16(img.data + idx * 2u);
            } else {
                const std::uint8_t index = img.data[idx];
                out[i] = index < img.palette_size ? img.palette[index] : img.palette[0];
            }
        }
    }
    return area;
}

Rect draw_asset(Surface& dst, const AssetImage& img) {
    return draw_asset_region(dst, img, img.physical_bounds());
}

Rect draw_asset_frame(Surface& dst, const AssetImage& img, const Rect& src,
                      int dst_x, int dst_y, bool mirror) {
    if (!dst.valid() || !img.valid() || src.empty()) {
        return Rect{};
    }

    // Clip the source against the image first. A frame rectangle that runs off
    // the atlas is a manifest error the importer should have caught, but if one
    // arrives the overlap is drawn and the rest left alone rather than reading
    // past the blob.
    const Rect s = clip(src, Rect{0, 0, img.width, img.height});
    if (s.empty()) {
        return Rect{};
    }

    const int scale = img.scale;
    // Where the clipped source lands, in physical destination coordinates. The
    // offset of `s` inside `src` is scaled too, so a frame clipped on its left
    // edge still draws its remaining columns in the right place.
    const Rect want{dst_x + (s.x - src.x) * scale,
                    dst_y + (s.y - src.y) * scale,
                    s.w * scale, s.h * scale};
    const Rect area = clip(want, dst.active_clip());
    if (area.empty()) {
        return Rect{};
    }

    const bool keyed = img.format == AssetFormat::kIndexed8 &&
                       img.transparent_index != kNoTransparency;

    // Walk PHYSICAL destination pixels and divide back into the source, for
    // the same reason draw_asset_region() does: a band cut from a 2x asset at
    // an odd offset starts part-way through an authored pixel, and iterating
    // the source instead would misplace it by one row.
    for (int y = area.y; y < area.bottom(); ++y) {
        const int sy = s.y + (y - want.y) / scale;
        const std::size_t row = uz(sy) * uz(img.width);
        Rgb565* out = dst.at(area.x, y);
        for (int i = 0; i < area.w; ++i) {
            const int off = (area.x + i - want.x) / scale;
            const int sx = mirror ? (s.x + s.w - 1 - off) : (s.x + off);
            const std::size_t idx = row + uz(sx);
            if (img.format == AssetFormat::kRgb565) {
                out[i] = read_le16(img.data + idx * 2u);
            } else {
                const std::uint8_t index = img.data[idx];
                if (keyed && index == img.transparent_index) {
                    continue;
                }
                out[i] = index < img.palette_size ? img.palette[index] : img.palette[0];
            }
        }
    }
    return area;
}

Rect draw_asset_frame_scaled(Surface& dst, const AssetImage& img, const Rect& src,
                             const Rect& dest, bool mirror) {
    if (!dst.valid() || !img.valid() || src.empty() || dest.empty()) {
        return Rect{};
    }
    // The source rectangle is in AUTHORED pixels and must lie inside the atlas.
    const Rect s = clip(src, Rect{0, 0, img.width, img.height});
    if (s.empty() || s.w != src.w || s.h != src.h) {
        // A partially off-atlas source would make the destination mapping
        // ambiguous - which part of `dest` does the missing part occupy? The
        // unscaled path can answer that because the mapping is 1:1; here it
        // cannot, so a clipped source is refused outright rather than guessed.
        return Rect{};
    }

    // Clip the DESTINATION, then sample only what survives. This is what lets a
    // 480x12 staging band draw its slice of a scaled sprite without building
    // the whole thing first.
    const Rect area = clip(dest, dst.active_clip());
    if (area.empty()) {
        return Rect{};
    }

    const bool keyed = img.format == AssetFormat::kIndexed8 &&
                       img.transparent_index != kNoTransparency;
    // `img.scale` multiplies the AUTHORED pixels, and `dest` is already in
    // physical pixels - so the source span to spread across `dest` is the
    // authored rectangle, and a 2x asset simply has fewer source pixels per
    // destination pixel. Both are handled by the same division.
    const int sw = s.w;
    const int sh = s.h;

    for (int y = area.y; y < area.bottom(); ++y) {
        // Nearest neighbour: the source row whose band contains this
        // destination row. Truncating division, which puts the sample at the
        // top of each band - consistent for every row, which is what matters:
        // an inconsistent rule makes a scaled sprite shimmer as it moves.
        const int sy = s.y + static_cast<int>(
            (static_cast<std::int64_t>(y - dest.y) * sh) / dest.h);
        const std::size_t row = uz(sy) * uz(img.width);
        Rgb565* out = dst.at(area.x, y);
        for (int i = 0; i < area.w; ++i) {
            const int off = static_cast<int>(
                (static_cast<std::int64_t>(area.x + i - dest.x) * sw) / dest.w);
            const int sx = mirror ? (s.x + sw - 1 - off) : (s.x + off);
            const std::size_t idx = row + uz(sx);
            if (img.format == AssetFormat::kRgb565) {
                out[i] = read_le16(img.data + idx * 2u);
            } else {
                const std::uint8_t index = img.data[idx];
                if (keyed && index == img.transparent_index) {
                    continue;   // BINARY transparency: the key is never blended
                }
                out[i] = index < img.palette_size ? img.palette[index] : img.palette[0];
            }
        }
    }
    return area;
}

}  // namespace lumen
