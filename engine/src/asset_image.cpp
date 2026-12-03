// SPDX-License-Identifier: MIT
#include "lumen/asset_image.h"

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

}  // namespace lumen
