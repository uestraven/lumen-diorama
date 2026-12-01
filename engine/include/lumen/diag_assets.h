// SPDX-License-Identifier: MIT
// Project LUMEN - procedurally generated diagnostic assets.
//
// These are deliberately crude geometric placeholders, NOT Willowbrook artwork.
// Their purpose is to make D06 cost the same per frame as the eventual village
// renderer: 8-bit indexed source data, a palette indirection, transparent
// sprite pixels and a 4-frame animation cycle.
//
// Everything is `constexpr`, so the pixel data is materialised at compile time
// into .rodata and stays in flash. That is the memory model Architecture B
// depends on, and docs/architecture/DISPLAY_ARCHITECTURE.md explains why: with a
// 450 KiB framebuffer resident in SRAM there is no room to also hold assets
// there. The linker map is the proof - see scripts/report_size.sh.
#ifndef LUMEN_DIAG_ASSETS_H
#define LUMEN_DIAG_ASSETS_H

#include <array>
#include <cstdint>

#include "lumen/color.h"
#include "lumen/raster.h"

namespace lumen {
namespace assets {

// --- Palette -------------------------------------------------------------
// Index 0 is the sprite transparency key. It is a garish magenta so that an
// accidental opaque draw is immediately visible rather than blending in.
constexpr int kPaletteSize = 32;

enum PaletteIndex : std::uint8_t {
    kTransparent = 0,
    kGrassDark = 1,
    kGrassLight = 2,
    kDirt = 3,
    kDirtLight = 4,
    kWaterDeep = 5,
    kWaterMid = 6,
    kWaterLight = 7,
    kStone = 8,
    kStoneLight = 9,
    kRoofRed = 10,
    kRoofDark = 11,
    kWallTan = 12,
    kWallShadow = 13,
    kLeafDark = 14,
    kLeafLight = 15,
    kTrunk = 16,
    kFlowerA = 17,
    kFlowerB = 18,
    kSkin = 19,
    kTunicA = 20,
    kTunicB = 21,
    kTunicC = 22,
    kTunicD = 23,
    kBoot = 24,
    kHair = 25,
    kWhite = 26,
    kBlack = 27,
    kGlow = 28,
    kSnow = 29,
    kRain = 30,
    kSpare = 31,
};

constexpr std::array<Rgb565, kPaletteSize> base_palette() {
    std::array<Rgb565, kPaletteSize> p{};
    p[uz(kTransparent)] = rgb888(255, 0, 255);
    p[uz(kGrassDark)] = rgb888(42, 92, 48);
    p[uz(kGrassLight)] = rgb888(66, 128, 62);
    p[uz(kDirt)] = rgb888(122, 96, 62);
    p[uz(kDirtLight)] = rgb888(150, 122, 84);
    p[uz(kWaterDeep)] = rgb888(24, 58, 112);
    p[uz(kWaterMid)] = rgb888(38, 92, 160);
    p[uz(kWaterLight)] = rgb888(96, 160, 210);
    p[uz(kStone)] = rgb888(104, 104, 112);
    p[uz(kStoneLight)] = rgb888(146, 146, 154);
    p[uz(kRoofRed)] = rgb888(152, 58, 44);
    p[uz(kRoofDark)] = rgb888(104, 38, 30);
    p[uz(kWallTan)] = rgb888(198, 174, 134);
    p[uz(kWallShadow)] = rgb888(146, 124, 92);
    p[uz(kLeafDark)] = rgb888(30, 78, 40);
    p[uz(kLeafLight)] = rgb888(58, 118, 56);
    p[uz(kTrunk)] = rgb888(86, 62, 40);
    p[uz(kFlowerA)] = rgb888(220, 206, 92);
    p[uz(kFlowerB)] = rgb888(206, 108, 150);
    p[uz(kSkin)] = rgb888(226, 178, 140);
    p[uz(kTunicA)] = rgb888(60, 92, 168);
    p[uz(kTunicB)] = rgb888(150, 72, 62);
    p[uz(kTunicC)] = rgb888(86, 134, 78);
    p[uz(kTunicD)] = rgb888(142, 112, 170);
    p[uz(kBoot)] = rgb888(62, 48, 38);
    p[uz(kHair)] = rgb888(78, 54, 36);
    p[uz(kWhite)] = rgb888(240, 240, 232);
    p[uz(kBlack)] = rgb888(16, 16, 20);
    p[uz(kGlow)] = rgb888(248, 214, 128);
    p[uz(kSnow)] = rgb888(232, 238, 248);
    p[uz(kRain)] = rgb888(168, 196, 226);
    p[uz(kSpare)] = rgb888(255, 255, 255);
    return p;
}

// --- Deterministic value noise -------------------------------------------
// A tiny integer hash. Deterministic across hosts and targets, which matters
// because the host tests assert on generated pixel values.
constexpr std::uint32_t hash2(std::uint32_t x, std::uint32_t y) {
    std::uint32_t h = x * 374761393u + y * 668265263u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return h ^ (h >> 16);
}

// --- Tiles ---------------------------------------------------------------
constexpr int kTileSize = 16;         // logical pixels
constexpr int kTilePixels = kTileSize * kTileSize;
constexpr int kTileTypeCount = 8;

enum TileType : std::uint8_t {
    kTileGrass = 0,
    kTilePath = 1,
    kTileWater = 2,
    kTileStone = 3,
    kTileRoof = 4,
    kTileWall = 5,
    kTileTree = 6,
    kTileFlowers = 7,
};

// Index of pixel `i` of tile `type` in the packed tile array.
constexpr std::size_t tile_index(int type, int i) { return uz(type * kTilePixels + i); }

constexpr std::array<std::uint8_t, kTileTypeCount * kTilePixels> make_tiles() {
    std::array<std::uint8_t, kTileTypeCount * kTilePixels> t{};
    for (int ty = 0; ty < kTileSize; ++ty) {
        for (int tx = 0; tx < kTileSize; ++tx) {
            const int i = ty * kTileSize + tx;
            const std::uint32_t n = hash2(static_cast<std::uint32_t>(tx),
                                          static_cast<std::uint32_t>(ty));
            const bool speckle = (n & 3u) == 0u;
            const bool edge = (tx == 0 || ty == 0);

            t[tile_index(kTileGrass, i)] = speckle ? kGrassLight : kGrassDark;
            t[tile_index(kTilePath, i)] = ((n >> 2) & 7u) == 0u ? kDirtLight : kDirt;
            // Water is flat here; the animation comes from palette rotation of
            // kWaterDeep/kWaterMid/kWaterLight, which is what the real renderer
            // will do for ponds and the mill race.
            t[tile_index(kTileWater, i)] =
                static_cast<std::uint8_t>(kWaterDeep + ((tx + ty) % 3));
            t[tile_index(kTileStone, i)] =
                (((tx + (ty / 4) * 2) % 8) == 0 || (ty % 4) == 0) ? kStoneLight : kStone;
            t[tile_index(kTileRoof, i)] = ((ty % 4) == 3) ? kRoofDark : kRoofRed;
            t[tile_index(kTileWall, i)] = edge ? kWallShadow : kWallTan;
            // A round-ish canopy with a trunk notch at the bottom centre.
            {
                const int dx = tx - 8;
                const int dy = ty - 7;
                const bool in_canopy = (dx * dx + dy * dy) <= 56;
                const bool in_trunk = (ty >= 12 && tx >= 7 && tx <= 9);
                std::uint8_t v = kTransparent;
                if (in_trunk) {
                    v = kTrunk;
                } else if (in_canopy) {
                    v = speckle ? kLeafLight : kLeafDark;
                }
                t[tile_index(kTileTree, i)] = v;
            }
            {
                std::uint8_t v = speckle ? kGrassLight : kGrassDark;
                if (((n >> 5) & 15u) == 0u) {
                    v = ((n >> 9) & 1u) ? kFlowerA : kFlowerB;
                }
                t[tile_index(kTileFlowers, i)] = v;
            }
        }
    }
    return t;
}

// --- Villager sprites ----------------------------------------------------
constexpr int kSpriteWidth = 16;
constexpr int kSpriteHeight = 24;
constexpr int kSpriteFrames = 4;
constexpr int kSpritePixels = kSpriteWidth * kSpriteHeight;
constexpr int kSpriteVariants = 4;  // four tunic colours

// Frames are stacked vertically so one IndexedBitmap can address them all:
// layout is [variant][frame][row][col].
// Offset of pixel (x, y) within a sprite frame.
constexpr std::size_t sprite_px(int x, int y) { return uz(y * kSpriteWidth + x); }

constexpr std::array<std::uint8_t, kSpriteVariants * kSpriteFrames * kSpritePixels>
make_sprites() {
    std::array<std::uint8_t, kSpriteVariants * kSpriteFrames * kSpritePixels> s{};
    constexpr std::uint8_t tunics[kSpriteVariants] = {kTunicA, kTunicB, kTunicC, kTunicD};
    // Per-frame vertical bob and leg stride, giving a readable 4-frame walk.
    constexpr int bob[kSpriteFrames] = {0, 1, 0, 1};
    constexpr int stride[kSpriteFrames] = {0, 2, 0, -2};

    for (int v = 0; v < kSpriteVariants; ++v) {
        for (int f = 0; f < kSpriteFrames; ++f) {
            const std::size_t base = uz((v * kSpriteFrames + f) * kSpritePixels);
            for (int y = 0; y < kSpriteHeight; ++y) {
                for (int x = 0; x < kSpriteWidth; ++x) {
                    s[base + sprite_px(x, y)] = kTransparent;
                }
            }
            const int dy = bob[f];
            // Hair cap.
            for (int y = 2 + dy; y < 5 + dy; ++y) {
                for (int x = 5; x < 11; ++x) {
                    s[base + sprite_px(x, y)] = kHair;
                }
            }
            // Head.
            for (int y = 5 + dy; y < 10 + dy; ++y) {
                for (int x = 5; x < 11; ++x) {
                    s[base + sprite_px(x, y)] = kSkin;
                }
            }
            // Eyes.
            s[base + sprite_px(6, 7 + dy)] = kBlack;
            s[base + sprite_px(9, 7 + dy)] = kBlack;
            // Torso.
            for (int y = 10 + dy; y < 18 + dy; ++y) {
                for (int x = 4; x < 12; ++x) {
                    s[base + sprite_px(x, y)] = tunics[v];
                }
            }
            // Arms.
            for (int y = 11 + dy; y < 16 + dy; ++y) {
                s[base + sprite_px(3, y)] = kSkin;
                s[base + sprite_px(12, y)] = kSkin;
            }
            // Legs, offset by the stride so the walk cycle reads at 2x scale.
            for (int y = 18 + dy; y < 22 + dy; ++y) {
                const int lx = 6 + (stride[f] > 0 ? 0 : -stride[f] / 2);
                const int rx = 9 + (stride[f] > 0 ? stride[f] / 2 : 0);
                for (int x = lx; x < lx + 2; ++x) {
                    if (x >= 0 && x < kSpriteWidth) {
                        s[base + sprite_px(x, y)] = tunics[v];
                    }
                }
                for (int x = rx; x < rx + 2; ++x) {
                    if (x >= 0 && x < kSpriteWidth) {
                        s[base + sprite_px(x, y)] = tunics[v];
                    }
                }
            }
            // Boots.
            for (int x = 5; x < 12; ++x) {
                const int y = 22 + dy;
                if (y < kSpriteHeight) {
                    s[base + sprite_px(x, y)] = kBoot;
                }
            }
        }
    }
    return s;
}

// Storage. `inline constexpr` gives these internal-linkage-free definitions in
// a header without needing a .cpp, and keeps them in .rodata.
inline constexpr auto kPalette = base_palette();
inline constexpr auto kTiles = make_tiles();
inline constexpr auto kSprites = make_sprites();

// Byte sizes, so the memory report can quote them without recomputing.
constexpr std::size_t kPaletteBytes = sizeof(kPalette);
constexpr std::size_t kTileBytes = sizeof(kTiles);
constexpr std::size_t kSpriteBytes = sizeof(kSprites);

// Accessors returning engine view types.
inline IndexedBitmap tile_bitmap(TileType type) {
    IndexedBitmap b;
    b.pixels = kTiles.data() + tile_index(type, 0);
    b.w = kTileSize;
    b.h = kTileSize;
    b.frame_count = 1;
    b.transparent_index = (type == kTileTree) ? kTransparent : kNoTransparency;
    return b;
}

inline IndexedBitmap sprite_bitmap(int variant) {
    IndexedBitmap b;
    const int v = (variant % kSpriteVariants + kSpriteVariants) % kSpriteVariants;
    b.pixels = kSprites.data() + uz(v * kSpriteFrames * kSpritePixels);
    b.w = kSpriteWidth;
    b.h = kSpriteHeight;
    b.frame_count = kSpriteFrames;
    b.transparent_index = kTransparent;
    return b;
}

}  // namespace assets
}  // namespace lumen

#endif  // LUMEN_DIAG_ASSETS_H
