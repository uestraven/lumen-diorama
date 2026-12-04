// SPDX-License-Identifier: MIT
#include "firmware/renderer/environment.h"

#include "pico/time.h"

#include "lumen/asset_image.h"
#include "lumen/dirty.h"
#include "lumen/raster.h"
#include "lumen/scene_compositor.h"

#include "firmware/renderer/framebuffer.h"

#include "candidate_b/assets_generated.h"

namespace lumen {
namespace fb {
namespace {

using assets::candidate_b::kBlob;
using assets::candidate_b::kEntries;
using assets::candidate_b::kEntryCount;
using assets::candidate_b::Entry;

// Entry order in the manifest: background, E01, E02-A, E02-B. Asserted rather
// than trusted - the header is machine-written, and an order that silently
// changed would draw one element's atlas in another's rectangle.
static_assert(kEntryCount == 16,
              "candidate B holds the background, E01, E02-A/B, the five E03 water "
              "elements, E04 chimney smoke, the E05 willow and flowers, and the "
              "three E06-A passing-breeze canopy regions, PLUS the CH02 "
              "Traveler sprite sheet. THE E05 CANOPY IS RETIRED - it is not in "
              "the compiled firmware at all");

constexpr int kBgIndex = 0;
constexpr int kIndexOf[kEnvElementCount] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14};

constexpr int entry_index(EnvElement e) { return kIndexOf[static_cast<int>(e)]; }

// Every approved number, asserted against the generated header. If the artwork
// or the manifest changes, the build stops here rather than on the panel.
static_assert(kEntries[1].frames == 16 && kEntries[1].frame_width == 82 &&
                  kEntries[1].frame_height == 81 && kEntries[1].origin_x == 78 &&
                  kEntries[1].origin_y == 188 && kEntries[1].period_ms == 150 &&
                  kEntries[1].is_rgb565 == 1 && kEntries[1].opaque == 1 &&
                  kEntries[1].bytes == 212544u,
              "E01: 16 frames of 82x81 at (78,188), 150 ms, raw RGB565, 212,544 B");
static_assert(kEntries[2].frames == 8 && kEntries[2].frame_width == 61 &&
                  kEntries[2].frame_height == 51 && kEntries[2].origin_x == 86 &&
                  kEntries[2].origin_y == 269 && kEntries[2].period_ms == 120 &&
                  kEntries[2].is_rgb565 == 1 && kEntries[2].opaque == 1 &&
                  kEntries[2].bytes == 49776u,
              "E02-A: 8 frames of 61x51 at (86,269), 120 ms, raw RGB565, 49,776 B");
static_assert(kEntries[3].frames == 10 && kEntries[3].frame_width == 85 &&
                  kEntries[3].frame_height == 16 && kEntries[3].origin_x == 104 &&
                  kEntries[3].origin_y == 320 && kEntries[3].period_ms == 160 &&
                  kEntries[3].is_rgb565 == 1 && kEntries[3].opaque == 1 &&
                  kEntries[3].bytes == 27200u,
              "E02-B: 10 frames of 85x16 at (104,320), 160 ms, raw RGB565, 27,200 B");
// The five E03 elements, every approved number checked against the generated
// header. Delivered and approved rectangles, not the provisional engineering
// estimates the E03 contract proposed - those were superseded on delivery.
static_assert(kEntries[4].frames == 8 && kEntries[4].frame_width == 41 &&
                  kEntries[4].frame_height == 28 && kEntries[4].origin_x == 45 &&
                  kEntries[4].origin_y == 302 && kEntries[4].period_ms == 200 &&
                  kEntries[4].is_rgb565 == 1 && kEntries[4].bytes == 18368u,
              "E03-A1 approach: 8 frames of 41x28 at (45,302), 200 ms, 18,368 B");
static_assert(kEntries[5].frames == 8 && kEntries[5].frame_width == 114 &&
                  kEntries[5].frame_height == 28 && kEntries[5].origin_x == 64 &&
                  kEntries[5].origin_y == 338 && kEntries[5].period_ms == 200 &&
                  kEntries[5].is_rgb565 == 1 && kEntries[5].bytes == 51072u,
              "E03-A2 middle: 8 frames of 114x28 at (64,338), 200 ms, 51,072 B");
static_assert(kEntries[6].frames == 8 && kEntries[6].frame_width == 131 &&
                  kEntries[6].frame_height == 42 && kEntries[6].origin_x == 348 &&
                  kEntries[6].origin_y == 437 && kEntries[6].period_ms == 200 &&
                  kEntries[6].is_rgb565 == 1 && kEntries[6].bytes == 88032u,
              "E03-A3 outflow: 8 frames of 131x42 at (348,437), 200 ms, 88,032 B");
static_assert(kEntries[7].frames == 8 && kEntries[7].frame_width == 100 &&
                  kEntries[7].frame_height == 55 && kEntries[7].origin_x == 291 &&
                  kEntries[7].origin_y == 380 && kEntries[7].period_ms == 300 &&
                  kEntries[7].is_rgb565 == 1 && kEntries[7].bytes == 88000u,
              "E03-B bridge: 8 frames of 100x55 at (291,380), 300 ms, 88,000 B");
static_assert(kEntries[8].frames == 8 && kEntries[8].frame_width == 88 &&
                  kEntries[8].frame_height == 22 && kEntries[8].origin_x == 83 &&
                  kEntries[8].origin_y == 368 && kEntries[8].period_ms == 600 &&
                  kEntries[8].is_rgb565 == 1 && kEntries[8].bytes == 30976u,
              "E03-C pool: 8 frames of 88x22 at (83,368), 600 ms, 30,976 B");

// E04 chimney smoke. Composited offline from background-matched binary-alpha
// source into opaque RGB565 - see environment.h. The permitted-change mask is
// 536 px of a 2,058 px rectangle, and the moving footprint is 525, so the smoke
// genuinely occupies about a quarter of its own tile: it is small, as asked.
static_assert(kEntries[9].frames == 8 && kEntries[9].frame_width == 42 &&
                  kEntries[9].frame_height == 49 && kEntries[9].origin_x == 318 &&
                  kEntries[9].origin_y == 15 && kEntries[9].period_ms == 200 &&
                  kEntries[9].is_rgb565 == 1 && kEntries[9].opaque == 1 &&
                  kEntries[9].bytes == 32928u,
              "E04 smoke: 8 frames of 42x49 at (318,15), 200 ms, opaque raw "
              "RGB565, 32,928 B");

// E05 VEGETATION - the first elements with a resting state, and the first whose
// atlas is DEDUPLICATED. `frames` is the runtime count (what the blob holds and
// what indexes the atlas); `source_frames` is what the artwork was authored as;
// `steps` is the logical cycle length and `sequence` the mapping between them.
//
// Approved by the owner 2026-12-04 with: "this iteration is approved for
// integration. i think they are on the subtler side and we can add more life."
// That is approval to INTEGRATE, not final acceptance of the movement
// intensity - the artwork is the baseline and its amplitude is not to be
// changed without a further artistic review.
//
// The importer proves, for each of these three and for no other element, that
// the resting frame 0 AND the final logical phase are byte-identical to the
// approved background over the WHOLE rectangle. That is what makes
// return-to-rest residue-free and `e05x off` restoration exact by
// construction. See _validate_rest_frames() in tools/asset_import.py.
static_assert(kEntries[10].frames == 9 && kEntries[10].source_frames == 14 &&
                  kEntries[10].steps == 14 && kEntries[10].frame_width == 43 &&
                  kEntries[10].frame_height == 73 && kEntries[10].origin_x == 405 &&
                  kEntries[10].origin_y == 83 && kEntries[10].period_ms == 200 &&
                  kEntries[10].rest_hold_ms == 2200 &&
                  kEntries[10].phase_offset_ms == 0 &&
                  kEntries[10].is_rgb565 == 1 && kEntries[10].opaque == 1 &&
                  kEntries[10].bytes == 56504u,
              "E05-A willow: 14 source frames -> 9 runtime frames of 43x73 at "
              "(405,83), 200 ms x 14 + 2,200 ms hold = 5,000 ms, 56,504 B");
static_assert(kEntries[11].frames == 9 && kEntries[11].source_frames == 13 &&
                  kEntries[11].steps == 13 && kEntries[11].frame_width == 40 &&
                  kEntries[11].frame_height == 35 && kEntries[11].origin_x == 144 &&
                  kEntries[11].origin_y == 432 && kEntries[11].period_ms == 220 &&
                  kEntries[11].rest_hold_ms == 3300 &&
                  kEntries[11].phase_offset_ms == 880 &&
                  kEntries[11].is_rgb565 == 1 && kEntries[11].opaque == 1 &&
                  kEntries[11].bytes == 25200u,
              "E05-C flowers: 13 source frames -> 9 runtime frames of 40x35 at "
              "(144,432), 220 ms x 13 + 3,300 ms hold = 6,160 ms, 25,200 B");

// E06-A THE PASSING BREEZE - three regions, ONE cycle, ordered offsets.
//
// Variation C, approved by the owner 2026-12-04 after Variations A and B were
// excluded. A1 and A2 remain approved COMPONENTS of C; their exclusion as
// standalone configurations is not an exclusion of their artwork, and no
// standalone A or B configuration is provided.
//
// This REPLACES the E05-B canopy, whose moving footprint of 195 px the owner
// found too subtle. A1's rectangle [126,26,92,48] CONTAINS the retired
// [159,35,40,33], so the two could never be simultaneously active - and the
// retired atlas is not in this firmware at all. Its source assets and its
// historical release are preserved in assets/e06a_canopy/historical/ and
// assets/e05_vegetation/.
//
// Moving footprints: 1,088 + 748 + 527 = 2,363 px, against the 195 px that
// failed and the 404 px (flowers) that passed. The design target was 600.
//
// All three share a 16 x 200 ms gust plus a 2,800 ms hold = 6,000 ms cycle.
// The offsets are what make the gust travel: a LARGER offset puts an element
// further along its cycle, so A3 (1,000) leads A1 (500) by 500 ms and A1 leads
// A2 (0) by 500 ms - outward from the trunk.
static_assert(kEntries[12].frames == 9 && kEntries[12].source_frames == 16 &&
                  kEntries[12].steps == 16 && kEntries[12].frame_width == 92 &&
                  kEntries[12].frame_height == 48 && kEntries[12].origin_x == 126 &&
                  kEntries[12].origin_y == 26 && kEntries[12].period_ms == 200 &&
                  kEntries[12].rest_hold_ms == 2800 &&
                  kEntries[12].phase_offset_ms == 500 &&
                  kEntries[12].is_rgb565 == 1 && kEntries[12].opaque == 1 &&
                  kEntries[12].bytes == 79488u,
              "E06-A A1 main: 16 source frames -> 9 runtime frames of 92x48 at "
              "(126,26), 200 ms x 16 + 2,800 ms hold = 6,000 ms, offset 500 ms, "
              "79,488 B");
static_assert(kEntries[13].frames == 10 && kEntries[13].source_frames == 16 &&
                  kEntries[13].steps == 16 && kEntries[13].frame_width == 60 &&
                  kEntries[13].frame_height == 32 && kEntries[13].origin_x == 218 &&
                  kEntries[13].origin_y == 0 && kEntries[13].period_ms == 200 &&
                  kEntries[13].rest_hold_ms == 2800 &&
                  kEntries[13].phase_offset_ms == 0 &&
                  kEntries[13].is_rgb565 == 1 && kEntries[13].opaque == 1 &&
                  kEntries[13].bytes == 38400u,
              "E06-A A2 tip: 16 source frames -> 10 runtime frames of 60x32 at "
              "(218,0), 200 ms x 16 + 2,800 ms hold = 6,000 ms, offset 0 ms, "
              "38,400 B");
static_assert(kEntries[14].frames == 10 && kEntries[14].source_frames == 16 &&
                  kEntries[14].steps == 16 && kEntries[14].frame_width == 54 &&
                  kEntries[14].frame_height == 58 && kEntries[14].origin_x == 86 &&
                  kEntries[14].origin_y == 74 && kEntries[14].period_ms == 200 &&
                  kEntries[14].rest_hold_ms == 2800 &&
                  kEntries[14].phase_offset_ms == 1000 &&
                  kEntries[14].is_rgb565 == 1 && kEntries[14].opaque == 1 &&
                  kEntries[14].bytes == 62640u,
              "E06-A A3 lower: 16 source frames -> 10 runtime frames of 54x58 at "
              "(86,74), 200 ms x 16 + 2,800 ms hold = 6,000 ms, offset 1,000 ms, "
              "62,640 B");

// THE RETIRED CANOPY IS NOT LINKED. Asserted by the absence of its rectangle:
// nothing in the entry table may sit at [159,35,40,33], because A1 contains it
// and two elements may not own a pixel.
constexpr bool retired_canopy_absent() {
    for (int i = 0; i < kEntryCount; ++i) {
        if (kEntries[i].origin_x == 159 && kEntries[i].origin_y == 35 &&
            kEntries[i].frame_width == 40 && kEntries[i].frame_height == 33) {
            return false;
        }
    }
    return true;
}
static_assert(retired_canopy_absent(),
              "the retired E05-B canopy at [159,35,40,33] must not be linked: "
              "A1 contains its rectangle and they could never both be active");

// THE BREEZE SHARES ONE CYCLE. Three regions on unrelated rhythms read as three
// patches twitching rather than one gust, so the equality is asserted rather
// than trusted.
constexpr bool breeze_shares_one_cycle() {
    const Entry& a1 = kEntries[12];
    for (int i = 13; i <= 14; ++i) {
        if (kEntries[i].period_ms != a1.period_ms ||
            kEntries[i].steps != a1.steps ||
            kEntries[i].rest_hold_ms != a1.rest_hold_ms) {
            return false;
        }
    }
    return true;
}
static_assert(breeze_shares_one_cycle(),
              "the three E06-A regions must share one cycle: same period, same "
              "step count, same resting hold");

// AND THE OFFSETS ORDER THE GUST, 500 ms apart, outward from the trunk.
static_assert(kEntries[14].phase_offset_ms == kEntries[12].phase_offset_ms + 500u &&
                  kEntries[12].phase_offset_ms == kEntries[13].phase_offset_ms + 500u,
              "the passing breeze requires A3 to lead A1 by 500 ms and A1 to "
              "lead A2 by 500 ms; a larger offset leads because it is added "
              "before the modulo");

// THE CANOPY'S HOLD IS NOT A WHOLE NUMBER OF PHASES, and that is the whole
// reason rest_hold_ms exists rather than extra atlas frames: 3,100 / 220 is
// 14.09, so a uniform-period atlas cannot express the approved cycle without
// rounding it. Asserted so nobody "simplifies" it away.
// E05-B's 3,100 ms hold at a 220 ms phase was 14.09 phases, and it is why
// rest_hold_ms is a duration. That element is retired; the E06-A holds happen to
// divide their period (2,800 / 200 = 14), so the property is asserted on the
// element that still carries it - the flowers at 3,300 / 220 = 15 do too, so
// the demonstration now lives only in the host tests and in this comment.
// Nothing in the fourteen-element set has a fractional hold, and the mechanism
// must not be "simplified" away on that basis: the next delivery may.
static_assert(kEntries[12].rest_hold_ms == 2800u && kEntries[12].period_ms == 200u,
              "E06-A holds 2,800 ms at a 200 ms phase");

// Every sequence must END at the resting frame, which is what lets the hold be
// implemented as "keep showing the last step" with no extra state.
constexpr bool sequences_end_at_rest() {
    for (int i = 0; i < kEnvElementCount; ++i) {
        const Entry& e = kEntries[kIndexOf[i]];
        if (e.steps > 0 && e.sequence[e.steps - 1] != 0) {
            return false;
        }
    }
    return true;
}
static_assert(sequences_end_at_rest(),
              "a sequenced element must end its cycle on runtime frame 0, the "
              "resting pose the importer proved equals the background");

// Every runtime frame must be reachable, or the atlas carries dead flash.
constexpr bool sequences_use_every_frame() {
    for (int i = 0; i < kEnvElementCount; ++i) {
        const Entry& e = kEntries[kIndexOf[i]];
        if (e.steps <= 0) {
            continue;
        }
        for (int f = 0; f < e.frames; ++f) {
            bool found = false;
            for (int k = 0; k < e.steps; ++k) {
                if (e.sequence[k] == f) {
                    found = true;
                    break;
                }
            }
            if (!found) {
                return false;
            }
        }
    }
    return true;
}
static_assert(sequences_use_every_frame(),
              "every deduplicated runtime frame must appear in its sequence; an "
              "unreachable frame is flash nothing can display");

static_assert(kEntries[kBgIndex].width == kPhysicalWidth &&
                  kEntries[kBgIndex].height == kPhysicalHeight &&
                  kEntries[kBgIndex].frames == 1,
              "candidate B's first entry must be the single-frame background");

// The property this module's simplicity rests on. Checked for all three pairs
// at compile time, because "the approved rectangles do not overlap" is an
// assumption that would quietly stop being true if any rectangle moved.
constexpr bool disjoint(int a, int b) {
    return kEntries[a].origin_x + kEntries[a].frame_width <= kEntries[b].origin_x ||
           kEntries[b].origin_x + kEntries[b].frame_width <= kEntries[a].origin_x ||
           kEntries[a].origin_y + kEntries[a].frame_height <= kEntries[b].origin_y ||
           kEntries[b].origin_y + kEntries[b].frame_height <= kEntries[a].origin_y;
}
// All 36 pairs, checked at compile time rather than by hand. The loop scales
// with the element count, so a tenth element is covered the moment it is added -
// which is the point: the E03 contract records four rectangles that overlapped
// something before delivery, and a hand-written list would not have grown.
constexpr bool all_pairs_disjoint() {
    for (int i = 0; i < kEnvElementCount; ++i) {
        for (int j = i + 1; j < kEnvElementCount; ++j) {
            if (!disjoint(kIndexOf[i], kIndexOf[j])) {
                return false;
            }
        }
    }
    return true;
}
static_assert(all_pairs_disjoint(),
              "all fourteen environmental rectangles must be pairwise disjoint; an "
              "overlapping pair would need a declared composition order and a "
              "merged commit, neither of which this renderer implements");

// Total unmerged dirty area if every element changed phase in the same update.
constexpr std::uint32_t worst_dirty_px() {
    std::uint32_t t = 0;
    for (int i = 0; i < kEnvElementCount; ++i) {
        t += static_cast<std::uint32_t>(kEntries[kIndexOf[i]].frame_width) *
             static_cast<std::uint32_t>(kEntries[kIndexOf[i]].frame_height);
    }
    return t;
}
static_assert(worst_dirty_px() == 44456u,
              "the approved worst-case unmerged dirty area is 44,456 px, 19.30% "
              "of the panel; if this changes the performance analysis is stale");

constexpr AssetImage make_rgb565(int i) {
    AssetImage img;
    img.data = kBlob + kEntries[i].offset;
    img.width = kEntries[i].width;
    img.height = kEntries[i].height;
    img.format = AssetFormat::kRgb565;
    img.scale = kEntries[i].logical_scale;
    return img;
}

const AssetImage kBackground = make_rgb565(kBgIndex);
const AssetImage kAtlas[kEnvElementCount] = {
    make_rgb565(1), make_rgb565(2), make_rgb565(3), make_rgb565(4),
    make_rgb565(5), make_rgb565(6), make_rgb565(7), make_rgb565(8),
    make_rgb565(9), make_rgb565(10), make_rgb565(11), make_rgb565(12),
    make_rgb565(13), make_rgb565(14)};

struct Element {
    PhaseTracker phase{};
    bool enabled = false;
};

Element g_el[kEnvElementCount];
WheelSpeed g_wheel_speed = WheelSpeed::kModerate;
CurrentTiming g_current_timing = CurrentTiming::kApproved200;
EnvStats g_stats;
bool g_init = false;

constexpr AnimPhase anim_of(int ix) {
    AnimPhase a{};
    a.period_ms = kEntries[ix].period_ms;
    a.frames = kEntries[ix].frames;
    a.sequence = kEntries[ix].sequence;
    a.steps = kEntries[ix].steps;
    a.rest_hold_ms = kEntries[ix].rest_hold_ms;
    a.offset_ms = kEntries[ix].phase_offset_ms;
    return a;
}

// THE SHARED SCENE STATE - E06-B.1 §4.
//
// One description of the whole scene, kept in step with the elements' own
// state, so that ANY region can be composed complete from it: background, every
// intersecting element at its CURRENT frame, then every intersecting moving
// object. That is the whole point. The previous composer took one atlas and one
// frame index, which is correct for that element's own rectangle and wrong for
// every other region - and erasing a moving sprite means recomposing an
// arbitrary region.
//
// `g_layer` is sized to the element count and lives in static SRAM, which is
// the cost of being able to describe the scene at all; it is measured in the
// memory report. The alternative - rebuilding the array on the stack every tick
// - would cost the same bytes transiently and would not be available to
// env_redraw() or to the disable path.
// The combined workload against the shared list - E06-B.1 §7, risk R38. Every
// enabled element can change frame in the same update (`env on` forces exactly
// that), and every object contributes two rectangles, so this is the real
// ceiling rather than a typical case.
static_assert(kEnvElementCount + 2 * kMaxMovingObjects <= kMaxDirtyRegions,
              "the combined element and object workload overflows the dirty list");

EnvLayer g_layer[kEnvElementCount];
const MovingObjectPool* g_objects = nullptr;
SceneState g_scene;

// The layer array mirrors the elements, so there is exactly one place where an
// element's frame becomes a thing the compositor can see.
void sync_layer(int i) {
    const int ix = kIndexOf[i];
    g_layer[i].atlas = &kAtlas[i];
    g_layer[i].rect = Rect{kEntries[ix].origin_x, kEntries[ix].origin_y,
                           kEntries[ix].frame_width, kEntries[ix].frame_height};
    g_layer[i].frame = g_el[i].phase.frame();
    // A paused or held element is still DRAWABLE - it shows its held frame.
    // Only a disabled element reverts to the approved background, which is what
    // makes disabling exact: frame 0 is a gust phase, not the still scene.
    g_layer[i].enabled = g_el[i].enabled;
}

void sync_all_layers() {
    for (int i = 0; i < kEnvElementCount; ++i) {
        sync_layer(i);
    }
}

void compose_scene_band(Surface& stage, const Rect& window, void* ctx) {
    (void)ctx;
    // The band is NOT cleared first, and compose_region() draws the background
    // over the whole window before anything else - so a window containing no
    // element and no sprite is still fully written.
    compose_region(stage, window, g_scene);
}

// Commit one arbitrary region, composed COMPLETE from the shared state.
void commit_scene_region(const Rect& region, CommitStats& stats) {
    commit_physical_region(region, compose_scene_band, nullptr, CommitMode::kBeamAware,
                           stats);
}

// Fold one update's commit measurements into the cumulative statistics.
//
// Separate from the per-element attribution because the two answer different
// questions and now have different lifetimes: an update can commit regions
// without any element having changed frame, once moving objects exist.
void record_commit_stats(const CommitStats& cs, std::uint32_t total_us) {
    g_stats.last_regions = cs.regions;
    g_stats.last_bands = cs.bands;
    g_stats.last_compose_us = cs.compose_us;
    g_stats.last_commit_us = cs.commit_us;
    g_stats.last_total_us = total_us;
    if (cs.compose_us > g_stats.max_compose_us) {
        g_stats.max_compose_us = cs.compose_us;
    }
    if (cs.commit_us > g_stats.max_commit_us) {
        g_stats.max_commit_us = cs.commit_us;
    }
    if (total_us > g_stats.max_total_us) {
        g_stats.max_total_us = total_us;
    }
    // R46: per-band and per-region maxima alongside the per-update sum.
    if (cs.max_band_commit_us > g_stats.max_band_commit_us) {
        g_stats.max_band_commit_us = cs.max_band_commit_us;
    }
    if (cs.max_region_commit_us > g_stats.max_region_commit_us) {
        g_stats.max_region_commit_us = cs.max_region_commit_us;
    }
    g_stats.beam_waits += cs.beam_waits;
    g_stats.beam_wait_us += cs.beam_wait_us;
    // Two different worsts, previously conflated: the worst SINGLE band wait,
    // and the worst per-UPDATE total. The figure reported as "worst beam wait"
    // at twelve elements was the second.
    if (cs.max_beam_wait_us > g_stats.max_beam_wait_us) {
        g_stats.max_beam_wait_us = cs.max_beam_wait_us;
    }
    if (cs.beam_wait_us > g_stats.max_update_beam_wait_us) {
        g_stats.max_update_beam_wait_us = cs.beam_wait_us;
    }
}

void ensure_init() {
    if (g_init) {
        return;
    }
    for (int i = 0; i < kEnvElementCount; ++i) {
        const int ix = kIndexOf[i];
        g_el[i].phase.configure(anim_of(ix));
    }
    g_init = true;
    sync_all_layers();
    g_scene.background = &kBackground;
    g_scene.env = g_layer;
    g_scene.env_count = kEnvElementCount;
    g_scene.objects = g_objects;
    // Foreground occlusion is NOT IMPLEMENTED - see SceneState::occlusion.
    // Moving objects therefore draw in front of all scenery.
    g_scene.occlusion = nullptr;
}

}  // namespace

const char* wheel_speed_name(WheelSpeed s) {
    switch (s) {
        case WheelSpeed::kSlow: return "slow";
        case WheelSpeed::kModerate: return "moderate";
        case WheelSpeed::kFast: return "fast";
    }
    return "unknown";
}

std::uint32_t wheel_speed_period_ms(WheelSpeed s) {
    switch (s) {
        case WheelSpeed::kSlow: return kWheelSlowMs;
        case WheelSpeed::kModerate: return kWheelModerateMs;
        case WheelSpeed::kFast: return kWheelFastMs;
    }
    return kWheelModerateMs;
}

std::uint32_t wheel_milli_rpm(std::uint32_t period_ms) {
    if (period_ms == 0) {
        return 0;
    }
    // One revolution is eight loops: the wheel has eightfold rotational
    // symmetry, so 45 degrees returns it to an identical pose.
    const std::uint64_t revolution_ms =
        static_cast<std::uint64_t>(period_ms) * 16ull * 8ull;
    return static_cast<std::uint32_t>(60000ull * 1000ull / revolution_ms);
}

const char* env_element_name(EnvElement e) {
    switch (e) {
        case EnvElement::kE01Wheel: return "E01 waterwheel";
        case EnvElement::kE02Tailrace: return "E02-A tailrace";
        case EnvElement::kE02Wake: return "E02-B downstream wake";
        case EnvElement::kE03Approach: return "E03-A1 approach current";
        case EnvElement::kE03Middle: return "E03-A2 middle current";
        case EnvElement::kE03Outflow: return "E03-A3 lower outflow";
        case EnvElement::kE03Bridge: return "E03-B bridge channel";
        case EnvElement::kE03Pool: return "E03-C pool reflections";
        case EnvElement::kE04Smoke: return "E04 chimney smoke";
        case EnvElement::kE05Willow: return "E05-A willow fronds";
        case EnvElement::kE05Flowers: return "E05-C flowers";
        case EnvElement::kE06ACanopyMain: return "E06-A A1 main foliage";
        case EnvElement::kE06ACanopyTip: return "E06-A A2 outer foliage";
        case EnvElement::kE06ACanopyLower: return "E06-A A3 lower foliage";
    }
    return "unknown";
}

const char* env_element_id(EnvElement e) {
    switch (e) {
        case EnvElement::kE01Wheel: return "e01";
        case EnvElement::kE02Tailrace: return "e02a";
        case EnvElement::kE02Wake: return "e02b";
        case EnvElement::kE03Approach: return "e03a1";
        case EnvElement::kE03Middle: return "e03a2";
        case EnvElement::kE03Outflow: return "e03a3";
        case EnvElement::kE03Bridge: return "e03b";
        case EnvElement::kE03Pool: return "e03c";
        case EnvElement::kE04Smoke: return "e04";
        case EnvElement::kE05Willow: return "e05a";
        case EnvElement::kE05Flowers: return "e05c";
        case EnvElement::kE06ACanopyMain: return "a1";
        case EnvElement::kE06ACanopyTip: return "a2";
        case EnvElement::kE06ACanopyLower: return "a3";
    }
    return "?";
}

const char* env_group_name(EnvGroup g) {
    switch (g) {
        case EnvGroup::kE01: return "E01";
        case EnvGroup::kE02: return "E02";
        case EnvGroup::kE03: return "E03";
        case EnvGroup::kE04: return "E04";
        case EnvGroup::kE05: return "E05";
        case EnvGroup::kE06A: return "E06-A breeze";
        case EnvGroup::kAll: return "all";
    }
    return "?";
}

bool env_in_group(EnvElement e, EnvGroup g) {
    if (g == EnvGroup::kAll) {
        return true;
    }
    switch (e) {
        case EnvElement::kE01Wheel:
            return g == EnvGroup::kE01;
        case EnvElement::kE02Tailrace:
        case EnvElement::kE02Wake:
            return g == EnvGroup::kE02;
        case EnvElement::kE03Approach:
        case EnvElement::kE03Middle:
        case EnvElement::kE03Outflow:
        case EnvElement::kE03Bridge:
        case EnvElement::kE03Pool:
            return g == EnvGroup::kE03;
        case EnvElement::kE04Smoke:
            return g == EnvGroup::kE04;
        case EnvElement::kE05Willow:
        case EnvElement::kE05Flowers:
            return g == EnvGroup::kE05;
        case EnvElement::kE06ACanopyMain:
        case EnvElement::kE06ACanopyTip:
        case EnvElement::kE06ACanopyLower:
            return g == EnvGroup::kE06A;
    }
    return false;
}

// THE COORDINATED BREEZE. See environment.h for why nothing can destroy it.
std::uint32_t env_breeze_offset_ms(EnvElement e) {
    for (int i = 0; i < kE06ACount; ++i) {
        if (kE06AElements[i] == e) {
            return kEntries[entry_index(e)].phase_offset_ms;
        }
    }
    return 0;
}

bool env_breeze_coordinated() {
    ensure_init();
    const AnimPhase& a = g_el[static_cast<int>(kE06AElements[0])].phase.anim();
    for (int i = 1; i < kE06ACount; ++i) {
        const AnimPhase& b = g_el[static_cast<int>(kE06AElements[i])].phase.anim();
        if (b.loop_ms() != a.loop_ms() || b.period_ms != a.period_ms) {
            return false;
        }
    }
    // A3 leads A1 by 500 ms, A1 leads A2 by 500 ms. kE06AElements is in gust
    // order, so each entry's offset must be 500 ms LESS than the one before.
    for (int i = 1; i < kE06ACount; ++i) {
        const std::uint32_t prev =
            g_el[static_cast<int>(kE06AElements[i - 1])].phase.anim().offset_ms;
        const std::uint32_t cur =
            g_el[static_cast<int>(kE06AElements[i])].phase.anim().offset_ms;
        if (prev != cur + 500u) {
            return false;
        }
    }
    return true;
}

// An element whose authored cycle has a resting state. For these, and only for
// these, "the frame did not change" is the designed behaviour rather than a
// stalled clock - which is why the diagnostics report rest separately.
bool env_rests(EnvElement e) {
    ensure_init();
    return g_el[static_cast<int>(e)].phase.anim().rest_hold_ms > 0;
}

// The activation seam M4 will own. Today it is simply enable/disable on the
// smoke element, and the diagnostic commands route through it so that a future
// time-of-day policy replaces a CALLER rather than reaching into the renderer.
// Nothing here consults the RTC, and nothing may: smoke must run whether or not
// the clock is trustworthy.
void env_smoke_set_active(bool on) {
    if (on) {
        env_enable(EnvElement::kE04Smoke);
    } else {
        env_disable(EnvElement::kE04Smoke);
    }
}

bool env_smoke_active() { return env_enabled(EnvElement::kE04Smoke); }

void env_group_enable(EnvGroup g) {
    for (int i = 0; i < kEnvElementCount; ++i) {
        const EnvElement e = static_cast<EnvElement>(i);
        if (env_in_group(e, g)) {
            env_enable(e);
        }
    }
}

void env_group_disable(EnvGroup g) {
    for (int i = 0; i < kEnvElementCount; ++i) {
        const EnvElement e = static_cast<EnvElement>(i);
        if (env_in_group(e, g)) {
            env_disable(e);
        }
    }
}

const char* env_current_timing_name(CurrentTiming t) {
    switch (t) {
        case CurrentTiming::kApproved200: return "200ms approved";
        case CurrentTiming::kExperimental280: return "280ms experiment";
    }
    return "?";
}

void env_set_current_timing(CurrentTiming t) {
    ensure_init();
    g_current_timing = t;
    const std::uint32_t pm = (t == CurrentTiming::kExperimental280)
                                 ? kCurrentExperimentalMs
                                 : kCurrentApprovedMs;
    for (int i = 0; i < kE03CurrentCount; ++i) {
        const int ix = static_cast<int>(kE03Currents[i]);
        // configure() keeps the current frame, so retiming does not restart the
        // currents in step with each other - or with anything else.
        AnimPhase a = g_el[ix].phase.anim();
        a.period_ms = pm;
        g_el[ix].phase.configure(a);
    }
}

CurrentTiming env_current_timing() { return g_current_timing; }

std::uint32_t env_combined_period_ms() {
    ensure_init();
    // LCM of every element's loop, computed rather than written down.
    std::uint64_t acc = 1;
    for (int i = 0; i < kEnvElementCount; ++i) {
        std::uint64_t b = g_el[i].phase.anim().loop_ms();
        if (b == 0) {
            continue;
        }
        std::uint64_t a = acc;
        while (b != 0) {  // gcd
            const std::uint64_t t = a % b;
            a = b;
            b = t;
        }
        acc = acc / a * g_el[i].phase.anim().loop_ms();
    }
    return static_cast<std::uint32_t>(acc);
}

bool env_available(EnvElement e) {
    return kAtlas[static_cast<int>(e)].valid() && kBackground.valid();
}

Rect env_rect(EnvElement e) {
    const int ix = entry_index(e);
    return Rect{kEntries[ix].origin_x, kEntries[ix].origin_y,
                kEntries[ix].frame_width, kEntries[ix].frame_height};
}

std::uint16_t env_frames(EnvElement e) { return kEntries[entry_index(e)].frames; }

std::uint32_t env_flash_bytes(EnvElement e) { return kEntries[entry_index(e)].bytes; }

std::uint32_t env_approved_period_ms(EnvElement e) {
    return kEntries[entry_index(e)].period_ms;
}

std::uint32_t env_period_ms(EnvElement e) {
    ensure_init();
    return g_el[static_cast<int>(e)].phase.anim().period_ms;
}

std::uint32_t env_loop_ms(EnvElement e) {
    ensure_init();
    return static_cast<std::uint32_t>(g_el[static_cast<int>(e)].phase.anim().loop_ms());
}

void env_enable(EnvElement e) {
    ensure_init();
    Element& el = g_el[static_cast<int>(e)];
    el.enabled = true;
    el.phase.resume();
    el.phase.force_redraw();
}

void env_disable(EnvElement e) {
    ensure_init();
    g_el[static_cast<int>(e)].enabled = false;
    sync_layer(static_cast<int>(e));
    // Restore this element's rectangle. Frame 0 is an animation phase, not the
    // still scene, so a disabled element must revert to the approved background.
    //
    // Composed from the shared state rather than from the background alone: with
    // this element disabled there is normally nothing else over its rectangle -
    // the fourteen are disjoint - but a moving object may be sitting there, and
    // restoring the background alone would erase it. The compositor settles that
    // without this function needing to know.
    CommitStats discard;
    commit_scene_region(env_rect(e), discard);
}

bool env_enabled(EnvElement e) {
    ensure_init();
    return g_el[static_cast<int>(e)].enabled;
}

int env_frame(EnvElement e) {
    ensure_init();
    return g_el[static_cast<int>(e)].phase.frame();
}

std::uint32_t env_phase_changes(EnvElement e) {
    ensure_init();
    return g_el[static_cast<int>(e)].phase.changes();
}

std::uint32_t env_phase_skips(EnvElement e) {
    ensure_init();
    return g_el[static_cast<int>(e)].phase.skips();
}

int env_logical_phase(EnvElement e) {
    ensure_init();
    return g_el[static_cast<int>(e)].phase.phase();
}

std::uint16_t env_source_frames(EnvElement e) {
    return kEntries[entry_index(e)].source_frames;
}

std::uint16_t env_sequence_steps(EnvElement e) {
    return kEntries[entry_index(e)].steps;
}

std::uint32_t env_rest_hold_ms(EnvElement e) {
    ensure_init();
    return g_el[static_cast<int>(e)].phase.anim().rest_hold_ms;
}

std::uint32_t env_phase_offset_ms(EnvElement e) {
    ensure_init();
    return g_el[static_cast<int>(e)].phase.anim().offset_ms;
}

std::uint32_t env_avoided_redraws(EnvElement e) {
    ensure_init();
    return g_el[static_cast<int>(e)].phase.avoided();
}

std::uint32_t env_dedup_saved_bytes(EnvElement e) {
    const Entry& en = kEntries[entry_index(e)];
    if (en.source_frames <= en.frames) {
        return 0;
    }
    return static_cast<std::uint32_t>(en.source_frames - en.frames) *
           static_cast<std::uint32_t>(en.frame_width) *
           static_cast<std::uint32_t>(en.frame_height) * 2u;
}

bool env_paused(EnvElement e) {
    ensure_init();
    return g_el[static_cast<int>(e)].phase.paused();
}

void env_pause(EnvElement e) {
    ensure_init();
    g_el[static_cast<int>(e)].phase.pause();
}

void env_resume(EnvElement e) {
    ensure_init();
    g_el[static_cast<int>(e)].phase.resume();
    g_el[static_cast<int>(e)].phase.force_redraw();
}

void env_hold(EnvElement e, int frame) {
    ensure_init();
    g_el[static_cast<int>(e)].phase.hold(frame);
    g_el[static_cast<int>(e)].phase.force_redraw();
}

void env_enable_all() {
    for (int i = 0; i < kEnvElementCount; ++i) {
        env_enable(static_cast<EnvElement>(i));
    }
}

void env_disable_all() {
    for (int i = 0; i < kEnvElementCount; ++i) {
        env_disable(static_cast<EnvElement>(i));
    }
}

void env_pause_all() {
    for (int i = 0; i < kEnvElementCount; ++i) {
        env_pause(static_cast<EnvElement>(i));
    }
}

void env_resume_all() {
    for (int i = 0; i < kEnvElementCount; ++i) {
        env_resume(static_cast<EnvElement>(i));
    }
}

void env_restore_defaults() {
    ensure_init();
    g_wheel_speed = WheelSpeed::kModerate;
    g_current_timing = CurrentTiming::kApproved200;
    for (int i = 0; i < kEnvElementCount; ++i) {
        const int ix = kIndexOf[i];
        g_el[i].phase.configure(anim_of(ix));
        g_el[i].phase.resume();
        g_el[i].phase.force_redraw();
    }
}

void env_set_wheel_speed(WheelSpeed s) {
    ensure_init();
    g_wheel_speed = s;
    // configure() keeps the current frame, so changing speed does not lurch the
    // wheel back to frame 0.
    AnimPhase a = g_el[static_cast<int>(EnvElement::kE01Wheel)].phase.anim();
    a.period_ms = wheel_speed_period_ms(s);
    g_el[static_cast<int>(EnvElement::kE01Wheel)].phase.configure(a);
}

WheelSpeed env_wheel_speed() { return g_wheel_speed; }

const EnvStats& env_stats() { return g_stats; }

void env_reset_stats() { g_stats = EnvStats{}; }

int env_tick(std::uint64_t now_ms) {
    ensure_init();
    ++g_stats.updates;

    const std::uint32_t t_start = time_us_32();
    CommitStats cs;
    int drawn = 0;
    int forced = 0;
    int natural = 0;
    std::uint32_t dirty_px = 0;
    std::uint32_t forced_px = 0;
    std::uint32_t natural_px = 0;

    // ONE DIRTY LIST FOR THE WHOLE UPDATE - E06-B.1 §5.
    //
    // Before this, each element committed its own rectangle the moment its phase
    // changed. That is correct ONLY because all 66 element-rectangle pairs are
    // disjoint, so no pixel ever had two owners in one update. A moving object
    // breaks that immediately: a butterfly over the waterwheel puts two owners
    // in one region, and two independent commits would write the shared pixels
    // twice - which is the M0-F blink defect, with the half-finished state
    // exposed to a scanout that never stops.
    //
    // So: PHASE first, for every element, into one list. Then COMMIT the merged
    // regions, each composed complete and written once.
    //
    // For the fourteen-element environment with no moving objects the merge is a
    // no-op - the rectangles are disjoint, asserted at compile time - so the
    // region count, the band count and the dirty area are IDENTICAL to the
    // previous implementation's. That is what makes this refactor comparable to
    // the accepted baseline rather than a new measurement.
    DirtyList dirty;
    int before_merge = 0;

    for (int i = 0; i < kEnvElementCount; ++i) {
        const EnvElement e = static_cast<EnvElement>(i);
        Element& el = g_el[i];
        if (!el.enabled || !env_available(e)) {
            continue;
        }
        // Cheap when nothing changed, which is most updates: one 64-bit divide
        // and a comparison per element. No region is marked and no pixel moves.
        //
        // For a sequenced element this is also where RESTING COSTS NOTHING. A
        // logical phase transition whose runtime frame equals the one already
        // displayed returns false here, so the rectangle is not recomposed and
        // not written. The tracker counts those separately - they are the
        // mechanism's return, and `env status` reports them.
        const std::uint32_t before = el.phase.avoided();
        const PhaseTracker::Advance why = el.phase.advance_reason(now_ms);
        if (why == PhaseTracker::Advance::kNone) {
            g_stats.avoided += el.phase.avoided() - before;
            continue;
        }
        // The element's new frame becomes visible to the compositor here, and
        // its rectangle becomes dirty. Nothing is drawn yet.
        sync_layer(i);
        const Rect r = env_rect(e);
        dirty.add(r);
        ++before_merge;
        const std::uint32_t px =
            static_cast<std::uint32_t>(r.w) * static_cast<std::uint32_t>(r.h);
        dirty_px += px;
        if (why == PhaseTracker::Advance::kForced) {
            ++forced; forced_px += px;
        } else {
            ++natural; natural_px += px;
        }
        ++drawn;
    }

    // Moving objects contribute their PREVIOUS and CURRENT bounds, plus the
    // rectangles vacated by anything despawned since the last update. The
    // previous bounds are the erase mechanism; dropping one leaves a trail.
    int obj_rects = 0;
    if (g_objects != nullptr) {
        // EVERY ACTIVE SLOT, not draw_order(). draw_order() returns only the
        // VISIBLE objects, and an object that has just been hidden is precisely
        // the one whose previous rectangle must be recomposed to erase it - so
        // collecting from the draw order would leave a hidden sprite on the
        // panel forever.
        for (int k = 0; k < kMaxMovingObjects; ++k) {
            if (!g_objects->slot_active(k)) {
                continue;
            }
            const MovingObject& o = g_objects->at(k);
            // ONLY IF SOMETHING ABOUT IT CHANGED. A parked sprite's `prev`
            // equals its `cur`, so adding it unconditionally would make its
            // rectangle dirty on every single update - a continuous redraw of
            // something that is not changing. Sub-pixel motion that crossed no
            // pixel boundary counts as unchanged, because it produces the
            // identical pixels.
            if (!o.needs_redraw) {
                continue;
            }
            if (!o.prev.empty()) {
                dirty.add(o.prev);
                ++before_merge;
                ++obj_rects;
            }
            if (!o.cur.empty() && !(o.cur == o.prev)) {
                dirty.add(o.cur);
                ++before_merge;
                ++obj_rects;
            }
        }
        for (int k = 0; k < g_objects->despawned_count(); ++k) {
            dirty.add(g_objects->despawned_bounds(k));
            ++before_merge;
            ++obj_rects;
        }
    }

    if (dirty.count() == 0) {
        // Nothing was written, so the "last" figures must say so rather than
        // keep reporting the previous update's. A reader sampling these every
        // tick would otherwise see a stale region count forever.
        g_stats.last_regions = 0;
        g_stats.last_bands = 0;
        g_stats.last_regions_before_merge = 0;
        g_stats.last_obj_regions = 0;
        g_stats.last_merged_px = 0;
        g_stats.last_dirty_px = 0;
        return 0;
    }

    // COMMIT. Each merged region once, composed complete.
    for (int k = 0; k < dirty.count(); ++k) {
        commit_scene_region(dirty.at(k), cs);
    }

    const std::uint32_t total = time_us_32() - t_start;

    // Region bookkeeping, separate from the element attribution above. With no
    // moving objects these are equal; with them, `merged` is what was actually
    // written and `before_merge` is what was asked for.
    g_stats.last_regions_before_merge = static_cast<std::uint32_t>(before_merge);
    if (static_cast<std::uint32_t>(before_merge) > g_stats.max_regions_before_merge) {
        g_stats.max_regions_before_merge = static_cast<std::uint32_t>(before_merge);
    }
    g_stats.last_obj_regions = static_cast<std::uint32_t>(obj_rects);
    if (static_cast<std::uint32_t>(obj_rects) > g_stats.max_obj_regions) {
        g_stats.max_obj_regions = static_cast<std::uint32_t>(obj_rects);
    }
    g_stats.last_merged_px = static_cast<std::uint32_t>(dirty.total_area());
    if (g_stats.last_merged_px > g_stats.max_merged_px) {
        g_stats.max_merged_px = g_stats.last_merged_px;
    }
    if (static_cast<std::uint32_t>(dirty.count()) > g_stats.max_merged_regions) {
        g_stats.max_merged_regions = static_cast<std::uint32_t>(dirty.count());
    }
    // OVERFLOW IS DETECTABLE, NOT CORRUPTING. A full list widens an existing
    // region rather than dropping one, so the update gets bigger and never
    // incorrect - but a benchmark that silently did more work than a well-sized
    // list would is a benchmark measuring the wrong thing. See §7 and R38.
    if (dirty.overflowed()) {
        ++g_stats.dirty_overflows;
    }
    if (!dirty.disjoint()) {
        ++g_stats.dirty_not_disjoint;  // must stay zero; add() maintains it
    }

    record_commit_stats(cs, total);

    if (drawn == 0) {
        // Only moving objects moved. Everything below attributes ELEMENT draws,
        // of which there were none - but the commit happened and is recorded.
        return 0;
    }

    ++g_stats.updates_drawn;
    if (drawn >= 2) {
        ++g_stats.multi_change;
    }
    if (static_cast<std::uint32_t>(drawn) > g_stats.max_simultaneous) {
        g_stats.max_simultaneous = static_cast<std::uint32_t>(drawn);
    }
    if (drawn == kEnvElementCount) {
        ++g_stats.all_change;
    }
    // FORCED against NATURAL. `env on` forces all fourteen in one update and
    // produces exactly the figure a natural alignment would, so the two are
    // counted apart - max_natural_dirty_px is the one the performance analysis
    // wants. See EnvStats in environment.h.
    g_stats.forced_draws += static_cast<std::uint32_t>(forced);
    g_stats.natural_draws += static_cast<std::uint32_t>(natural);
    if (forced > 0) {
        ++g_stats.forced_updates;
    }
    if (natural == kEnvElementCount) {
        ++g_stats.natural_all_change;
    }
    if (static_cast<std::uint32_t>(natural) > g_stats.max_natural_simultaneous) {
        g_stats.max_natural_simultaneous = static_cast<std::uint32_t>(natural);
    }
    if (forced_px > g_stats.max_forced_dirty_px) {
        g_stats.max_forced_dirty_px = forced_px;
    }
    if (natural_px > g_stats.max_natural_dirty_px) {
        g_stats.max_natural_dirty_px = natural_px;
    }
    g_stats.last_dirty_px = dirty_px;
    if (dirty_px > g_stats.max_dirty_px) {
        g_stats.max_dirty_px = dirty_px;
    }
    return drawn;
}

void env_redraw(EnvElement e) {
    ensure_init();
    if (!env_available(e)) {
        return;
    }
    sync_layer(static_cast<int>(e));
    CommitStats cs;
    commit_scene_region(env_rect(e), cs);
}

void env_attach_objects(const MovingObjectPool* pool) {
    ensure_init();
    g_objects = pool;
    g_scene.objects = pool;
}

const MovingObjectPool* env_attached_objects() {
    ensure_init();
    return g_objects;
}

const SceneState& env_scene_state() {
    ensure_init();
    sync_all_layers();
    return g_scene;
}

void env_commit_region(const Rect& region) {
    ensure_init();
    sync_all_layers();
    CommitStats cs;
    commit_scene_region(region, cs);
}

int env_layers_over(const Rect& region) {
    ensure_init();
    sync_all_layers();
    return env_layers_intersecting(region, g_layer, kEnvElementCount);
}

}  // namespace fb
}  // namespace lumen
