// SPDX-License-Identifier: MIT
// Project LUMEN - RGB565 colour primitives.
//
// Platform-independent and host-testable: this header must not include any
// Pico SDK or other target-specific headers.
#ifndef LUMEN_COLOR_H
#define LUMEN_COLOR_H

#include <cstdint>

namespace lumen {

// A pixel as the ST7701 consumes it over the 16-bit parallel RGB bus.
//
// Bit layout (bit 15 .. bit 0):  R4 R3 R2 R1 R0 G5 G4 G3 G2 G1 G0 B4 B3 B2 B1 B0
//
// On the Waveshare RP2350-LCD-4 the 16 data lines are wired to GPIO24..GPIO39 in
// ascending bit order, so bit 0 of this value appears on GPIO24 and bit 15 on
// GPIO39. See docs/hardware/HARDWARE_REFERENCE.md for the board wiring.
using Rgb565 = std::uint16_t;

// Channel widths of the RGB565 encoding.
constexpr int kRedBits = 5;
constexpr int kGreenBits = 6;
constexpr int kBlueBits = 5;

constexpr int kRedShift = 11;
constexpr int kGreenShift = 5;
constexpr int kBlueShift = 0;

// Pack already-quantised channel values. Values wider than the channel are
// masked rather than clamped, which keeps the function branch-free; callers
// that need clamping should use rgb888() or clamp beforehand.
constexpr Rgb565 rgb565(std::uint8_t r5, std::uint8_t g6, std::uint8_t b5) {
    return static_cast<Rgb565>((static_cast<std::uint16_t>(r5 & 0x1Fu) << kRedShift) |
                               (static_cast<std::uint16_t>(g6 & 0x3Fu) << kGreenShift) |
                               (static_cast<std::uint16_t>(b5 & 0x1Fu) << kBlueShift));
}

// Convert 8-bit-per-channel colour to RGB565 by truncation of the low bits.
// Truncation (rather than rounding) is used so that the conversion is exactly
// invertible by expand_* below for values that originated as RGB565.
constexpr Rgb565 rgb888(std::uint8_t r, std::uint8_t g, std::uint8_t b) {
    return rgb565(static_cast<std::uint8_t>(r >> 3), static_cast<std::uint8_t>(g >> 2),
                  static_cast<std::uint8_t>(b >> 3));
}

constexpr std::uint8_t red5(Rgb565 c) {
    return static_cast<std::uint8_t>((c >> kRedShift) & 0x1Fu);
}
constexpr std::uint8_t green6(Rgb565 c) {
    return static_cast<std::uint8_t>((c >> kGreenShift) & 0x3Fu);
}
constexpr std::uint8_t blue5(Rgb565 c) {
    return static_cast<std::uint8_t>((c >> kBlueShift) & 0x1Fu);
}

// Expand a channel back to 8 bits by bit replication, so 0x1F -> 0xFF and
// 0x00 -> 0x00 (a plain shift would top out at 0xF8).
constexpr std::uint8_t expand5(std::uint8_t v5) {
    const std::uint8_t v = static_cast<std::uint8_t>(v5 & 0x1Fu);
    return static_cast<std::uint8_t>((v << 3) | (v >> 2));
}
constexpr std::uint8_t expand6(std::uint8_t v6) {
    const std::uint8_t v = static_cast<std::uint8_t>(v6 & 0x3Fu);
    return static_cast<std::uint8_t>((v << 2) | (v >> 4));
}

constexpr std::uint8_t red8(Rgb565 c) { return expand5(red5(c)); }
constexpr std::uint8_t green8(Rgb565 c) { return expand6(green6(c)); }
constexpr std::uint8_t blue8(Rgb565 c) { return expand5(blue5(c)); }

// Byte-swapped view of a pixel. The scanout path on this board does NOT need
// byte swapping (the PIO shifts the native little-endian half-word straight at
// the data pins), but D02 deliberately renders a swapped ramp so that a wrong
// byte order shows up as an obvious visual defect rather than a subtle one.
constexpr Rgb565 byteswap(Rgb565 c) {
    return static_cast<Rgb565>(((c & 0x00FFu) << 8) | ((c >> 8) & 0x00FFu));
}

// Named diagnostic colours. Full-scale primaries, so D01 exercises every data
// line on the RGB bus.
constexpr Rgb565 kBlack = rgb565(0, 0, 0);
constexpr Rgb565 kWhite = rgb565(31, 63, 31);
constexpr Rgb565 kRed = rgb565(31, 0, 0);
constexpr Rgb565 kGreen = rgb565(0, 63, 0);
constexpr Rgb565 kBlue = rgb565(0, 0, 31);
constexpr Rgb565 kYellow = rgb565(31, 63, 0);
constexpr Rgb565 kCyan = rgb565(0, 63, 31);
constexpr Rgb565 kMagenta = rgb565(31, 0, 31);

// Linear interpolation between two colours in (truncated) RGB565 space.
// `t` is a 0..256 fixed-point weight; t == 0 yields `a`, t == 256 yields `b`.
Rgb565 lerp(Rgb565 a, Rgb565 b, int t_256);

// Scale all channels by `num/den`, saturating at full scale. Used by the
// day/night lighting transition in D06.
Rgb565 scale_brightness(Rgb565 c, int num, int den);

}  // namespace lumen

#endif  // LUMEN_COLOR_H
