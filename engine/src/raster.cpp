// SPDX-License-Identifier: MIT
#include "lumen/raster.h"

namespace lumen {

void fill(Surface& s, Rgb565 c) { fill_rect(s, s.active_clip(), c); }

void fill_rect(Surface& s, const Rect& r, Rgb565 c) {
    if (!s.valid()) {
        return;
    }
    const Rect a = clip(r, s.active_clip());
    if (a.empty()) {
        return;
    }
    for (int y = a.y; y < a.bottom(); ++y) {
        Rgb565* p = s.at(a.x, y);
        for (int x = 0; x < a.w; ++x) {
            p[x] = c;
        }
    }
}

void draw_hline(Surface& s, int x, int y, int len, Rgb565 c) {
    if (len <= 0) {
        return;
    }
    fill_rect(s, Rect{x, y, len, 1}, c);
}

void draw_vline(Surface& s, int x, int y, int len, Rgb565 c) {
    if (len <= 0) {
        return;
    }
    fill_rect(s, Rect{x, y, 1, len}, c);
}

void draw_rect_outline(Surface& s, const Rect& r, Rgb565 c) {
    if (r.empty()) {
        return;
    }
    draw_hline(s, r.x, r.y, r.w, c);
    draw_hline(s, r.x, r.bottom() - 1, r.w, c);
    // Skip the corners already covered by the horizontal runs.
    if (r.h > 2) {
        draw_vline(s, r.x, r.y + 1, r.h - 2, c);
        draw_vline(s, r.right() - 1, r.y + 1, r.h - 2, c);
    }
}

void put_pixel(Surface& s, int x, int y, Rgb565 c) {
    if (!s.valid() || !contains(s.active_clip(), x, y)) {
        return;
    }
    *s.at(x, y) = c;
}

Rgb565 get_pixel(const Surface& s, int x, int y, Rgb565 fallback) {
    // Bounds, not clip: reading back a pixel the clip currently excludes is a
    // legitimate thing for a test or a diagnostic to do.
    if (!s.valid() || !contains(s.bounds(), x, y)) {
        return fallback;
    }
    return *s.at(x, y);
}

void put_logical_pixel(Surface& s, int lx, int ly, Rgb565 c) {
    fill_rect(s, Rect{lx * kScale, ly * kScale, kScale, kScale}, c);
}

void fill_logical_rect(Surface& s, const Rect& logical_rect, Rgb565 c) {
    fill_rect(s, to_physical(logical_rect), c);
}

void expand_logical_row(Surface& s, int lx0, int ly, const Rgb565* src, int logical_w) {
    if (!s.valid() || src == nullptr || logical_w <= 0) {
        return;
    }
    const Rect ac = s.active_clip();
    const int py0 = ly * kScale;
    for (int sy = 0; sy < kScale; ++sy) {
        const int py = py0 + sy;
        if (py < ac.y || py >= ac.bottom()) {
            continue;
        }
        for (int i = 0; i < logical_w; ++i) {
            const int px = (lx0 + i) * kScale;
            const Rgb565 c = src[i];
            for (int sx = 0; sx < kScale; ++sx) {
                const int x = px + sx;
                if (x >= ac.x && x < ac.right()) {
                    *s.at(x, py) = c;
                }
            }
        }
    }
}

int animation_frame(int ticks, int ticks_per_frame, int frame_count) {
    if (frame_count <= 1) {
        return 0;
    }
    const int per = ticks_per_frame > 0 ? ticks_per_frame : 1;
    // Floor-divide so that negative tick counts still advance backwards through
    // the cycle instead of producing a negative index.
    int step = ticks / per;
    if (ticks < 0 && (ticks % per) != 0) {
        --step;
    }
    int frame = step % frame_count;
    if (frame < 0) {
        frame += frame_count;
    }
    return frame;
}

Rect draw_indexed(Surface& s, const IndexedBitmap& bmp, int frame, int lx, int ly,
                  const Palette& pal) {
    if (!s.valid() || !bmp.valid() || !pal.valid()) {
        return Rect{};
    }
    if (frame < 0 || frame >= bmp.frame_count) {
        return Rect{};
    }
    const Rect want = to_physical(Rect{lx, ly, bmp.w, bmp.h});
    const Rect area = clip(want, s.active_clip());
    if (area.empty()) {
        return Rect{};
    }

    const std::uint8_t* frame_base = bmp.pixels + bmp.frame_offset(frame);

    // Iterate over physical pixels inside the clipped area and sample the
    // source. This is slower than iterating the source and clipping spans, but
    // it is obviously correct at every clip boundary, which matters more for
    // diagnostics firmware than raw throughput. The benchmark path in D06 uses
    // the same routine, so measured frame rates reflect this implementation.
    for (int py = area.y; py < area.bottom(); ++py) {
        const int sy = (py / kScale) - ly;
        if (sy < 0 || sy >= bmp.h) {
            continue;
        }
        const std::uint8_t* srow = frame_base + uz(sy) * uz(bmp.w);
        // Base of the clipped span, indexed from 0 - not from the scene x, which
        // for a staging surface would mean forming a pointer before the buffer.
        Rgb565* drow = s.at(area.x, py);
        for (int px = area.x; px < area.right(); ++px) {
            const int sx = (px / kScale) - lx;
            if (sx < 0 || sx >= bmp.w) {
                continue;
            }
            const std::uint8_t index = srow[sx];
            if (bmp.transparent_index >= 0 && index == bmp.transparent_index) {
                continue;
            }
            drow[px - area.x] = pal.at(index);
        }
    }
    return area;
}

bool logical_to_tile(const Tilemap& map, int lx, int ly, int* tx, int* ty) {
    if (!map.valid() || lx < 0 || ly < 0) {
        return false;
    }
    const int cx = lx / map.tile_size;
    const int cy = ly / map.tile_size;
    if (!map.in_bounds(cx, cy)) {
        return false;
    }
    if (tx != nullptr) {
        *tx = cx;
    }
    if (ty != nullptr) {
        *ty = cy;
    }
    return true;
}

}  // namespace lumen
