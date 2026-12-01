// SPDX-License-Identifier: MIT
// RGB565 conversion coverage.
#include "lumen/color.h"
#include "lumen_test.h"

using namespace lumen;

LUMEN_TEST(color, bit_layout_matches_panel_wiring) {
    // The 16-bit value is wired straight to the ST7701 data lines, so the bit
    // positions are part of the hardware contract, not an internal choice.
    CHECK_EQ(static_cast<int>(rgb565(31, 0, 0)), 0xF800);
    CHECK_EQ(static_cast<int>(rgb565(0, 63, 0)), 0x07E0);
    CHECK_EQ(static_cast<int>(rgb565(0, 0, 31)), 0x001F);
    CHECK_EQ(static_cast<int>(rgb565(0, 0, 0)), 0x0000);
    CHECK_EQ(static_cast<int>(rgb565(31, 63, 31)), 0xFFFF);
}

LUMEN_TEST(color, named_constants) {
    CHECK_EQ(static_cast<int>(kBlack), 0x0000);
    CHECK_EQ(static_cast<int>(kWhite), 0xFFFF);
    CHECK_EQ(static_cast<int>(kRed), 0xF800);
    CHECK_EQ(static_cast<int>(kGreen), 0x07E0);
    CHECK_EQ(static_cast<int>(kBlue), 0x001F);
    CHECK_EQ(static_cast<int>(kYellow), 0xFFE0);
    CHECK_EQ(static_cast<int>(kCyan), 0x07FF);
    CHECK_EQ(static_cast<int>(kMagenta), 0xF81F);
}

LUMEN_TEST(color, channel_extraction_round_trips) {
    for (int r = 0; r < 32; ++r) {
        for (int g = 0; g < 64; g += 7) {
            for (int b = 0; b < 32; b += 3) {
                const Rgb565 c = rgb565(static_cast<std::uint8_t>(r),
                                        static_cast<std::uint8_t>(g),
                                        static_cast<std::uint8_t>(b));
                CHECK_EQ(static_cast<int>(red5(c)), r);
                CHECK_EQ(static_cast<int>(green6(c)), g);
                CHECK_EQ(static_cast<int>(blue5(c)), b);
            }
        }
    }
}

LUMEN_TEST(color, rgb888_truncates_low_bits) {
    CHECK_EQ(static_cast<int>(rgb888(255, 255, 255)), 0xFFFF);
    CHECK_EQ(static_cast<int>(rgb888(0, 0, 0)), 0x0000);
    // 0xFF >> 3 == 31, 0xFF >> 2 == 63.
    CHECK_EQ(static_cast<int>(rgb888(248, 252, 248)), 0xFFFF);
    // Values just below a step boundary must not round up.
    CHECK_EQ(static_cast<int>(red5(rgb888(247, 0, 0))), 30);
    CHECK_EQ(static_cast<int>(green6(rgb888(0, 251, 0))), 62);
}

LUMEN_TEST(color, expansion_reaches_full_scale) {
    // Bit replication, not a plain shift: 31 must expand to 255, not 248.
    CHECK_EQ(static_cast<int>(expand5(31)), 255);
    CHECK_EQ(static_cast<int>(expand5(0)), 0);
    CHECK_EQ(static_cast<int>(expand6(63)), 255);
    CHECK_EQ(static_cast<int>(expand6(0)), 0);
    CHECK_EQ(static_cast<int>(red8(kRed)), 255);
    CHECK_EQ(static_cast<int>(green8(kGreen)), 255);
    CHECK_EQ(static_cast<int>(blue8(kBlue)), 255);
}

LUMEN_TEST(color, expansion_is_monotonic) {
    for (int v = 1; v < 32; ++v) {
        CHECK_GT(static_cast<int>(expand5(static_cast<std::uint8_t>(v))),
                 static_cast<int>(expand5(static_cast<std::uint8_t>(v - 1))));
    }
    for (int v = 1; v < 64; ++v) {
        CHECK_GT(static_cast<int>(expand6(static_cast<std::uint8_t>(v))),
                 static_cast<int>(expand6(static_cast<std::uint8_t>(v - 1))));
    }
}

LUMEN_TEST(color, rgb888_to_565_and_back_is_stable) {
    // Any colour that originated as RGB565 must survive a round trip through
    // 8-bit expansion and re-truncation unchanged. This is the property the
    // asset pipeline will rely on.
    for (int v = 0; v < 65536; v += 97) {
        const Rgb565 c = static_cast<Rgb565>(v);
        CHECK_EQ(static_cast<int>(rgb888(red8(c), green8(c), blue8(c))), static_cast<int>(c));
    }
}

LUMEN_TEST(color, byteswap_is_an_involution) {
    CHECK_EQ(static_cast<int>(byteswap(0xF800)), 0x00F8);
    CHECK_EQ(static_cast<int>(byteswap(0x1234)), 0x3412);
    for (int v = 0; v < 65536; v += 311) {
        const Rgb565 c = static_cast<Rgb565>(v);
        CHECK_EQ(static_cast<int>(byteswap(byteswap(c))), static_cast<int>(c));
    }
}

LUMEN_TEST(color, lerp_endpoints_and_midpoint) {
    CHECK_EQ(static_cast<int>(lerp(kBlack, kWhite, 0)), static_cast<int>(kBlack));
    CHECK_EQ(static_cast<int>(lerp(kBlack, kWhite, 256)), static_cast<int>(kWhite));
    // Out-of-range weights clamp rather than wrap.
    CHECK_EQ(static_cast<int>(lerp(kBlack, kWhite, -50)), static_cast<int>(kBlack));
    CHECK_EQ(static_cast<int>(lerp(kBlack, kWhite, 9999)), static_cast<int>(kWhite));
    const Rgb565 mid = lerp(kBlack, kWhite, 128);
    CHECK_EQ(static_cast<int>(red5(mid)), 15);
    CHECK_EQ(static_cast<int>(green6(mid)), 31);
    CHECK_EQ(static_cast<int>(blue5(mid)), 15);
}

LUMEN_TEST(color, scale_brightness_bounds) {
    CHECK_EQ(static_cast<int>(scale_brightness(kWhite, 255, 255)), static_cast<int>(kWhite));
    CHECK_EQ(static_cast<int>(scale_brightness(kWhite, 0, 255)), static_cast<int>(kBlack));
    // A zero denominator must not divide by zero; the input passes through.
    CHECK_EQ(static_cast<int>(scale_brightness(kRed, 1, 0)), static_cast<int>(kRed));
    // Negative numerators are treated as zero.
    CHECK_EQ(static_cast<int>(scale_brightness(kRed, -5, 255)), static_cast<int>(kBlack));
    // Scaling never exceeds full scale even with num > den.
    const Rgb565 over = scale_brightness(kWhite, 1000, 255);
    CHECK_EQ(static_cast<int>(over), static_cast<int>(kWhite));
}

LUMEN_TEST(color, scale_brightness_is_monotonic_in_level) {
    int prev = -1;
    for (int level = 0; level <= 255; level += 5) {
        const int g = green6(scale_brightness(kWhite, level, 255));
        CHECK_GE(g, prev);
        prev = g;
    }
}
