// SPDX-License-Identifier: MIT
#include "lumen/staged_update.h"

#include <cstring>

namespace lumen {

int band_count(const Rect& logical_region, int band_logical_rows) {
    if (logical_region.empty() || band_logical_rows <= 0) {
        return 0;
    }
    return (logical_region.h + band_logical_rows - 1) / band_logical_rows;
}

Rect band_logical_rect(const Rect& logical_region, int band_logical_rows, int i) {
    const int n = band_count(logical_region, band_logical_rows);
    if (i < 0 || i >= n) {
        return Rect{};
    }
    const int y = logical_region.y + i * band_logical_rows;
    const int remaining = logical_region.bottom() - y;
    const int h = remaining < band_logical_rows ? remaining : band_logical_rows;
    return Rect{logical_region.x, y, logical_region.w, h};
}

void blit_region(Surface& dst, const Surface& src, const Rect& physical) {
    if (!dst.valid() || !src.valid()) {
        return;
    }
    const Rect area = clip(clip(physical, dst.bounds()), src.bounds());
    if (area.empty()) {
        return;
    }
    const std::size_t row_bytes = static_cast<std::size_t>(area.w) * sizeof(Rgb565);
    for (int y = area.y; y < area.bottom(); ++y) {
        // memcpy rather than a pixel loop: this is the only part of a staged
        // update whose duration the panel can see, so it is the one place where
        // the generated code matters.
        std::memcpy(dst.at(area.x, y), src.at(area.x, y), row_bytes);
    }
}

}  // namespace lumen
