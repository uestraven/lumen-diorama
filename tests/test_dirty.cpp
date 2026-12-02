// SPDX-License-Identifier: MIT
// M0-F defect A: dirty-region accumulation and merging.
//
// The property that matters is the one the panel depends on: after any sequence
// of add() calls, no two regions overlap. If two did, the overlap would be
// composed and written twice, and between the two writes the framebuffer would
// hold the first write's output - which is exactly the kind of transient state
// this round exists to eliminate.
#include <vector>

#include "lumen/dirty.h"
#include "lumen/geometry.h"
#include "lumen_test.h"

using namespace lumen;

namespace {

// Does `r` cover `(x, y)` in any of the list's regions?
bool covered(const DirtyList& d, int x, int y) {
    for (int i = 0; i < d.count(); ++i) {
        if (contains(d.at(i), x, y)) {
            return true;
        }
    }
    return false;
}

}  // namespace

LUMEN_TEST(dirty, starts_empty) {
    DirtyList d;
    CHECK_EQ(d.count(), 0);
    CHECK_EQ(d.total_area(), 0);
    CHECK(d.disjoint());
    CHECK(!d.overflowed());
}

LUMEN_TEST(dirty, ignores_empty_rectangles) {
    DirtyList d;
    d.add(Rect{});
    d.add(Rect{10, 10, 0, 5});
    d.add(Rect{10, 10, 5, -1});
    CHECK_EQ(d.count(), 0);
}

LUMEN_TEST(dirty, keeps_disjoint_rectangles_separate) {
    DirtyList d;
    d.add(Rect{0, 0, 10, 10});
    d.add(Rect{100, 100, 10, 10});
    CHECK_EQ(d.count(), 2);
    CHECK_EQ(d.total_area(), 200);
    CHECK(d.disjoint());
}

LUMEN_TEST(dirty, merges_overlapping_rectangles) {
    DirtyList d;
    d.add(Rect{0, 0, 10, 10});
    d.add(Rect{5, 5, 10, 10});
    CHECK_EQ(d.count(), 1);
    CHECK(d.at(0) == (Rect{0, 0, 15, 15}));
}

LUMEN_TEST(dirty, touching_but_not_overlapping_stays_separate) {
    // Half-open rectangles: {0,0,10,10} covers x in [0,10), so {10,0,10,10}
    // shares no pixel with it. Merging them would be harmless but wasteful, and
    // the distinction is worth pinning down because an off-by-one here silently
    // doubles the size of every update.
    DirtyList d;
    d.add(Rect{0, 0, 10, 10});
    d.add(Rect{10, 0, 10, 10});
    CHECK_EQ(d.count(), 2);
}

LUMEN_TEST(dirty, a_bridging_rectangle_collapses_both_transitively) {
    // The case a single-pass merge gets wrong: two regions that do not touch
    // each other, plus a third that overlaps both. One pass would fold the new
    // rectangle into the first and leave it overlapping the second.
    DirtyList d;
    d.add(Rect{0, 0, 10, 10});
    d.add(Rect{40, 0, 10, 10});
    CHECK_EQ(d.count(), 2);
    d.add(Rect{5, 0, 40, 10});
    CHECK_EQ(d.count(), 1);
    CHECK(d.at(0) == (Rect{0, 0, 50, 10}));
    CHECK(d.disjoint());
}

LUMEN_TEST(dirty, merging_is_order_independent) {
    const Rect a{10, 10, 20, 20};
    const Rect b{25, 25, 20, 20};
    const Rect c{200, 200, 5, 5};

    DirtyList forward;
    forward.add(a);
    forward.add(b);
    forward.add(c);

    DirtyList backward;
    backward.add(c);
    backward.add(b);
    backward.add(a);

    CHECK_EQ(forward.count(), backward.count());
    CHECK_EQ(forward.total_area(), backward.total_area());
}

LUMEN_TEST(dirty, every_added_pixel_remains_covered) {
    // Merging may enlarge regions; it must never lose any.
    DirtyList d;
    const Rect rects[] = {{0, 0, 8, 8},     {4, 4, 8, 8},    {100, 50, 16, 24},
                          {110, 60, 16, 24}, {200, 200, 4, 4}, {30, 30, 60, 2}};
    for (const Rect& r : rects) {
        d.add(r);
    }
    CHECK(d.disjoint());
    for (const Rect& r : rects) {
        for (int y = r.y; y < r.bottom(); ++y) {
            for (int x = r.x; x < r.right(); ++x) {
                CHECK(covered(d, x, y));
            }
        }
    }
}

LUMEN_TEST(dirty, stays_disjoint_under_many_insertions) {
    // Deterministic pseudo-random rectangles, which is where a merge bug that
    // only shows up for a particular overlap geometry gets caught.
    DirtyList d;
    std::uint32_t seed = 0x1234567u;
    const auto next = [&seed](int limit) {
        seed = seed * 1664525u + 1013904223u;
        return static_cast<int>((seed >> 16) % static_cast<std::uint32_t>(limit));
    };
    for (int i = 0; i < 400; ++i) {
        const Rect r{next(220), next(220), 1 + next(30), 1 + next(30)};
        d.add(r);
        CHECK(d.disjoint());
        CHECK(d.count() <= kMaxDirtyRegions);
    }
}

LUMEN_TEST(dirty, overflow_widens_rather_than_dropping) {
    DirtyList d;
    // Far more disjoint rectangles than there are slots.
    for (int i = 0; i < kMaxDirtyRegions * 3; ++i) {
        d.add(Rect{i * 10, i * 10, 4, 4});
    }
    CHECK(d.overflowed());
    CHECK(d.count() <= kMaxDirtyRegions);
    CHECK(d.disjoint());
    // Nothing was lost: every rectangle is still inside some region.
    for (int i = 0; i < kMaxDirtyRegions * 3; ++i) {
        CHECK(covered(d, i * 10, i * 10));
        CHECK(covered(d, i * 10 + 3, i * 10 + 3));
    }
}

LUMEN_TEST(dirty, clear_resets_the_overflow_flag) {
    DirtyList d;
    for (int i = 0; i < kMaxDirtyRegions * 2; ++i) {
        d.add(Rect{i * 10, i * 10, 4, 4});
    }
    CHECK(d.overflowed());
    d.clear();
    CHECK_EQ(d.count(), 0);
    CHECK(!d.overflowed());
}

LUMEN_TEST(dirty, intersects_matches_clip) {
    const Rect a{0, 0, 10, 10};
    CHECK(intersects(a, (Rect{9, 9, 1, 1})));
    CHECK(!intersects(a, (Rect{10, 0, 1, 1})));
    CHECK(!intersects(a, (Rect{0, 10, 1, 1})));
    CHECK(!intersects(a, Rect{}));
    CHECK(!intersects(Rect{}, a));
}
