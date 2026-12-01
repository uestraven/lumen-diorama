// SPDX-License-Identifier: MIT
// Display test patterns: the properties the owner will be asked to confirm
// visually are asserted here numerically, so a regression is caught before the
// board is ever plugged in.
#include <vector>

#include "lumen/geometry.h"
#include "lumen/patterns.h"
#include "lumen_test.h"

using namespace lumen;
using namespace lumen::patterns;

namespace {

struct Fb {
    std::vector<Rgb565> storage;
    Surface s;
    explicit Fb(Rgb565 init = 0)
        : storage(static_cast<std::size_t>(kPhysicalWidth) * kPhysicalHeight, init) {
        s.pixels = storage.data();
        s.w = kPhysicalWidth;
        s.h = kPhysicalHeight;
        s.stride = kPhysicalWidth;
    }
    Rgb565 at(int x, int y) const { return get_pixel(s, x, y); }
};

int count_colour(const Fb& fb, Rgb565 c) {
    int n = 0;
    for (Rgb565 v : fb.storage) {
        if (v == c) {
            ++n;
        }
    }
    return n;
}

}  // namespace

// --- D01 ------------------------------------------------------------------

LUMEN_TEST(d01, colour_order_is_black_white_rgb) {
    CHECK_EQ(static_cast<int>(solid_colour(0)), static_cast<int>(kBlack));
    CHECK_EQ(static_cast<int>(solid_colour(1)), static_cast<int>(kWhite));
    CHECK_EQ(static_cast<int>(solid_colour(2)), static_cast<int>(kRed));
    CHECK_EQ(static_cast<int>(solid_colour(3)), static_cast<int>(kGreen));
    CHECK_EQ(static_cast<int>(solid_colour(4)), static_cast<int>(kBlue));
    // Out-of-range phases fall back to black rather than reading past the table.
    CHECK_EQ(static_cast<int>(solid_colour(-1)), static_cast<int>(kBlack));
    CHECK_EQ(static_cast<int>(solid_colour(5)), static_cast<int>(kBlack));
}

LUMEN_TEST(d01, fills_every_pixel_with_one_colour) {
    for (int phase = 0; phase < 5; ++phase) {
        Fb fb(0x1234);
        draw_d01(fb.s, phase);
        CHECK_EQ(count_colour(fb, solid_colour(phase)), kPhysicalWidth * kPhysicalHeight);
    }
}

LUMEN_TEST(d01, primaries_exercise_each_channel_fully) {
    // A full-scale primary drives every data line of that channel high, which
    // is what makes a broken data line visible.
    CHECK_EQ(static_cast<int>(red5(solid_colour(2))), 31);
    CHECK_EQ(static_cast<int>(green6(solid_colour(2))), 0);
    CHECK_EQ(static_cast<int>(blue5(solid_colour(2))), 0);
    CHECK_EQ(static_cast<int>(green6(solid_colour(3))), 63);
    CHECK_EQ(static_cast<int>(blue5(solid_colour(4))), 31);
    CHECK_EQ(static_cast<int>(solid_colour(1)), 0xFFFF);
}

// --- D02 ------------------------------------------------------------------

LUMEN_TEST(d02, ramps_are_monotonic_left_to_right) {
    Fb fb;
    draw_d02(fb.s, 0);
    const int band = kPhysicalHeight / 4;
    // Red band.
    int prev = -1;
    for (int x = 0; x < kPhysicalWidth; ++x) {
        const int r = red5(fb.at(x, band / 2));
        CHECK_GE(r, prev);
        prev = r;
    }
    // Green band.
    prev = -1;
    for (int x = 0; x < kPhysicalWidth; ++x) {
        const int g = green6(fb.at(x, band + band / 2));
        CHECK_GE(g, prev);
        prev = g;
    }
}

LUMEN_TEST(d02, ramps_reach_both_extremes) {
    Fb fb;
    draw_d02(fb.s, 0);
    const int band = kPhysicalHeight / 4;
    CHECK_EQ(static_cast<int>(red5(fb.at(0, band / 2))), 0);
    CHECK_EQ(static_cast<int>(red5(fb.at(kPhysicalWidth - 1, band / 2))), 31);
    CHECK_EQ(static_cast<int>(green6(fb.at(kPhysicalWidth - 1, band + band / 2))), 63);
}

LUMEN_TEST(d02, each_band_isolates_one_channel) {
    Fb fb;
    draw_d02(fb.s, 0);
    const int band = kPhysicalHeight / 4;
    const int x = kPhysicalWidth - 1;
    // Red band: green and blue stay zero, so cross-talk between data lines is
    // visible as a colour cast.
    CHECK_EQ(static_cast<int>(green6(fb.at(x, band / 2))), 0);
    CHECK_EQ(static_cast<int>(blue5(fb.at(x, band / 2))), 0);
    // Green band.
    CHECK_EQ(static_cast<int>(red5(fb.at(x, band + band / 2))), 0);
    CHECK_EQ(static_cast<int>(blue5(fb.at(x, band + band / 2))), 0);
    // Blue band.
    CHECK_EQ(static_cast<int>(red5(fb.at(x, 2 * band + band / 2))), 0);
    CHECK_EQ(static_cast<int>(green6(fb.at(x, 2 * band + band / 2))), 0);
    // Grey band drives all three.
    CHECK_GT(static_cast<int>(red5(fb.at(x, 3 * band + band / 2))), 0);
    CHECK_GT(static_cast<int>(green6(fb.at(x, 3 * band + band / 2))), 0);
    CHECK_GT(static_cast<int>(blue5(fb.at(x, 3 * band + band / 2))), 0);
}

LUMEN_TEST(d02, colour_bars_are_eight_equal_full_height_bars) {
    Fb fb;
    draw_d02(fb.s, 1);
    const int bar_w = kPhysicalWidth / 8;
    for (int i = 0; i < 8; ++i) {
        const Rgb565 top = fb.at(i * bar_w + 1, 0);
        const Rgb565 bottom = fb.at(i * bar_w + 1, kPhysicalHeight - 1);
        CHECK_EQ(static_cast<int>(top), static_cast<int>(bottom));
    }
    // Neighbouring bars must differ, or a bar boundary would be invisible.
    for (int i = 1; i < 8; ++i) {
        CHECK_NE(static_cast<int>(fb.at((i - 1) * bar_w + 1, 10)),
                 static_cast<int>(fb.at(i * bar_w + 1, 10)));
    }
}

LUMEN_TEST(d02, byte_order_halves_differ) {
    Fb fb;
    draw_d02(fb.s, 2);
    const int half = kPhysicalHeight / 2;
    const int step = kPhysicalWidth / 16;
    int differing = 0;
    for (int i = 0; i < 16; ++i) {
        const int x = i * step + 1;
        const Rgb565 ref = fb.at(x, 2);
        const Rgb565 swapped = fb.at(x, half + 2);
        CHECK_EQ(static_cast<int>(swapped), static_cast<int>(byteswap(ref)));
        if (ref != swapped) {
            ++differing;
        }
    }
    // Most columns must visibly differ; only palindromic values can match.
    CHECK_GE(differing, 14);
}

// --- D03 ------------------------------------------------------------------

LUMEN_TEST(d03, border_covers_the_outermost_row_and_column) {
    Fb fb;
    draw_d03(fb.s, 0);
    // Corner pixels are magenta markers, so test the edges away from them.
    for (int x = 40; x < kPhysicalWidth - 40; ++x) {
        CHECK_NE(static_cast<int>(fb.at(x, 0)), static_cast<int>(kBlack));
        CHECK_NE(static_cast<int>(fb.at(x, kPhysicalHeight - 1)), static_cast<int>(kBlack));
    }
    for (int y = 40; y < kPhysicalHeight - 40; ++y) {
        CHECK_NE(static_cast<int>(fb.at(0, y)), static_cast<int>(kBlack));
        CHECK_NE(static_cast<int>(fb.at(kPhysicalWidth - 1, y)), static_cast<int>(kBlack));
    }
    // One pixel in from the border is background, proving the border is exactly
    // one pixel wide.
    CHECK_EQ(static_cast<int>(fb.at(200, 1)), static_cast<int>(kBlack));
    CHECK_EQ(static_cast<int>(fb.at(1, 200)), static_cast<int>(kBlack));
}

LUMEN_TEST(d03, extreme_corner_pixels_are_addressed) {
    // If the panel were addressed as 479 x 479 these would be missing.
    Fb fb;
    draw_d03(fb.s, 0);
    CHECK_EQ(static_cast<int>(fb.at(0, 0)), static_cast<int>(kMagenta));
    CHECK_EQ(static_cast<int>(fb.at(kPhysicalWidth - 1, 0)), static_cast<int>(kMagenta));
    CHECK_EQ(static_cast<int>(fb.at(0, kPhysicalHeight - 1)), static_cast<int>(kMagenta));
    CHECK_EQ(static_cast<int>(fb.at(kPhysicalWidth - 1, kPhysicalHeight - 1)),
             static_cast<int>(kMagenta));
}

LUMEN_TEST(d03, corner_markers_are_distinguishable) {
    Fb fb;
    draw_d03(fb.s, 0);
    CHECK_EQ(static_cast<int>(fb.at(8, 8)), static_cast<int>(kRed));
    CHECK_EQ(static_cast<int>(fb.at(kPhysicalWidth - 9, 8)), static_cast<int>(kGreen));
    CHECK_EQ(static_cast<int>(fb.at(8, kPhysicalHeight - 9)), static_cast<int>(kBlue));
    CHECK_EQ(static_cast<int>(fb.at(kPhysicalWidth - 9, kPhysicalHeight - 9)),
             static_cast<int>(kYellow));
}

LUMEN_TEST(d03, alternating_lines_are_exactly_one_pixel) {
    Fb fb;
    draw_d03(fb.s, 1);
    const int half = kPhysicalHeight / 2;
    // Top half: horizontal lines, so colour depends only on y.
    for (int y = 0; y < half; ++y) {
        const Rgb565 want = (y & 1) ? kBlack : kWhite;
        CHECK_EQ(static_cast<int>(fb.at(0, y)), static_cast<int>(want));
        CHECK_EQ(static_cast<int>(fb.at(239, y)), static_cast<int>(want));
        CHECK_EQ(static_cast<int>(fb.at(kPhysicalWidth - 1, y)), static_cast<int>(want));
    }
    // Bottom half: vertical lines, so colour depends only on x.
    for (int x = 0; x < kPhysicalWidth; ++x) {
        const Rgb565 want = (x & 1) ? kBlack : kWhite;
        CHECK_EQ(static_cast<int>(fb.at(x, half)), static_cast<int>(want));
        CHECK_EQ(static_cast<int>(fb.at(x, kPhysicalHeight - 1)), static_cast<int>(want));
    }
}

LUMEN_TEST(d03, checkerboard_is_one_pixel_and_balanced) {
    Fb fb;
    draw_d03(fb.s, 2);
    for (int y = 0; y < kPhysicalHeight; y += 37) {
        for (int x = 0; x < kPhysicalWidth; x += 41) {
            const Rgb565 want = ((x ^ y) & 1) ? kBlack : kWhite;
            CHECK_EQ(static_cast<int>(fb.at(x, y)), static_cast<int>(want));
        }
    }
    // Exactly half the pixels of each colour.
    const int total = kPhysicalWidth * kPhysicalHeight;
    CHECK_EQ(count_colour(fb, kWhite), total / 2);
    CHECK_EQ(count_colour(fb, kBlack), total / 2);
}

// --- D04 ------------------------------------------------------------------

LUMEN_TEST(d04, checkerboard_blocks_are_two_by_two) {
    Fb fb;
    draw_d04(fb.s, 0);
    // Away from the corner blocks and the label, every 2 x 2 block must be
    // internally uniform and differ from its neighbour.
    for (int ly = 20; ly < 100; ++ly) {
        for (int lx = 20; lx < 100; ++lx) {
            const Rgb565 c = fb.at(lx * 2, ly * 2);
            CHECK_EQ(static_cast<int>(fb.at(lx * 2 + 1, ly * 2)), static_cast<int>(c));
            CHECK_EQ(static_cast<int>(fb.at(lx * 2, ly * 2 + 1)), static_cast<int>(c));
            CHECK_EQ(static_cast<int>(fb.at(lx * 2 + 1, ly * 2 + 1)), static_cast<int>(c));
            CHECK_NE(static_cast<int>(fb.at(lx * 2 + 2, ly * 2)), static_cast<int>(c));
        }
    }
}

LUMEN_TEST(d04, logical_corner_blocks_are_sixteen_physical_pixels_wide) {
    Fb fb;
    draw_d04(fb.s, 0);
    // 8 logical pixels at 2x == 16 physical pixels.
    CHECK_EQ(static_cast<int>(fb.at(0, 0)), static_cast<int>(kRed));
    CHECK_EQ(static_cast<int>(fb.at(15, 15)), static_cast<int>(kRed));
    CHECK_NE(static_cast<int>(fb.at(16, 15)), static_cast<int>(kRed));
    CHECK_EQ(static_cast<int>(fb.at(kPhysicalWidth - 1, 0)), static_cast<int>(kGreen));
    CHECK_EQ(static_cast<int>(fb.at(kPhysicalWidth - 16, 15)), static_cast<int>(kGreen));
    CHECK_EQ(static_cast<int>(fb.at(0, kPhysicalHeight - 1)), static_cast<int>(kBlue));
    CHECK_EQ(static_cast<int>(fb.at(kPhysicalWidth - 1, kPhysicalHeight - 1)),
             static_cast<int>(kYellow));
}

LUMEN_TEST(d04, isolated_logical_pixel_is_a_two_by_two_square) {
    Fb fb;
    draw_d04(fb.s, 1);
    // Logical (120, 60) is drawn red; the diagonals avoid that point.
    CHECK_EQ(static_cast<int>(fb.at(240, 120)), static_cast<int>(kRed));
    CHECK_EQ(static_cast<int>(fb.at(241, 120)), static_cast<int>(kRed));
    CHECK_EQ(static_cast<int>(fb.at(240, 121)), static_cast<int>(kRed));
    CHECK_EQ(static_cast<int>(fb.at(241, 121)), static_cast<int>(kRed));
    CHECK_NE(static_cast<int>(fb.at(242, 120)), static_cast<int>(kRed));
    CHECK_NE(static_cast<int>(fb.at(239, 120)), static_cast<int>(kRed));
    CHECK_NE(static_cast<int>(fb.at(240, 122)), static_cast<int>(kRed));
}

LUMEN_TEST(d04, diagonal_occupies_two_by_two_steps) {
    Fb fb;
    draw_d04(fb.s, 1);
    for (int l = 10; l < 100; ++l) {
        CHECK_EQ(static_cast<int>(fb.at(l * 2, l * 2)), static_cast<int>(kWhite));
        CHECK_EQ(static_cast<int>(fb.at(l * 2 + 1, l * 2 + 1)), static_cast<int>(kWhite));
    }
}

LUMEN_TEST(d04, uses_only_even_aligned_blocks) {
    // The decisive property for D04: every written pixel belongs to a uniform
    // 2 x 2 block aligned to even coordinates. A single-physical-pixel artefact
    // anywhere would fail this.
    for (int phase = 0; phase < 2; ++phase) {
        Fb fb;
        draw_d04(fb.s, phase);
        int violations = 0;
        for (int ly = 0; ly < kLogicalHeight; ++ly) {
            for (int lx = 0; lx < kLogicalWidth; ++lx) {
                const Rgb565 c = fb.at(lx * 2, ly * 2);
                if (fb.at(lx * 2 + 1, ly * 2) != c || fb.at(lx * 2, ly * 2 + 1) != c ||
                    fb.at(lx * 2 + 1, ly * 2 + 1) != c) {
                    ++violations;
                }
            }
        }
        CHECK_EQ(violations, 0);
    }
}

// --- D05 ------------------------------------------------------------------

LUMEN_TEST(d05, is_a_pure_function_of_time) {
    Fb a;
    Fb b;
    draw_d05(a.s, 1234);
    draw_d05(b.s, 1234);
    CHECK(a.storage == b.storage);
}

LUMEN_TEST(d05, content_changes_over_time) {
    Fb a;
    Fb b;
    draw_d05(a.s, 0);
    draw_d05(b.s, 500);
    CHECK_FALSE(a.storage == b.storage);
}

LUMEN_TEST(d05, sweeping_bar_covers_the_whole_height_over_a_cycle) {
    // The bar is the tearing probe, so it must actually traverse the panel.
    bool seen_top = false;
    bool seen_bottom = false;
    const auto row_has_white = [](const Fb& fb, int y) {
        for (int x = 0; x < kPhysicalWidth; ++x) {
            if (fb.at(x, y) == kWhite) {
                return true;
            }
        }
        return false;
    };
    for (std::uint32_t t = 0; t < 2600; t += 4) {
        Fb fb;
        draw_d05(fb.s, t);
        if (row_has_white(fb, 2)) {
            seen_top = true;
        }
        if (row_has_white(fb, kPhysicalHeight - 3)) {
            seen_bottom = true;
        }
    }
    CHECK(seen_top);
    CHECK(seen_bottom);
}

LUMEN_TEST(d05, never_writes_out_of_bounds_across_a_long_sweep) {
    // Shapes deliberately straddle the edges; under ASan this is the real
    // assertion. The surrounding checks confirm the frame is still drawn.
    for (std::uint32_t t = 0; t < 40000; t += 311) {
        Fb fb(0xDEAD);
        draw_d05(fb.s, t);
        CHECK_EQ(count_colour(fb, 0xDEAD), 0);
    }
}

// --- D07 ------------------------------------------------------------------

LUMEN_TEST(d07, brightness_schedule_descends_then_restores) {
    CHECK_EQ(d07_brightness_percent(0), 100);
    CHECK_GT(d07_brightness_percent(0), d07_brightness_percent(1));
    CHECK_GT(d07_brightness_percent(1), d07_brightness_percent(2));
    CHECK_GT(d07_brightness_percent(2), d07_brightness_percent(3));
    // The final phase restores the normal operating brightness, as required.
    CHECK_EQ(d07_brightness_percent(kD07PhaseCount - 1), kOperatingBrightnessPercent);
}

LUMEN_TEST(d07, brightness_levels_are_in_range) {
    for (int p = 0; p < kD07PhaseCount; ++p) {
        CHECK_GE(d07_brightness_percent(p), 0);
        CHECK_LE(d07_brightness_percent(p), 100);
    }
    // Out-of-range phases fall back to the safe operating level rather than
    // leaving the panel dark.
    CHECK_EQ(d07_brightness_percent(-1), kOperatingBrightnessPercent);
    CHECK_EQ(d07_brightness_percent(99), kOperatingBrightnessPercent);
}

LUMEN_TEST(d07, step_marker_tracks_the_phase) {
    for (int p = 0; p < kD07PhaseCount; ++p) {
        Fb fb;
        draw_d07(fb.s, p, d07_brightness_percent(p));
        for (int i = 0; i < kD07PhaseCount; ++i) {
            const Rgb565 c = fb.at(20 + i * 40 + 4, 44);
            if (i == p) {
                CHECK_EQ(static_cast<int>(c), static_cast<int>(kWhite));
            } else {
                CHECK_NE(static_cast<int>(c), static_cast<int>(kWhite));
            }
        }
    }
}

LUMEN_TEST(d07, grey_wedge_is_monotonic) {
    Fb fb;
    draw_d07(fb.s, 0, 100);
    const int y = kPhysicalHeight / 3 + 10;
    int prev = -1;
    for (int x = 0; x < kPhysicalWidth; ++x) {
        const int g = green6(fb.at(x, y));
        CHECK_GE(g, prev);
        prev = g;
    }
}

// --- Cross-pattern safety -------------------------------------------------

LUMEN_TEST(patterns, all_patterns_tolerate_an_invalid_surface) {
    Surface bad;
    draw_d01(bad, 0);
    draw_d02(bad, 0);
    draw_d03(bad, 0);
    draw_d04(bad, 0);
    draw_d05(bad, 0);
    draw_d07(bad, 0, 50);
    CHECK(true);  // reaching here without a crash is the assertion
}

LUMEN_TEST(patterns, all_patterns_tolerate_a_tiny_surface) {
    // Not the shipping geometry, but a guard against hard-coded 480 assumptions
    // writing past the end of a smaller buffer.
    std::vector<Rgb565> small(8 * 8, 0);
    Surface s;
    s.pixels = small.data();
    s.w = 8;
    s.h = 8;
    s.stride = 8;
    for (int p = 0; p < 5; ++p) {
        draw_d01(s, p);
    }
    for (int p = 0; p < 3; ++p) {
        draw_d02(s, p);
        draw_d03(s, p);
    }
    for (int p = 0; p < 2; ++p) {
        draw_d04(s, p);
    }
    draw_d05(s, 777);
    draw_d07(s, 2, 40);
    CHECK(true);
}

LUMEN_TEST(patterns, every_phase_of_every_pattern_writes_something) {
    const int phases[7] = {5, 3, 3, 2, 1, 1, kD07PhaseCount};
    for (int test = 1; test <= 7; ++test) {
        for (int p = 0; p < phases[test - 1]; ++p) {
            Fb fb(0xDEAD);
            switch (test) {
                case 1: draw_d01(fb.s, p); break;
                case 2: draw_d02(fb.s, p); break;
                case 3: draw_d03(fb.s, p); break;
                case 4: draw_d04(fb.s, p); break;
                case 5: draw_d05(fb.s, 100); break;
                case 6: continue;  // D06 is covered by test_scene
                case 7: draw_d07(fb.s, p, d07_brightness_percent(p)); break;
                default: break;
            }
            // Every pattern must repaint the entire panel, so no stale content
            // from a previous test can survive a transition.
            CHECK_EQ(count_colour(fb, 0xDEAD), 0);
        }
    }
}
