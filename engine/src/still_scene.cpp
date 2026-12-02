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

// Bounding box of one cottage's drawn details, in logical pixels: the chimney
// above the roof down to the bottom of the wall row.
Rect cottage_detail_bounds(const Cottage& k) {
    const int roof_y = k.ty * kStillTile;
    const int wall_y = (k.ty + 1) * kStillTile;
    return Rect{k.tx * kStillTile, roof_y - 5, k.tw * kStillTile,
                (wall_y + kStillTile) - (roof_y - 5)};
}

// Each overlay is culled against the region before it draws.
//
// The surface clip already guarantees correctness, so this is purely about
// cost - but cost is what put the first implementation's update time over the
// vertical blanking interval. Restoring a 16x24 sprite footprint used to run
// 240 clipped put_logical_pixel calls for the fence and 196 for the chequer
// patch, every time, none of which could write a pixel. Culling first makes a
// small region cost roughly what its area suggests.
void draw_cottage_details(Surface& s, const Palette& pal, const Rect& region) {
    for (int c = 0; c < kCottageCount; ++c) {
        const Cottage& k = kCottages[c];
        if (!intersects(region, cottage_detail_bounds(k))) {
            continue;
        }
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

void draw_trees(Surface& s, const Palette& pal, const Rect& region) {
    const IndexedBitmap tree = tile_bitmap(kTileTree);
    // A row along the very top, plus two more beside the pond.
    constexpr int kTreeCount = 7;
    constexpr int kTreeX[kTreeCount] = {1 * kStillTile,  4 * kStillTile,  7 * kStillTile,
                                        10 * kStillTile, 13 * kStillTile, 8 * kStillTile,
                                        14 * kStillTile};
    constexpr int kTreeY[kTreeCount] = {0, 0, 0, 0, 0, 12 * kStillTile, 6 * kStillTile};
    for (int i = 0; i < kTreeCount; ++i) {
        const Rect b{kTreeX[i], kTreeY[i], kStillTile, kStillTile};
        if (intersects(region, b)) {
            draw_indexed(s, tree, 0, kTreeX[i], kTreeY[i], pal);
        }
    }
}

constexpr int kFenceRailY = 6 * kStillTile + 12;
constexpr Rect kFenceBounds{0, kFenceRailY - 4, kLogicalWidth, 5};

void draw_fence(Surface& s, const Palette& pal, const Rect& region) {
    // A single-logical-pixel-high rail with posts every four pixels: the finest
    // detail in the scene, and the first thing that smears if the panel is not
    // addressing every pixel cleanly.
    const Rect hit = clip(region, kFenceBounds);
    if (hit.empty()) {
        return;
    }
    const Rgb565 c = pal.at(assets::kTrunk);
    // The rail is a run, not a sequence of pixels: one fill_logical_rect over
    // the intersected span replaces up to 240 individually clipped writes.
    if (kFenceRailY >= region.y && kFenceRailY < region.bottom()) {
        fill_logical_rect(s, Rect{hit.x, kFenceRailY, hit.w, 1}, c);
    }
    const int first_post = ((hit.x - 2) / 8) * 8 + 2;
    for (int lx = first_post; lx < hit.right(); lx += 8) {
        if (lx < 2) {
            continue;
        }
        fill_logical_rect(s, Rect{lx, kFenceRailY - 4, 1, 5}, c);
    }
}

constexpr Rect kChequerBounds{1, 1, 14, 14};
constexpr Rect kSwatchBounds{kLogicalWidth - 14, 1, 12, 6 * 7};

void draw_test_patches(Surface& s, const Palette& pal, const Rect& region) {
    // High-contrast single-pixel checkerboard. At 2x scaling each cell is a
    // 2x2 physical block; if this patch shimmers, moires or looks grey rather
    // than crisply chequered, the problem is addressing or timing, not content.
    const int cx = 1;
    const int cy = 1;
    if (intersects(region, kChequerBounds)) {
        for (int y = 0; y < 14; ++y) {
            for (int x = 0; x < 14; ++x) {
                const bool on = ((x ^ y) & 1) != 0;
                put_logical_pixel(s, cx + x, cy + y,
                                  on ? pal.at(assets::kWhite) : pal.at(assets::kBlack));
            }
        }
    }
    // Saturated colour swatches, full-scale primaries and secondaries, so the
    // owner can judge colour and brightness against a known reference.
    const Rgb565 swatches[6] = {lumen::kRed,     lumen::kGreen, lumen::kBlue,
                                lumen::kYellow,  lumen::kCyan,  lumen::kMagenta};
    if (intersects(region, kSwatchBounds)) {
        for (int i = 0; i < 6; ++i) {
            fill_logical_rect(s, Rect{kLogicalWidth - 14, 1 + i * 7, 12, 6}, swatches[i]);
        }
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
    //
    // The clipped region is used for the tile loop and the overlay culling as
    // well, so an out-of-range request behaves exactly like the in-range one it
    // overlaps instead of walking tiles that cannot be drawn.
    const Rect region = clip(logical_region, logical_viewport());
    if (region.empty()) {
        return;
    }
    const Rect saved = s.set_clip(to_physical(region));

    // Terrain. Only the tiles overlapping the region are visited, so a small
    // region costs a handful of tiles rather than all 225.
    const int tx0 = region.x / kStillTile;
    const int ty0 = region.y / kStillTile;
    const int tx1 = (region.right() + kStillTile - 1) / kStillTile;
    const int ty1 = (region.bottom() + kStillTile - 1) / kStillTile;

    for (int ty = ty0; ty < ty1; ++ty) {
        for (int tx = tx0; tx < tx1; ++tx) {
            if (tx < 0 || ty < 0 || tx >= kStillTileCols || ty >= kStillTileRows) {
                continue;
            }
            const TileType type = terrain_at(tx, ty);
            if (type == kTileWater) {
                // Water is generated per pixel rather than blitted, so the phase
                // can shift without a second set of tiles - which makes it the
                // most expensive terrain in the scene, and the one worth
                // intersecting with the region rather than drawing whole and
                // letting the clip discard most of it.
                const Rect tile_rect{tx * kStillTile, ty * kStillTile, kStillTile,
                                     kStillTile};
                const Rect part = clip(tile_rect, region);
                for (int ly = part.y; ly < part.bottom(); ++ly) {
                    for (int lx = part.x; lx < part.right(); ++lx) {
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

    // Static overlays. The surface clip makes calling them all correct; culling
    // each against the region first makes a small update cheap. Both matter: the
    // clip is the correctness property the tests assert, the cull is what keeps
    // a sprite-sized update inside the vertical blanking interval.
    draw_cottage_details(s, pal, region);
    draw_trees(s, pal, region);
    draw_fence(s, pal, region);
    draw_test_patches(s, pal, region);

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

int smoke_step_for(std::uint32_t ticks_ms) {
    // Must match the step used by draw_smoke, or the smoke column would be
    // recomposed on frames where nothing changed and skipped on frames where it
    // did. Kept adjacent so the two cannot drift apart unnoticed.
    return static_cast<int>((ticks_ms / 300u) % 4u);
}

Rect smoke_logical_rect() { return smoke_logical_rect_of(kSmokingCottage); }

Rect smoke_logical_rect_of(int cottage) {
    const int c = (cottage >= 0 && cottage < kCottageCount) ? cottage : kSmokingCottage;
    const Cottage& k = kCottages[c];
    const int lx = k.tx * kStillTile + 1;
    const int roof_y = k.ty * kStillTile;
    // The puffs rise from just above the chimney cap.
    const int top = roof_y - 5 - 4 * kSmokePuffs - 4;
    const int height = (roof_y - 5) - top;
    return clip(Rect{lx - 3, top, 12, height}, logical_viewport());
}

// --- Complete scene state and whole-region composition ------------------

// The row every character shares in the overlapping-paths variant. Chosen so the
// band sits over the pond as well, which makes the one configuration exercise
// sprite-over-sprite AND sprite-over-animated-background at once.
constexpr int kOverlapRowY = 148;

Rect mover_rect_in(const StillSceneState& st, int i) {
    if (i < 0 || i >= st.mover_count || i >= kStillMoverCount) {
        return Rect{};
    }
    const Rect base = mover_rect(i, st.ticks_ms);
    if (!st.overlap_paths) {
        return base;
    }
    return Rect{base.x, kOverlapRowY, base.w, base.h};
}

void draw_mover_in(Surface& s, const StillSceneState& st, int i, const Palette& pal) {
    if (i < 0 || i >= st.mover_count || i >= kStillMoverCount) {
        return;
    }
    const Rect r = mover_rect_in(st, i);
    const IndexedBitmap bmp = sprite_bitmap(kStillMovers[i].variant);
    draw_indexed(s, bmp, mover_frame(i, st.ticks_ms), r.x, r.y, pal);
}

void still_depth_order(const StillSceneState& st, int* out) {
    if (out == nullptr) {
        return;
    }
    const int n = st.mover_count < kStillMoverCount ? st.mover_count : kStillMoverCount;
    for (int i = 0; i < n; ++i) {
        out[i] = i;
    }
    // Insertion sort: n is at most 3, and a stable sort keeps the index
    // tie-break that makes the order deterministic when sprites share a row.
    for (int i = 1; i < n; ++i) {
        const int key = out[i];
        const int key_bottom = mover_rect_in(st, key).bottom();
        int j = i - 1;
        while (j >= 0 && mover_rect_in(st, out[j]).bottom() > key_bottom) {
            out[j + 1] = out[j];
            --j;
        }
        out[j + 1] = key;
    }
}

void compose_region(Surface& s, const Rect& logical_region, const StillSceneState& st) {
    if (!s.valid()) {
        return;
    }
    const Rect logical = clip(logical_region, logical_viewport());
    if (logical.empty()) {
        return;
    }
    const Rect physical = to_physical(logical);
    const Palette pal = still_palette();

    // One clip for the whole composition. Every stage below writes only inside
    // it, which is what makes "compose this region" equivalent to "compose
    // everything, then throw away the pixels outside this region".
    const Rect saved = s.set_clip(physical);

    compose_background_region(s, logical, st.water_phase());

    if (st.animate_smoke && intersects(logical, smoke_logical_rect_of(st.smoke_cottage))) {
        draw_smoke_of(s, st.smoke_cottage, st.ticks_ms, pal);
    }

    // Characters last, back to front, so a nearer character overlaps a farther
    // one and both overlap the scenery.
    int order[kStillMoverCount] = {0, 0, 0};
    still_depth_order(st, order);
    const int n = st.mover_count < kStillMoverCount ? st.mover_count : kStillMoverCount;
    for (int k = 0; k < n; ++k) {
        const int i = order[k];
        if (intersects(logical, mover_rect_in(st, i))) {
            draw_mover_in(s, st, i, pal);
        }
    }

    s.set_clip(saved);
}

void compose_scene(Surface& s, const StillSceneState& st) {
    compose_region(s, logical_viewport(), st);
}

void collect_dirty(const StillSceneState& prev, const StillSceneState& now, DirtyList& out) {
    out.clear();

    const int n = (prev.mover_count > now.mover_count ? prev.mover_count : now.mover_count);
    for (int i = 0; i < n && i < kStillMoverCount; ++i) {
        // Both positions, every update. The old one has to be recomposed to
        // remove the character from where it was; the new one to draw it where
        // it is. They usually overlap heavily - a character moving a pixel or
        // two per frame - and the merge collapses them into one region, which is
        // both less work and one write instead of two.
        out.add(mover_rect_in(prev, i));
        out.add(mover_rect_in(now, i));
    }

    // The pond, only when the phase actually changed. This is the write that
    // used to erase the characters walking through it.
    if (now.animate_water && now.water_phase() != prev.water_phase()) {
        out.add(pond_logical_rect());
    }

    // The smoke column, only when its frame changed.
    if (now.animate_smoke && now.smoke_step() != prev.smoke_step()) {
        out.add(smoke_logical_rect_of(now.smoke_cottage));
    }
    // And the old column too, if the test or a caller moved it.
    if (prev.animate_smoke && prev.smoke_cottage != now.smoke_cottage) {
        out.add(smoke_logical_rect_of(prev.smoke_cottage));
    }
}

void draw_smoke(Surface& s, std::uint32_t ticks_ms, const Palette& pal) {
    draw_smoke_of(s, kSmokingCottage, ticks_ms, pal);
}

void draw_smoke_of(Surface& s, int cottage, std::uint32_t ticks_ms, const Palette& pal) {
    const int c = (cottage >= 0 && cottage < kCottageCount) ? cottage : kSmokingCottage;
    const Cottage& k = kCottages[c];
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
