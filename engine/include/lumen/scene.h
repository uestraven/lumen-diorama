// SPDX-License-Identifier: MIT
// Project LUMEN - the D06 representative rendering workload.
//
// This is the synthetic scene whose frame rate decides whether the board can
// host Willowbrook. It is sized to match the real thing exactly:
//
//   * a 15 x 15 tilemap of 16 x 16 logical tiles, which tiles the full
//     240 x 240 logical viewport,
//   * ten moving 16 x 24 logical sprites with four-frame animation and
//     transparent pixels,
//   * static environmental decorations drawn over the terrain,
//   * an animated water region driven by palette rotation,
//   * a palette-wide lighting transition standing in for the day/night cycle,
//   * a bounded weather-particle budget.
//
// The state update is integer-only and deterministic, so the host tests can run
// thousands of simulated frames and assert that nothing leaves the viewport.
#ifndef LUMEN_SCENE_H
#define LUMEN_SCENE_H

#include <cstdint>

#include "lumen/color.h"
#include "lumen/diag_assets.h"
#include "lumen/geometry.h"
#include "lumen/raster.h"

namespace lumen {

constexpr int kSceneTileCols = 15;
constexpr int kSceneTileRows = 15;
constexpr int kVillagerCount = 10;
constexpr int kMaxParticles = 48;

static_assert(kSceneTileCols * assets::kTileSize == kLogicalWidth,
              "tilemap must tile the logical viewport horizontally");
static_assert(kSceneTileRows * assets::kTileSize == kLogicalHeight,
              "tilemap must tile the logical viewport vertically");

// Positions are 8.8 fixed point in logical pixels, which gives sub-pixel
// motion without floating point.
constexpr int kFixedShift = 8;
constexpr int kFixedOne = 1 << kFixedShift;

struct Villager {
    std::int32_t x = 0;   // 8.8 logical
    std::int32_t y = 0;   // 8.8 logical
    std::int32_t vx = 0;  // 8.8 logical pixels per tick
    std::int32_t vy = 0;
    int variant = 0;
    std::uint32_t anim_ticks = 0;
};

struct Particle {
    std::int32_t x = 0;  // 8.8 logical
    std::int32_t y = 0;
    std::int32_t vy = 0;
    bool active = false;
};

enum class Weather : std::uint8_t {
    kClear = 0,
    kRain = 1,
    kSnow = 2,
};

// Compute back-to-front draw order for `count` villagers, writing indices into
// `out` (which must hold `count` entries).
//
// Ordered by ascending y, so a villager lower on screen - nearer the viewer -
// is drawn later and occludes those behind. The sort is STABLE: villagers at
// the same depth keep their relative order, which stops two sprites at equal y
// from flickering past each other between frames.
//
// Exposed because the renderer's own output cannot test this reliably: two
// overlapping villagers often share a tunic colour, so a wrong draw order
// produces identical pixels and an end-to-end test proves nothing.
void depth_order(const Villager* villagers, int count, int* out);

class Scene {
  public:
    // Builds the tilemap and places the villagers. Deterministic for a given
    // seed, so a failing host test can be reproduced exactly.
    void init(std::uint32_t seed = 1);

    // Advance by one simulation tick of `dt_ms`.
    void update(std::uint32_t dt_ms);

    // Draw the whole scene. Returns the number of logical pixels of sprite and
    // particle coverage drawn, which the benchmark reports as a crude measure
    // of per-frame work.
    int render(Surface& s) const;

    // --- inspection, for tests and the `report` command ---
    const Tilemap& tilemap() const { return map_; }
    const Villager& villager(int i) const { return villagers_[i]; }
    int active_particles() const;
    Weather weather() const { return weather_; }
    // Lighting level, 0 = deep night .. 255 = full day.
    std::uint8_t light() const { return light_; }
    std::uint32_t ticks_ms() const { return ticks_ms_; }

    // The palette actually used for the current frame: the base palette with
    // the water indices rotated and every entry scaled by the lighting level.
    // Exposed so tests can check the lighting transition independently of
    // drawing.
    void current_palette(Rgb565* out, int out_count) const;

  private:
    void draw_terrain(Surface& s, const Palette& pal) const;
    int draw_decorations(Surface& s, const Palette& pal) const;
    int draw_villagers(Surface& s, const Palette& pal) const;
    int draw_particles(Surface& s, const Palette& pal) const;

    std::uint8_t tiles_[kSceneTileCols * kSceneTileRows] = {};
    Tilemap map_{};
    Villager villagers_[kVillagerCount] = {};
    Particle particles_[kMaxParticles] = {};
    Weather weather_ = Weather::kClear;
    std::uint8_t light_ = 255;
    std::uint32_t ticks_ms_ = 0;
    std::uint32_t rng_ = 1;
    int water_phase_ = 0;
    int spawn_accum_ms_ = 0;
};

}  // namespace lumen

#endif  // LUMEN_SCENE_H
