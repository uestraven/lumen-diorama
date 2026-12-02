// SPDX-License-Identifier: MIT
// M0-F: the deterministic diorama and localized region composition.
//
// The decisive property tested here is that composing a REGION of the
// background produces bit-identical pixels to composing the whole background
// and looking at the same region. Localized animation depends on it entirely:
// if a restored region differed from a full compose by even one pixel, every
// sprite would leave a permanent trail, and a trail is indistinguishable from
// the rendering artefact this milestone is investigating.
#include <vector>

#include "lumen/geometry.h"
#include "lumen/raster.h"
#include "lumen/still_scene.h"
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
    Rgb565 at(int x, int y) const { return get_pixel(s, x, y); }
};

constexpr Rgb565 kSentinel = 0xDEAD;

}  // namespace

// --- Surface clip --------------------------------------------------------

LUMEN_TEST(clip, defaults_to_the_whole_surface) {
    Fb fb(kSentinel);
    CHECK(fb.s.active_clip() == fb.s.bounds());
    fill(fb.s, 0x1234);
    for (Rgb565 v : fb.storage) {
        CHECK_EQ(static_cast<int>(v), 0x1234);
    }
}

LUMEN_TEST(clip, confines_fill_rect) {
    Fb fb(kSentinel);
    fb.s.set_clip(Rect{10, 20, 30, 40});
    fill_rect(fb.s, fb.s.bounds(), 0x1111);
    // Inside the clip.
    CHECK_EQ(static_cast<int>(fb.at(10, 20)), 0x1111);
    CHECK_EQ(static_cast<int>(fb.at(39, 59)), 0x1111);
    // Just outside, on every side.
    CHECK_EQ(static_cast<int>(fb.at(9, 20)), kSentinel);
    CHECK_EQ(static_cast<int>(fb.at(40, 20)), kSentinel);
    CHECK_EQ(static_cast<int>(fb.at(10, 19)), kSentinel);
    CHECK_EQ(static_cast<int>(fb.at(10, 60)), kSentinel);
}

LUMEN_TEST(clip, confines_put_pixel_and_logical_pixel) {
    Fb fb(kSentinel);
    fb.s.set_clip(Rect{100, 100, 10, 10});
    put_pixel(fb.s, 50, 50, 0x2222);
    put_pixel(fb.s, 105, 105, 0x2222);
    CHECK_EQ(static_cast<int>(fb.at(50, 50)), kSentinel);
    CHECK_EQ(static_cast<int>(fb.at(105, 105)), 0x2222);
    // A logical pixel straddling the clip edge is partially drawn.
    fb.s.set_clip(Rect{0, 0, 1, 1});
    put_logical_pixel(fb.s, 0, 0, 0x3333);
    CHECK_EQ(static_cast<int>(fb.at(0, 0)), 0x3333);
    CHECK_EQ(static_cast<int>(fb.at(1, 0)), kSentinel);
}

LUMEN_TEST(clip, set_clip_returns_the_previous_value_so_it_can_nest) {
    Fb fb;
    const Rect a{1, 2, 3, 4};
    const Rect b{5, 6, 7, 8};
    const Rect first = fb.s.set_clip(a);
    CHECK(first.empty());
    const Rect second = fb.s.set_clip(b);
    CHECK(second == a);
    fb.s.set_clip(second);
    CHECK(fb.s.clip_rect == a);
}

LUMEN_TEST(clip, an_empty_clip_restores_full_access) {
    Fb fb(kSentinel);
    fb.s.set_clip(Rect{0, 0, 4, 4});
    fb.s.set_clip(Rect{});
    fill(fb.s, 0x4444);
    CHECK_EQ(static_cast<int>(fb.at(kPhysicalWidth - 1, kPhysicalHeight - 1)), 0x4444);
}

// --- Background composition ---------------------------------------------

LUMEN_TEST(still, background_covers_every_pixel) {
    // No gaps: a gap would show as uninitialised SRAM on the panel.
    Fb fb(kSentinel);
    compose_background(fb.s, 0);
    int untouched = 0;
    for (Rgb565 v : fb.storage) {
        if (v == kSentinel) {
            ++untouched;
        }
    }
    CHECK_EQ(untouched, 0);
}

LUMEN_TEST(still, background_is_deterministic) {
    Fb a;
    Fb b;
    compose_background(a.s, 0);
    compose_background(b.s, 0);
    CHECK(a.storage == b.storage);
    // And composing twice into the same buffer changes nothing the second time,
    // which is what makes V01's "compose once" meaningful.
    Fb c;
    compose_background(c.s, 0);
    const std::vector<Rgb565> first = c.storage;
    compose_background(c.s, 0);
    CHECK(c.storage == first);
}

LUMEN_TEST(still, background_has_no_global_lighting_multiplier) {
    // The palette used must be the base palette, unscaled. If a lighting
    // multiplier crept back in, full-scale swatches would stop being full
    // scale - and "the display looks dim" would become a software artefact
    // again.
    const Palette p = still_palette();
    CHECK_EQ(p.count, 32);
    Fb fb;
    compose_background(fb.s, 0);
    // The scene paints saturated primaries as swatches. At least one pixel must
    // be a full-scale primary somewhere on screen.
    bool found_full_red = false;
    bool found_full_green = false;
    bool found_full_blue = false;
    for (Rgb565 v : fb.storage) {
        if (v == kRed) found_full_red = true;
        if (v == kGreen) found_full_green = true;
        if (v == kBlue) found_full_blue = true;
    }
    CHECK(found_full_red);
    CHECK(found_full_green);
    CHECK(found_full_blue);
}

LUMEN_TEST(still, full_region_compose_equals_full_compose) {
    Fb a;
    Fb b;
    compose_background(a.s, 0);
    compose_background_region(b.s, logical_viewport(), 0);
    CHECK(a.storage == b.storage);
}

LUMEN_TEST(still, region_compose_matches_full_compose_and_touches_nothing_else) {
    // THE critical property. For a spread of rectangles - including ones over
    // the pond, the cottages, the fine fence line and the test patches, and
    // ones straddling tile boundaries - a region compose must reproduce the
    // full compose exactly inside, and leave every pixel outside untouched.
    Fb reference;
    compose_background(reference.s, 0);

    const Rect regions[] = {
        {0, 0, 16, 16},        // tile-aligned corner, over the checker patch
        {7, 11, 23, 29},       // deliberately unaligned, odd sizes
        {144, 144, 80, 64},    // the pond
        {16, 48, 48, 32},      // a cottage with door and windows
        {0, 108, 240, 4},      // a wide thin strip across the fence
        {226, 1, 14, 42},      // the colour swatches at the right edge
        {100, 100, 1, 1},      // a single logical pixel
        {239, 239, 1, 1},      // the far corner
    };

    for (const Rect& r : regions) {
        Fb fb(kSentinel);
        compose_background_region(fb.s, r, 0);

        const Rect phys = to_physical(clip(r, logical_viewport()));
        int inside_mismatch = 0;
        int outside_touched = 0;
        for (int y = 0; y < kPhysicalHeight; ++y) {
            for (int x = 0; x < kPhysicalWidth; ++x) {
                const bool inside = contains(phys, x, y);
                const Rgb565 got = fb.at(x, y);
                if (inside) {
                    if (got != reference.at(x, y)) {
                        ++inside_mismatch;
                    }
                } else if (got != kSentinel) {
                    ++outside_touched;
                }
            }
        }
        CHECK_EQ(inside_mismatch, 0);
        CHECK_EQ(outside_touched, 0);
    }
}

LUMEN_TEST(still, region_compose_handles_out_of_range_rectangles) {
    Fb fb(kSentinel);
    compose_background_region(fb.s, Rect{-50, -50, 20, 20}, 0);  // fully outside
    compose_background_region(fb.s, Rect{300, 300, 20, 20}, 0);  // fully outside
    compose_background_region(fb.s, Rect{}, 0);                   // empty
    for (Rgb565 v : fb.storage) {
        CHECK_EQ(static_cast<int>(v), kSentinel);
    }
    // Straddling the far edge draws only the in-range part.
    compose_background_region(fb.s, Rect{230, 230, 40, 40}, 0);
    CHECK_NE(static_cast<int>(fb.at(479, 479)), kSentinel);
    CHECK_EQ(static_cast<int>(fb.at(459, 459)), kSentinel);
}

LUMEN_TEST(still, sprite_draw_then_background_restore_leaves_no_residue) {
    // The round trip localized animation performs every frame: draw a sprite,
    // then restore the background where it was. If restoration is not exact the
    // sprite leaves a trail, which on a panel reads as smearing.
    Fb fb;
    compose_background(fb.s, 0);
    const std::vector<Rgb565> pristine = fb.storage;

    const Palette pal = still_palette();
    for (std::uint32_t t = 0; t < 4000; t += 311) {
        const Rect r = mover_rect(0, t);
        const Rect saved = fb.s.set_clip(to_physical(r));
        draw_mover(fb.s, 0, t, pal);
        fb.s.set_clip(saved);
        // The sprite must actually have changed something, or the test is
        // vacuous.
        CHECK(fb.storage != pristine);

        compose_background_region(fb.s, r, 0);
        CHECK(fb.storage == pristine);
    }
}

LUMEN_TEST(still, restoring_all_three_movers_leaves_no_residue) {
    Fb fb;
    compose_background(fb.s, 0);
    const std::vector<Rgb565> pristine = fb.storage;
    const Palette pal = still_palette();

    for (std::uint32_t t = 0; t < 3000; t += 137) {
        Rect rects[kStillMoverCount];
        for (int i = 0; i < kStillMoverCount; ++i) {
            rects[i] = mover_rect(i, t);
            const Rect saved = fb.s.set_clip(to_physical(rects[i]));
            draw_mover(fb.s, i, t, pal);
            fb.s.set_clip(saved);
        }
        for (int i = 0; i < kStillMoverCount; ++i) {
            compose_background_region(fb.s, rects[i], 0);
        }
        CHECK(fb.storage == pristine);
    }
}

LUMEN_TEST(still, smoke_draw_then_restore_leaves_no_residue) {
    Fb fb;
    compose_background(fb.s, 0);
    const std::vector<Rgb565> pristine = fb.storage;
    const Palette pal = still_palette();
    const Rect sr = smoke_logical_rect();

    for (std::uint32_t t = 0; t < 2400; t += 97) {
        const Rect saved = fb.s.set_clip(to_physical(sr));
        draw_smoke(fb.s, t, pal);
        fb.s.set_clip(saved);
        compose_background_region(fb.s, sr, 0);
        CHECK(fb.storage == pristine);
    }
}

// --- Movers --------------------------------------------------------------

LUMEN_TEST(still, movers_stay_fully_on_screen) {
    for (int i = 0; i < kStillMoverCount; ++i) {
        for (std::uint32_t t = 0; t < 200000; t += 17) {
            const Rect r = mover_rect(i, t);
            CHECK_GE(r.x, 0);
            CHECK_GE(r.y, 0);
            CHECK_LE(r.right(), kLogicalWidth);
            CHECK_LE(r.bottom(), kLogicalHeight);
        }
    }
}

LUMEN_TEST(still, mover_position_is_a_pure_function_of_time) {
    // No accumulated state, so a long run cannot drift and a restored frame can
    // always be reproduced from a timestamp alone.
    for (int i = 0; i < kStillMoverCount; ++i) {
        for (std::uint32_t t = 0; t < 50000; t += 997) {
            CHECK_EQ(mover_logical_x(i, t), mover_logical_x(i, t));
            CHECK_EQ(mover_frame(i, t), mover_frame(i, t));
        }
    }
}

LUMEN_TEST(still, movers_actually_move_and_reverse) {
    for (int i = 0; i < kStillMoverCount; ++i) {
        int lo = kLogicalWidth;
        int hi = -1;
        for (std::uint32_t t = 0; t < 60000; t += 50) {
            const int x = mover_logical_x(i, t);
            if (x < lo) lo = x;
            if (x > hi) hi = x;
        }
        // Each mover should sweep most of its configured span.
        CHECK_GT(hi - lo, 40);
        CHECK_GE(lo, kStillMovers[i].min_x);
        CHECK_LE(hi, kStillMovers[i].max_x);
    }
}

LUMEN_TEST(still, mover_indices_out_of_range_are_safe) {
    CHECK_EQ(mover_logical_x(-1, 100), 0);
    CHECK_EQ(mover_logical_x(99, 100), 0);
    CHECK(mover_rect(-1, 100).empty());
    CHECK(mover_rect(99, 100).empty());
    CHECK_EQ(mover_frame(-1, 100), 0);
    Fb fb(kSentinel);
    draw_mover(fb.s, -1, 0, still_palette());
    draw_mover(fb.s, 99, 0, still_palette());
    for (Rgb565 v : fb.storage) {
        CHECK_EQ(static_cast<int>(v), kSentinel);
    }
}

LUMEN_TEST(still, mover_frames_cycle_through_all_four) {
    bool seen[4] = {};
    for (std::uint32_t t = 0; t < 2000; t += 10) {
        const int f = mover_frame(0, t);
        CHECK_GE(f, 0);
        CHECK_LT(f, 4);
        seen[f] = true;
    }
    for (bool b : seen) {
        CHECK(b);
    }
}

// --- Localized animated details ----------------------------------------

LUMEN_TEST(still, water_phase_cycles_and_changes_only_the_pond) {
    bool seen[3] = {};
    for (std::uint32_t t = 0; t < 4000; t += 50) {
        const int p = water_phase_for(t);
        CHECK_GE(p, 0);
        CHECK_LT(p, 3);
        seen[p] = true;
    }
    for (bool b : seen) {
        CHECK(b);
    }

    // Changing the phase must alter the pond and nothing else. A global palette
    // rotation would fail this - which is exactly why the pond is generated
    // per-pixel rather than animated through the palette.
    Fb a;
    Fb b;
    compose_background(a.s, 0);
    compose_background(b.s, 1);
    const Rect pond = to_physical(pond_logical_rect());
    int changed_in_pond = 0;
    int changed_outside = 0;
    for (int y = 0; y < kPhysicalHeight; ++y) {
        for (int x = 0; x < kPhysicalWidth; ++x) {
            if (a.at(x, y) == b.at(x, y)) {
                continue;
            }
            if (contains(pond, x, y)) {
                ++changed_in_pond;
            } else {
                ++changed_outside;
            }
        }
    }
    CHECK_GT(changed_in_pond, 0);
    CHECK_EQ(changed_outside, 0);
}

LUMEN_TEST(still, pond_and_smoke_rectangles_are_inside_the_viewport) {
    const Rect pond = pond_logical_rect();
    CHECK_FALSE(pond.empty());
    CHECK(clip(pond, logical_viewport()) == pond);

    const Rect smoke = smoke_logical_rect();
    CHECK_FALSE(smoke.empty());
    CHECK(clip(smoke, logical_viewport()) == smoke);
}

LUMEN_TEST(still, localized_updates_touch_far_less_than_a_full_frame) {
    // The quantitative claim behind the fix: a localized update writes a small
    // fraction of the panel, which is what lets it fit inside a blanking
    // interval. A full redraw writes all 230,400 pixels.
    long localized = 0;
    for (int i = 0; i < kStillMoverCount; ++i) {
        const Rect r = mover_rect(i, 1234);
        localized += 2L * r.w * r.h * kScale * kScale;  // restore + draw
    }
    localized += static_cast<long>(pond_logical_rect().w) * pond_logical_rect().h * kScale *
                 kScale;
    const Rect sm = smoke_logical_rect();
    localized += static_cast<long>(sm.w) * sm.h * kScale * kScale;

    const long full = static_cast<long>(kPhysicalWidth) * kPhysicalHeight;
    CHECK_LT(localized, full);
    // The whole V07 workload should be well under half a frame.
    CHECK_LT(localized, full / 2);
}
