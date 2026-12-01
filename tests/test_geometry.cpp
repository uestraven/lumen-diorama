// SPDX-License-Identifier: MIT
// Rectangle clipping and logical/physical coordinate transformation.
#include "lumen/geometry.h"
#include "lumen_test.h"

using namespace lumen;

LUMEN_TEST(geometry, viewport_dimensions) {
    CHECK_EQ(kLogicalWidth, 240);
    CHECK_EQ(kLogicalHeight, 240);
    CHECK_EQ(kPhysicalWidth, 480);
    CHECK_EQ(kPhysicalHeight, 480);
    CHECK_EQ(kScale, 2);
    CHECK_EQ(physical_viewport().area(), 480 * 480);
    CHECK_EQ(logical_viewport().area(), 240 * 240);
}

LUMEN_TEST(geometry, empty_detection) {
    CHECK((Rect{}.empty()));
    CHECK((Rect{5, 5, 0, 10}.empty()));
    CHECK((Rect{5, 5, 10, 0}.empty()));
    CHECK((Rect{5, 5, -1, 10}.empty()));
    CHECK_FALSE((Rect{0, 0, 1, 1}.empty()));
    CHECK_EQ((Rect{5, 5, 0, 10}.area()), 0);
}

LUMEN_TEST(geometry, clip_overlapping) {
    const Rect a{0, 0, 100, 100};
    const Rect b{50, 60, 100, 100};
    const Rect c = clip(a, b);
    CHECK_EQ(c.x, 50);
    CHECK_EQ(c.y, 60);
    CHECK_EQ(c.w, 50);
    CHECK_EQ(c.h, 40);
}

LUMEN_TEST(geometry, clip_contained_and_containing) {
    const Rect outer{0, 0, 100, 100};
    const Rect inner{10, 10, 20, 20};
    CHECK(clip(outer, inner) == inner);
    CHECK(clip(inner, outer) == inner);
    CHECK(clip(outer, outer) == outer);
}

LUMEN_TEST(geometry, clip_disjoint_returns_empty) {
    CHECK(clip(Rect{0, 0, 10, 10}, Rect{20, 20, 5, 5}).empty());
    // Touching edges do not overlap: the ranges are half-open.
    CHECK(clip(Rect{0, 0, 10, 10}, Rect{10, 0, 10, 10}).empty());
    CHECK(clip(Rect{0, 0, 10, 10}, Rect{0, 10, 10, 10}).empty());
    // One pixel of overlap is not empty.
    CHECK_EQ(clip(Rect{0, 0, 10, 10}, Rect{9, 9, 10, 10}).area(), 1);
}

LUMEN_TEST(geometry, clip_with_empty_input) {
    CHECK(clip(Rect{}, Rect{0, 0, 10, 10}).empty());
    CHECK(clip(Rect{0, 0, 10, 10}, Rect{}).empty());
}

LUMEN_TEST(geometry, clip_negative_origin) {
    // Sprites straddling the top-left edge are the common case in D05.
    const Rect c = clip(Rect{-20, -10, 50, 40}, physical_viewport());
    CHECK_EQ(c.x, 0);
    CHECK_EQ(c.y, 0);
    CHECK_EQ(c.w, 30);
    CHECK_EQ(c.h, 30);
}

LUMEN_TEST(geometry, clip_past_far_edge) {
    const Rect c = clip(Rect{470, 460, 50, 40}, physical_viewport());
    CHECK_EQ(c.x, 470);
    CHECK_EQ(c.y, 460);
    CHECK_EQ(c.w, 10);
    CHECK_EQ(c.h, 20);
}

LUMEN_TEST(geometry, clip_is_commutative) {
    const Rect a{3, 7, 40, 11};
    const Rect b{10, 2, 9, 60};
    CHECK(clip(a, b) == clip(b, a));
}

LUMEN_TEST(geometry, clip_is_idempotent) {
    const Rect v = physical_viewport();
    const Rect once = clip(Rect{-5, 400, 600, 200}, v);
    CHECK(clip(once, v) == once);
}

LUMEN_TEST(geometry, unite) {
    CHECK(unite(Rect{0, 0, 10, 10}, Rect{20, 20, 10, 10}) == (Rect{0, 0, 30, 30}));
    CHECK(unite(Rect{}, Rect{5, 5, 2, 2}) == (Rect{5, 5, 2, 2}));
    CHECK(unite(Rect{5, 5, 2, 2}, Rect{}) == (Rect{5, 5, 2, 2}));
    CHECK(unite(Rect{}, Rect{}).empty());
}

LUMEN_TEST(geometry, contains) {
    const Rect r{10, 10, 5, 5};
    CHECK(contains(r, 10, 10));
    CHECK(contains(r, 14, 14));
    CHECK_FALSE(contains(r, 15, 14));
    CHECK_FALSE(contains(r, 14, 15));
    CHECK_FALSE(contains(r, 9, 10));
    CHECK_FALSE(contains(Rect{}, 0, 0));
}

LUMEN_TEST(geometry, logical_to_physical_rect) {
    CHECK(to_physical(Rect{0, 0, 240, 240}) == physical_viewport());
    CHECK(to_physical(Rect{3, 4, 1, 1}) == (Rect{6, 8, 2, 2}));
    CHECK(to_physical(Rect{119, 119, 2, 2}) == (Rect{238, 238, 4, 4}));
}

LUMEN_TEST(geometry, physical_to_logical_coord) {
    // Both physical pixels of a logical pair must map back to the same logical
    // coordinate.
    for (int l = 0; l < kLogicalWidth; ++l) {
        CHECK_EQ(to_logical_coord(l * 2), l);
        CHECK_EQ(to_logical_coord(l * 2 + 1), l);
    }
}

LUMEN_TEST(geometry, index_arithmetic) {
    CHECK_EQ(logical_index(0, 0), 0);
    CHECK_EQ(logical_index(239, 239), 239 * 240 + 239);
    CHECK_EQ(logical_index(239, 239), 57599);
    CHECK_EQ(physical_index(0, 0), 0);
    CHECK_EQ(physical_index(479, 479), 479 * 480 + 479);
    CHECK_EQ(physical_index(479, 479), 230399);
    CHECK_EQ(physical_index_of_logical(0, 0), 0);
    CHECK_EQ(physical_index_of_logical(239, 239), physical_index(478, 478));
}

LUMEN_TEST(geometry, framebuffer_size_matches_brief) {
    // 480 x 480 x 2 bytes == 460800 == 450 KiB. This is the number the whole
    // memory budget turns on, so it is asserted rather than assumed.
    const long bytes = static_cast<long>(kPhysicalWidth) * kPhysicalHeight * 2;
    CHECK_EQ(bytes, 460800L);
    CHECK_EQ(bytes / 1024, 450L);
}
