// SPDX-License-Identifier: MIT
#include "firmware/diagnostics/traveler.h"

#include "pico/time.h"

#include "firmware/renderer/environment.h"

#include "candidate_b/assets_generated.h"

namespace lumen {
namespace diag {
namespace {

using assets::candidate_b::Entry;
using assets::candidate_b::kBlob;
using assets::candidate_b::kEntries;
using assets::candidate_b::kEntryCount;

// The production atlas, located by NAME rather than by index, so adding an
// asset to the manifest cannot silently point this at the wrong entry.
constexpr int find_entry(const char* want) {
    for (int i = 0; i < kEntryCount; ++i) {
        const char* a = kEntries[i].name;
        const char* b = want;
        while (*a && *a == *b) {
            ++a;
            ++b;
        }
        if (*a == '\0' && *b == '\0') {
            return i;
        }
    }
    return -1;
}

constexpr int kAtlasIndex = find_entry("ch02_traveler_walk");
static_assert(kAtlasIndex >= 0,
              "the CH02 Traveler atlas is not in the generated asset table");

// The approved geometry, asserted against the generated record rather than
// restated. A change to the artwork that altered any of these would fail the
// build instead of rendering wrongly.
static_assert(kEntries[kAtlasIndex].width == 128 &&
              kEntries[kAtlasIndex].height == 432,
              "CH02 atlas must be 128x432");
static_assert(kEntries[kAtlasIndex].frame_width == 32 &&
              kEntries[kAtlasIndex].frame_height == 48,
              "CH02 frames must be 32x48 native");
static_assert(kEntries[kAtlasIndex].frames == 9,
              "CH02 must have 9 rows: one idle plus eight walks");
static_assert(kEntries[kAtlasIndex].directions == 4,
              "CH02 must have four authored directions");
static_assert(kEntries[kAtlasIndex].mirror_left == 0,
              "CH02 directions are independently authored; mirroring is "
              "declarable but UNIMPLEMENTED in the renderer");
static_assert(kEntries[kAtlasIndex].anchor_x == 16 &&
              kEntries[kAtlasIndex].anchor_y == 46,
              "CH02 rendering anchor must be [16, 46]");
static_assert(kEntries[kAtlasIndex].is_rgb565 == 0,
              "CH02 is indexed8 with a transparency key");
static_assert(kEntries[kAtlasIndex].logical_scale == 1,
              "CH02 is authored at native resolution");
static_assert(kRowsPerDirection == kEntries[kAtlasIndex].frames,
              "character_walk.h and the atlas disagree about rows per direction");

constexpr int kAnchorX = 16;
constexpr int kAnchorY = 46;
// The depth-sorting reference. For a ground character it coincides with the
// visual anchor's row - both are the feet - and it is still carried separately,
// because for a flyer they differ and conflating them is the defect the
// importer's foot_anchor warning is about.
constexpr int kDepthRow = kAnchorY;

AssetImage make_atlas() {
    const Entry& e = kEntries[kAtlasIndex];
    AssetImage img;
    img.data = kBlob + e.offset;
    img.width = e.width;
    img.height = e.height;
    img.format = AssetFormat::kIndexed8;
    img.palette = assets::candidate_b::kCh02TravelerWalkPalette;
    img.palette_size = assets::candidate_b::kCh02TravelerWalkPaletteSize;
    img.transparent_index = 0;   // the magenta key, 0xF81F
    img.scale = e.logical_scale;
    return img;
}

const AssetImage& atlas() {
    static const AssetImage img = make_atlas();
    return img;
}

// --- the routes ----------------------------------------------------------
//
// Anchor coordinates, verified in tools/ch02_diagrams.py: no anchor position on
// water, vegetation or dark structure, and no sprite position off the panel.

struct Segment {
    int x0, y0, x1, y1;        // anchor start and end
    std::uint32_t dwell_ms;    // idle pause on arrival
};

// Route A - the art agent's illustrative route, independently assessed.
// Diagonal travel with a dominant facing, which is what the hysteresis is for.
constexpr Segment kRouteA[] = {
    {270, 281, 275, 295, 600},
    {275, 295, 315, 309, 600},
    {315, 309, 275, 295, 600},
    {275, 295, 270, 283, 600},
};

// Route B - the animated-background restore test. Straight, slow-phased, and
// deliberately over two animated rectangles.
constexpr Segment kRouteB[] = {
    {129, 434, 199, 434, 800},
    {199, 434, 129, 434, 800},
};

// Route C - CH02-P2's DEPTH SWEEP. Extracted by breadth-first search over
// anchor positions that are clean at ALL THREE extreme sprite sizes, then
// simplified by line-of-sight until no waypoint could be removed without the
// bypass crossing something. Every one is load-bearing: the route threads a
// narrow corridor from the cottage down across the village to the foreground.
//
// Verified: 392 anchor positions, ZERO on water, vegetation or dark structure,
// nothing off-panel at 42, 48 or 54 px tall, y 210..470 - 261 rows, which the
// provisional curve maps to 44..54 px and 11 of the 13 distinct heights.
//
// The sprite overlaps `e05_flowers` for 14 positions near the end, which is
// welcome: it means the restore is exercised at a NON-UNITY scale.
constexpr Segment kRouteC[] = {
    {300, 210, 305, 250, 250}, {305, 250, 322, 277, 250},
    {322, 277, 325, 292, 200}, {325, 292, 325, 295, 150},
    {325, 295, 324, 299, 150}, {324, 299, 361, 342, 250},
    {361, 342, 319, 346, 250}, {319, 346, 318, 347, 150},
    {318, 347, 306, 351, 200}, {306, 351, 235, 368, 250},
    {235, 368, 234, 369, 150}, {234, 369, 212, 387, 250},
    {212, 387, 211, 394, 200}, {211, 394, 199, 436, 250},
    {199, 436, 246, 470, 600},
    // and back, so the sweep repeats without a teleport
    {246, 470, 199, 436, 250}, {199, 436, 211, 394, 250},
    {211, 394, 212, 387, 200}, {212, 387, 234, 369, 250},
    {234, 369, 235, 368, 150}, {235, 368, 306, 351, 250},
    {306, 351, 318, 347, 200}, {318, 347, 319, 346, 150},
    {319, 346, 361, 342, 250}, {361, 342, 324, 299, 250},
    {324, 299, 325, 295, 150}, {325, 295, 325, 292, 150},
    {325, 292, 322, 277, 200}, {322, 277, 305, 250, 250},
    {305, 250, 300, 210, 600},
};

// The showcase: four VERIFIED standing positions at representative depths,
// cycled with a long dwell so the sizes can be compared directly. Each one's
// sprite is clear of every animated rectangle at every size, so nothing in the
// comparison is moving except the character's own idle pose.
//
//   far    (307, 209)  the upper path  -> 43 px
//   door   (282, 246)  the MEASURED unity depth -> 48 px, the authored size
//   middle (327, 348)  the village path -> 51 px
//   near   (213, 464)  the foreground path -> 54 px
constexpr Segment kShowcase[] = {
    {307, 209, 307, 209, 2500},
    {282, 246, 282, 246, 2500},
    {327, 348, 327, 348, 2500},
    {213, 464, 213, 464, 2500},
};

constexpr int kRouteACount = static_cast<int>(sizeof(kRouteA) / sizeof(kRouteA[0]));
constexpr int kRouteBCount = static_cast<int>(sizeof(kRouteB) / sizeof(kRouteB[0]));
constexpr int kRouteCCount = static_cast<int>(sizeof(kRouteC) / sizeof(kRouteC[0]));
constexpr int kShowcaseCount = static_cast<int>(sizeof(kShowcase) / sizeof(kShowcase[0]));

MovingObjectPool g_pool;
CharacterWalk g_walk;
TravRoute g_route = TravRoute::kNone;
TravStats g_stats;
int g_slot = -1;
int g_seg = 0;
std::uint32_t g_dwell_us = 0;
bool g_dwelling = false;
int g_fps = 30;
std::uint64_t g_start_us = 0;
std::uint64_t g_next_due_us = 0;
std::uint32_t g_env_skip_base = 0;
std::uint32_t g_overflow_base = 0;
bool g_init = false;

WalkConfig g_cfg{};
Perspective g_persp;
PerspectiveConfig g_pcfg{};
int g_fixed_h = 0;

const Segment* route_table(TravRoute r, int* n) {
    switch (r) {
        case TravRoute::kA: *n = kRouteACount; return kRouteA;
        case TravRoute::kB: *n = kRouteBCount; return kRouteB;
        case TravRoute::kC: *n = kRouteCCount; return kRouteC;
        case TravRoute::kShowcase: *n = kShowcaseCount; return kShowcase;
        case TravRoute::kNone: break;
    }
    *n = 0;
    return nullptr;
}

std::uint32_t total_env_skips() {
    std::uint32_t n = 0;
    for (int i = 0; i < fb::kEnvElementCount; ++i) {
        n += fb::env_phase_skips(static_cast<fb::EnvElement>(i));
    }
    return n;
}

constexpr std::int32_t fx(int px) { return px * kObjOne; }

void apply_config() {
    g_walk.configure(g_cfg);
}

void ensure_init() {
    if (g_init) {
        return;
    }
    // The initial projections from the brief. NOT approved speeds.
    g_cfg = WalkConfig{};
    g_cfg.cycle_ms = 1200;
    g_cfg.stride_px[static_cast<int>(Facing::kDown)] = 14;
    g_cfg.stride_px[static_cast<int>(Facing::kLeft)] = 40;
    g_cfg.stride_px[static_cast<int>(Facing::kRight)] = 40;
    g_cfg.stride_px[static_cast<int>(Facing::kUp)] = 12;
    g_cfg.hysteresis_q8 = 3 * kObjOne;
    apply_config();
    // Perspective OFF by default: the shipped behaviour is the CH02 pilot the
    // owner is already running, and the comparison is one command away.
    g_pcfg = PerspectiveConfig{};
    g_pcfg.enabled = false;
    g_persp.configure(g_pcfg);
    g_fixed_h = 0;
    g_init = true;
}

// Drive the walk towards the current segment's end. Velocity is a vector, with
// magnitude set by the DOMINANT facing's reference speed, so a diagonal segment
// keeps the 1,200 ms cadence rather than inheriting one axis's speed.
void aim_at_segment() {
    int n = 0;
    const Segment* t = route_table(g_route, &n);
    if (t == nullptr || n == 0) {
        return;
    }
    const Segment& s = t[g_seg];
    const int dx = s.x1 - g_walk.px();
    const int dy = s.y1 - g_walk.py();
    const int adx = dx < 0 ? -dx : dx;
    const int ady = dy < 0 ? -dy : dy;
    if (adx == 0 && ady == 0) {
        g_walk.set_velocity(0, 0);
        return;
    }
    const Facing dom = (adx >= ady) ? (dx > 0 ? Facing::kRight : Facing::kLeft)
                                    : (dy > 0 ? Facing::kDown : Facing::kUp);
    const std::int32_t speed = g_walk.reference_speed(dom);
    // Scale the components so the dominant axis moves at `speed`.
    const int major = adx >= ady ? adx : ady;
    const std::int32_t vx = static_cast<std::int32_t>(
        (static_cast<std::int64_t>(speed) * dx) / major);
    const std::int32_t vy = static_cast<std::int32_t>(
        (static_cast<std::int64_t>(speed) * dy) / major);
    g_walk.set_velocity(vx, vy);
}

bool reached_segment_end() {
    int n = 0;
    const Segment* t = route_table(g_route, &n);
    if (t == nullptr) {
        return false;
    }
    const Segment& s = t[g_seg];
    // Within one pixel: the anchor is integer and the position is 8.8, so
    // demanding exactness would overshoot forever.
    const int dx = s.x1 - g_walk.px();
    const int dy = s.y1 - g_walk.py();
    return (dx * dx + dy * dy) <= 1;
}

void seed_route() {
    int n = 0;
    const Segment* t = route_table(g_route, &n);
    g_seg = 0;
    g_dwelling = false;
    g_dwell_us = 0;
    if (t == nullptr || n == 0) {
        return;
    }
    // Face along the first segment from the outset, so the pilot does not open
    // with a turn.
    const Segment& s = t[0];
    const int adx = (s.x1 - s.x0) < 0 ? -(s.x1 - s.x0) : (s.x1 - s.x0);
    const int ady = (s.y1 - s.y0) < 0 ? -(s.y1 - s.y0) : (s.y1 - s.y0);
    const Facing face = (adx >= ady) ? ((s.x1 > s.x0) ? Facing::kRight : Facing::kLeft)
                                     : ((s.y1 > s.y0) ? Facing::kDown : Facing::kUp);
    g_walk.reset(fx(s.x0), fx(s.y0), face);
    g_slot = g_pool.spawn(&atlas(), 32, 48, ObjLayer::kCharacter,
                          fx(s.x0), fx(s.y0), kAnchorX, kAnchorY, kDepthRow);
    if (g_slot >= 0) {
        g_pool.set_cell(g_slot, static_cast<int>(face), kIdleRow);
    }
    aim_at_segment();
}

}  // namespace

const char* trav_route_id(TravRoute r) {
    switch (r) {
        case TravRoute::kNone: return "-";
        case TravRoute::kA: return "A";
        case TravRoute::kB: return "B";
        case TravRoute::kC: return "C";
        case TravRoute::kShowcase: return "S";
    }
    return "?";
}

const char* trav_route_name(TravRoute r) {
    switch (r) {
        case TravRoute::kNone: return "no Traveler";
        case TravRoute::kA: return "four directions, clear of every animated rectangle";
        case TravRoute::kB: return "sprite over the flowers and the pool";
        case TravRoute::kC: return "DEPTH SWEEP - far to near and back, 261 rows";
        case TravRoute::kShowcase: return "four standing depths: far, door, middle, near";
    }
    return "unknown";
}

const char* trav_route_purpose(TravRoute r) {
    switch (r) {
        case TravRoute::kNone:
            return "the fourteen-element environment exactly as accepted";
        case TravRoute::kA:
            return "walking, idling and turning in all four directions. Its "
                   "sprite never overlaps an animated element, so a trail here "
                   "is a previous-bounds defect and nothing else";
        case TravRoute::kB:
            return "THE RESTORE TEST. The anchor stays on garden ground while "
                   "the 32x48 sprite overlaps e05_flowers at every position and "
                   "e03_c_pool at most of them - so a frozen flower or pool "
                   "patch would be visible, and the sprite rectangle is plainly "
                   "not the ground footprint";
        case TravRoute::kC:
            return "THE PERSPECTIVE DEMONSTRATION. 16 verified waypoints from "
                   "y 210 to y 470 - 261 rows of depth, 11 of the 13 distinct "
                   "heights - with ZERO anchor positions on water, vegetation "
                   "or dark structure at any of the three extreme sizes. Walk "
                   "it with `trav persp off` and again with it on";
        case TravRoute::kShowcase:
            return "four VERIFIED standing depths, cycled with a long dwell so "
                   "the sizes can be compared directly. The second is the "
                   "cottage door's threshold - the one MEASURED calibration "
                   "point, where the character is drawn at its authored 32x48";
    }
    return "";
}

TravRoute trav_route_from_letter(char c) {
    if (c == 'a' || c == 'A') {
        return TravRoute::kA;
    }
    if (c == 'b' || c == 'B') {
        return TravRoute::kB;
    }
    if (c == 'c' || c == 'C') {
        return TravRoute::kC;
    }
    if (c == 's' || c == 'S') {
        return TravRoute::kShowcase;
    }
    return TravRoute::kNone;
}

bool trav_available() { return kAtlasIndex >= 0 && kEntries[kAtlasIndex].bytes > 0; }

void trav_select(TravRoute r) {
    ensure_init();

    // Remove whatever is there and restore the rectangle it vacated, so
    // switching routes cannot leave a character behind.
    g_pool.begin_update();
    if (g_slot >= 0) {
        g_pool.despawn(g_slot);
        g_slot = -1;
    }
    for (int i = 0; i < g_pool.despawned_count(); ++i) {
        fb::env_commit_region(g_pool.despawned_bounds(i));
    }
    g_pool.clear();

    g_route = r;
    g_stats = TravStats{};
    g_stats.requested_fps = static_cast<std::uint32_t>(g_fps);
    g_env_skip_base = total_env_skips();
    g_overflow_base = fb::env_stats().dirty_overflows;
    g_start_us = time_us_64();
    g_next_due_us = g_start_us;

    // Attached unconditionally, including for kNone: a detached pool and an
    // empty one must produce the identical scene.
    g_persp.reset();
    fb::env_attach_objects(&g_pool);
    seed_route();
    if (g_slot >= 0) {
        fb::env_commit_region(g_pool.at(g_slot).cur);
    }
}

TravRoute trav_current() { return g_route; }

void trav_reset() { trav_select(g_route); }

void trav_set_fps(int fps) {
    g_fps = fps < 0 ? 0 : fps;
    g_stats.requested_fps = static_cast<std::uint32_t>(g_fps);
    g_next_due_us = time_us_64();
}
int trav_fps() { return g_fps; }

void trav_set_stride(Facing f, int px) {
    ensure_init();
    if (px <= 0) {
        return;
    }
    g_cfg.stride_px[static_cast<int>(f)] = px;
    apply_config();
}
int trav_stride(Facing f) {
    ensure_init();
    return g_cfg.stride_px[static_cast<int>(f)];
}

void trav_set_cycle_ms(std::uint32_t ms) {
    ensure_init();
    if (ms == 0) {
        return;
    }
    g_cfg.cycle_ms = ms;
    apply_config();
}
std::uint32_t trav_cycle_ms() {
    ensure_init();
    return g_cfg.cycle_ms;
}

void trav_set_hysteresis_px(int px) {
    ensure_init();
    if (px < 0) {
        return;
    }
    g_cfg.hysteresis_q8 = px * kObjOne;
    apply_config();
}
int trav_hysteresis_px() {
    ensure_init();
    return g_cfg.hysteresis_q8 / kObjOne;
}

void trav_restore_projected() {
    ensure_init();
    g_cfg.cycle_ms = 1200;
    g_cfg.stride_px[static_cast<int>(Facing::kDown)] = 14;
    g_cfg.stride_px[static_cast<int>(Facing::kLeft)] = 40;
    g_cfg.stride_px[static_cast<int>(Facing::kRight)] = 40;
    g_cfg.stride_px[static_cast<int>(Facing::kUp)] = 12;
    g_cfg.hysteresis_q8 = 3 * kObjOne;
    apply_config();
}

void trav_perspective_enable(bool on) {
    ensure_init();
    g_pcfg.enabled = on;
    g_persp.configure(g_pcfg);
    g_fixed_h = 0;
}
bool trav_perspective_on() {
    ensure_init();
    return g_pcfg.enabled;
}

void trav_set_height_range(int min_h, int max_h) {
    ensure_init();
    if (min_h < 8 || max_h < min_h || max_h > 96) {
        return;
    }
    g_pcfg.min_height = min_h;
    g_pcfg.max_height = max_h;
    g_persp.configure(g_pcfg);
}
int trav_min_height() { ensure_init(); return g_pcfg.min_height; }
int trav_max_height() { ensure_init(); return g_pcfg.max_height; }

void trav_set_depth_points(int far_y, int near_y, int unity_y) {
    ensure_init();
    if (near_y <= far_y || far_y < 0 || near_y > 479) {
        return;
    }
    g_pcfg.far_y = far_y;
    g_pcfg.near_y = near_y;
    g_pcfg.unity_y = unity_y;
    g_persp.configure(g_pcfg);
}
int trav_far_y() { ensure_init(); return g_pcfg.far_y; }
int trav_near_y() { ensure_init(); return g_pcfg.near_y; }
int trav_unity_y() { ensure_init(); return g_pcfg.unity_y; }

void trav_set_scale_hysteresis(int rows) {
    ensure_init();
    if (rows < 0 || rows > 40) {
        return;
    }
    g_pcfg.hysteresis_rows = rows;
    g_persp.configure(g_pcfg);
}
int trav_scale_hysteresis() { ensure_init(); return g_pcfg.hysteresis_rows; }

void trav_set_fixed_height(int h) {
    ensure_init();
    if (h != 0 && (h < 8 || h > 96)) {
        return;
    }
    g_fixed_h = h;
}
int trav_fixed_height() { ensure_init(); return g_fixed_h; }

void trav_perspective_defaults() {
    ensure_init();
    g_pcfg = PerspectiveConfig{};
    g_pcfg.enabled = false;
    g_persp.configure(g_pcfg);
    g_fixed_h = 0;
}

const Perspective& trav_perspective() { ensure_init(); return g_persp; }

int trav_displayed_height() {
    ensure_init();
    if (g_slot >= 0 && g_pool.at(g_slot).dest_h > 0) {
        return g_pool.at(g_slot).dest_h;
    }
    return kCharSrcHeight;
}
int trav_displayed_width() {
    ensure_init();
    if (g_slot >= 0 && g_pool.at(g_slot).dest_w > 0) {
        return g_pool.at(g_slot).dest_w;
    }
    return kCharSrcWidth;
}
int trav_displayed_percent() {
    ensure_init();
    return g_persp.percent_of_authored(trav_displayed_height());
}

const CharacterWalk& trav_walk() { return g_walk; }
const MovingObjectPool& trav_pool() { return g_pool; }
int trav_slot() { return g_slot; }
int trav_segment() { return g_seg; }
int trav_segment_count() {
    int n = 0;
    route_table(g_route, &n);
    return n;
}

int trav_step(std::uint64_t now_us) {
    ensure_init();
    if (g_route == TravRoute::kNone || g_slot < 0) {
        return -1;
    }

    // PACING, ENFORCED - the same contract as the moving-object mode. A step
    // that is not due does not run, and one that became due while the previous
    // was still running is a missed deadline rather than an absorbed one.
    std::uint32_t dt_us = 0;
    if (g_fps > 0) {
        if (now_us < g_next_due_us) {
            return -1;
        }
        const std::uint64_t period = 1000000ull / static_cast<std::uint32_t>(g_fps);
        const std::uint64_t late = now_us - g_next_due_us;
        if (late >= period) {
            ++g_stats.missed_deadlines;
            if (late > g_stats.worst_overrun_us) {
                g_stats.worst_overrun_us = static_cast<std::uint32_t>(late);
            }
            g_next_due_us = now_us + period;
        } else {
            g_next_due_us += period;
        }
        dt_us = static_cast<std::uint32_t>(period);
    } else {
        dt_us = 33333;   // unpaced comparison only
    }

    const std::uint32_t t0 = time_us_32();

    int n = 0;
    const Segment* t = route_table(g_route, &n);

    // 1. Route logic. Dwelling is an IDLE PERIOD, not a pause in the
    //    simulation: the walk still advances, with zero velocity, so it
    //    settles to idle through the same path a real stop would.
    if (g_dwelling) {
        g_walk.set_velocity(0, 0);
        g_dwell_us += dt_us;
        if (g_dwell_us >= t[g_seg].dwell_ms * 1000u) {
            g_dwelling = false;
            g_dwell_us = 0;
            const int prev = g_seg;
            g_seg = (g_seg + 1) % n;
            if (g_seg == 0 && prev == n - 1) {
                ++g_stats.laps;
            }
            aim_at_segment();
        }
    } else {
        aim_at_segment();
        if (reached_segment_end()) {
            g_dwelling = true;
            g_dwell_us = 0;
            ++g_stats.idle_periods;
            g_walk.set_velocity(0, 0);
        }
    }

    // 2. Locomotion, from the real elapsed interval.
    g_pool.begin_update();
    g_walk.advance(dt_us);

    // 3. PERSPECTIVE. The displayed height comes from the ground-contact Y,
    //    and the SAME scale is handed to locomotion - once - so the screen
    //    speed shrinks with distance while the cadence does not.
    //
    //    The order matters: the scale is applied to the walk BEFORE advancing
    //    it, which happened in step 2, so it is read here from the position the
    //    character is at NOW and used for the NEXT advance. Using it both ways
    //    in one update would double-apply it.
    int dest_h = kCharSrcHeight;
    if (g_fixed_h > 0) {
        // FIXED-SCALE COMPARISON: hold one size and walk the same route.
        dest_h = g_fixed_h;
    } else if (g_pcfg.enabled) {
        dest_h = g_persp.displayed_height(g_walk.py());
    }
    const int dest_w = perspective_width_for(dest_h);
    g_walk.set_perspective_scale((dest_h * kObjOne) / kCharSrcHeight);

    g_pool.set_position(g_slot, g_walk.pool_x(), g_walk.pool_y());
    g_pool.set_cell(g_slot, static_cast<int>(g_walk.facing()), g_walk.row());
    if (dest_h == kCharSrcHeight && dest_w == kCharSrcWidth) {
        // The authored size: 0,0 takes the UNSCALED draw path, so perspective
        // disabled is bit-identical to the CH02 pilot.
        g_pool.set_dest_size(g_slot, 0, 0);
    } else {
        g_pool.set_dest_size(g_slot, dest_w, dest_h);
    }

    // 4. ONE shared update: the elements advance from their own clocks, every
    //    changed element rectangle and the character's previous and current
    //    bounds go into ONE dirty list, and each merged region is composed
    //    complete and written once.
    fb::env_tick(now_us / 1000ull);

    const std::uint32_t dt = time_us_32() - t0;
    ++g_stats.steps;
    g_stats.elapsed_us = now_us - g_start_us;
    g_stats.last_update_us = dt;
    g_stats.update_us_sum += dt;
    if (dt > g_stats.max_update_us) {
        g_stats.max_update_us = dt;
    }

    const fb::EnvStats& es = fb::env_stats();
    g_stats.last_regions = es.last_regions;
    g_stats.last_dirty_px = es.last_merged_px;
    if (es.last_regions > g_stats.max_regions) {
        g_stats.max_regions = es.last_regions;
    }
    if (es.last_regions_before_merge > g_stats.max_regions_before_merge) {
        g_stats.max_regions_before_merge = es.last_regions_before_merge;
    }
    if (es.last_merged_px > g_stats.max_dirty_px) {
        g_stats.max_dirty_px = es.last_merged_px;
    }
    g_stats.overflows = (es.dirty_overflows >= g_overflow_base)
                            ? es.dirty_overflows - g_overflow_base : 0;
    if (es.last_regions > 0) {
        ++g_stats.steps_committed;
    }

    g_stats.facing_changes = g_walk.facing_changes();
    g_stats.facing_suppressed = g_walk.facing_suppressed();
    g_stats.gait_advances = g_walk.phase_advances();
    g_stats.gait_skipped = g_walk.skipped_poses();
    g_stats.distance_px = static_cast<std::uint32_t>(g_walk.distance_q8() >> kObjShift);
    g_stats.scale_changes = g_persp.height_changes();
    g_stats.scale_suppressed = g_persp.changes_suppressed();
    const std::uint32_t dh = static_cast<std::uint32_t>(trav_displayed_height());
    if (g_stats.min_height_seen == 0 || dh < g_stats.min_height_seen) {
        g_stats.min_height_seen = dh;
    }
    if (dh > g_stats.max_height_seen) {
        g_stats.max_height_seen = dh;
    }
    const std::uint32_t sk = total_env_skips();
    g_stats.env_skipped_poses = (sk >= g_env_skip_base) ? sk - g_env_skip_base : 0;

    if (g_stats.elapsed_us > 0) {
        g_stats.achieved_centi_fps = static_cast<std::uint32_t>(
            (static_cast<std::uint64_t>(g_stats.steps) * 100000000ull) /
            g_stats.elapsed_us);
        g_stats.committed_centi_fps = static_cast<std::uint32_t>(
            (static_cast<std::uint64_t>(g_stats.steps_committed) * 100000000ull) /
            g_stats.elapsed_us);
    }
    return static_cast<int>(es.last_regions);
}

const TravStats& trav_stats() { return g_stats; }

int trav_elements_under_sprite() {
    if (g_slot < 0 || !g_pool.slot_active(g_slot)) {
        return 0;
    }
    return fb::env_layers_over(g_pool.at(g_slot).cur);
}

}  // namespace diag
}  // namespace lumen
