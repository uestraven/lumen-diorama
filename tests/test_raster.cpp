// SPDX-License-Identifier: MIT
// Integer scaling, sprite transparency, animation indexing and tilemap bounds.
#include <vector>

#include "lumen/raster.h"
#include "lumen_test.h"

using namespace lumen;

namespace {

// A heap-backed surface so AddressSanitizer catches any out-of-bounds write.
struct TestSurface {
    std::vector<Rgb565> storage;
    Surface s;

    TestSurface(int w, int h, Rgb565 fill_value = 0)
        : storage(static_cast<std::size_t>(w) * static_cast<std::size_t>(h), fill_value) {
        s.pixels = storage.data();
        s.w = w;
        s.h = h;
        s.stride = w;
    }
};

}  // namespace

LUMEN_TEST(raster, surface_validity) {
    Surface bad;
    CHECK_FALSE(bad.valid());
    TestSurface t(4, 4);
    CHECK(t.s.valid());
    // A stride narrower than the width is invalid, since rows would overlap.
    Surface narrow = t.s;
    narrow.stride = 2;
    CHECK_FALSE(narrow.valid());
}

LUMEN_TEST(raster, fill_and_fill_rect) {
    TestSurface t(8, 8);
    fill(t.s, 0x1234);
    for (Rgb565 v : t.storage) {
        CHECK_EQ(static_cast<int>(v), 0x1234);
    }
    fill_rect(t.s, Rect{2, 3, 2, 2}, 0xBEEF);
    CHECK_EQ(static_cast<int>(get_pixel(t.s, 2, 3)), 0xBEEF);
    CHECK_EQ(static_cast<int>(get_pixel(t.s, 3, 4)), 0xBEEF);
    CHECK_EQ(static_cast<int>(get_pixel(t.s, 4, 3)), 0x1234);
    CHECK_EQ(static_cast<int>(get_pixel(t.s, 2, 5)), 0x1234);
}

LUMEN_TEST(raster, fill_rect_clips_rather_than_overflowing) {
    TestSurface t(8, 8);
    // Each of these would corrupt memory if clipping were missing; under ASan
    // the test process would abort.
    fill_rect(t.s, Rect{-100, -100, 1000, 1000}, 0x00FF);
    for (Rgb565 v : t.storage) {
        CHECK_EQ(static_cast<int>(v), 0x00FF);
    }
    fill_rect(t.s, Rect{100, 100, 10, 10}, 0xDEAD);
    fill_rect(t.s, Rect{-50, 0, 10, 10}, 0xDEAD);
    fill_rect(t.s, Rect{0, 0, 0, 0}, 0xDEAD);
    for (Rgb565 v : t.storage) {
        CHECK_EQ(static_cast<int>(v), 0x00FF);
    }
}

LUMEN_TEST(raster, lines_and_outline) {
    TestSurface t(10, 10);
    draw_hline(t.s, 2, 5, 4, 0x1111);
    CHECK_EQ(static_cast<int>(get_pixel(t.s, 2, 5)), 0x1111);
    CHECK_EQ(static_cast<int>(get_pixel(t.s, 5, 5)), 0x1111);
    CHECK_EQ(static_cast<int>(get_pixel(t.s, 6, 5)), 0);
    draw_vline(t.s, 7, 1, 3, 0x2222);
    CHECK_EQ(static_cast<int>(get_pixel(t.s, 7, 3)), 0x2222);
    CHECK_EQ(static_cast<int>(get_pixel(t.s, 7, 4)), 0);
    // Zero and negative lengths draw nothing.
    draw_hline(t.s, 0, 0, 0, 0x3333);
    draw_hline(t.s, 0, 0, -5, 0x3333);
    CHECK_EQ(static_cast<int>(get_pixel(t.s, 0, 0)), 0);

    TestSurface o(6, 6);
    draw_rect_outline(o.s, o.s.bounds(), 0xFFFF);
    // Border set, interior clear.
    CHECK_EQ(static_cast<int>(get_pixel(o.s, 0, 0)), 0xFFFF);
    CHECK_EQ(static_cast<int>(get_pixel(o.s, 5, 5)), 0xFFFF);
    CHECK_EQ(static_cast<int>(get_pixel(o.s, 0, 3)), 0xFFFF);
    CHECK_EQ(static_cast<int>(get_pixel(o.s, 5, 3)), 0xFFFF);
    CHECK_EQ(static_cast<int>(get_pixel(o.s, 1, 1)), 0);
    CHECK_EQ(static_cast<int>(get_pixel(o.s, 4, 4)), 0);
}

LUMEN_TEST(raster, put_and_get_pixel_bounds) {
    TestSurface t(4, 4);
    put_pixel(t.s, -1, 0, 0xAAAA);
    put_pixel(t.s, 0, -1, 0xAAAA);
    put_pixel(t.s, 4, 0, 0xAAAA);
    put_pixel(t.s, 0, 4, 0xAAAA);
    for (Rgb565 v : t.storage) {
        CHECK_EQ(static_cast<int>(v), 0);
    }
    CHECK_EQ(static_cast<int>(get_pixel(t.s, -1, 0, 0x5555)), 0x5555);
    CHECK_EQ(static_cast<int>(get_pixel(t.s, 99, 99, 0x5555)), 0x5555);
}

// --- Integer scaling ------------------------------------------------------

LUMEN_TEST(scaling, one_logical_pixel_is_exactly_four_physical) {
    // This is the D04 acceptance property, asserted directly.
    TestSurface t(kPhysicalWidth, kPhysicalHeight);
    put_logical_pixel(t.s, 37, 91, 0xABCD);

    int hits = 0;
    for (int y = 0; y < kPhysicalHeight; ++y) {
        for (int x = 0; x < kPhysicalWidth; ++x) {
            if (get_pixel(t.s, x, y) == 0xABCD) {
                ++hits;
                CHECK_EQ(x / kScale, 37);
                CHECK_EQ(y / kScale, 91);
            }
        }
    }
    CHECK_EQ(hits, 4);
    CHECK_EQ(static_cast<int>(get_pixel(t.s, 74, 182)), 0xABCD);
    CHECK_EQ(static_cast<int>(get_pixel(t.s, 75, 182)), 0xABCD);
    CHECK_EQ(static_cast<int>(get_pixel(t.s, 74, 183)), 0xABCD);
    CHECK_EQ(static_cast<int>(get_pixel(t.s, 75, 183)), 0xABCD);
}

LUMEN_TEST(scaling, logical_corners_land_on_physical_corners) {
    TestSurface t(kPhysicalWidth, kPhysicalHeight);
    put_logical_pixel(t.s, 0, 0, 0x0001);
    put_logical_pixel(t.s, kLogicalWidth - 1, kLogicalHeight - 1, 0x0002);
    CHECK_EQ(static_cast<int>(get_pixel(t.s, 0, 0)), 0x0001);
    CHECK_EQ(static_cast<int>(get_pixel(t.s, 1, 1)), 0x0001);
    CHECK_EQ(static_cast<int>(get_pixel(t.s, 478, 478)), 0x0002);
    CHECK_EQ(static_cast<int>(get_pixel(t.s, 479, 479)), 0x0002);
}

LUMEN_TEST(scaling, full_logical_sweep_covers_every_physical_pixel_once) {
    // Fills the logical plane with a per-pixel unique-ish value and checks that
    // every physical pixel was written and that the four pixels of each block
    // agree. This is the strongest available host-side evidence that the 2x
    // expansion addresses the whole 480 x 480 area.
    TestSurface t(kPhysicalWidth, kPhysicalHeight, 0xFFFF);
    for (int ly = 0; ly < kLogicalHeight; ++ly) {
        for (int lx = 0; lx < kLogicalWidth; ++lx) {
            put_logical_pixel(t.s, lx, ly, static_cast<Rgb565>((lx * 251 + ly * 7) & 0x7FFF));
        }
    }
    int mismatches = 0;
    int unwritten = 0;
    for (int ly = 0; ly < kLogicalHeight; ++ly) {
        for (int lx = 0; lx < kLogicalWidth; ++lx) {
            const Rgb565 want = static_cast<Rgb565>((lx * 251 + ly * 7) & 0x7FFF);
            for (int dy = 0; dy < kScale; ++dy) {
                for (int dx = 0; dx < kScale; ++dx) {
                    const Rgb565 got = get_pixel(t.s, lx * kScale + dx, ly * kScale + dy);
                    if (got == 0xFFFF && want != 0xFFFF) {
                        ++unwritten;
                    } else if (got != want) {
                        ++mismatches;
                    }
                }
            }
        }
    }
    CHECK_EQ(mismatches, 0);
    CHECK_EQ(unwritten, 0);
}

LUMEN_TEST(scaling, expand_logical_row_duplicates_both_axes) {
    TestSurface t(kPhysicalWidth, kPhysicalHeight);
    Rgb565 src[4] = {0x1000, 0x2000, 0x3000, 0x4000};
    expand_logical_row(t.s, 5, 9, src, 4);
    for (int i = 0; i < 4; ++i) {
        const int px = (5 + i) * kScale;
        for (int dy = 0; dy < kScale; ++dy) {
            for (int dx = 0; dx < kScale; ++dx) {
                CHECK_EQ(static_cast<int>(get_pixel(t.s, px + dx, 9 * kScale + dy)),
                         static_cast<int>(src[i]));
            }
        }
    }
    // Nothing outside the written span changed.
    CHECK_EQ(static_cast<int>(get_pixel(t.s, 9, 18)), 0);
    CHECK_EQ(static_cast<int>(get_pixel(t.s, 18, 18)), 0);
    CHECK_EQ(static_cast<int>(get_pixel(t.s, 10, 20)), 0);
}

LUMEN_TEST(scaling, expand_logical_row_clips_and_tolerates_null) {
    TestSurface t(16, 16);
    Rgb565 src[8] = {1, 2, 3, 4, 5, 6, 7, 8};
    // Row beyond the surface, negative offset, null source, zero width: none of
    // these may write out of bounds.
    expand_logical_row(t.s, 0, 100, src, 8);
    expand_logical_row(t.s, -4, 2, src, 8);
    expand_logical_row(t.s, 0, 0, nullptr, 8);
    expand_logical_row(t.s, 0, 0, src, 0);
    expand_logical_row(t.s, 0, 0, src, -3);
    // The negative-offset call should have drawn only the in-range tail.
    CHECK_EQ(static_cast<int>(get_pixel(t.s, 0, 4)), 5);
    CHECK_EQ(static_cast<int>(get_pixel(t.s, 1, 5)), 5);
}

LUMEN_TEST(scaling, fill_logical_rect) {
    TestSurface t(kPhysicalWidth, kPhysicalHeight);
    fill_logical_rect(t.s, Rect{10, 20, 3, 4}, 0x0F0F);
    CHECK_EQ(static_cast<int>(get_pixel(t.s, 20, 40)), 0x0F0F);
    CHECK_EQ(static_cast<int>(get_pixel(t.s, 25, 47)), 0x0F0F);
    CHECK_EQ(static_cast<int>(get_pixel(t.s, 26, 40)), 0);
    CHECK_EQ(static_cast<int>(get_pixel(t.s, 20, 48)), 0);
}

// --- Animation frame indexing --------------------------------------------

LUMEN_TEST(animation, basic_cycle) {
    CHECK_EQ(animation_frame(0, 100, 4), 0);
    CHECK_EQ(animation_frame(99, 100, 4), 0);
    CHECK_EQ(animation_frame(100, 100, 4), 1);
    CHECK_EQ(animation_frame(299, 100, 4), 2);
    CHECK_EQ(animation_frame(300, 100, 4), 3);
    CHECK_EQ(animation_frame(400, 100, 4), 0);
    CHECK_EQ(animation_frame(700, 100, 4), 3);
}

LUMEN_TEST(animation, single_frame_and_degenerate_counts) {
    CHECK_EQ(animation_frame(12345, 100, 1), 0);
    CHECK_EQ(animation_frame(12345, 100, 0), 0);
    CHECK_EQ(animation_frame(12345, 100, -3), 0);
}

LUMEN_TEST(animation, zero_or_negative_period_does_not_divide_by_zero) {
    CHECK_EQ(animation_frame(5, 0, 4), 1);
    CHECK_EQ(animation_frame(5, -10, 4), 1);
}

LUMEN_TEST(animation, negative_ticks_stay_in_range) {
    // A naive implementation returns -1 here, which would index out of bounds.
    for (int t = -1000; t < 0; ++t) {
        const int f = animation_frame(t, 100, 4);
        CHECK_GE(f, 0);
        CHECK_LT(f, 4);
    }
    CHECK_EQ(animation_frame(-1, 100, 4), 3);
    CHECK_EQ(animation_frame(-100, 100, 4), 3);
    CHECK_EQ(animation_frame(-101, 100, 4), 2);
}

LUMEN_TEST(animation, always_within_bounds_over_wide_range) {
    for (int count = 1; count <= 8; ++count) {
        for (int t = -5000; t <= 5000; t += 37) {
            const int f = animation_frame(t, 120, count);
            CHECK_GE(f, 0);
            CHECK_LT(f, count);
        }
    }
}

// --- Sprite transparency --------------------------------------------------

namespace {

constexpr int kTransparentIndex = 0;

// 2 x 2 source: transparent, A, B, transparent.
const std::uint8_t kTinySprite[4] = {0, 1, 2, 0};

Palette tiny_palette() {
    static const Rgb565 entries[3] = {0xF81F, 0x1111, 0x2222};
    Palette p;
    p.entries = entries;
    p.count = 3;
    return p;
}

IndexedBitmap tiny_bitmap(int transparent) {
    IndexedBitmap b;
    b.pixels = kTinySprite;
    b.w = 2;
    b.h = 2;
    b.frame_count = 1;
    b.transparent_index = transparent;
    return b;
}

}  // namespace

LUMEN_TEST(sprite, transparent_index_is_not_written) {
    TestSurface t(kPhysicalWidth, kPhysicalHeight, 0xAAAA);
    const Rect r = draw_indexed(t.s, tiny_bitmap(kTransparentIndex), 0, 0, 0, tiny_palette());
    CHECK(r == (Rect{0, 0, 4, 4}));
    // Source (0,0) is transparent, so its 2 x 2 block keeps the background.
    CHECK_EQ(static_cast<int>(get_pixel(t.s, 0, 0)), 0xAAAA);
    CHECK_EQ(static_cast<int>(get_pixel(t.s, 1, 1)), 0xAAAA);
    // Source (1,0) is index 1.
    CHECK_EQ(static_cast<int>(get_pixel(t.s, 2, 0)), 0x1111);
    CHECK_EQ(static_cast<int>(get_pixel(t.s, 3, 1)), 0x1111);
    // Source (0,1) is index 2.
    CHECK_EQ(static_cast<int>(get_pixel(t.s, 0, 2)), 0x2222);
    CHECK_EQ(static_cast<int>(get_pixel(t.s, 1, 3)), 0x2222);
    // Source (1,1) is transparent.
    CHECK_EQ(static_cast<int>(get_pixel(t.s, 2, 2)), 0xAAAA);
    CHECK_EQ(static_cast<int>(get_pixel(t.s, 3, 3)), 0xAAAA);
}

LUMEN_TEST(sprite, opaque_bitmap_writes_every_pixel) {
    TestSurface t(kPhysicalWidth, kPhysicalHeight, 0xAAAA);
    draw_indexed(t.s, tiny_bitmap(kNoTransparency), 0, 0, 0, tiny_palette());
    // Now index 0 is drawn as the magenta key colour instead of being skipped.
    CHECK_EQ(static_cast<int>(get_pixel(t.s, 0, 0)), 0xF81F);
    CHECK_EQ(static_cast<int>(get_pixel(t.s, 3, 3)), 0xF81F);
}

LUMEN_TEST(sprite, clipped_at_every_edge) {
    TestSurface t(kPhysicalWidth, kPhysicalHeight, 0xAAAA);
    const IndexedBitmap b = tiny_bitmap(kNoTransparency);
    const Palette p = tiny_palette();

    // Entirely off each edge: nothing drawn, empty rect returned.
    CHECK(draw_indexed(t.s, b, 0, -2, 0, p).empty());
    CHECK(draw_indexed(t.s, b, 0, kLogicalWidth, 0, p).empty());
    CHECK(draw_indexed(t.s, b, 0, 0, -2, p).empty());
    CHECK(draw_indexed(t.s, b, 0, 0, kLogicalHeight, p).empty());
    for (Rgb565 v : t.storage) {
        CHECK_EQ(static_cast<int>(v), 0xAAAA);
    }

    // Half off the left edge: only the right source column is visible.
    const Rect r = draw_indexed(t.s, b, 0, -1, 0, p);
    CHECK(r == (Rect{0, 0, 2, 4}));
    CHECK_EQ(static_cast<int>(get_pixel(t.s, 0, 0)), 0x1111);
    CHECK_EQ(static_cast<int>(get_pixel(t.s, 1, 0)), 0x1111);
    CHECK_EQ(static_cast<int>(get_pixel(t.s, 2, 0)), 0xAAAA);
}

LUMEN_TEST(sprite, invalid_inputs_are_rejected) {
    TestSurface t(16, 16, 0xAAAA);
    const Palette p = tiny_palette();
    CHECK(draw_indexed(t.s, tiny_bitmap(0), -1, 0, 0, p).empty());   // frame < 0
    CHECK(draw_indexed(t.s, tiny_bitmap(0), 5, 0, 0, p).empty());    // frame >= count
    CHECK(draw_indexed(t.s, IndexedBitmap{}, 0, 0, 0, p).empty());   // null bitmap
    CHECK(draw_indexed(t.s, tiny_bitmap(0), 0, 0, 0, Palette{}).empty());  // null palette
    Surface bad;
    CHECK(draw_indexed(bad, tiny_bitmap(0), 0, 0, 0, p).empty());
    for (Rgb565 v : t.storage) {
        CHECK_EQ(static_cast<int>(v), 0xAAAA);
    }
}

LUMEN_TEST(sprite, palette_index_beyond_count_is_clamped) {
    // A corrupt asset must not read past the palette.
    static const std::uint8_t pixels[1] = {200};
    IndexedBitmap b;
    b.pixels = pixels;
    b.w = 1;
    b.h = 1;
    b.frame_count = 1;
    b.transparent_index = kNoTransparency;
    TestSurface t(4, 4, 0xAAAA);
    draw_indexed(t.s, b, 0, 0, 0, tiny_palette());
    CHECK_EQ(static_cast<int>(get_pixel(t.s, 0, 0)), 0xF81F);  // entry 0 fallback
}

// --- Tilemap bounds -------------------------------------------------------

namespace {

const std::uint8_t kMapData[6] = {1, 2, 3, 4, 5, 6};

Tilemap tiny_map() {
    Tilemap m;
    m.tiles = kMapData;
    m.cols = 3;
    m.rows = 2;
    m.tile_size = 16;
    return m;
}

}  // namespace

LUMEN_TEST(tilemap, in_bounds_predicate) {
    const Tilemap m = tiny_map();
    CHECK(m.in_bounds(0, 0));
    CHECK(m.in_bounds(2, 1));
    CHECK_FALSE(m.in_bounds(3, 1));
    CHECK_FALSE(m.in_bounds(2, 2));
    CHECK_FALSE(m.in_bounds(-1, 0));
    CHECK_FALSE(m.in_bounds(0, -1));
}

LUMEN_TEST(tilemap, tile_at_returns_zero_out_of_bounds) {
    const Tilemap m = tiny_map();
    CHECK_EQ(static_cast<int>(m.tile_at(0, 0)), 1);
    CHECK_EQ(static_cast<int>(m.tile_at(2, 0)), 3);
    CHECK_EQ(static_cast<int>(m.tile_at(0, 1)), 4);
    CHECK_EQ(static_cast<int>(m.tile_at(2, 1)), 6);
    // Out of bounds must read 0, not off the end of kMapData.
    CHECK_EQ(static_cast<int>(m.tile_at(3, 0)), 0);
    CHECK_EQ(static_cast<int>(m.tile_at(0, 2)), 0);
    CHECK_EQ(static_cast<int>(m.tile_at(-1, -1)), 0);
    CHECK_EQ(static_cast<int>(m.tile_at(9999, 9999)), 0);
    CHECK_EQ(static_cast<int>(Tilemap{}.tile_at(0, 0)), 0);
}

LUMEN_TEST(tilemap, logical_dimensions) {
    const Tilemap m = tiny_map();
    CHECK_EQ(m.logical_width(), 48);
    CHECK_EQ(m.logical_height(), 32);
}

LUMEN_TEST(tilemap, logical_to_tile_mapping) {
    const Tilemap m = tiny_map();
    int tx = -1;
    int ty = -1;
    CHECK(logical_to_tile(m, 0, 0, &tx, &ty));
    CHECK_EQ(tx, 0);
    CHECK_EQ(ty, 0);
    CHECK(logical_to_tile(m, 15, 15, &tx, &ty));
    CHECK_EQ(tx, 0);
    CHECK_EQ(ty, 0);
    CHECK(logical_to_tile(m, 16, 16, &tx, &ty));
    CHECK_EQ(tx, 1);
    CHECK_EQ(ty, 1);
    CHECK(logical_to_tile(m, 47, 31, &tx, &ty));
    CHECK_EQ(tx, 2);
    CHECK_EQ(ty, 1);
    // Outside the map.
    CHECK_FALSE(logical_to_tile(m, 48, 0, &tx, &ty));
    CHECK_FALSE(logical_to_tile(m, 0, 32, &tx, &ty));
    CHECK_FALSE(logical_to_tile(m, -1, 0, &tx, &ty));
    CHECK_FALSE(logical_to_tile(Tilemap{}, 0, 0, &tx, &ty));
    // Null outputs are allowed.
    CHECK(logical_to_tile(m, 0, 0, nullptr, nullptr));
}
