// SPDX-License-Identifier: MIT
// M0-F defect A: staged, complete-region updates.
//
// WHAT THE OWNER SAW, AND WHAT IS TESTED HERE
//
// In V07 - three characters, animated pond, chimney smoke - each character
// visibly blinked several times a second. V05, the same localized update with
// one character and no environment animation, was stable.
//
// The mechanism is in the update order, not in the drawing. The first
// implementation restored the BACKGROUND under each character's old position,
// then animated the pond, then drew the characters. Two of the three characters
// walk through the pond, so on every water-phase change the pond restore erased
// them from the framebuffer and nothing put them back until the final step -
// and the scanout engine is reading the framebuffer throughout. The water phase
// changes 3.1 times a second, which is "several times a second".
//
// The fix is that a dirty region is composed COMPLETE - every element that
// covers it, including the characters - and the finished region is copied in.
// The tests below assert the two properties that makes the panel depend on:
//
//   1. EQUIVALENCE. A sequence of localized updates leaves the framebuffer
//      byte-identical to a full compose of the final state. No residue, no
//      seams, no drift.
//
//   2. ATOMICITY. At every intermediate point during an update - after every
//      individual band copy - every pixel of the framebuffer equals either its
//      value in the previous frame or its value in the next one. Never anything
//      else, and in particular never background where a character should be.
//      This is the property the old path violated, and it is the one that
//      cannot be observed by looking only at the finished frame.
//
// Neither establishes that the panel looks right. Only the owner can do that.
#include <utility>
#include <vector>

#include "lumen/dirty.h"
#include "lumen/geometry.h"
#include "lumen/raster.h"
#include "lumen/staged_update.h"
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
    Rgb565 at(int x, int y) const { return storage[static_cast<std::size_t>(y) * kPhysicalWidth +
                                                   static_cast<std::size_t>(x)]; }
};

// A staging buffer, mirroring firmware/renderer/staging.h: full panel width, a
// few physical rows tall. The tests run several band heights, so the properties
// are shown to hold independently of the firmware's particular choice.
struct Stage {
    std::vector<Rgb565> storage;
    int rows;
    explicit Stage(int physical_rows)
        : storage(static_cast<std::size_t>(kPhysicalWidth) * static_cast<std::size_t>(physical_rows),
                  0),
          rows(physical_rows) {}

    Surface window(const Rect& physical) {
        Surface s;
        s.pixels = storage.data();
        s.w = physical.w;
        s.h = physical.h;
        s.stride = kPhysicalWidth;
        s.origin_x = physical.x;
        s.origin_y = physical.y;
        return s;
    }
};

StillSceneState state(std::uint32_t ticks, int movers, bool overlap, bool water, bool smoke) {
    StillSceneState st;
    st.ticks_ms = ticks;
    st.mover_count = movers;
    st.overlap_paths = overlap;
    st.animate_water = water;
    st.animate_smoke = smoke;
    return st;
}

// The full V07 workload.
StillSceneState v07(std::uint32_t ticks) { return state(ticks, 3, false, true, true); }

// Run one staged update, exactly as firmware/renderer/staging.cpp does, calling
// `after_band` after each individual band copy. That hook is what makes the
// atomicity property observable.
template <typename F>
void staged_update(Fb& fb, Stage& stage, const StillSceneState& prev,
                   const StillSceneState& now, int band_logical_rows, F after_band) {
    DirtyList dirty;
    collect_dirty(prev, now, dirty);
    for (int r = 0; r < dirty.count(); ++r) {
        const Rect region = clip(dirty.at(r), logical_viewport());
        const int bands = band_count(region, band_logical_rows);
        for (int b = 0; b < bands; ++b) {
            const Rect band = band_logical_rect(region, band_logical_rows, b);
            const Rect physical = to_physical(band);
            Surface win = stage.window(physical);
            compose_region(win, band, now);
            blit_region(fb.s, win, physical);
            after_band();
        }
    }
}

void staged_update(Fb& fb, Stage& stage, const StillSceneState& prev,
                   const StillSceneState& now, int band_logical_rows) {
    staged_update(fb, stage, prev, now, band_logical_rows, [] {});
}

// The original, defective path: restore background under the old positions,
// animate the environment, then draw the characters. Kept here so the defect is
// demonstrated by a test rather than only described in a document - and so that
// if anyone ever "simplifies" the staged path back into this shape, the
// atomicity test below fails loudly.
void legacy_update(Fb& fb, const StillSceneState& prev, const StillSceneState& now) {
    const Palette pal = still_palette();
    const int phase = now.water_phase();
    for (int i = 0; i < prev.mover_count; ++i) {
        compose_background_region(fb.s, mover_rect_in(prev, i), phase);
    }
    if (now.animate_water && phase != prev.water_phase()) {
        compose_background_region(fb.s, pond_logical_rect(), phase);
    }
    if (now.animate_smoke) {
        const Rect sr = smoke_logical_rect();
        compose_background_region(fb.s, sr, phase);
        const Rect saved = fb.s.set_clip(to_physical(sr));
        draw_smoke(fb.s, now.ticks_ms, pal);
        fb.s.set_clip(saved);
    }
    for (int i = 0; i < now.mover_count; ++i) {
        const Rect saved = fb.s.set_clip(to_physical(mover_rect_in(now, i)));
        draw_mover_in(fb.s, now, i, pal);
        fb.s.set_clip(saved);
    }
}

int count_differences(const Fb& a, const Fb& b) {
    int n = 0;
    for (std::size_t i = 0; i < a.storage.size(); ++i) {
        if (a.storage[i] != b.storage[i]) {
            ++n;
        }
    }
    return n;
}

// Is every pixel either what the previous frame had or what the next one will?
int count_pixels_in_neither(const Fb& live, const Fb& before, const Fb& after) {
    int n = 0;
    for (std::size_t i = 0; i < live.storage.size(); ++i) {
        const Rgb565 v = live.storage[i];
        if (v != before.storage[i] && v != after.storage[i]) {
            ++n;
        }
    }
    return n;
}

// A tick at which the water phase changes - the frames on which the defect
// appeared. water_phase_for() steps every 320 ms.
constexpr std::uint32_t kBeforePhaseChange = 319;
constexpr std::uint32_t kAtPhaseChange = 320;

}  // namespace

// --- Band geometry -------------------------------------------------------

LUMEN_TEST(bands, empty_region_has_no_bands) {
    CHECK_EQ(band_count(Rect{}, 6), 0);
    CHECK_EQ(band_count(Rect{0, 0, 10, 0}, 6), 0);
    CHECK(band_logical_rect(Rect{}, 6, 0).empty());
}

LUMEN_TEST(bands, non_positive_band_height_is_rejected) {
    CHECK_EQ(band_count(Rect{0, 0, 10, 10}, 0), 0);
    CHECK_EQ(band_count(Rect{0, 0, 10, 10}, -4), 0);
}

LUMEN_TEST(bands, exact_multiple_splits_evenly) {
    const Rect r{10, 20, 30, 12};
    CHECK_EQ(band_count(r, 6), 2);
    CHECK(band_logical_rect(r, 6, 0) == (Rect{10, 20, 30, 6}));
    CHECK(band_logical_rect(r, 6, 1) == (Rect{10, 26, 30, 6}));
    CHECK(band_logical_rect(r, 6, 2).empty());
}

LUMEN_TEST(bands, last_band_is_short_when_it_has_to_be) {
    const Rect r{0, 0, 8, 14};
    CHECK_EQ(band_count(r, 6), 3);
    CHECK_EQ(band_logical_rect(r, 6, 2).h, 2);
    CHECK_EQ(band_logical_rect(r, 6, 2).y, 12);
}

LUMEN_TEST(bands, bands_tile_the_region_exactly) {
    // Every row of the region belongs to exactly one band. An off-by-one here
    // would leave an unwritten row inside an updated region, which on the panel
    // is a one-pixel seam.
    for (int h = 1; h <= 40; ++h) {
        for (int bh = 1; bh <= 8; ++bh) {
            const Rect r{3, 7, 11, h};
            const int n = band_count(r, bh);
            int covered = 0;
            int expect_y = r.y;
            for (int i = 0; i < n; ++i) {
                const Rect b = band_logical_rect(r, bh, i);
                CHECK_EQ(b.y, expect_y);
                CHECK_EQ(b.x, r.x);
                CHECK_EQ(b.w, r.w);
                CHECK(b.h > 0);
                CHECK(b.h <= bh);
                covered += b.h;
                expect_y = b.bottom();
            }
            CHECK_EQ(covered, h);
            CHECK_EQ(expect_y, r.bottom());
        }
    }
}

// --- blit_region ---------------------------------------------------------

LUMEN_TEST(blit, copies_a_staging_window_to_the_right_place) {
    Fb fb(0x1111);
    Stage stage(12);
    const Rect physical{100, 200, 64, 12};
    Surface win = stage.window(physical);
    fill(win, 0x2222);
    blit_region(fb.s, win, physical);

    for (int y = 0; y < kPhysicalHeight; ++y) {
        for (int x = 0; x < kPhysicalWidth; ++x) {
            const Rgb565 want = contains(physical, x, y) ? 0x2222 : 0x1111;
            CHECK_EQ(static_cast<int>(fb.at(x, y)), static_cast<int>(want));
        }
    }
}

LUMEN_TEST(blit, a_staging_surface_addresses_pixels_in_scene_coordinates) {
    // The property the origin exists for: drawing at scene coordinate (101, 201)
    // through a staging window based at (100, 200) must land in the staging
    // buffer's own (1, 1), and come back out at (101, 201) in the framebuffer.
    Fb fb(0);
    Stage stage(12);
    const Rect physical{100, 200, 64, 12};
    Surface win = stage.window(physical);
    fill(win, 0x0001);
    put_pixel(win, 101, 201, 0xBEEF);
    CHECK_EQ(static_cast<int>(stage.storage[static_cast<std::size_t>(1) * kPhysicalWidth + 1]),
             0xBEEF);
    blit_region(fb.s, win, physical);
    CHECK_EQ(static_cast<int>(fb.at(101, 201)), 0xBEEF);
    CHECK_EQ(static_cast<int>(fb.at(100, 200)), 0x0001);
}

LUMEN_TEST(blit, writes_nothing_outside_either_surface) {
    Fb fb(0x3333);
    Stage stage(12);
    // A window that runs off the right edge of the panel.
    const Rect physical{kPhysicalWidth - 10, 0, 64, 12};
    Surface win = stage.window(physical);
    fill(win, 0x4444);
    blit_region(fb.s, win, physical);
    for (int y = 0; y < 12; ++y) {
        for (int x = 0; x < kPhysicalWidth; ++x) {
            const Rgb565 want = (x >= kPhysicalWidth - 10) ? 0x4444 : 0x3333;
            CHECK_EQ(static_cast<int>(fb.at(x, y)), static_cast<int>(want));
        }
    }
}

LUMEN_TEST(blit, ignores_an_invalid_surface) {
    Fb fb(0x5555);
    Surface none;
    blit_region(fb.s, none, physical_viewport());
    for (Rgb565 v : fb.storage) {
        CHECK_EQ(static_cast<int>(v), 0x5555);
    }
}

// --- compose_region completeness -----------------------------------------

LUMEN_TEST(compose_region, matches_the_same_region_of_a_full_compose) {
    const StillSceneState st = v07(1234);
    Fb full;
    compose_scene(full.s, st);

    const Rect regions[] = {
        {0, 0, kLogicalWidth, kLogicalHeight},  // everything
        {0, 0, 1, 1},                           // one logical pixel
        mover_rect_in(st, 0),
        mover_rect_in(st, 1),
        mover_rect_in(st, 2),
        pond_logical_rect(),
        smoke_logical_rect(),
        {100, 100, 40, 40},
        {230, 230, 20, 20},  // partly outside the viewport
    };

    for (const Rect& region : regions) {
        Fb part(0x7777);
        compose_region(part.s, region, st);
        const Rect phys = to_physical(clip(region, logical_viewport()));
        for (int y = 0; y < kPhysicalHeight; ++y) {
            for (int x = 0; x < kPhysicalWidth; ++x) {
                if (contains(phys, x, y)) {
                    CHECK_EQ(static_cast<int>(part.at(x, y)), static_cast<int>(full.at(x, y)));
                } else {
                    CHECK_EQ(static_cast<int>(part.at(x, y)), 0x7777);
                }
            }
        }
    }
}

LUMEN_TEST(compose_region, includes_characters_that_cross_the_pond) {
    // THE REGRESSION TEST FOR DEFECT A.
    //
    // Recomposing the pond must not erase the characters walking through it.
    // Under a background-only restore this fails: every pixel of the overlap
    // comes back as water and the character is gone until something redraws it.
    //
    // The characters walk at 5 to 10 logical pixels per second, so they take
    // 12 to 19 seconds of animation time to reach the pond at all, and
    // character 0's row (112..136) never intersects it. The tick is therefore
    // searched for over a long window rather than assumed. An earlier version
    // of this test asserted an overlap at one chosen tick, failed, and that is
    // how the "all three characters are erased by the pond" version of the
    // story got corrected - see docs/milestones/M0F_BLINK_INVESTIGATION.md.
    const Rect pond = pond_logical_rect();
    int ticks_with_overlap = 0;

    for (std::uint32_t t = 12000; t < 40000; t += 250) {
        const StillSceneState st = v07(t);
        int overlapping = 0;
        for (int i = 0; i < st.mover_count; ++i) {
            if (intersects(mover_rect_in(st, i), pond)) {
                ++overlapping;
            }
        }
        if (overlapping == 0) {
            continue;
        }
        ++ticks_with_overlap;

        Fb full;
        compose_scene(full.s, st);
        Fb after;
        compose_scene(after.s, st);
        compose_region(after.s, pond, st);
        CHECK_EQ(count_differences(after, full), 0);
    }

    // If the scene's geometry ever changes so that no character crosses the
    // pond, the loop above would assert nothing. Fail instead of passing
    // vacuously.
    CHECK(ticks_with_overlap > 10);
}

LUMEN_TEST(compose_region, a_character_in_the_pond_keeps_its_own_pixels) {
    // The same property stated as pixels rather than as a frame comparison, so a
    // failure says what went wrong. At a tick where a character overlaps the
    // pond, recomposing the pond alone must leave that overlap showing the
    // character, not water.
    const Rect pond = pond_logical_rect();
    bool tested = false;
    for (std::uint32_t t = 12000; t < 40000 && !tested; t += 50) {
        const StillSceneState st = v07(t);
        for (int i = 0; i < st.mover_count; ++i) {
            const Rect over = clip(mover_rect_in(st, i), pond);
            // Want a substantial overlap, so the sprite's transparent margins
            // cannot account for the whole of it.
            if (over.w < 8 || over.h < 8) {
                continue;
            }
            Fb with_character;
            compose_scene(with_character.s, st);

            StillSceneState empty_scene = st;
            empty_scene.mover_count = 0;
            Fb without;
            compose_scene(without.s, empty_scene);

            // Collect pixels the character actually paints inside the pond.
            std::vector<std::pair<int, int>> character_pixels;
            const Rect phys = to_physical(over);
            for (int y = phys.y; y < phys.bottom(); ++y) {
                for (int x = phys.x; x < phys.right(); ++x) {
                    if (with_character.at(x, y) != without.at(x, y)) {
                        character_pixels.emplace_back(x, y);
                    }
                }
            }
            CHECK(character_pixels.size() > 50u);

            Fb fb;
            compose_scene(fb.s, st);
            compose_region(fb.s, pond, st);
            for (const auto& p : character_pixels) {
                CHECK_EQ(static_cast<int>(fb.at(p.first, p.second)),
                         static_cast<int>(with_character.at(p.first, p.second)));
            }
            tested = true;
            break;
        }
    }
    CHECK(tested);
}

LUMEN_TEST(compose_region, includes_characters_under_the_smoke_column) {
    // Same defect, the other environment element.
    //
    // V07 smokes cottage 0, whose chimney is at the top of the scene where no
    // character ever walks - so with the default scene this test would compare
    // two frames that have nothing to do with each other and pass regardless.
    // Cottage 2 stands in the character rows, so the smoke genuinely covers
    // them and the interaction is actually exercised. The overlap is asserted,
    // not assumed.
    // Cottage 2's smoke column is 12 logical pixels wide, so the characters are
    // only under it for a few seconds of each traverse. The tick is searched
    // for, exactly as it is for the pond.
    const Rect smoke = smoke_logical_rect_of(2);
    StillSceneState st = state(0, 3, true, false, true);
    st.smoke_cottage = 2;
    bool found = false;
    for (std::uint32_t t = 0; t < 60000 && !found; t += 50) {
        StillSceneState probe = state(t, 3, true, false, true);
        probe.smoke_cottage = 2;
        for (int i = 0; i < probe.mover_count; ++i) {
            const Rect over = clip(mover_rect_in(probe, i), smoke);
            if (over.w >= 6 && over.h >= 10) {
                st = probe;
                found = true;
                break;
            }
        }
    }
    CHECK(found);

    Fb full;
    compose_scene(full.s, st);

    // The characters' own pixels inside the smoke column.
    StillSceneState no_movers = st;
    no_movers.mover_count = 0;
    Fb without;
    compose_scene(without.s, no_movers);
    std::vector<std::pair<int, int>> character_pixels;
    const Rect phys = to_physical(smoke);
    for (int y = phys.y; y < phys.bottom(); ++y) {
        for (int x = phys.x; x < phys.right(); ++x) {
            if (full.at(x, y) != without.at(x, y)) {
                character_pixels.emplace_back(x, y);
            }
        }
    }
    CHECK(character_pixels.size() > 20u);

    Fb after;
    compose_scene(after.s, st);
    compose_region(after.s, smoke, st);
    CHECK_EQ(count_differences(after, full), 0);
    for (const auto& p : character_pixels) {
        CHECK_EQ(static_cast<int>(after.at(p.first, p.second)),
                 static_cast<int>(full.at(p.first, p.second)));
    }
}

LUMEN_TEST(staged, smoke_over_the_characters_leaves_no_residue_over_a_run) {
    Fb fb;
    Stage stage(240);
    StillSceneState st = state(0, 3, true, false, true);
    st.smoke_cottage = 2;
    compose_scene(fb.s, st);
    for (int step = 1; step <= 120; ++step) {
        StillSceneState next = state(static_cast<std::uint32_t>(step) * 311u, 3, true, false,
                                     true);
        next.smoke_cottage = 2;
        staged_update(fb, stage, st, next, 6);
        st = next;
    }
    Fb reference;
    compose_scene(reference.s, st);
    CHECK_EQ(count_differences(fb, reference), 0);
}

LUMEN_TEST(atomicity, environment_animation_over_a_character_stays_atomic) {
    // Smoke drawn over a character, checked after every band copy. This is the
    // "environmental animation overlapping character bounds" case, with the
    // smoke moved to a cottage where that overlap is real.
    Stage stage(240);
    StillSceneState st = state(0, 3, true, false, true);
    st.smoke_cottage = 2;
    Fb fb;
    compose_scene(fb.s, st);

    for (std::uint32_t t = 300; t <= 3000; t += 300) {
        StillSceneState next = state(t, 3, true, false, true);
        next.smoke_cottage = 2;
        Fb before;
        for (std::size_t i = 0; i < fb.storage.size(); ++i) {
            before.storage[i] = fb.storage[i];
        }
        Fb after;
        compose_scene(after.s, next);
        int violations = 0;
        staged_update(fb, stage, st, next, 6, [&] {
            violations += count_pixels_in_neither(fb, before, after);
        });
        CHECK_EQ(violations, 0);
        st = next;
    }
}

LUMEN_TEST(compose_region, composing_twice_changes_nothing) {
    const StillSceneState st = v07(777);
    Fb once;
    compose_region(once.s, Rect{40, 100, 80, 60}, st);
    Fb twice;
    compose_region(twice.s, Rect{40, 100, 80, 60}, st);
    compose_region(twice.s, Rect{40, 100, 80, 60}, st);
    CHECK_EQ(count_differences(once, twice), 0);
}

// --- Content presence ----------------------------------------------------
//
// Equivalence tests compare compose_region against compose_scene, and both go
// through the same code - so an element dropped from BOTH is self-consistent and
// invisible to them. A mutation that removed the smoke from composition was
// caught by only one test for exactly that reason. These three assert that each
// animated element is actually drawn, and drawn only where it belongs.

LUMEN_TEST(content, the_characters_are_drawn_and_only_in_their_own_rectangles) {
    const StillSceneState with = v07(2000);
    StillSceneState without = with;
    without.mover_count = 0;

    Fb a;
    Fb b;
    compose_scene(a.s, with);
    compose_scene(b.s, without);
    CHECK(count_differences(a, b) > 500);

    for (int y = 0; y < kPhysicalHeight; ++y) {
        for (int x = 0; x < kPhysicalWidth; ++x) {
            if (a.at(x, y) == b.at(x, y)) {
                continue;
            }
            bool inside_some_character = false;
            for (int i = 0; i < with.mover_count; ++i) {
                if (contains(to_physical(mover_rect_in(with, i)), x, y)) {
                    inside_some_character = true;
                    break;
                }
            }
            CHECK(inside_some_character);
        }
    }
}

LUMEN_TEST(content, the_smoke_is_drawn_and_only_in_its_column) {
    StillSceneState with = v07(600);
    StillSceneState without = with;
    without.animate_smoke = false;

    Fb a;
    Fb b;
    compose_scene(a.s, with);
    compose_scene(b.s, without);
    CHECK(count_differences(a, b) > 20);

    const Rect column = to_physical(smoke_logical_rect_of(with.smoke_cottage));
    for (int y = 0; y < kPhysicalHeight; ++y) {
        for (int x = 0; x < kPhysicalWidth; ++x) {
            if (a.at(x, y) != b.at(x, y)) {
                CHECK(contains(column, x, y));
            }
        }
    }
}

LUMEN_TEST(content, the_water_phase_changes_the_pond_and_nothing_else) {
    const StillSceneState a_state = v07(0);
    const StillSceneState b_state = v07(kAtPhaseChange);
    CHECK(a_state.water_phase() != b_state.water_phase());

    // Compose the background alone at each phase, so the comparison isolates
    // the water from the characters and the smoke.
    Fb f0;
    Fb f1;
    compose_background_region(f0.s, logical_viewport(), 0);
    compose_background_region(f1.s, logical_viewport(), 1);
    const int diffs = count_differences(f0, f1);
    CHECK(diffs > 100);

    const Rect pond = to_physical(pond_logical_rect());
    for (int y = 0; y < kPhysicalHeight; ++y) {
        for (int x = 0; x < kPhysicalWidth; ++x) {
            if (f0.at(x, y) != f1.at(x, y)) {
                CHECK(contains(pond, x, y));
            }
        }
    }
}

// --- Depth ordering ------------------------------------------------------

LUMEN_TEST(depth, orders_characters_back_to_front) {
    const StillSceneState st = v07(0);
    int order[3] = {-1, -1, -1};
    still_depth_order(st, order);
    // Default paths are on rows 112, 136, 160, so the order is already by index.
    CHECK_EQ(order[0], 0);
    CHECK_EQ(order[1], 1);
    CHECK_EQ(order[2], 2);
    for (int k = 1; k < 3; ++k) {
        CHECK(mover_rect_in(st, order[k - 1]).bottom() <=
              mover_rect_in(st, order[k]).bottom());
    }
}

LUMEN_TEST(depth, ties_are_broken_by_index_so_the_order_is_deterministic) {
    // Overlapping paths put every character on the same row, so every bottom
    // edge is equal and the sort has nothing to order by but the index. Without
    // a stable tie-break, which character is drawn in front would depend on the
    // sort's internals.
    const StillSceneState st = state(1000, 3, true, false, false);
    CHECK_EQ(mover_rect_in(st, 0).bottom(), mover_rect_in(st, 1).bottom());
    CHECK_EQ(mover_rect_in(st, 1).bottom(), mover_rect_in(st, 2).bottom());
    int order[3] = {-1, -1, -1};
    still_depth_order(st, order);
    CHECK_EQ(order[0], 0);
    CHECK_EQ(order[1], 1);
    CHECK_EQ(order[2], 2);
}

LUMEN_TEST(depth, respects_fewer_characters) {
    const StillSceneState st = state(0, 1, false, false, false);
    int order[3] = {-1, -1, -1};
    still_depth_order(st, order);
    CHECK_EQ(order[0], 0);
    CHECK_EQ(order[1], -1);
}

LUMEN_TEST(depth, overlapping_characters_compose_identically_region_and_full) {
    // Sprite-over-sprite is the case the default scene cannot reach at all,
    // because its characters walk on separate rows. With crossing paths they
    // genuinely overlap, and a region containing two of them must compose them
    // in the same order a full compose does.
    for (std::uint32_t t = 0; t < 4000; t += 137) {
        const StillSceneState st = state(t, 3, true, false, false);
        bool any_overlap = false;
        for (int i = 0; i < 3 && !any_overlap; ++i) {
            for (int j = i + 1; j < 3; ++j) {
                if (intersects(mover_rect_in(st, i), mover_rect_in(st, j))) {
                    any_overlap = true;
                    break;
                }
            }
        }
        if (!any_overlap) {
            continue;
        }
        Fb full;
        compose_scene(full.s, st);
        Fb part(0);
        compose_scene(part.s, st);
        // Recompose a band covering the whole character row.
        compose_region(part.s, Rect{0, 140, kLogicalWidth, 40}, st);
        CHECK_EQ(count_differences(part, full), 0);
    }
}

// --- Equivalence over a run ---------------------------------------------

LUMEN_TEST(staged, a_character_that_has_moved_leaves_no_residue) {
    // The specific failure a missing old-position rectangle produces: the
    // character is drawn in its new place and left behind in its old one.
    //
    // Needs a step long enough for the sprite to move clear of where it was, so
    // the residue would be unmistakable rather than a one-pixel edge.
    Fb fb;
    Stage stage(240);
    StillSceneState st = v07(0);
    compose_scene(fb.s, st);

    // 4 seconds: the slowest character moves 20 logical pixels, more than its
    // own width.
    const StillSceneState next = v07(4000);
    for (int i = 0; i < 3; ++i) {
        const Rect before = mover_rect_in(st, i);
        const Rect after = mover_rect_in(next, i);
        CHECK(!intersects(before, after));
    }

    staged_update(fb, stage, st, next, 6);

    Fb reference;
    compose_scene(reference.s, next);
    CHECK_EQ(count_differences(fb, reference), 0);
}

LUMEN_TEST(staged, a_long_run_with_real_movement_matches_a_full_compose) {
    // Coarse steps, so the characters actually travel: 300 ms per update moves
    // them 1 to 3 logical pixels each, and across 400 updates they cross their
    // whole paths, enter and leave the pond, and reverse direction.
    Fb fb;
    Stage stage(240);
    StillSceneState st = v07(0);
    compose_scene(fb.s, st);

    for (int step = 1; step <= 400; ++step) {
        const StillSceneState next = v07(static_cast<std::uint32_t>(step) * 300u);
        staged_update(fb, stage, st, next, 6);
        st = next;
        if ((step % 50) == 0) {
            Fb reference;
            compose_scene(reference.s, st);
            CHECK_EQ(count_differences(fb, reference), 0);
        }
    }
    Fb reference;
    compose_scene(reference.s, st);
    CHECK_EQ(count_differences(fb, reference), 0);
}

LUMEN_TEST(staged, a_run_of_updates_matches_a_full_compose) {
    // The property that rules out residue, trails and seams: after many
    // localized updates the framebuffer is byte-identical to a full compose of
    // the state it has reached.
    for (int band_rows : {1, 2, 6, 12, 240}) {
        Fb fb;
        Stage stage(kPhysicalHeight);  // large enough for any band height tested
        StillSceneState st = v07(0);
        compose_scene(fb.s, st);

        for (int step = 1; step <= 200; ++step) {
            // 193 ms per step: coarse enough that the characters move, and not a
            // multiple of the 320 ms water period or the 300 ms smoke period, so
            // the three animations drift against each other.
            const StillSceneState next = v07(static_cast<std::uint32_t>(step) * 193u);
            staged_update(fb, stage, st, next, band_rows);
            st = next;
        }

        Fb reference;
        compose_scene(reference.s, st);
        CHECK_EQ(count_differences(fb, reference), 0);
    }
}

LUMEN_TEST(staged, a_run_with_crossing_paths_matches_a_full_compose) {
    Fb fb;
    Stage stage(240);
    StillSceneState st = state(0, 3, true, true, true);
    compose_scene(fb.s, st);
    for (int step = 1; step <= 300; ++step) {
        StillSceneState next =
            state(static_cast<std::uint32_t>(step) * 211u, 3, true, true, true);
        staged_update(fb, stage, st, next, 6);
        st = next;
    }
    Fb reference;
    compose_scene(reference.s, st);
    CHECK_EQ(count_differences(fb, reference), 0);
}

LUMEN_TEST(staged, characters_entering_and_leaving_the_pond_leave_no_residue) {
    // Walk long enough for the characters to cross the pond repeatedly while the
    // water phase cycles underneath them. This is the interaction that produced
    // the defect.
    Fb fb;
    Stage stage(240);
    StillSceneState st = v07(0);
    compose_scene(fb.s, st);
    for (std::uint32_t t = 200; t <= 40000; t += 200) {
        const StillSceneState next = v07(t);
        staged_update(fb, stage, st, next, 6);
        st = next;
        if ((t % 1000u) == 0u) {
            Fb reference;
            compose_scene(reference.s, st);
            CHECK_EQ(count_differences(fb, reference), 0);
        }
    }
    Fb reference;
    compose_scene(reference.s, st);
    CHECK_EQ(count_differences(fb, reference), 0);
}

LUMEN_TEST(staged, every_dirty_region_is_written_so_nothing_stale_survives) {
    // The complement of equivalence: if collect_dirty missed a rectangle, the
    // framebuffer would keep a stale character. Equivalence would catch it; this
    // checks the mechanism directly, so a failure says which part broke.
    //
    // The tick gap matters. The characters walk at 5 to 10 logical pixels per
    // second, so over 40 ms none of them moves a whole pixel and the old and new
    // rectangles are IDENTICAL - which would make this test pass without
    // checking anything about the old position. A mutation that deleted the old
    // position from collect_dirty survived exactly that mistake. The gap below
    // is large enough that every character has genuinely moved, and that is
    // asserted rather than assumed.
    const StillSceneState prev = v07(1000);
    const StillSceneState now = v07(1800);
    for (int i = 0; i < 3; ++i) {
        CHECK(mover_rect_in(prev, i) != mover_rect_in(now, i));
    }
    DirtyList d;
    collect_dirty(prev, now, d);
    bool covers_old[3] = {false, false, false};
    bool covers_new[3] = {false, false, false};
    for (int i = 0; i < 3; ++i) {
        for (int r = 0; r < d.count(); ++r) {
            const Rect reg = d.at(r);
            const Rect o = mover_rect_in(prev, i);
            const Rect n = mover_rect_in(now, i);
            if (clip(o, reg) == o) {
                covers_old[i] = true;
            }
            if (clip(n, reg) == n) {
                covers_new[i] = true;
            }
        }
        CHECK(covers_old[i]);
        CHECK(covers_new[i]);
    }
}

LUMEN_TEST(staged, the_pond_is_only_dirty_when_its_phase_changes) {
    // Recomposing 20,480 physical pixels on a frame where nothing changed was a
    // measurable share of the update time, and it is what pushed the write past
    // the blanking interval.
    const StillSceneState a = v07(kBeforePhaseChange - 10);
    const StillSceneState b = v07(kBeforePhaseChange);
    CHECK_EQ(a.water_phase(), b.water_phase());
    DirtyList quiet;
    collect_dirty(a, b, quiet);
    for (int i = 0; i < quiet.count(); ++i) {
        CHECK(clip(quiet.at(i), pond_logical_rect()) != pond_logical_rect());
    }

    const StillSceneState c = v07(kAtPhaseChange);
    CHECK(b.water_phase() != c.water_phase());
    DirtyList changed;
    collect_dirty(b, c, changed);
    bool pond_covered = false;
    for (int i = 0; i < changed.count(); ++i) {
        if (clip(pond_logical_rect(), changed.at(i)) == pond_logical_rect()) {
            pond_covered = true;
        }
    }
    CHECK(pond_covered);
}

// --- Atomicity ----------------------------------------------------------

LUMEN_TEST(atomicity, no_intermediate_state_shows_anything_but_old_or_new_pixels) {
    // THE PROPERTY THE OLD PATH VIOLATED.
    //
    // After every single band copy, every pixel must equal either what the
    // previous frame showed or what the next frame will show. A pixel that is
    // neither is a transient the panel can display - and a character erased but
    // not yet redrawn is exactly that.
    Stage stage(240);
    StillSceneState st = v07(0);
    Fb fb;
    compose_scene(fb.s, st);

    // Step across a water-phase change, which is when the defect appeared.
    for (std::uint32_t t : {kBeforePhaseChange, kAtPhaseChange, kAtPhaseChange + 40u,
                            kAtPhaseChange + 320u, 13000u, 13400u, 20000u}) {
        const StillSceneState next = v07(t);
        Fb before(0);
        for (std::size_t i = 0; i < fb.storage.size(); ++i) {
            before.storage[i] = fb.storage[i];
        }
        Fb after(0);
        compose_scene(after.s, next);

        int violations = 0;
        staged_update(fb, stage, st, next, 6, [&] {
            violations += count_pixels_in_neither(fb, before, after);
        });
        CHECK_EQ(violations, 0);
        st = next;
    }
}

LUMEN_TEST(atomicity, the_legacy_path_violates_it_which_is_the_defect) {
    // Demonstrates the defect rather than only describing it, and fails if the
    // staged path is ever "simplified" back into this shape.
    //
    // The legacy path is run as a whole here because its intermediate states are
    // internal to it; the check is that the state it passes through - background
    // where a character should be - is observable in the finished frame when the
    // character is not redrawn. To see that, the character redraw step is
    // omitted, which is precisely what the scanout catches it mid-update.
    const StillSceneState prev = v07(kBeforePhaseChange);
    const StillSceneState now = v07(kAtPhaseChange);

    Fb reference;
    compose_scene(reference.s, now);

    // First: the legacy path's FINISHED frame is correct. That is why a test of
    // the finished frame could not see this defect, and why the atomicity check
    // below is the one that matters.
    Fb finished;
    compose_scene(finished.s, prev);
    legacy_update(finished, prev, now);
    CHECK_EQ(count_differences(finished, reference), 0);

    Fb fb;
    compose_scene(fb.s, prev);
    // The first three steps of the legacy update, stopping before the character
    // redraw - the exact state the panel was being shown.
    const int phase = now.water_phase();
    for (int i = 0; i < prev.mover_count; ++i) {
        compose_background_region(fb.s, mover_rect_in(prev, i), phase);
    }
    compose_background_region(fb.s, pond_logical_rect(), phase);

    // Characters that cross the pond have been erased and not replaced, so the
    // frame differs from both the old and the new one.
    Fb old_frame;
    compose_scene(old_frame.s, prev);
    const int in_neither = count_pixels_in_neither(fb, old_frame, reference);
    CHECK(in_neither > 0);

    // And the staged path, over the same transition, shows none.
    Stage stage(240);
    Fb staged;
    compose_scene(staged.s, prev);
    int violations = 0;
    staged_update(staged, stage, prev, now, 6, [&] {
        violations += count_pixels_in_neither(staged, old_frame, reference);
    });
    CHECK_EQ(violations, 0);
    CHECK_EQ(count_differences(staged, reference), 0);
}

// --- The M1-A ten-character benchmark workload --------------------------
//
// The benchmark exists to measure, but it has to be CORRECT to be worth
// measuring: if ten characters left residue or exposed intermediate states, the
// numbers would describe a renderer nobody would ship. These are the same two
// properties the three-character workload is held to, at the workload M1-C will
// actually be judged against.

namespace {

StillSceneState bench10(std::uint32_t ticks) {
    return state(ticks, kStillMoverCount, false, true, true);
}

}  // namespace

LUMEN_TEST(bench10, the_workload_really_has_ten_characters_and_they_overlap) {
    // Guards the table itself. If someone trims it back to three, the benchmark
    // silently stops being a ten-character benchmark.
    CHECK_EQ(kStillMoverCount, 10);

    // Two pairs are meant to share a row so sprites genuinely overlap. Assert
    // that the table still provides at least one such pair, and that the
    // characters really do overlap at some point on their shared row.
    int shared_rows = 0;
    for (int i = 0; i < kStillMoverCount; ++i) {
        for (int j = i + 1; j < kStillMoverCount; ++j) {
            if (kStillMovers[i].logical_y == kStillMovers[j].logical_y) {
                ++shared_rows;
            }
        }
    }
    CHECK(shared_rows >= 2);

    bool observed_overlap = false;
    for (std::uint32_t t = 0; t < 60000 && !observed_overlap; t += 100) {
        const StillSceneState st = bench10(t);
        for (int i = 0; i < kStillMoverCount && !observed_overlap; ++i) {
            for (int j = i + 1; j < kStillMoverCount; ++j) {
                if (intersects(mover_rect_in(st, i), mover_rect_in(st, j))) {
                    observed_overlap = true;
                    break;
                }
            }
        }
    }
    CHECK(observed_overlap);
}

LUMEN_TEST(bench10, speeds_vary_so_dirty_region_sizes_vary) {
    // A benchmark in which every character moves at the same speed produces
    // identically sized dirty rectangles every frame, which is not what the
    // production scene will do.
    int slowest = kStillMovers[0].speed_8_8;
    int fastest = slowest;
    for (int i = 1; i < kStillMoverCount; ++i) {
        const int sp = kStillMovers[i].speed_8_8;
        if (sp < slowest) {
            slowest = sp;
        }
        if (sp > fastest) {
            fastest = sp;
        }
    }
    CHECK(fastest >= slowest * 4);

    // And the merged dirty area actually differs across frames.
    int distinct_areas = 0;
    int last_area = -1;
    for (std::uint32_t t = 0; t < 4000; t += 211) {
        DirtyList d;
        collect_dirty(bench10(t), bench10(t + 211), d);
        if (d.total_area() != last_area) {
            ++distinct_areas;
            last_area = d.total_area();
        }
    }
    CHECK(distinct_areas > 4);
}

LUMEN_TEST(bench10, ten_characters_never_overflow_the_dirty_list) {
    // Twenty-two rectangles before merging against a capacity of 24. Overflow
    // is handled by widening a region, which is correct but does more work -
    // and a benchmark that silently did more work than a well-sized list would
    // is measuring the wrong thing.
    for (std::uint32_t t = 0; t < 30000; t += 97) {
        DirtyList d;
        collect_dirty(bench10(t), bench10(t + 97), d);
        CHECK(!d.overflowed());
        CHECK(d.disjoint());
    }
}

LUMEN_TEST(bench10, a_long_run_leaves_no_residue) {
    Fb fb;
    Stage stage(240);
    StillSceneState st = bench10(0);
    compose_scene(fb.s, st);

    for (int step = 1; step <= 300; ++step) {
        const StillSceneState next = bench10(static_cast<std::uint32_t>(step) * 211u);
        staged_update(fb, stage, st, next, 6);
        st = next;
        if ((step % 60) == 0) {
            Fb reference;
            compose_scene(reference.s, st);
            CHECK_EQ(count_differences(fb, reference), 0);
        }
    }
    Fb reference;
    compose_scene(reference.s, st);
    CHECK_EQ(count_differences(fb, reference), 0);
}

LUMEN_TEST(atomicity, ten_characters_stay_atomic) {
    Stage stage(240);
    StillSceneState st = bench10(0);
    Fb fb;
    compose_scene(fb.s, st);

    for (std::uint32_t t = 320; t <= 4000; t += 320) {
        const StillSceneState next = bench10(t);
        Fb before;
        for (std::size_t i = 0; i < fb.storage.size(); ++i) {
            before.storage[i] = fb.storage[i];
        }
        Fb after;
        compose_scene(after.s, next);
        int violations = 0;
        staged_update(fb, stage, st, next, 6, [&] {
            violations += count_pixels_in_neither(fb, before, after);
        });
        CHECK_EQ(violations, 0);
        st = next;
    }
}

LUMEN_TEST(bench10, the_diagnostic_three_are_unchanged_by_the_benchmark_table) {
    // The M0 diagnostic scene and V07 use the first three entries. Extending
    // the table for the benchmark must not have moved them, or every M0 visual
    // result would refer to a scene that no longer exists.
    CHECK_EQ(kDiagnosticMoverCount, 3);
    CHECK_EQ(kStillMovers[0].logical_y, 112);
    CHECK_EQ(kStillMovers[0].min_x, 16);
    CHECK_EQ(kStillMovers[0].max_x, 200);
    CHECK_EQ(kStillMovers[0].speed_8_8, 96);
    CHECK_EQ(kStillMovers[1].logical_y, 136);
    CHECK_EQ(kStillMovers[1].speed_8_8, 64);
    CHECK_EQ(kStillMovers[2].logical_y, 160);
    CHECK_EQ(kStillMovers[2].speed_8_8, 128);
}

// --- Work done ----------------------------------------------------------

LUMEN_TEST(staged, an_update_writes_far_less_than_a_whole_frame) {
    // Not a correctness property, but the reason for the whole approach: if a
    // localized update were not much smaller than a frame there would be no
    // point to it. Also guards against a dirty-region regression that quietly
    // starts recomposing the viewport.
    const StillSceneState prev = v07(1000);
    const StillSceneState now = v07(1040);
    DirtyList d;
    collect_dirty(prev, now, d);
    const int logical_area = d.total_area();
    const int physical_area = logical_area * kScale * kScale;
    CHECK(physical_area > 0);
    // A whole frame is 230,400 physical pixels.
    CHECK(physical_area < 230400 / 4);
    CHECK(!d.overflowed());
}

LUMEN_TEST(staged, a_water_phase_change_costs_the_pond_and_no_more) {
    const StillSceneState prev = v07(kBeforePhaseChange);
    const StillSceneState now = v07(kAtPhaseChange);
    DirtyList d;
    collect_dirty(prev, now, d);
    const Rect pond = pond_logical_rect();
    // The pond plus three character rectangles and the smoke column, merged.
    // Still well under half the frame.
    CHECK(d.total_area() * kScale * kScale < 230400 / 2);
    CHECK(d.total_area() >= pond.area());
}
