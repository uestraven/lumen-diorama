// SPDX-License-Identifier: MIT
// M1-A: drawing from a flash-resident image.
//
// The arithmetic here is the kind that produces a shifted, sheared or
// colour-swapped picture when it is wrong - and all three failure modes look
// like an art problem on the panel, so they have to be caught here instead.
//
// Every fixture is synthetic: gradients, index ramps and corner markers chosen
// so a transposition or an off-by-one is unmistakable. They are test data, not
// artwork.
#include <vector>

#include "lumen/asset_image.h"
#include "lumen/geometry.h"
#include "lumen/raster.h"
#include "lumen_test.h"

using namespace lumen;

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
    Rgb565 at(int x, int y) const {
        return storage[static_cast<std::size_t>(y) * kPhysicalWidth +
                       static_cast<std::size_t>(x)];
    }
};

// An RGB565 image whose every pixel encodes its own coordinates, so a
// misaddressed read is visible as a specific wrong number rather than as
// "something looks off".
struct Rgb565Fixture {
    std::vector<std::uint8_t> bytes;
    AssetImage img;

    Rgb565Fixture(int w, int h, int scale) : bytes(static_cast<std::size_t>(w) * h * 2) {
        for (int y = 0; y < h; ++y) {
            for (int x = 0; x < w; ++x) {
                const Rgb565 v = static_cast<Rgb565>((x & 0xFF) | ((y & 0xFF) << 8));
                const std::size_t i = (static_cast<std::size_t>(y) * w + x) * 2;
                bytes[i] = static_cast<std::uint8_t>(v & 0xFF);
                bytes[i + 1] = static_cast<std::uint8_t>(v >> 8);
            }
        }
        img.data = bytes.data();
        img.width = w;
        img.height = h;
        img.format = AssetFormat::kRgb565;
        img.scale = scale;
    }
    static Rgb565 expected(int x, int y) {
        return static_cast<Rgb565>((x & 0xFF) | ((y & 0xFF) << 8));
    }
};

struct IndexedFixture {
    std::vector<std::uint8_t> indices;
    std::vector<Rgb565> palette;
    AssetImage img;

    IndexedFixture(int w, int h, int scale, int palette_size)
        : indices(static_cast<std::size_t>(w) * h), palette(static_cast<std::size_t>(palette_size)) {
        for (int i = 0; i < palette_size; ++i) {
            palette[static_cast<std::size_t>(i)] =
                static_cast<Rgb565>(0x1000 + i * 7);
        }
        for (int y = 0; y < h; ++y) {
            for (int x = 0; x < w; ++x) {
                indices[static_cast<std::size_t>(y) * w + x] =
                    static_cast<std::uint8_t>((x + y * 3) % palette_size);
            }
        }
        img.data = indices.data();
        img.width = w;
        img.height = h;
        img.format = AssetFormat::kIndexed8;
        img.palette = palette.data();
        img.palette_size = palette_size;
        img.scale = scale;
    }
    Rgb565 expected(int x, int y) const {
        return palette[static_cast<std::size_t>((x + y * 3) %
                                                static_cast<int>(palette.size()))];
    }
};

constexpr Rgb565 kSentinel = 0xDEAD;

}  // namespace

// --- Validity and geometry ----------------------------------------------

LUMEN_TEST(asset_image, an_empty_image_is_not_valid) {
    AssetImage img;
    CHECK(!img.valid());
    CHECK_EQ(img.physical_width(), 0);
    CHECK_EQ(img.byte_count(), 0u);
}

LUMEN_TEST(asset_image, an_indexed_image_without_a_palette_is_not_valid) {
    std::uint8_t data[4] = {0, 1, 2, 3};
    AssetImage img;
    img.data = data;
    img.width = 2;
    img.height = 2;
    img.format = AssetFormat::kIndexed8;
    CHECK(!img.valid());
    Rgb565 pal[2] = {0x1111, 0x2222};
    img.palette = pal;
    img.palette_size = 2;
    CHECK(img.valid());
}

LUMEN_TEST(asset_image, physical_size_accounts_for_scale) {
    Rgb565Fixture one(240, 240, 1);
    CHECK_EQ(one.img.physical_width(), 240);
    CHECK_EQ(one.img.physical_height(), 240);

    Rgb565Fixture two(240, 240, 2);
    CHECK_EQ(two.img.physical_width(), 480);
    CHECK_EQ(two.img.physical_height(), 480);
    CHECK(two.img.physical_bounds() == (Rect{0, 0, 480, 480}));
}

LUMEN_TEST(asset_image, byte_count_matches_the_format) {
    Rgb565Fixture raw(480, 480, 1);
    CHECK_EQ(raw.img.byte_count(), 460800u);

    IndexedFixture idx(240, 240, 2, 251);
    CHECK_EQ(idx.img.byte_count(), 57600u);
}

// --- Pixel addressing ---------------------------------------------------

LUMEN_TEST(asset_image, rgb565_pixels_are_read_little_endian) {
    // The blob is written with struct "<H". Reading it big-endian would swap
    // red and blue and look like an artwork problem.
    std::uint8_t bytes[2] = {0x34, 0x12};
    AssetImage img;
    img.data = bytes;
    img.width = 1;
    img.height = 1;
    img.format = AssetFormat::kRgb565;
    CHECK_EQ(static_cast<int>(img.authored_pixel(0, 0)), 0x1234);
}

LUMEN_TEST(asset_image, authored_pixel_rejects_out_of_range_coordinates) {
    Rgb565Fixture f(8, 4, 1);
    CHECK_EQ(static_cast<int>(f.img.authored_pixel(0, 0)), 0x0000);
    CHECK_EQ(static_cast<int>(f.img.authored_pixel(7, 3)),
             static_cast<int>(Rgb565Fixture::expected(7, 3)));
    for (const auto& bad : {std::pair<int, int>{-1, 0}, {0, -1}, {8, 0}, {0, 4}}) {
        CHECK_EQ(static_cast<int>(f.img.authored_pixel(bad.first, bad.second, 0xBEEF)),
                 0xBEEF);
    }
}

LUMEN_TEST(asset_image, an_out_of_range_index_resolves_to_entry_zero) {
    // Same rule as Palette::at(), for the same reason: a corrupt asset should
    // look obviously wrong rather than read past the table.
    std::uint8_t indices[2] = {0, 200};
    Rgb565 pal[3] = {0xF81F, 0x07E0, 0x001F};
    AssetImage img;
    img.data = indices;
    img.width = 2;
    img.height = 1;
    img.format = AssetFormat::kIndexed8;
    img.palette = pal;
    img.palette_size = 3;
    CHECK_EQ(static_cast<int>(img.authored_pixel(0, 0)), 0xF81F);
    CHECK_EQ(static_cast<int>(img.authored_pixel(1, 0)), 0xF81F);
}

// --- Full draws ---------------------------------------------------------

LUMEN_TEST(asset_image, a_native_image_draws_one_to_one) {
    Fb fb(kSentinel);
    Rgb565Fixture f(kPhysicalWidth, kPhysicalHeight, 1);
    const Rect drawn = draw_asset(fb.s, f.img);
    CHECK(drawn == physical_viewport());
    for (int y = 0; y < kPhysicalHeight; ++y) {
        for (int x = 0; x < kPhysicalWidth; ++x) {
            CHECK_EQ(static_cast<int>(fb.at(x, y)),
                     static_cast<int>(Rgb565Fixture::expected(x, y)));
        }
    }
}

LUMEN_TEST(asset_image, a_2x_image_expands_each_pixel_into_exactly_four) {
    // The defining property of candidate A, and the same one D04 asserts for
    // the logical coordinate system.
    Fb fb(kSentinel);
    IndexedFixture f(kLogicalWidth, kLogicalHeight, 2, 251);
    const Rect drawn = draw_asset(fb.s, f.img);
    CHECK(drawn == physical_viewport());

    for (int ly = 0; ly < kLogicalHeight; ++ly) {
        for (int lx = 0; lx < kLogicalWidth; ++lx) {
            const Rgb565 want = f.expected(lx, ly);
            CHECK_EQ(static_cast<int>(fb.at(lx * 2, ly * 2)), static_cast<int>(want));
            CHECK_EQ(static_cast<int>(fb.at(lx * 2 + 1, ly * 2)), static_cast<int>(want));
            CHECK_EQ(static_cast<int>(fb.at(lx * 2, ly * 2 + 1)), static_cast<int>(want));
            CHECK_EQ(static_cast<int>(fb.at(lx * 2 + 1, ly * 2 + 1)),
                     static_cast<int>(want));
        }
    }
}

LUMEN_TEST(asset_image, drawing_is_not_transposed) {
    // A width/height swap in the addressing produces a plausible-looking image
    // for a square asset and nonsense for a rectangular one, so the fixture is
    // deliberately not square.
    Fb fb(kSentinel);
    Rgb565Fixture f(64, 16, 1);
    draw_asset(fb.s, f.img);
    CHECK_EQ(static_cast<int>(fb.at(63, 0)),
             static_cast<int>(Rgb565Fixture::expected(63, 0)));
    CHECK_EQ(static_cast<int>(fb.at(0, 15)),
             static_cast<int>(Rgb565Fixture::expected(0, 15)));
    // Outside the image, untouched.
    CHECK_EQ(static_cast<int>(fb.at(64, 0)), static_cast<int>(kSentinel));
    CHECK_EQ(static_cast<int>(fb.at(0, 16)), static_cast<int>(kSentinel));
}

// --- Region draws, which is how the firmware actually uses it -----------

LUMEN_TEST(asset_image, a_region_draw_matches_the_same_part_of_a_full_draw) {
    // The property the band-by-band commit depends on. If a region draw
    // differed from a full draw by one pixel, the panel would show seams at
    // every band boundary - 40 of them.
    for (int scale : {1, 2}) {
        Fb full(kSentinel);
        Fb part(kSentinel);
        const int authored = kPhysicalWidth / scale;
        Rgb565Fixture f(authored, authored, scale);
        draw_asset(full.s, f.img);

        // Bands of 12 physical rows, as firmware/renderer/staging.h uses.
        for (int y = 0; y < kPhysicalHeight; y += 12) {
            draw_asset_region(part.s, f.img, Rect{0, y, kPhysicalWidth, 12});
        }
        for (int y = 0; y < kPhysicalHeight; ++y) {
            for (int x = 0; x < kPhysicalWidth; ++x) {
                CHECK_EQ(static_cast<int>(part.at(x, y)), static_cast<int>(full.at(x, y)));
            }
        }
    }
}

LUMEN_TEST(asset_image, a_band_at_an_odd_offset_still_lands_correctly) {
    // A 2x image cut at an odd physical row means a band starts half-way
    // through an authored pixel. Walking authored pixels and multiplying gets
    // this wrong; walking physical pixels and dividing does not.
    Fb fb(kSentinel);
    IndexedFixture f(240, 240, 2, 64);
    const Rect band{0, 7, kPhysicalWidth, 5};
    const Rect drawn = draw_asset_region(fb.s, f.img, band);
    CHECK(drawn == band);
    for (int y = band.y; y < band.bottom(); ++y) {
        for (int x = 0; x < kPhysicalWidth; ++x) {
            CHECK_EQ(static_cast<int>(fb.at(x, y)),
                     static_cast<int>(f.expected(x / 2, y / 2)));
        }
    }
    // The rows either side are untouched.
    CHECK_EQ(static_cast<int>(fb.at(0, 6)), static_cast<int>(kSentinel));
    CHECK_EQ(static_cast<int>(fb.at(0, 12)), static_cast<int>(kSentinel));
}

LUMEN_TEST(asset_image, the_scaled_path_is_not_transposed_either) {
    // The non-square test above exercises the scale-1 RGB565 fast path. The
    // SCALED path needs its own, because every other fixture that reaches it is
    // square - and in a square image a width/height mix-up is invisible. A
    // mutation swapping width for height in the scaled row stride survived
    // until this existed.
    Fb fb(kSentinel);
    IndexedFixture f(64, 16, 2, 32);
    const Rect drawn = draw_asset(fb.s, f.img);
    CHECK(drawn == (Rect{0, 0, 128, 32}));
    for (int y = 0; y < 32; ++y) {
        for (int x = 0; x < 128; ++x) {
            CHECK_EQ(static_cast<int>(fb.at(x, y)),
                     static_cast<int>(f.expected(x / 2, y / 2)));
        }
    }
    CHECK_EQ(static_cast<int>(fb.at(128, 0)), static_cast<int>(kSentinel));
    CHECK_EQ(static_cast<int>(fb.at(0, 32)), static_cast<int>(kSentinel));
}

LUMEN_TEST(asset_image, a_non_square_rgb565_image_scales_without_shearing) {
    // Same hazard, the other format: a wide RGB565 asset at 2x.
    Fb fb(kSentinel);
    Rgb565Fixture f(100, 20, 2);
    const Rect drawn = draw_asset(fb.s, f.img);
    CHECK(drawn == (Rect{0, 0, 200, 40}));
    for (int y = 0; y < 40; ++y) {
        for (int x = 0; x < 200; ++x) {
            CHECK_EQ(static_cast<int>(fb.at(x, y)),
                     static_cast<int>(Rgb565Fixture::expected(x / 2, y / 2)));
        }
    }
}

LUMEN_TEST(asset_image, a_region_outside_the_image_draws_nothing) {
    Fb fb(kSentinel);
    Rgb565Fixture f(64, 64, 1);
    CHECK(draw_asset_region(fb.s, f.img, Rect{100, 100, 32, 32}).empty());
    for (Rgb565 v : fb.storage) {
        CHECK_EQ(static_cast<int>(v), static_cast<int>(kSentinel));
    }
}

LUMEN_TEST(asset_image, a_region_partly_outside_the_image_draws_the_overlap_only) {
    Fb fb(kSentinel);
    Rgb565Fixture f(64, 64, 1);
    const Rect drawn = draw_asset_region(fb.s, f.img, Rect{48, 48, 32, 32});
    CHECK(drawn == (Rect{48, 48, 16, 16}));
    CHECK_EQ(static_cast<int>(fb.at(63, 63)),
             static_cast<int>(Rgb565Fixture::expected(63, 63)));
    CHECK_EQ(static_cast<int>(fb.at(64, 64)), static_cast<int>(kSentinel));
}

LUMEN_TEST(asset_image, the_surface_clip_is_honoured) {
    Fb fb(kSentinel);
    Rgb565Fixture f(kPhysicalWidth, kPhysicalHeight, 1);
    const Rect window{100, 100, 40, 40};
    fb.s.set_clip(window);
    draw_asset(fb.s, f.img);
    for (int y = 0; y < kPhysicalHeight; ++y) {
        for (int x = 0; x < kPhysicalWidth; ++x) {
            const Rgb565 want = contains(window, x, y) ? Rgb565Fixture::expected(x, y)
                                                       : kSentinel;
            CHECK_EQ(static_cast<int>(fb.at(x, y)), static_cast<int>(want));
        }
    }
}

LUMEN_TEST(asset_image, drawing_into_a_staging_surface_lands_in_scene_coordinates) {
    // How the firmware actually composes: a staging band stands in for a window
    // of the framebuffer and is addressed in scene coordinates.
    std::vector<Rgb565> stage(static_cast<std::size_t>(kPhysicalWidth) * 12, kSentinel);
    const Rect window{0, 120, kPhysicalWidth, 12};
    Surface s;
    s.pixels = stage.data();
    s.w = window.w;
    s.h = window.h;
    s.stride = kPhysicalWidth;
    s.origin_x = window.x;
    s.origin_y = window.y;

    Rgb565Fixture f(kPhysicalWidth, kPhysicalHeight, 1);
    const Rect drawn = draw_asset_region(s, f.img, window);
    CHECK(drawn == window);

    // Scene row 120 must be the staging buffer's row 0.
    for (int x = 0; x < kPhysicalWidth; ++x) {
        CHECK_EQ(static_cast<int>(stage[static_cast<std::size_t>(x)]),
                 static_cast<int>(Rgb565Fixture::expected(x, 120)));
    }
    const std::size_t last_row = static_cast<std::size_t>(11) * kPhysicalWidth;
    CHECK_EQ(static_cast<int>(stage[last_row]),
             static_cast<int>(Rgb565Fixture::expected(0, 131)));
}

LUMEN_TEST(asset_image, an_invalid_image_or_surface_draws_nothing) {
    Fb fb(kSentinel);
    AssetImage bad;
    CHECK(draw_asset(fb.s, bad).empty());

    Surface none;
    Rgb565Fixture f(16, 16, 1);
    CHECK(draw_asset(none, f.img).empty());

    for (Rgb565 v : fb.storage) {
        CHECK_EQ(static_cast<int>(v), static_cast<int>(kSentinel));
    }
}

LUMEN_TEST(asset_image, a_240_image_at_1x_covers_only_a_quarter_of_the_panel) {
    // The failure this guards: a 240x240 asset drawn at scale 1 must not read
    // past its own data for the remaining three quarters of the screen.
    Fb fb(kSentinel);
    Rgb565Fixture f(240, 240, 1);
    const Rect drawn = draw_asset(fb.s, f.img);
    CHECK(drawn == (Rect{0, 0, 240, 240}));
    CHECK_EQ(static_cast<int>(fb.at(239, 239)),
             static_cast<int>(Rgb565Fixture::expected(239, 239)));
    CHECK_EQ(static_cast<int>(fb.at(240, 0)), static_cast<int>(kSentinel));
    CHECK_EQ(static_cast<int>(fb.at(0, 240)), static_cast<int>(kSentinel));
}
