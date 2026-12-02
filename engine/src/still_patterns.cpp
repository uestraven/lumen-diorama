// SPDX-License-Identifier: MIT
#include "lumen/still_patterns.h"

#include "lumen/geometry.h"

namespace lumen {
namespace {

enum class Kind : std::uint8_t {
    kSolid,
    kChecker,
    kCheckerShifted,
    kVStripe,
    kHStripe,
    kGradient,
    kTexture,
};

struct Desc {
    const char* name;
    const char* purpose;
    Kind kind;
    int feature_px;
    Rgb565 a;
    Rgb565 b;
    ShimmerProbe probe;
};

// Named colours, written out in channel terms so the exact RGB565 value is
// derivable from the source rather than from a magic constant.
constexpr Rgb565 kPatBlack = rgb565(0, 0, 0);          // 0x0000
constexpr Rgb565 kPatWhite = rgb565(31, 63, 31);       // 0xFFFF
constexpr Rgb565 kPatRed = rgb565(31, 0, 0);           // 0xF800
constexpr Rgb565 kPatGreen = rgb565(0, 63, 0);         // 0x07E0
constexpr Rgb565 kPatBlue = rgb565(0, 0, 31);          // 0x001F
constexpr Rgb565 kPatGray25 = rgb565(8, 16, 8);        // 0x4208
constexpr Rgb565 kPatGray50 = rgb565(16, 32, 16);      // 0x8410
constexpr Rgb565 kPatGray75 = rgb565(24, 48, 24);      // 0xC618
constexpr Rgb565 kPatTeal = rgb565(12, 25, 19);        // uniform intermediate
// One step above mid-gray on every channel: the smallest change the format can
// express, for the low-contrast case.
constexpr Rgb565 kPatGray50Plus = rgb565(17, 33, 17);

// The suite.
//
// Ordering is deliberate: uniform fields first, so the owner establishes a clean
// baseline before looking at anything fine; then the orientation pair, which is
// the measurement that separates a data-timing cause from everything else; then
// the line-count probes; then realistic content.
constexpr Desc kPatterns[] = {
    {"black", "Uniform black. Baseline: a flat field must be perfectly still.",
     Kind::kSolid, 0, kPatBlack, kPatBlack, ShimmerProbe::kBaseline},
    {"white", "Uniform white, all 16 data lines high and unchanging.", Kind::kSolid, 0,
     kPatWhite, kPatWhite, ShimmerProbe::kBaseline},
    {"red", "Uniform full red.", Kind::kSolid, 0, kPatRed, kPatRed, ShimmerProbe::kBaseline},
    {"green", "Uniform full green.", Kind::kSolid, 0, kPatGreen, kPatGreen,
     ShimmerProbe::kBaseline},
    {"blue", "Uniform full blue.", Kind::kSolid, 0, kPatBlue, kPatBlue,
     ShimmerProbe::kBaseline},

    {"gray25", "Uniform 25% gray. Shimmer here points at panel inversion, not at us.",
     Kind::kSolid, 0, kPatGray25, kPatGray25, ShimmerProbe::kUniformTone},
    {"gray50", "Uniform mid gray - the classic worst case for inversion flicker.",
     Kind::kSolid, 0, kPatGray50, kPatGray50, ShimmerProbe::kUniformTone},
    {"gray75", "Uniform 75% gray.", Kind::kSolid, 0, kPatGray75, kPatGray75,
     ShimmerProbe::kUniformTone},
    {"teal", "Uniform intermediate colour, no channel at an extreme.", Kind::kSolid, 0,
     kPatTeal, kPatTeal, ShimmerProbe::kUniformTone},

    {"checker1", "1-pixel chequerboard, black/white. Highest spatial frequency possible.",
     Kind::kChecker, 1, kPatBlack, kPatWhite, ShimmerProbe::kHorizontal},
    {"checker1p", "1-pixel chequerboard, phase shifted one pixel. Pairs with checker1.",
     Kind::kCheckerShifted, 1, kPatBlack, kPatWhite, ShimmerProbe::kHorizontal},
    {"checker2", "2-pixel chequerboard.", Kind::kChecker, 2, kPatBlack, kPatWhite,
     ShimmerProbe::kHorizontal},
    {"checker4", "4-pixel chequerboard.", Kind::kChecker, 4, kPatBlack, kPatWhite,
     ShimmerProbe::kHorizontal},

    {"vstripe1", "1-pixel VERTICAL stripes: data lines toggle every pixel clock.",
     Kind::kVStripe, 1, kPatBlack, kPatWhite, ShimmerProbe::kHorizontal},
    {"vstripe2", "2-pixel vertical stripes.", Kind::kVStripe, 2, kPatBlack, kPatWhite,
     ShimmerProbe::kHorizontal},
    {"vstripe4", "4-pixel vertical stripes.", Kind::kVStripe, 4, kPatBlack, kPatWhite,
     ShimmerProbe::kHorizontal},

    {"hstripe1",
     "1-pixel HORIZONTAL stripes: data constant along each row. THE decisive "
     "comparison against vstripe1.",
     Kind::kHStripe, 1, kPatBlack, kPatWhite, ShimmerProbe::kVertical},
    {"hstripe2", "2-pixel horizontal stripes.", Kind::kHStripe, 2, kPatBlack, kPatWhite,
     ShimmerProbe::kVertical},
    {"hstripe4", "4-pixel horizontal stripes.", Kind::kHStripe, 4, kPatBlack, kPatWhite,
     ShimmerProbe::kVertical},

    {"vred1", "1-pixel vertical red/black: only the 5 red lines toggle.", Kind::kVStripe, 1,
     kPatBlack, kPatRed, ShimmerProbe::kBusWidth},
    {"vgreen1", "1-pixel vertical green/black: only the 6 green lines toggle.",
     Kind::kVStripe, 1, kPatBlack, kPatGreen, ShimmerProbe::kBusWidth},
    {"vblue1", "1-pixel vertical blue/black: only the 5 blue lines toggle.", Kind::kVStripe,
     1, kPatBlack, kPatBlue, ShimmerProbe::kBusWidth},
    {"vredgreen1", "1-pixel vertical red/green: 11 lines toggle, maximum colour contrast.",
     Kind::kVStripe, 1, kPatRed, kPatGreen, ShimmerProbe::kBusWidth},
    {"vlow1",
     "1-pixel vertical, mid-gray against one step brighter: 3 lines toggle, "
     "minimum amplitude.",
     Kind::kVStripe, 1, kPatGray50, kPatGray50Plus, ShimmerProbe::kBusWidth},

    {"gradient", "Smooth horizontal gradient across all three channels.", Kind::kGradient, 0,
     kPatBlack, kPatWhite, ShimmerProbe::kRealistic},
    {"texture", "Representative detailed pixel-art texture at 2x logical scale.",
     Kind::kTexture, 2, kPatBlack, kPatWhite, ShimmerProbe::kRealistic},
};

constexpr int kCount = static_cast<int>(sizeof(kPatterns) / sizeof(Desc));

bool valid_index(int i) { return i >= 0 && i < kCount; }

// A small deterministic palette for the texture pattern. Eight entries, chosen
// to span the gamut without any two being adjacent in value, so the texture has
// real colour variety rather than being noise around one tone.
constexpr Rgb565 kTexturePalette[8] = {
    rgb565(4, 12, 4),   rgb565(9, 24, 7),   rgb565(20, 40, 12), rgb565(28, 56, 20),
    rgb565(12, 10, 24), rgb565(26, 14, 8),  rgb565(31, 60, 28), rgb565(2, 4, 8),
};

// Deterministic 32-bit hash of a coordinate pair. No PRNG state, so the pattern
// is identical every time it is drawn - which is what lets a framebuffer
// checksum prove the image is being held rather than redrawn.
std::uint32_t hash_coord(int x, int y) {
    std::uint32_t h = static_cast<std::uint32_t>(x) * 0x9E3779B9u;
    h ^= static_cast<std::uint32_t>(y) * 0x85EBCA6Bu;
    h ^= h >> 15;
    h *= 0xC2B2AE35u;
    h ^= h >> 13;
    return h;
}

bool streq(const char* a, const char* b) {
    if (a == nullptr || b == nullptr) {
        return false;
    }
    while (*a != '\0' && *a == *b) {
        ++a;
        ++b;
    }
    return *a == *b;
}

}  // namespace

const char* shimmer_probe_name(ShimmerProbe p) {
    switch (p) {
        case ShimmerProbe::kBaseline: return "baseline-uniform";
        case ShimmerProbe::kHorizontal: return "toggles-along-row";
        case ShimmerProbe::kVertical: return "constant-along-row";
        case ShimmerProbe::kUniformTone: return "uniform-mid-tone";
        case ShimmerProbe::kBusWidth: return "line-count";
        case ShimmerProbe::kRealistic: return "realistic-content";
    }
    return "unknown";
}

int static_pattern_count() { return kCount; }

const char* static_pattern_name(int index) {
    return valid_index(index) ? kPatterns[index].name : "";
}

const char* static_pattern_purpose(int index) {
    return valid_index(index) ? kPatterns[index].purpose : "";
}

ShimmerProbe static_pattern_probe(int index) {
    return valid_index(index) ? kPatterns[index].probe : ShimmerProbe::kBaseline;
}

void static_pattern_colors(int index, Rgb565* a, Rgb565* b) {
    const Rgb565 ca = valid_index(index) ? kPatterns[index].a : Rgb565{0};
    const Rgb565 cb = valid_index(index) ? kPatterns[index].b : Rgb565{0};
    if (a != nullptr) {
        *a = ca;
    }
    if (b != nullptr) {
        *b = cb;
    }
}

int static_pattern_feature_px(int index) {
    return valid_index(index) ? kPatterns[index].feature_px : 0;
}

int static_pattern_by_name(const char* name) {
    for (int i = 0; i < kCount; ++i) {
        if (streq(name, kPatterns[i].name)) {
            return i;
        }
    }
    return -1;
}

void draw_static_pattern(Surface& s, int index) {
    if (!s.valid() || !valid_index(index)) {
        return;
    }
    const Desc& d = kPatterns[index];
    const Rect area = s.active_clip();
    const int f = d.feature_px > 0 ? d.feature_px : 1;

    for (int y = area.y; y < area.bottom(); ++y) {
        for (int x = area.x; x < area.right(); ++x) {
            Rgb565 c = d.a;
            switch (d.kind) {
                case Kind::kSolid:
                    c = d.a;
                    break;
                case Kind::kChecker:
                    c = (((x / f) ^ (y / f)) & 1) ? d.b : d.a;
                    break;
                case Kind::kCheckerShifted:
                    c = ((((x + 1) / f) ^ (y / f)) & 1) ? d.b : d.a;
                    break;
                case Kind::kVStripe:
                    c = ((x / f) & 1) ? d.b : d.a;
                    break;
                case Kind::kHStripe:
                    c = ((y / f) & 1) ? d.b : d.a;
                    break;
                case Kind::kGradient: {
                    const int w = s.w > 1 ? s.w - 1 : 1;
                    const int t = x - s.origin_x;
                    c = rgb565(static_cast<std::uint8_t>((t * 31) / w),
                               static_cast<std::uint8_t>((t * 63) / w),
                               static_cast<std::uint8_t>((t * 31) / w));
                    break;
                }
                case Kind::kTexture: {
                    // Logical-scale detail: 2x2 physical blocks, which is what
                    // LUMEN's artwork will actually look like, plus a 1-pixel
                    // grid every 16 physical pixels so there is fine detail too.
                    const int lx = x / kScale;
                    const int ly = y / kScale;
                    c = kTexturePalette[hash_coord(lx, ly) & 7u];
                    if ((x % 16) == 0 || (y % 16) == 0) {
                        c = kPatWhite;
                    }
                    break;
                }
            }
            *s.at(x, y) = c;
        }
    }
}

}  // namespace lumen
