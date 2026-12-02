// SPDX-License-Identifier: MIT
#include "lumen/patterns.h"

#include "lumen/font.h"
#include "lumen/geometry.h"

namespace lumen {
namespace patterns {
namespace {

constexpr Rgb565 kSolids[5] = {kBlack, kWhite, kRed, kGreen, kBlue};

constexpr Rgb565 kBars[8] = {kWhite, kYellow, kCyan, kGreen, kMagenta, kRed, kBlue, kBlack};

constexpr int kD07Levels[kD07PhaseCount] = {100, 70, 40, 15, kOperatingBrightnessPercent};

}  // namespace

Rgb565 solid_colour(int phase) {
    if (phase < 0 || phase >= 5) {
        return kBlack;
    }
    return kSolids[phase];
}

void draw_d01(Surface& s, int phase) { fill(s, solid_colour(phase)); }

void draw_d02(Surface& s, int phase) {
    if (!s.valid()) {
        return;
    }
    switch (phase) {
        case 0: {
            // Four horizontal bands. Each band steps one channel across its full
            // range using every representable level exactly once per 480/32 (or
            // /64) columns, so quantisation banding is expected and uniform; an
            // uneven or reversed ramp indicates a wiring or conversion fault.
            const int band = s.h / 4;
            for (int y = 0; y < s.h; ++y) {
                const int which = band > 0 ? (y / band) : 0;
                Rgb565* row = s.at(s.origin_x, y);  // D-patterns always target the framebuffer
                for (int x = 0; x < s.w; ++x) {
                    const int r5 = (x * 32) / (s.w > 0 ? s.w : 1);
                    const int g6 = (x * 64) / (s.w > 0 ? s.w : 1);
                    Rgb565 c = kBlack;
                    switch (which) {
                        case 0: c = rgb565(static_cast<std::uint8_t>(r5), 0, 0); break;
                        case 1: c = rgb565(0, static_cast<std::uint8_t>(g6), 0); break;
                        case 2: c = rgb565(0, 0, static_cast<std::uint8_t>(r5)); break;
                        default:
                            c = rgb565(static_cast<std::uint8_t>(r5),
                                       static_cast<std::uint8_t>(g6),
                                       static_cast<std::uint8_t>(r5));
                            break;
                    }
                    row[x] = c;
                }
            }
            break;
        }
        case 1: {
            for (int i = 0; i < 8; ++i) {
                const int x0 = (s.w * i) / 8;
                const int x1 = (s.w * (i + 1)) / 8;
                fill_rect(s, Rect{x0, 0, x1 - x0, s.h}, kBars[i]);
            }
            break;
        }
        default: {
            // Byte-order check. The top half shows a reference sequence; the
            // bottom half shows the same values byte-swapped. If the scanout
            // path swapped bytes, the halves would look identical instead of
            // obviously different.
            fill(s, kBlack);
            const int half = s.h / 2;
            const int step = s.w / 16 > 0 ? s.w / 16 : 1;
            for (int i = 0; i < 16; ++i) {
                const Rgb565 ref = rgb565(static_cast<std::uint8_t>(i * 2),
                                          static_cast<std::uint8_t>(i * 4),
                                          static_cast<std::uint8_t>(31 - i * 2));
                fill_rect(s, Rect{i * step, 0, step, half}, ref);
                fill_rect(s, Rect{i * step, half, step, s.h - half}, byteswap(ref));
            }
            draw_text_physical(s, 8, half - 12, "REF", kWhite, kBlack);
            draw_text_physical(s, 8, half + 4, "SWAPPED", kWhite, kBlack);
            break;
        }
    }
}

void draw_d03(Surface& s, int phase) {
    if (!s.valid()) {
        return;
    }
    switch (phase) {
        case 0: {
            fill(s, kBlack);
            // One-pixel border on the outermost row and column. If any edge is
            // missing the panel is not being addressed over its full extent.
            draw_rect_outline(s, s.bounds(), kWhite);
            // Corner markers: 16 x 16 squares, each a different colour so the
            // owner can describe exactly which corner is wrong.
            const int m = 16;
            fill_rect(s, Rect{1, 1, m, m}, kRed);                       // top-left
            fill_rect(s, Rect{s.w - 1 - m, 1, m, m}, kGreen);           // top-right
            fill_rect(s, Rect{1, s.h - 1 - m, m, m}, kBlue);            // bottom-left
            fill_rect(s, Rect{s.w - 1 - m, s.h - 1 - m, m, m}, kYellow);  // bottom-right
            // Orientation labels.
            draw_text_physical(s, s.w / 2 - 12, 20, "TOP", kWhite, kBlack);
            draw_text_physical(s, s.w / 2 - 24, s.h - 28, "BOTTOM", kWhite, kBlack);
            draw_text_physical(s, 22, s.h / 2 - 4, "LEFT", kWhite, kBlack);
            draw_text_physical(s, s.w - 22 - 5 * kGlyphAdvance, s.h / 2 - 4, "RIGHT", kWhite,
                               kBlack);
            draw_text_physical(s, s.w / 2 - 36, s.h / 2 - 12, "D03 480X480", kWhite, kBlack);
            // Single pixels one in from each corner, to confirm there is no
            // off-by-one in the addressed area.
            put_pixel(s, 0, 0, kMagenta);
            put_pixel(s, s.w - 1, 0, kMagenta);
            put_pixel(s, 0, s.h - 1, kMagenta);
            put_pixel(s, s.w - 1, s.h - 1, kMagenta);
            break;
        }
        case 1: {
            // Alternating single-pixel lines: horizontal in the top half,
            // vertical in the bottom. Any row or column doubling, or a visible
            // beat pattern, points at a timing or addressing fault.
            const int half = s.h / 2;
            for (int y = 0; y < s.h; ++y) {
                Rgb565* row = s.at(s.origin_x, y);  // D-patterns always target the framebuffer
                if (y < half) {
                    const Rgb565 c = (y & 1) ? kBlack : kWhite;
                    for (int x = 0; x < s.w; ++x) {
                        row[x] = c;
                    }
                } else {
                    for (int x = 0; x < s.w; ++x) {
                        row[x] = (x & 1) ? kBlack : kWhite;
                    }
                }
            }
            break;
        }
        default: {
            for (int y = 0; y < s.h; ++y) {
                Rgb565* row = s.at(s.origin_x, y);  // D-patterns always target the framebuffer
                for (int x = 0; x < s.w; ++x) {
                    row[x] = ((x ^ y) & 1) ? kBlack : kWhite;
                }
            }
            break;
        }
    }
}

void draw_d04(Surface& s, int phase) {
    if (!s.valid()) {
        return;
    }
    // Everything below goes through the logical coordinate helpers, so the
    // 2x expansion is the only path exercised.
    if (phase == 0) {
        for (int ly = 0; ly < kLogicalHeight; ++ly) {
            for (int lx = 0; lx < kLogicalWidth; ++lx) {
                put_logical_pixel(s, lx, ly, ((lx ^ ly) & 1) ? kBlack : kWhite);
            }
        }
        // Logical corner blocks: 8 logical pixels => 16 physical pixels.
        fill_logical_rect(s, Rect{0, 0, 8, 8}, kRed);
        fill_logical_rect(s, Rect{kLogicalWidth - 8, 0, 8, 8}, kGreen);
        fill_logical_rect(s, Rect{0, kLogicalHeight - 8, 8, 8}, kBlue);
        fill_logical_rect(s, Rect{kLogicalWidth - 8, kLogicalHeight - 8, 8, 8}, kYellow);
        draw_text_logical(s, 40, 112, "D04 2X 240", kWhite, kBlack);
        return;
    }

    // phase 1: a logical diagonal plus a ruler every 10 logical pixels.
    fill(s, kBlack);
    for (int i = 0; i < kLogicalWidth; ++i) {
        put_logical_pixel(s, i, i, kWhite);
        put_logical_pixel(s, kLogicalWidth - 1 - i, i, kCyan);
    }
    for (int i = 0; i < kLogicalWidth; i += 10) {
        const Rgb565 c = (i % 50 == 0) ? kYellow : kMagenta;
        fill_logical_rect(s, Rect{i, 0, 1, (i % 50 == 0) ? 8 : 4}, c);
        fill_logical_rect(s, Rect{0, i, (i % 50 == 0) ? 8 : 4, 1}, c);
    }
    // A single isolated logical pixel. On a correct 2x expansion this is a
    // 2 x 2 physical square; if it appears as a single physical pixel the
    // scaling path is wrong.
    put_logical_pixel(s, 120, 60, kRed);
    draw_text_logical(s, 30, 130, "ONE LOGICAL PX = 2X2", kWhite, kBlack);
}

void draw_d05(Surface& s, std::uint32_t tick_ms) {
    if (!s.valid()) {
        return;
    }
    fill(s, rgb888(16, 16, 32));

    // A static reference grid, so tearing shows as a displaced grid line rather
    // than only as a smeared sprite.
    for (int x = 0; x < s.w; x += 60) {
        draw_vline(s, x, 0, s.h, rgb888(48, 48, 72));
    }
    for (int y = 0; y < s.h; y += 60) {
        draw_hline(s, 0, y, s.w, rgb888(48, 48, 72));
    }

    const int t = static_cast<int>(tick_ms);

    // Horizontal bar sweeping top to bottom: the classic tearing probe. A tear
    // appears as a horizontal discontinuity in this bar.
    {
        const int span = s.h + 40;
        const int y = ((t / 4) % span) - 20;
        fill_rect(s, Rect{0, y, s.w, 8}, kWhite);
    }

    // Four bouncing squares of different sizes and speeds.
    struct Mover {
        int size;
        int period_x;
        int period_y;
        Rgb565 colour;
    };
    const Mover movers[4] = {
        {40, 2300, 1700, kRed},
        {28, 1300, 2900, kGreen},
        {56, 3100, 1100, kCyan},
        {16, 700, 900, kYellow},
    };
    for (const Mover& m : movers) {
        const int range_x = s.w - m.size;
        const int range_y = s.h - m.size;
        // Triangle wave in each axis.
        const int px = range_x > 0 ? ((t % (2 * m.period_x)) < m.period_x
                                          ? (t % m.period_x) * range_x / m.period_x
                                          : range_x - (t % m.period_x) * range_x / m.period_x)
                                   : 0;
        const int py = range_y > 0 ? ((t % (2 * m.period_y)) < m.period_y
                                          ? (t % m.period_y) * range_y / m.period_y
                                          : range_y - (t % m.period_y) * range_y / m.period_y)
                                   : 0;
        fill_rect(s, Rect{px, py, m.size, m.size}, m.colour);
    }

    // Two shapes that straddle the viewport edge, to exercise clipping.
    {
        const int o = (t / 6) % 120;
        fill_rect(s, Rect{-30 + o, 10, 60, 24}, kMagenta);
        fill_rect(s, Rect{s.w - 30 - o, s.h - 40, 60, 24}, kMagenta);
    }

    draw_text_physical(s, 8, s.h - 12, "D05 MOTION", kWhite, kBlack);
}

int d07_brightness_percent(int phase) {
    if (phase < 0 || phase >= kD07PhaseCount) {
        return kOperatingBrightnessPercent;
    }
    return kD07Levels[phase];
}

void draw_d07(Surface& s, int phase, int percent) {
    if (!s.valid()) {
        return;
    }
    fill(s, kBlack);
    // A grey wedge spanning the full panel: at low backlight levels the dark
    // end should crush first, which is what makes a brightness change visible.
    const int bar_h = s.h / 3;
    for (int x = 0; x < s.w; ++x) {
        const int g6 = (x * 64) / (s.w > 0 ? s.w : 1);
        const int r5 = (x * 32) / (s.w > 0 ? s.w : 1);
        const Rgb565 c = rgb565(static_cast<std::uint8_t>(r5),
                                static_cast<std::uint8_t>(g6),
                                static_cast<std::uint8_t>(r5));
        draw_vline(s, x, bar_h, bar_h, c);
    }
    // Step markers so the operator can count the phases without the serial log.
    for (int i = 0; i < kD07PhaseCount; ++i) {
        const Rect r{20 + i * 40, 40, 32, 32};
        fill_rect(s, r, i == phase ? kWhite : rgb888(60, 60, 60));
    }
    char label[20] = {'D', '0', '7', ' ', 'B', 'L', ' ', 0};
    int n = 7;
    if (percent >= 100) {
        label[n++] = '1';
        label[n++] = '0';
        label[n++] = '0';
    } else {
        if (percent >= 10) {
            label[n++] = static_cast<char>('0' + (percent / 10) % 10);
        }
        label[n++] = static_cast<char>('0' + percent % 10);
    }
    label[n++] = '%';
    label[n] = '\0';
    draw_text_physical(s, 20, 2 * bar_h + 20, label, kWhite, kBlack);
}

}  // namespace patterns
}  // namespace lumen
