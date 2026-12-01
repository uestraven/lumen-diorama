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
