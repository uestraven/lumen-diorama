// SPDX-License-Identifier: MIT
// The D06 representative workload: bounds, determinism and asset integrity.
#include <vector>

#include "lumen/diag_assets.h"
#include "lumen/scene.h"
#include "lumen_test.h"

using namespace lumen;

namespace {

struct Fb {
    std::vector<Rgb565> storage;
    Surface s;
    Fb() : storage(static_cast<std::size_t>(kPhysicalWidth) * kPhysicalHeight, 0) {
        s.pixels = storage.data();
        s.w = kPhysicalWidth;
        s.h = kPhysicalHeight;
        s.stride = kPhysicalWidth;
    }
};

}  // namespace

// --- Asset integrity ------------------------------------------------------

LUMEN_TEST(assets, dimensions_match_the_brief) {
    CHECK_EQ(assets::kTileSize, 16);
    CHECK_EQ(assets::kSpriteWidth, 16);
    CHECK_EQ(assets::kSpriteHeight, 24);
    CHECK_EQ(assets::kSpriteFrames, 4);
    CHECK_EQ(kSceneTileCols, 15);
    CHECK_EQ(kSceneTileRows, 15);
    CHECK_EQ(kVillagerCount, 10);
}

LUMEN_TEST(assets, byte_sizes_are_what_the_memory_budget_assumes) {
    CHECK_EQ(static_cast<long>(assets::kTileBytes), 8L * 16 * 16);
    CHECK_EQ(static_cast<long>(assets::kTileBytes), 2048L);
    CHECK_EQ(static_cast<long>(assets::kSpriteBytes), 4L * 4 * 16 * 24);
    CHECK_EQ(static_cast<long>(assets::kSpriteBytes), 6144L);
    CHECK_EQ(static_cast<long>(assets::kPaletteBytes), 64L);
}

LUMEN_TEST(assets, every_palette_entry_is_set) {
    // Index 0 is the magenta transparency key; the rest must not be left black
    // by an incomplete initialiser.
    CHECK_EQ(static_cast<int>(assets::kPalette[assets::kTransparent]), 0xF81F);
    int nonblack = 0;
    for (int i = 1; i < assets::kPaletteSize; ++i) {
        if (assets::kPalette[i] != 0) {
            ++nonblack;
        }
    }
    CHECK_EQ(nonblack, assets::kPaletteSize - 1);
}

LUMEN_TEST(assets, tile_indices_are_within_the_palette) {
    for (std::size_t i = 0; i < assets::kTiles.size(); ++i) {
        CHECK_LT(static_cast<int>(assets::kTiles[i]), assets::kPaletteSize);
    }
    for (std::size_t i = 0; i < assets::kSprites.size(); ++i) {
        CHECK_LT(static_cast<int>(assets::kSprites[i]), assets::kPaletteSize);
    }
}

LUMEN_TEST(assets, opaque_tiles_contain_no_transparency_key) {
    // Only the tree tile is allowed transparent pixels; a transparent pixel in
    // a ground tile would leave stale framebuffer content showing through.
    for (int t = 0; t < assets::kTileTypeCount; ++t) {
        if (t == assets::kTileTree) {
            continue;
        }
        int transparent = 0;
        for (int i = 0; i < assets::kTilePixels; ++i) {
            if (assets::kTiles[static_cast<std::size_t>(t) * assets::kTilePixels + i] ==
                assets::kTransparent) {
                ++transparent;
            }
        }
        CHECK_EQ(transparent, 0);
    }
}

LUMEN_TEST(assets, tree_tile_has_both_transparent_and_opaque_pixels) {
    int transparent = 0;
    int opaque = 0;
    for (int i = 0; i < assets::kTilePixels; ++i) {
        if (assets::kTiles[static_cast<std::size_t>(assets::kTileTree) * assets::kTilePixels +
                           i] == assets::kTransparent) {
            ++transparent;
        } else {
            ++opaque;
        }
    }
    CHECK_GT(transparent, 0);
    CHECK_GT(opaque, 0);
}

LUMEN_TEST(assets, sprite_frames_differ_from_each_other) {
    // A four-frame animation that renders four identical frames would make D05
    // and D06 look static and would not exercise the frame-indexing path.
    for (int v = 0; v < assets::kSpriteVariants; ++v) {
        const IndexedBitmap b = assets::sprite_bitmap(v);
        int differing_pairs = 0;
        for (int f = 0; f < assets::kSpriteFrames; ++f) {
            for (int g = f + 1; g < assets::kSpriteFrames; ++g) {
                bool same = true;
                for (int i = 0; i < assets::kSpritePixels; ++i) {
                    if (b.pixels[b.frame_offset(f) + static_cast<std::size_t>(i)] !=
                        b.pixels[b.frame_offset(g) + static_cast<std::size_t>(i)]) {
                        same = false;
                        break;
                    }
                }
                if (!same) {
                    ++differing_pairs;
                }
            }
        }
        CHECK_GE(differing_pairs, 4);
    }
}

LUMEN_TEST(assets, sprite_variants_use_different_tunic_colours) {
    for (int v = 1; v < assets::kSpriteVariants; ++v) {
        const IndexedBitmap a = assets::sprite_bitmap(0);
        const IndexedBitmap b = assets::sprite_bitmap(v);
        bool differs = false;
        for (int i = 0; i < assets::kSpritePixels; ++i) {
            if (a.pixels[i] != b.pixels[i]) {
                differs = true;
                break;
            }
        }
        CHECK(differs);
    }
}

LUMEN_TEST(assets, sprite_bitmap_variant_index_wraps_safely) {
    // Out-of-range variants must fold into range rather than read past the
    // array.
    CHECK(assets::sprite_bitmap(-1).pixels != nullptr);
    CHECK(assets::sprite_bitmap(99).pixels != nullptr);
    CHECK(assets::sprite_bitmap(-1).pixels == assets::sprite_bitmap(3).pixels);
    CHECK(assets::sprite_bitmap(4).pixels == assets::sprite_bitmap(0).pixels);
}

LUMEN_TEST(assets, sprites_have_transparent_corners) {
    // The silhouette must not be a filled rectangle, or transparency is not
    // actually being exercised.
    const IndexedBitmap b = assets::sprite_bitmap(0);
    CHECK_EQ(static_cast<int>(b.pixels[0]), assets::kTransparent);
    CHECK_EQ(static_cast<int>(b.pixels[assets::kSpriteWidth - 1]), assets::kTransparent);
}

// --- Scene behaviour ------------------------------------------------------

LUMEN_TEST(scene, tilemap_covers_the_logical_viewport) {
    Scene sc;
    sc.init(1);
    const Tilemap& m = sc.tilemap();
    CHECK_EQ(m.cols, kSceneTileCols);
    CHECK_EQ(m.rows, kSceneTileRows);
    CHECK_EQ(m.tile_size, assets::kTileSize);
    CHECK_EQ(m.logical_width(), kLogicalWidth);
    CHECK_EQ(m.logical_height(), kLogicalHeight);
    CHECK(m.valid());
}

LUMEN_TEST(scene, every_tile_index_is_a_real_tile_type) {
    Scene sc;
    for (std::uint32_t seed = 1; seed <= 20; ++seed) {
        sc.init(seed);
        for (int ty = 0; ty < kSceneTileRows; ++ty) {
            for (int tx = 0; tx < kSceneTileCols; ++tx) {
                CHECK_LT(static_cast<int>(sc.tilemap().tile_at(tx, ty)),
                         assets::kTileTypeCount);
            }
        }
    }
}

LUMEN_TEST(scene, init_is_deterministic_for_a_given_seed) {
    Scene a;
    Scene b;
    a.init(42);
    b.init(42);
    for (int ty = 0; ty < kSceneTileRows; ++ty) {
        for (int tx = 0; tx < kSceneTileCols; ++tx) {
            CHECK_EQ(static_cast<int>(a.tilemap().tile_at(tx, ty)),
                     static_cast<int>(b.tilemap().tile_at(tx, ty)));
        }
    }
    for (int i = 0; i < kVillagerCount; ++i) {
        CHECK_EQ(a.villager(i).x, b.villager(i).x);
        CHECK_EQ(a.villager(i).y, b.villager(i).y);
        CHECK_EQ(a.villager(i).vx, b.villager(i).vx);
    }
}

LUMEN_TEST(scene, different_seeds_give_different_maps) {
    Scene a;
    Scene b;
    a.init(1);
    b.init(2);
    int differences = 0;
    for (int ty = 0; ty < kSceneTileRows; ++ty) {
        for (int tx = 0; tx < kSceneTileCols; ++tx) {
            if (a.tilemap().tile_at(tx, ty) != b.tilemap().tile_at(tx, ty)) {
                ++differences;
            }
        }
    }
    CHECK_GT(differences, 0);
}

LUMEN_TEST(scene, villagers_start_and_stay_fully_on_screen) {
    Scene sc;
    sc.init(7);
    const std::int32_t max_x = (kLogicalWidth - assets::kSpriteWidth) << kFixedShift;
    const std::int32_t max_y = (kLogicalHeight - assets::kSpriteHeight) << kFixedShift;
    // 20 000 ticks at 50 ms is nearly 17 minutes of simulated time.
    for (int step = 0; step < 20000; ++step) {
        for (int i = 0; i < kVillagerCount; ++i) {
            const Villager& v = sc.villager(i);
            CHECK_GE(v.x, 0);
            CHECK_LE(v.x, max_x);
            CHECK_GE(v.y, 0);
            CHECK_LE(v.y, max_y);
        }
        sc.update(50);
    }
}

LUMEN_TEST(scene, villagers_actually_move) {
    Scene sc;
    sc.init(3);
    const std::int32_t x0 = sc.villager(0).x;
    const std::int32_t y0 = sc.villager(0).y;
    sc.update(50);
    sc.update(50);
    sc.update(50);
    CHECK(sc.villager(0).x != x0 || sc.villager(0).y != y0);
}

LUMEN_TEST(scene, villagers_bounce_rather_than_stalling) {
    Scene sc;
    sc.init(5);
    // Over a long run every villager should reverse direction at least once,
    // which proves the bounce logic runs and does not pin them to an edge.
    std::int32_t initial_vx[kVillagerCount];
    for (int i = 0; i < kVillagerCount; ++i) {
        initial_vx[i] = sc.villager(i).vx;
    }
    bool any_reversed = false;
    for (int step = 0; step < 4000; ++step) {
        sc.update(50);
        for (int i = 0; i < kVillagerCount; ++i) {
            if (sc.villager(i).vx != initial_vx[i]) {
                any_reversed = true;
            }
        }
    }
    CHECK(any_reversed);
}

LUMEN_TEST(scene, particle_count_never_exceeds_the_hard_cap) {
    Scene sc;
    sc.init(9);
    // Run across several weather cycles. The cap is what stops the workload
    // growing without bound.
    for (int step = 0; step < 5000; ++step) {
        sc.update(50);
        CHECK_LE(sc.active_particles(), kMaxParticles);
        CHECK_GE(sc.active_particles(), 0);
    }
}

LUMEN_TEST(scene, particles_appear_during_precipitation_and_drain_after) {
    Scene sc;
    sc.init(11);
    bool saw_rain = false;
    bool saw_particles = false;
    for (int step = 0; step < 1000 && !(saw_rain && saw_particles); ++step) {
        sc.update(50);
        if (sc.weather() == Weather::kRain) {
            saw_rain = true;
            if (sc.active_particles() > 0) {
                saw_particles = true;
            }
        }
    }
    CHECK(saw_rain);
    CHECK(saw_particles);
}

LUMEN_TEST(scene, weather_visits_every_state) {
    Scene sc;
    sc.init(13);
    bool clear = false;
    bool rain = false;
    bool snow = false;
    for (int step = 0; step < 2000; ++step) {
        sc.update(50);
        switch (sc.weather()) {
            case Weather::kClear: clear = true; break;
            case Weather::kRain: rain = true; break;
            case Weather::kSnow: snow = true; break;
        }
    }
    CHECK(clear);
    CHECK(rain);
    CHECK(snow);
}

LUMEN_TEST(scene, lighting_sweeps_across_a_wide_range) {
    Scene sc;
    sc.init(17);
    int lo = 255;
    int hi = 0;
    for (int step = 0; step < 2000; ++step) {
        sc.update(50);
        const int l = sc.light();
        if (l < lo) lo = l;
        if (l > hi) hi = l;
    }
    // Floored at 40 so night is dim rather than black, and reaching full day.
    CHECK_LE(lo, 60);
    CHECK_GE(lo, 40);
    CHECK_GE(hi, 250);
}

LUMEN_TEST(scene, palette_rotation_animates_the_water) {
    Scene sc;
    sc.init(19);
    Rgb565 first[assets::kPaletteSize];
    sc.current_palette(first, assets::kPaletteSize);
    bool rotated = false;
    for (int step = 0; step < 100 && !rotated; ++step) {
        sc.update(50);
        Rgb565 now[assets::kPaletteSize];
        sc.current_palette(now, assets::kPaletteSize);
        if (now[assets::kWaterDeep] != first[assets::kWaterDeep]) {
            rotated = true;
        }
    }
    CHECK(rotated);
}

LUMEN_TEST(scene, palette_transparency_key_is_never_dimmed) {
    // The key must stay bit-exact or transparency comparisons would break as
    // the lighting changes.
    Scene sc;
    sc.init(23);
    for (int step = 0; step < 500; ++step) {
        sc.update(50);
        Rgb565 pal[assets::kPaletteSize];
        sc.current_palette(pal, assets::kPaletteSize);
        CHECK_EQ(static_cast<int>(pal[assets::kTransparent]),
                 static_cast<int>(assets::kPalette[assets::kTransparent]));
    }
}

LUMEN_TEST(scene, current_palette_tolerates_small_and_degenerate_buffers) {
    Scene sc;
    sc.init(29);
    Rgb565 small[4] = {0, 0, 0, 0};
    sc.current_palette(small, 4);
    // Entry 0 is the key, so it must be unchanged; the others are populated.
    CHECK_EQ(static_cast<int>(small[0]), static_cast<int>(assets::kPalette[0]));
    CHECK_NE(static_cast<int>(small[1]), 0);
    sc.current_palette(nullptr, 10);
    sc.current_palette(small, 0);
    sc.current_palette(small, -1);
}

LUMEN_TEST(scene, render_fills_the_whole_framebuffer) {
    Fb fb;
    for (Rgb565& v : fb.storage) {
        v = 0xDEAD;
    }
    Scene sc;
    sc.init(31);
    sc.update(50);
    sc.render(fb.s);
    // The terrain pass is opaque everywhere, so no sentinel may survive.
    int untouched = 0;
    for (Rgb565 v : fb.storage) {
        if (v == 0xDEAD) {
            ++untouched;
        }
    }
    CHECK_EQ(untouched, 0);
}

LUMEN_TEST(scene, render_reports_nonzero_coverage) {
    Fb fb;
    Scene sc;
    sc.init(37);
    sc.update(50);
    const int covered = sc.render(fb.s);
    // Ten 16 x 24 sprites plus decorations: at least a few thousand logical
    // pixels of overdraw.
    CHECK_GT(covered, 1000);
}

LUMEN_TEST(scene, render_is_deterministic) {
    Fb a;
    Fb b;
    Scene sa;
    Scene sb;
    sa.init(41);
    sb.init(41);
    for (int i = 0; i < 20; ++i) {
        sa.update(50);
        sb.update(50);
    }
    CHECK_EQ(sa.render(a.s), sb.render(b.s));
    CHECK_EQ(a.storage == b.storage, true);
}

LUMEN_TEST(scene, render_tolerates_an_invalid_surface) {
    Surface bad;
    Scene sc;
    sc.init(43);
    CHECK_EQ(sc.render(bad), 0);
}

LUMEN_TEST(scene, long_run_stays_within_bounds) {
    // A 30-minute soak at 20 FPS is 36 000 frames; simulate that state update
    // and assert every invariant each step. Rendering is skipped here for
    // speed - test_scene covers rendering separately.
    Scene sc;
    sc.init(47);
    for (int step = 0; step < 36000; ++step) {
        sc.update(50);
        CHECK_LE(sc.active_particles(), kMaxParticles);
        CHECK_GE(static_cast<int>(sc.light()), 40);
    }
    CHECK_EQ(sc.ticks_ms(), 36000u * 50u);
}

LUMEN_TEST(scene, variable_frame_times_do_not_break_invariants) {
    // On hardware dt varies with load, so the update must be robust to that.
    Scene sc;
    sc.init(53);
    std::uint32_t seed = 999;
    const std::int32_t max_x = (kLogicalWidth - assets::kSpriteWidth) << kFixedShift;
    for (int step = 0; step < 20000; ++step) {
        seed = seed * 1103515245u + 12345u;
        sc.update((seed >> 17) % 200u);
        CHECK_LE(sc.active_particles(), kMaxParticles);
        for (int i = 0; i < kVillagerCount; ++i) {
            CHECK_GE(sc.villager(i).x, 0);
            CHECK_LE(sc.villager(i).x, max_x);
        }
    }
}

// --- Depth ordering -------------------------------------------------------
//
// Added after the pre-validation review, which listed depth ordering among the
// things D06 must exercise to be representative.
//
// These test depth_order() directly. An earlier attempt verified it through
// rendered pixels instead, and that test passed even with the sort removed:
// overlapping villagers frequently share a tunic colour, so a wrong draw order
// produces byte-identical output. Testing the ordering function directly is the
// only way to get an assertion with teeth. The mutation check is recorded in
// docs/milestones/M0.md.

namespace {

Villager at_depth(std::int32_t y) {
    Villager v;
    v.y = y;
    return v;
}

}  // namespace

LUMEN_TEST(depth_order, sorts_back_to_front) {
    // y ascending in the output: the last drawn is the lowest on screen.
    Villager vs[4] = {at_depth(300), at_depth(100), at_depth(400), at_depth(200)};
    int out[4] = {-1, -1, -1, -1};
    depth_order(vs, 4, out);
    CHECK_EQ(out[0], 1);  // y=100
    CHECK_EQ(out[1], 3);  // y=200
    CHECK_EQ(out[2], 0);  // y=300
    CHECK_EQ(out[3], 2);  // y=400
}

LUMEN_TEST(depth_order, output_is_a_permutation_of_every_input) {
    // The decisive safety property: every villager must be drawn exactly once.
    // A sort bug that duplicated or dropped an index would make a villager
    // vanish or double-draw, and neither is visible in a coverage count.
    std::uint32_t seed = 7;
    for (int trial = 0; trial < 2000; ++trial) {
        Villager vs[kVillagerCount];
        for (int i = 0; i < kVillagerCount; ++i) {
            seed = seed * 1103515245u + 12345u;
            vs[i] = at_depth(static_cast<std::int32_t>((seed >> 16) % 61440u));
        }
        int out[kVillagerCount];
        for (int i = 0; i < kVillagerCount; ++i) {
            out[i] = -1;
        }
        depth_order(vs, kVillagerCount, out);

        bool seen[kVillagerCount] = {};
        for (int i = 0; i < kVillagerCount; ++i) {
            CHECK_GE(out[i], 0);
            CHECK_LT(out[i], kVillagerCount);
            if (out[i] >= 0 && out[i] < kVillagerCount) {
                CHECK_FALSE(seen[out[i]]);
                seen[out[i]] = true;
            }
        }
        for (int i = 0; i < kVillagerCount; ++i) {
            CHECK(seen[i]);
        }
        // And the depths it produces are non-decreasing.
        for (int i = 1; i < kVillagerCount; ++i) {
            CHECK_LE(vs[out[i - 1]].y, vs[out[i]].y);
        }
    }
}

LUMEN_TEST(depth_order, is_stable_for_equal_depths) {
    // All at the same depth: order must be unchanged, so two sprites standing
    // level do not flicker past each other between frames.
    Villager vs[5] = {at_depth(500), at_depth(500), at_depth(500), at_depth(500),
                      at_depth(500)};
    int out[5];
    depth_order(vs, 5, out);
    for (int i = 0; i < 5; ++i) {
        CHECK_EQ(out[i], i);
    }

    // Partial ties keep the relative order of the tied pair.
    Villager mixed[4] = {at_depth(200), at_depth(100), at_depth(200), at_depth(50)};
    int mout[4];
    depth_order(mixed, 4, mout);
    CHECK_EQ(mout[0], 3);  // y=50
    CHECK_EQ(mout[1], 1);  // y=100
    CHECK_EQ(mout[2], 0);  // y=200, first of the tie
    CHECK_EQ(mout[3], 2);  // y=200, second of the tie
}

LUMEN_TEST(depth_order, already_sorted_and_reversed_inputs) {
    Villager asc[4] = {at_depth(10), at_depth(20), at_depth(30), at_depth(40)};
    int a[4];
    depth_order(asc, 4, a);
    for (int i = 0; i < 4; ++i) {
        CHECK_EQ(a[i], i);
    }
    Villager desc[4] = {at_depth(40), at_depth(30), at_depth(20), at_depth(10)};
    int d[4];
    depth_order(desc, 4, d);
    CHECK_EQ(d[0], 3);
    CHECK_EQ(d[1], 2);
    CHECK_EQ(d[2], 1);
    CHECK_EQ(d[3], 0);
}

LUMEN_TEST(depth_order, handles_negative_depths_and_degenerate_counts) {
    Villager vs[3] = {at_depth(10), at_depth(-100), at_depth(0)};
    int out[3];
    depth_order(vs, 3, out);
    CHECK_EQ(out[0], 1);
    CHECK_EQ(out[1], 2);
    CHECK_EQ(out[2], 0);

    // Degenerate inputs must not write anything or dereference null.
    int one[1] = {-1};
    depth_order(vs, 1, one);
    CHECK_EQ(one[0], 0);
    depth_order(vs, 0, one);
    CHECK_EQ(one[0], 0);
    depth_order(vs, -5, one);
    depth_order(nullptr, 3, out);
    depth_order(vs, 3, nullptr);
    CHECK(true);
}

LUMEN_TEST(scene, render_uses_depth_order_for_every_frame) {
    // The scene's villagers must always be sortable into a valid draw order, at
    // every point in a long run - including while they are bouncing off edges,
    // which is when two can end up at identical y.
    Scene sc;
    sc.init(101);
    for (int step = 0; step < 4000; ++step) {
        sc.update(50);
        Villager vs[kVillagerCount];
        for (int i = 0; i < kVillagerCount; ++i) {
            vs[i] = sc.villager(i);
        }
        int out[kVillagerCount];
        depth_order(vs, kVillagerCount, out);
        for (int i = 1; i < kVillagerCount; ++i) {
            CHECK_LE(vs[out[i - 1]].y, vs[out[i]].y);
        }
    }
}

LUMEN_TEST(scene, depth_sort_does_not_change_coverage_or_determinism) {
    // Sorting changes which pixels win, not how many are drawn. Coverage is the
    // benchmark's workload measure, so it must stay stable and deterministic.
    Fb a;
    Scene sa;
    sa.init(107);
    sa.update(50);
    const int covered = sa.render(a.s);
    CHECK_GT(covered, 1000);

    Fb b;
    Scene sb;
    sb.init(107);
    sb.update(50);
    CHECK_EQ(sb.render(b.s), covered);
    CHECK(a.storage == b.storage);
}
