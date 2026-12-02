// SPDX-License-Identifier: MIT
#include "lumen/still_scene.h"

namespace lumen {
namespace {

using namespace lumen::assets;

// Terrain classification. A pure function of tile coordinates, with no state,
// so compose_background() and compose_background_region() cannot disagree.
TileType terrain_at(int tx, int ty) {
    // Pond.
    if (tx >= kPondTiles.x && tx < kPondTiles.right() && ty >= kPondTiles.y &&
        ty < kPondTiles.bottom()) {
        return kTileWater;
    }
    // Cottages: roof row and the wall row beneath it.
    for (int c = 0; c < kCottageCount; ++c) {
        const Cottage& k = kCottages[c];
        if (tx >= k.tx && tx < k.tx + k.tw) {
            if (ty == k.ty) {
                return kTileRoof;
            }
            if (ty == k.ty + 1) {
                return kTileWall;
            }
        }
    }
    // Paths: one horizontal road and one vertical lane joining it.
    if (ty == 7) {
        return kTilePath;
    }
    if (tx == 7 && ty < 7) {
        return kTilePath;
    }
    // A band of flowers for colour variety.
    if (ty == 9 && tx < 6) {
        return kTileFlowers;
    }
    // Stone around the pond's south edge.
    if (ty == kPondTiles.bottom() && tx >= kPondTiles.x && tx < kPondTiles.right()) {
        return kTileStone;
    }
    return kTileGrass;
}

// Water tile index, phase-shifted per tile so the pond shimmers rather than
// flashing as one block. Phase advances only the pond.
std::uint8_t water_pixel(int lx, int ly, int phase) {
    // Three water shades, selected by a diagonal ripple plus the phase.
    const int ripple = (lx / 2 + ly / 3 + phase) % 3;
    return static_cast<std::uint8_t>(assets::kWaterDeep + ripple);
}

// --- Static overlay details --------------------------------------------
// Drawn on top of the terrain. Each is a fixed shape at a fixed place, so a
// region redraw just re-runs the ones that intersect it; the surface clip does
// the rest.

void draw_cottage_details(Surface& s, const Palette& pal) {
    for (int c = 0; c < kCottageCount; ++c) {
        const Cottage& k = kCottages[c];
        const int lx = k.tx * kStillTile;
        const int wall_y = (k.ty + 1) * kStillTile;

        // Door: dark rectangle, high contrast against the tan wall.
        fill_logical_rect(s, Rect{lx + 2, wall_y + 6, 5, 10}, pal.at(assets::kBoot));
        // Windows: saturated warm squares with a single-pixel dark frame, which
        // gives crisp edges to judge pixel boundaries against.
        for (int w = 0; w < k.tw - 1; ++w) {
            const int wx = lx + 9 + w * kStillTile;
            fill_logical_rect(s, Rect{wx - 1, wall_y + 3, 6, 6}, pal.at(assets::kBlack));
            fill_logical_rect(s, Rect{wx, wall_y + 4, 4, 4}, pal.at(assets::kGlow));
        }
        // Chimney on the left of the roof.
        const int roof_y = k.ty * kStillTile;
        fill_logical_rect(s, Rect{lx + 1, roof_y - 5, 4, 6}, pal.at(assets::kStone));
        fill_logical_rect(s, Rect{lx + 1, roof_y - 5, 4, 1}, pal.at(assets::kStoneLight));
    }
}

void draw_trees(Surface& s, const Palette& pal) {
    const IndexedBitmap tree = tile_bitmap(kTileTree);
    // A row along the very top, plus two more beside the pond.
    for (int i = 0; i < 5; ++i) {
        draw_indexed(s, tree, 0, (1 + i * 3) * kStillTile, 0, pal);
    }
    draw_indexed(s, tree, 0, 8 * kStillTile, 12 * kStillTile, pal);
    draw_indexed(s, tree, 0, 14 * kStillTile, 6 * kStillTile, pal);
}

void draw_fence(Surface& s, const Palette& pal) {
    // A single-logical-pixel-high rail with posts every four pixels: the finest
    // detail in the scene, and the first thing that smears if the panel is not
    // addressing every pixel cleanly.
    const int y = 6 * kStillTile + 12;
    for (int lx = 0; lx < kLogicalWidth; ++lx) {
        put_logical_pixel(s, lx, y, pal.at(assets::kTrunk));
    }
    for (int lx = 2; lx < kLogicalWidth; lx += 8) {
        fill_logical_rect(s, Rect{lx, y - 4, 1, 5}, pal.at(assets::kTrunk));
    }
}

void draw_test_patches(Surface& s, const Palette& pal) {
    // High-contrast single-pixel checkerboard. At 2x scaling each cell is a
    // 2x2 physical block; if this patch shimmers, moires or looks grey rather
    // than crisply chequered, the problem is addressing or timing, not content.
    const int cx = 1;
    const int cy = 1;
    for (int y = 0; y < 14; ++y) {
        for (int x = 0; x < 14; ++x) {
            const bool on = ((x ^ y) & 1) != 0;
            put_logical_pixel(s, cx + x, cy + y,
                              on ? pal.at(assets::kWhite) : pal.at(assets::kBlack));
        }
    }
    // Saturated colour swatches, full-scale primaries and secondaries, so the
    // owner can judge colour and brightness against a known reference.
    const Rgb565 swatches[6] = {lumen::kRed,     lumen::kGreen, lumen::kBlue,
                                lumen::kYellow,  lumen::kCyan,  lumen::kMagenta};
    for (int i = 0; i < 6; ++i) {
        fill_logical_rect(s, Rect{kLogicalWidth - 14, 1 + i * 7, 12, 6}, swatches[i]);
    }
}

}  // namespace

Palette still_palette() {
    Palette p;
    p.entries = kPalette.data();
    p.count = kPaletteSize;
    return p;
}

void compose_background_region(Surface& s, const Rect& logical_region, int water_phase) {
    if (!s.valid()) {
        return;
    }
    const Palette pal = still_palette();

    // Confine every write to the requested region. This is the whole point:
    // the identical composition code below runs for a full frame and for a
    // 16x24 patch, so a restored region matches a full compose exactly.
    const Rect physical = to_physical(clip(logical_region, logical_viewport()));
    if (physical.empty()) {
        return;
    }
    const Rect saved = s.set_clip(physical);

    // Terrain. Only the tiles overlapping the region are visited, so a small
    // region costs a handful of tiles rather than all 225.
    const int tx0 = logical_region.x / kStillTile;
    const int ty0 = logical_region.y / kStillTile;
    const int tx1 = (logical_region.right() + kStillTile - 1) / kStillTile;
    const int ty1 = (logical_region.bottom() + kStillTile - 1) / kStillTile;

    for (int ty = ty0; ty < ty1; ++ty) {
        for (int tx = tx0; tx < tx1; ++tx) {
            if (tx < 0 || ty < 0 || tx >= kStillTileCols || ty >= kStillTileRows) {
                continue;
            }
            const TileType type = terrain_at(tx, ty);
            if (type == kTileWater) {
                // Water is generated rather than blitted, so the phase can
                // shift without a second set of tiles.
                for (int y = 0; y < kStillTile; ++y) {
                    for (int x = 0; x < kStillTile; ++x) {
                        const int lx = tx * kStillTile + x;
                        const int ly = ty * kStillTile + y;
                        put_logical_pixel(s, lx, ly,
                                          pal.at(water_pixel(lx, ly, water_phase)));
                    }
                }
            } else {
                draw_indexed(s, tile_bitmap(type), 0, tx * kStillTile, ty * kStillTile,
                             pal);
            }
        }
    }

    // Static overlays. Each clips itself against the region via the surface
    // clip, so calling them all is correct - just not always cheap. For the
    // small rectangles localized updates use, the cost is dominated by the
    // clipped-away work, which is why draw_* here are all simple shape calls
    // rather than per-pixel loops.
    draw_cottage_details(s, pal);
    draw_trees(s, pal);
    draw_fence(s, pal);
    draw_test_patches(s, pal);

    s.set_clip(saved);
}

void compose_background(Surface& s, int water_phase) {
    compose_background_region(s, logical_viewport(), water_phase);
}

int mover_logical_x(int i, std::uint32_t ticks_ms) {
    if (i < 0 || i >= kStillMoverCount) {
        return 0;
    }
    const StillMover& m = kStillMovers[i];
    const int span = m.max_x - m.min_x;
    if (span <= 0) {
        return m.min_x;
    }
    // Triangle wave in 8.8 fixed point. Position is a pure function of time, so
    // there is no integration error to accumulate over a long run.
    const std::int64_t travel = (static_cast<std::int64_t>(ticks_ms) * m.speed_8_8) / 50;
    const std::int64_t period = static_cast<std::int64_t>(span) << (kFixedShiftStill + 1);
    std::int64_t pos = travel % period;
    if (pos < 0) {
        pos += period;
    }
    const std::int64_t one_way = static_cast<std::int64_t>(span) << kFixedShiftStill;
    if (pos > one_way) {
        pos = (one_way << 1) - pos;
    }
    return m.min_x + static_cast<int>(pos >> kFixedShiftStill);
}

int mover_frame(int i, std::uint32_t ticks_ms) {
    if (i < 0 || i >= kStillMoverCount) {
        return 0;
    }
    // Offset each mover so they do not step in lockstep.
    return animation_frame(static_cast<int>(ticks_ms) + i * 70, 140, kSpriteFrames);
}

Rect mover_rect(int i, std::uint32_t ticks_ms) {
    if (i < 0 || i >= kStillMoverCount) {
        return Rect{};
    }
    return Rect{mover_logical_x(i, ticks_ms), kStillMovers[i].logical_y, kStillSpriteW,
                kStillSpriteH};
}

void draw_mover(Surface& s, int i, std::uint32_t ticks_ms, const Palette& pal) {
    if (i < 0 || i >= kStillMoverCount) {
        return;
    }
    const IndexedBitmap bmp = sprite_bitmap(kStillMovers[i].variant);
    const Rect r = mover_rect(i, ticks_ms);
    draw_indexed(s, bmp, mover_frame(i, ticks_ms), r.x, r.y, pal);
}

int water_phase_for(std::uint32_t ticks_ms) {
    return static_cast<int>((ticks_ms / 320u) % 3u);
}

Rect smoke_logical_rect() {
    const Cottage& k = kCottages[kSmokingCottage];
    const int lx = k.tx * kStillTile + 1;
    const int roof_y = k.ty * kStillTile;
    // The puffs rise from just above the chimney cap.
    const int top = roof_y - 5 - 4 * kSmokePuffs - 4;
    const int height = (roof_y - 5) - top;
    return clip(Rect{lx - 3, top, 12, height}, logical_viewport());
}

void draw_smoke(Surface& s, std::uint32_t ticks_ms, const Palette& pal) {
    const Cottage& k = kCottages[kSmokingCottage];
    const int lx = k.tx * kStillTile + 2;
    const int chimney_top = k.ty * kStillTile - 5;
    // Four puffs drifting upward and sideways, on a 1.2 s loop.
    const int step = static_cast<int>((ticks_ms / 300u) % 4u);
    for (int p = 0; p < kSmokePuffs; ++p) {
        const int age = (p + step) % kSmokePuffs;
        const int y = chimney_top - 2 - age * 4;
        const int drift = (age * age) / 3;
        const int size = 1 + age / 2;
        if (y < 0) {
            continue;
        }
        fill_logical_rect(s, Rect{lx + drift, y, size + 1, size + 1}, pal.at(assets::kWhite));
    }
}

}  // namespace lumen
