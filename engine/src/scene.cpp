// SPDX-License-Identifier: MIT
#include "lumen/scene.h"

namespace lumen {
namespace {

using namespace lumen::assets;

// xorshift32: small, fast, and reproducible across compilers.
inline std::uint32_t next_rand(std::uint32_t& s) {
    std::uint32_t x = s ? s : 0x9E3779B9u;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    s = x;
    return x;
}

// The pond occupies a fixed block of tiles, and the mill race runs from it to
// the map edge. Keeping it fixed (rather than random) means the water animation
// always covers a known, non-trivial area.
constexpr bool is_water_tile(int tx, int ty) {
    const bool pond = (tx >= 9 && tx <= 13 && ty >= 9 && ty <= 12);
    const bool race = (ty == 10 && tx >= 5 && tx < 9);
    return pond || race;
}

constexpr bool is_path_tile(int tx, int ty) {
    return ty == 7 || (tx == 7 && ty < 7);
}

// Two cottages: walls with a roof row above.
constexpr bool is_wall_tile(int tx, int ty) {
    return (ty == 4 && tx >= 1 && tx <= 3) || (ty == 4 && tx >= 10 && tx <= 12);
}
constexpr bool is_roof_tile(int tx, int ty) {
    return (ty == 3 && tx >= 1 && tx <= 3) || (ty == 3 && tx >= 10 && tx <= 12);
}

constexpr std::int32_t clamp32(std::int32_t v, std::int32_t lo, std::int32_t hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}

}  // namespace

void Scene::init(std::uint32_t seed) {
    rng_ = seed ? seed : 1;
    ticks_ms_ = 0;
    water_phase_ = 0;
    light_ = 255;
    weather_ = Weather::kClear;
    spawn_accum_ms_ = 0;

    for (int ty = 0; ty < kSceneTileRows; ++ty) {
        for (int tx = 0; tx < kSceneTileCols; ++tx) {
            std::uint8_t t = kTileGrass;
            if (is_water_tile(tx, ty)) {
                t = kTileWater;
            } else if (is_roof_tile(tx, ty)) {
                t = kTileRoof;
            } else if (is_wall_tile(tx, ty)) {
                t = kTileWall;
            } else if (is_path_tile(tx, ty)) {
                t = kTilePath;
            } else if ((next_rand(rng_) & 7u) == 0u) {
                t = kTileFlowers;
            } else if ((next_rand(rng_) & 15u) == 0u) {
                t = kTileStone;
            }
            tiles_[ty * kSceneTileCols + tx] = t;
        }
    }

    map_.tiles = tiles_;
    map_.cols = kSceneTileCols;
    map_.rows = kSceneTileRows;
    map_.tile_size = kTileSize;

    // Villagers walk inside the logical viewport, inset so a whole sprite is
    // always on screen; the clipping path is exercised by D05 instead.
    const std::int32_t max_x = (kLogicalWidth - kSpriteWidth) << kFixedShift;
    const std::int32_t max_y = (kLogicalHeight - kSpriteHeight) << kFixedShift;
    for (int i = 0; i < kVillagerCount; ++i) {
        Villager& v = villagers_[i];
        v.x = static_cast<std::int32_t>(next_rand(rng_) % static_cast<std::uint32_t>(max_x + 1));
        v.y = static_cast<std::int32_t>(next_rand(rng_) % static_cast<std::uint32_t>(max_y + 1));
        // Roughly 0.1 to 0.4 logical pixels per 50 ms tick in each axis.
        v.vx = 24 + static_cast<std::int32_t>(next_rand(rng_) % 80u);
        v.vy = 24 + static_cast<std::int32_t>(next_rand(rng_) % 80u);
        if (next_rand(rng_) & 1u) v.vx = -v.vx;
        if (next_rand(rng_) & 1u) v.vy = -v.vy;
        v.variant = i % kSpriteVariants;
        v.anim_ticks = next_rand(rng_) % 1000u;
    }

    for (int i = 0; i < kMaxParticles; ++i) {
        particles_[i] = Particle{};
    }
}

void Scene::update(std::uint32_t dt_ms) {
    ticks_ms_ += dt_ms;

    // Water: rotate the three water palette slots about three times a second.
    water_phase_ = static_cast<int>((ticks_ms_ / 320u) % 3u);

    // Lighting: a full day/night ramp every 40 seconds, so a 15-second D06 run
    // always crosses a visible part of the transition. Floor at 40 so night is
    // dim rather than black.
    {
        const std::uint32_t phase = ticks_ms_ % 40000u;
        const std::uint32_t half = phase < 20000u ? phase : 40000u - phase;  // 0..20000
        const std::uint32_t level = 40u + (half * 215u) / 20000u;            // 40..255
        light_ = static_cast<std::uint8_t>(level > 255u ? 255u : level);
    }

    // Weather cycles clear -> rain -> clear -> snow every 12 seconds.
    switch ((ticks_ms_ / 12000u) % 4u) {
        case 1: weather_ = Weather::kRain; break;
        case 3: weather_ = Weather::kSnow; break;
        default: weather_ = Weather::kClear; break;
    }

    const std::int32_t max_x = (kLogicalWidth - kSpriteWidth) << kFixedShift;
    const std::int32_t max_y = (kLogicalHeight - kSpriteHeight) << kFixedShift;

    // Scale motion by dt so the scene runs at the same speed whatever frame
    // rate the board achieves. The reference tick is 50 ms (20 FPS).
    const std::int32_t scale = static_cast<std::int32_t>(dt_ms);
    for (int i = 0; i < kVillagerCount; ++i) {
        Villager& v = villagers_[i];
        v.anim_ticks += dt_ms;
        v.x += v.vx * scale / 50;
        v.y += v.vy * scale / 50;
        if (v.x < 0) {
            v.x = 0;
            v.vx = -v.vx;
        } else if (v.x > max_x) {
            v.x = max_x;
            v.vx = -v.vx;
        }
        if (v.y < 0) {
            v.y = 0;
            v.vy = -v.vy;
        } else if (v.y > max_y) {
            v.y = max_y;
            v.vy = -v.vy;
        }
    }

    // Particles: spawn at a bounded rate while precipitating, retire at the
    // bottom edge. The cap is a hard array bound, so a stuck spawn timer can
    // never grow the workload without limit.
    const bool precipitating = weather_ != Weather::kClear;
    if (precipitating) {
        spawn_accum_ms_ += static_cast<int>(dt_ms);
        const int spawn_interval_ms = 25;
        while (spawn_accum_ms_ >= spawn_interval_ms) {
            spawn_accum_ms_ -= spawn_interval_ms;
            for (int i = 0; i < kMaxParticles; ++i) {
                if (!particles_[i].active) {
                    Particle& p = particles_[i];
                    p.active = true;
                    p.x = static_cast<std::int32_t>(next_rand(rng_) %
                                                    (kLogicalWidth << kFixedShift));
                    p.y = 0;
                    p.vy = (weather_ == Weather::kRain)
                               ? (600 + static_cast<std::int32_t>(next_rand(rng_) % 200u))
                               : (140 + static_cast<std::int32_t>(next_rand(rng_) % 100u));
                    break;
                }
            }
        }
    } else {
        spawn_accum_ms_ = 0;
    }

    for (int i = 0; i < kMaxParticles; ++i) {
        Particle& p = particles_[i];
        if (!p.active) {
            continue;
        }
        p.y += p.vy * scale / 50;
        if (p.y >= (kLogicalHeight << kFixedShift)) {
            p.active = false;
        }
    }
}

int Scene::active_particles() const {
    int n = 0;
    for (int i = 0; i < kMaxParticles; ++i) {
        if (particles_[i].active) {
            ++n;
        }
    }
    return n;
}

void Scene::current_palette(Rgb565* out, int out_count) const {
    if (out == nullptr || out_count <= 0) {
        return;
    }
    const int n = out_count < kPaletteSize ? out_count : kPaletteSize;
    for (int i = 0; i < n; ++i) {
        out[i] = kPalette[uz(i)];
    }
    // Rotate the three water slots to animate the surface without touching any
    // pixel data. This is the mechanism the real renderer will use for ponds,
    // the mill race and torch flicker.
    if (n > kWaterLight) {
        Rgb565 w[3] = {kPalette[kWaterDeep], kPalette[kWaterMid], kPalette[kWaterLight]};
        for (int i = 0; i < 3; ++i) {
            out[kWaterDeep + i] = w[(i + water_phase_) % 3];
        }
    }
    // Apply the lighting level to every entry except the transparency key,
    // which must stay exactly comparable.
    for (int i = 0; i < n; ++i) {
        if (i == kTransparent) {
            continue;
        }
        out[i] = scale_brightness(out[i], light_, 255);
    }
}

void Scene::draw_terrain(Surface& s, const Palette& pal) const {
    for (int ty = 0; ty < kSceneTileRows; ++ty) {
        for (int tx = 0; tx < kSceneTileCols; ++tx) {
            const auto type = static_cast<TileType>(map_.tile_at(tx, ty));
            // The tree tile has transparent pixels, so terrain under it must be
            // drawn first; trees are handled in draw_decorations().
            const TileType ground = (type == kTileTree) ? kTileGrass : type;
            const IndexedBitmap bmp = tile_bitmap(ground);
            draw_indexed(s, bmp, 0, tx * kTileSize, ty * kTileSize, pal);
        }
    }
}

int Scene::draw_decorations(Surface& s, const Palette& pal) const {
    // Static decorations: a row of trees along the top edge and a stone wall
    // fragment. Fixed positions, so they are redrawn identically every frame
    // and contribute a constant cost.
    int covered = 0;
    const IndexedBitmap tree = tile_bitmap(kTileTree);
    for (int i = 0; i < 5; ++i) {
        const int tx = 1 + i * 3;
        const Rect r = draw_indexed(s, tree, 0, tx * kTileSize, 0, pal);
        covered += r.area() / (kScale * kScale);
    }
    const IndexedBitmap stone = tile_bitmap(kTileStone);
    for (int i = 0; i < 4; ++i) {
        const Rect r = draw_indexed(s, stone, 0, (2 + i) * kTileSize, 13 * kTileSize, pal);
        covered += r.area() / (kScale * kScale);
    }
    return covered;
}

void depth_order(const Villager* villagers, int count, int* out) {
    if (villagers == nullptr || out == nullptr || count <= 0) {
        return;
    }
    for (int i = 0; i < count; ++i) {
        out[i] = i;
    }
    // Insertion sort: at ten elements, nearly sorted between frames, this is
    // typically a handful of swaps. Using `>` rather than `>=` in the shift
    // condition is what makes it stable.
    for (int i = 1; i < count; ++i) {
        const int key = out[i];
        const std::int32_t key_depth = villagers[key].y;
        int j = i - 1;
        while (j >= 0 && villagers[out[j]].y > key_depth) {
            out[j + 1] = out[j];
            --j;
        }
        out[j + 1] = key;
    }
}

int Scene::draw_villagers(Surface& s, const Palette& pal) const {
    int covered = 0;

    // Depth ordering: draw back-to-front by foot position, so a villager
    // standing lower on screen occludes one standing behind them.
    //
    // This is not decoration. The eventual renderer must sort sprites against
    // each other and against buildings, and that sort is per-frame work the
    // benchmark has to include or D06 would understate the real cost.
    int order[kVillagerCount];
    depth_order(villagers_, kVillagerCount, order);

    for (int k = 0; k < kVillagerCount; ++k) {
        const Villager& v = villagers_[order[k]];
        const IndexedBitmap bmp = sprite_bitmap(v.variant);
        const int frame =
            animation_frame(static_cast<int>(v.anim_ticks), 120, bmp.frame_count);
        const int lx = v.x >> kFixedShift;
        const int ly = v.y >> kFixedShift;
        const Rect r = draw_indexed(s, bmp, frame, lx, ly, pal);
        covered += r.area() / (kScale * kScale);
    }
    return covered;
}

int Scene::draw_particles(Surface& s, const Palette& pal) const {
    if (weather_ == Weather::kClear) {
        return 0;
    }
    const Rgb565 c = (weather_ == Weather::kRain) ? pal.at(kRain) : pal.at(kSnow);
    const int len = (weather_ == Weather::kRain) ? 3 : 1;
    int covered = 0;
    for (int i = 0; i < kMaxParticles; ++i) {
        const Particle& p = particles_[i];
        if (!p.active) {
            continue;
        }
        const int lx = p.x >> kFixedShift;
        const int ly = p.y >> kFixedShift;
        for (int k = 0; k < len; ++k) {
            const int y = ly - k;
            if (y >= 0 && y < kLogicalHeight && lx >= 0 && lx < kLogicalWidth) {
                put_logical_pixel(s, lx, y, c);
                ++covered;
            }
        }
    }
    return covered;
}

int Scene::render(Surface& s) const {
    if (!s.valid()) {
        return 0;
    }
    Rgb565 pal_entries[assets::kPaletteSize];
    current_palette(pal_entries, assets::kPaletteSize);
    Palette pal;
    pal.entries = pal_entries;
    pal.count = assets::kPaletteSize;

    draw_terrain(s, pal);
    int covered = draw_decorations(s, pal);
    covered += draw_villagers(s, pal);
    covered += draw_particles(s, pal);
    return covered;
}

}  // namespace lumen
