// SPDX-License-Identifier: MIT
#include "firmware/diagnostics/diag_sprites.h"

#include <array>

namespace lumen {
namespace diag {
namespace {

// Garish by design - see the header. 0 is the key and is never drawn.
constexpr Rgb565 kPalette[kDiagPaletteSize] = {
    0xF81F,  // 0 magenta: the transparency key. Visible only if drawn by mistake.
    0x07FF,  // 1 cyan
    0xFFE0,  // 2 yellow
    0x07E0,  // 3 green
    0xF800,  // 4 red
    0xFFFF,  // 5 white - the one-pixel edge
    0x001F,  // 6 blue
    0x0000,  // 7 black
};

// The small sprite: a two-winged shape whose wings rise and fall over four
// frames, with a white one-pixel edge, a per-frame body colour and a marker
// pixel in the top-left that identifies the frame.
//
// Generated rather than hand-painted, so the shape is described by the rule
// that makes it useful rather than by 672 opaque bytes.
constexpr std::uint8_t small_pixel(int f, int x, int y) {
    // Wing span rises then falls: half-heights 2, 4, 5, 3 rows either side of
    // the body row, so the DRAWN AREA changes between frames as well as the
    // colours. A sprite whose footprint never changes cannot reveal a
    // transparency bug on its own.
    const int span[kDiagSmallFrames] = {2, 4, 5, 3};
    const int body_row = kDiagSmallH / 2;  // 6
    const int bx0 = kDiagSmallW / 2 - 1;   // 6
    const int bx1 = kDiagSmallW / 2;       // 7

    // The body: a two-pixel column, always drawn, coloured by frame.
    if (x >= bx0 && x <= bx1 && y >= body_row - 3 && y <= body_row + 3) {
        return static_cast<std::uint8_t>(1 + (f % 4));
    }
    // The frame marker: one pixel at (0, 0) of frame f, coloured by frame, so
    // the displayed frame is legible in a photograph.
    if (x == 0 && y == 0) {
        return static_cast<std::uint8_t>(1 + f);
    }
    // The wings: triangles either side of the body, with a white edge.
    const int dx = (x < bx0) ? (bx0 - x) : (x - bx1);
    if (dx >= 1 && dx <= kDiagSmallW / 2) {
        const int half = span[f] - (dx - 1) / 2;
        if (half > 0) {
            const int dy = (y > body_row) ? (y - body_row) : (body_row - y);
            if (dy == half) {
                return 5;  // the one-pixel edge
            }
            if (dy < half) {
                // A diagonal hatch whose phase advances with the frame, so
                // movement inside a stationary sprite is unmistakable.
                return ((x + y + f) % 3 == 0) ? std::uint8_t{2} : std::uint8_t{6};
            }
        }
    }
    return 0;  // the key
}

constexpr std::array<std::uint8_t, kDiagSmallW * kDiagSmallH * kDiagSmallFrames>
make_small() {
    std::array<std::uint8_t, kDiagSmallW * kDiagSmallH * kDiagSmallFrames> a{};
    for (int f = 0; f < kDiagSmallFrames; ++f) {
        for (int y = 0; y < kDiagSmallH; ++y) {
            for (int x = 0; x < kDiagSmallW; ++x) {
                a[static_cast<std::size_t>((f * kDiagSmallH + y) * kDiagSmallW + x)] =
                    small_pixel(f, x, y);
            }
        }
    }
    return a;
}

// The large sprite: a figure-shaped block with a white outline, a hatched
// torso whose phase advances with the frame, and a row of lit pixels at the
// bottom counting the frame index in unary - readable from a photograph without
// counting hatch stripes.
constexpr std::uint8_t large_pixel(int f, int x, int y) {
    const int w = kDiagLargeW;
    const int h = kDiagLargeH;

    // The frame counter: f+1 lit pixels along the bottom row, left-aligned.
    if (y == h - 1) {
        return (x <= f) ? std::uint8_t{2} : std::uint8_t{0};
    }
    // A head block, 10 wide, 12 tall, centred.
    const bool head = y >= 2 && y < 14 && x >= w / 2 - 5 && x < w / 2 + 5;
    // A body block, 16 wide, from the head to just above the counter row.
    const bool body = y >= 14 && y < h - 3 && x >= w / 2 - 8 && x < w / 2 + 8;
    if (!head && !body) {
        return 0;
    }
    // The one-pixel white edge: any drawn pixel with a non-drawn neighbour.
    const bool left = (x > 0) && ((y >= 2 && y < 14 && x - 1 >= w / 2 - 5 && x - 1 < w / 2 + 5) ||
                                  (y >= 14 && y < h - 3 && x - 1 >= w / 2 - 8 && x - 1 < w / 2 + 8));
    const bool right = (x + 1 < w) && ((y >= 2 && y < 14 && x + 1 >= w / 2 - 5 && x + 1 < w / 2 + 5) ||
                                       (y >= 14 && y < h - 3 && x + 1 >= w / 2 - 8 && x + 1 < w / 2 + 8));
    const bool up = (y > 0) && ((y - 1 >= 2 && y - 1 < 14 && x >= w / 2 - 5 && x < w / 2 + 5) ||
                                (y - 1 >= 14 && y - 1 < h - 3 && x >= w / 2 - 8 && x < w / 2 + 8));
    const bool down = (y + 1 < h) && ((y + 1 >= 2 && y + 1 < 14 && x >= w / 2 - 5 && x < w / 2 + 5) ||
                                      (y + 1 >= 14 && y + 1 < h - 3 && x >= w / 2 - 8 && x < w / 2 + 8));
    if (!left || !right || !up || !down) {
        return 5;  // white edge
    }
    if (head) {
        return static_cast<std::uint8_t>(1 + (f % 4));
    }
    return ((x + y * 2 + f * 3) % 5 == 0) ? std::uint8_t{4} : std::uint8_t{6};
}

constexpr std::array<std::uint8_t, kDiagLargeW * kDiagLargeH * kDiagLargeFrames>
make_large() {
    std::array<std::uint8_t, kDiagLargeW * kDiagLargeH * kDiagLargeFrames> a{};
    for (int f = 0; f < kDiagLargeFrames; ++f) {
        for (int y = 0; y < kDiagLargeH; ++y) {
            for (int x = 0; x < kDiagLargeW; ++x) {
                a[static_cast<std::size_t>((f * kDiagLargeH + y) * kDiagLargeW + x)] =
                    large_pixel(f, x, y);
            }
        }
    }
    return a;
}

// constexpr, so these are initialised data in flash - not built at boot and not
// occupying SRAM. The same property every production asset has.
constexpr auto kSmallData = make_small();
constexpr auto kLargeData = make_large();

// The key must actually be present, or the transparency path is untested. The
// corners of the small tile and the whole of the large tile's margins are key.
constexpr bool has_transparent_corner() {
    for (int f = 0; f < kDiagSmallFrames; ++f) {
        // (13, 0) - the top-right corner, deliberately never the frame marker.
        if (kSmallData[static_cast<std::size_t>((f * kDiagSmallH + 0) * kDiagSmallW + 13)] != 0) {
            return false;
        }
    }
    return true;
}
static_assert(has_transparent_corner(),
              "the diagnostic sprite must have transparent corners or it cannot "
              "reveal a transparency defect");

// And the drawn footprint must CHANGE between frames, or scenario F proves
// nothing: a sprite whose every frame covers the same pixels would hide a
// stale-pixel trail under its own tile.
constexpr int small_drawn(int f) {
    int n = 0;
    for (int y = 0; y < kDiagSmallH; ++y) {
        for (int x = 0; x < kDiagSmallW; ++x) {
            if (kSmallData[static_cast<std::size_t>((f * kDiagSmallH + y) * kDiagSmallW + x)] != 0) {
                ++n;
            }
        }
    }
    return n;
}
static_assert(small_drawn(0) != small_drawn(2),
              "the diagnostic sprite's footprint must differ between frames");
static_assert(small_drawn(0) > 0 && small_drawn(0) < kDiagSmallW * kDiagSmallH,
              "the diagnostic sprite must be neither empty nor fully opaque");

AssetImage make_small_image() {
    AssetImage img;
    img.data = kSmallData.data();
    img.width = kDiagSmallW;
    img.height = kDiagSmallH * kDiagSmallFrames;
    img.format = AssetFormat::kIndexed8;
    img.palette = kPalette;
    img.palette_size = kDiagPaletteSize;
    img.transparent_index = 0;
    img.scale = 1;
    return img;
}

AssetImage make_large_image() {
    AssetImage img;
    img.data = kLargeData.data();
    img.width = kDiagLargeW;
    img.height = kDiagLargeH * kDiagLargeFrames;
    img.format = AssetFormat::kIndexed8;
    img.palette = kPalette;
    img.palette_size = kDiagPaletteSize;
    img.transparent_index = 0;
    img.scale = 1;
    return img;
}

}  // namespace

const AssetImage& diag_small_sprite() {
    static const AssetImage img = make_small_image();
    return img;
}

const AssetImage& diag_large_sprite() {
    static const AssetImage img = make_large_image();
    return img;
}

std::uint32_t diag_sprite_flash_bytes() {
    return static_cast<std::uint32_t>(kSmallData.size() + kLargeData.size() +
                                      sizeof(kPalette));
}

}  // namespace diag
}  // namespace lumen
