// SPDX-License-Identifier: MIT
#include "lumen/color.h"

namespace lumen {
namespace {

constexpr int clampi(int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); }

}  // namespace

Rgb565 lerp(Rgb565 a, Rgb565 b, int t_256) {
    const int t = clampi(t_256, 0, 256);
    const int inv = 256 - t;
    const int r = (red5(a) * inv + red5(b) * t) >> 8;
    const int g = (green6(a) * inv + green6(b) * t) >> 8;
    const int bl = (blue5(a) * inv + blue5(b) * t) >> 8;
    return rgb565(static_cast<std::uint8_t>(r), static_cast<std::uint8_t>(g),
                  static_cast<std::uint8_t>(bl));
}

Rgb565 scale_brightness(Rgb565 c, int num, int den) {
    if (den <= 0) {
        return c;
    }
    const int n = num < 0 ? 0 : num;
    const int r = clampi(red5(c) * n / den, 0, 31);
    const int g = clampi(green6(c) * n / den, 0, 63);
    const int b = clampi(blue5(c) * n / den, 0, 31);
    return rgb565(static_cast<std::uint8_t>(r), static_cast<std::uint8_t>(g),
                  static_cast<std::uint8_t>(b));
}

}  // namespace lumen
