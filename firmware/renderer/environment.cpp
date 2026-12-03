// SPDX-License-Identifier: MIT
#include "firmware/renderer/environment.h"

#include "pico/time.h"

#include "lumen/asset_image.h"
#include "lumen/raster.h"

#include "firmware/renderer/framebuffer.h"

#include "candidate_b/assets_generated.h"

namespace lumen {
namespace fb {
namespace {

using assets::candidate_b::kBlob;
using assets::candidate_b::kEntries;
using assets::candidate_b::kEntryCount;

// Entry order in the manifest: background, E01, E02-A, E02-B. Asserted rather
// than trusted - the header is machine-written, and an order that silently
// changed would draw one element's atlas in another's rectangle.
static_assert(kEntryCount == 4,
              "candidate B holds the background, E01, E02-A and E02-B");

constexpr int kBgIndex = 0;
constexpr int kIndexOf[kEnvElementCount] = {1, 2, 3};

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
static_assert(disjoint(1, 2) && disjoint(1, 3) && disjoint(2, 3),
              "the three environmental rectangles must be disjoint; overlapping "
              "ones would need a declared composition order and a merged commit");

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
    make_rgb565(1), make_rgb565(2), make_rgb565(3)};

struct Element {
    PhaseTracker phase{};
    bool enabled = false;
};

Element g_el[kEnvElementCount];
WheelSpeed g_wheel_speed = WheelSpeed::kModerate;
EnvStats g_stats;
bool g_init = false;

void ensure_init() {
    if (g_init) {
        return;
    }
    for (int i = 0; i < kEnvElementCount; ++i) {
        const int ix = kIndexOf[i];
        g_el[i].phase.configure(AnimPhase{kEntries[ix].period_ms, kEntries[ix].frames});
    }
    g_init = true;
}

struct BandCtx {
    const AssetImage* atlas;  // nullptr = background only, for restoration
    int frame;
    int fw;
    int fh;
    int ox;
    int oy;
};

void compose_band(Surface& stage, const Rect& window, void* ctx) {
    const BandCtx* c = static_cast<const BandCtx*>(ctx);
    // The background first, always. The tiles are opaque and cover their whole
    // rectangle, so for the animated case this is redundant - but a band is not
    // cleared before composition, and depending on the artwork to cover every
    // pixel of the window is a property of the art rather than of the code.
    // Drawing it also makes the restore path (atlas == nullptr) the same code.
    draw_asset_region(stage, kBackground, window);
    if (c->atlas != nullptr) {
        draw_asset_frame(stage, *c->atlas, Rect{0, c->frame * c->fh, c->fw, c->fh},
                         c->ox, c->oy);
    }
}

void commit_element(EnvElement e, int frame, CommitStats& stats) {
    const int ix = entry_index(e);
    const AssetImage& atlas = kAtlas[static_cast<int>(e)];
    BandCtx ctx{frame >= 0 ? &atlas : nullptr, frame, kEntries[ix].frame_width,
                kEntries[ix].frame_height, kEntries[ix].origin_x,
                kEntries[ix].origin_y};
    commit_physical_region(env_rect(e), compose_band, &ctx, CommitMode::kBeamAware,
                           stats);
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
    }
    return "unknown";
}

const char* env_element_id(EnvElement e) {
    switch (e) {
        case EnvElement::kE01Wheel: return "e01";
        case EnvElement::kE02Tailrace: return "e02a";
        case EnvElement::kE02Wake: return "e02b";
    }
    return "?";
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
    // Restore the approved background over this element's rectangle. Frame 0 is
    // an animation phase, not the still scene.
    CommitStats discard;
    commit_element(e, -1, discard);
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
    for (int i = 0; i < kEnvElementCount; ++i) {
        const int ix = kIndexOf[i];
        g_el[i].phase.configure(AnimPhase{kEntries[ix].period_ms, kEntries[ix].frames});
        g_el[i].phase.resume();
        g_el[i].phase.force_redraw();
    }
}

void env_set_wheel_speed(WheelSpeed s) {
    ensure_init();
    g_wheel_speed = s;
    // configure() keeps the current frame, so changing speed does not lurch the
    // wheel back to frame 0.
    g_el[static_cast<int>(EnvElement::kE01Wheel)].phase.configure(
        AnimPhase{wheel_speed_period_ms(s), env_frames(EnvElement::kE01Wheel)});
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
    std::uint32_t dirty_px = 0;

    for (int i = 0; i < kEnvElementCount; ++i) {
        const EnvElement e = static_cast<EnvElement>(i);
        Element& el = g_el[i];
        if (!el.enabled || !env_available(e)) {
            continue;
        }
        // Cheap when nothing changed, which is most updates: one 64-bit divide
        // and a comparison per element. No region is marked and no pixel moves.
        if (!el.phase.advance(now_ms)) {
            continue;
        }
        commit_element(e, el.phase.frame(), cs);
        const Rect r = env_rect(e);
        dirty_px += static_cast<std::uint32_t>(r.w) * static_cast<std::uint32_t>(r.h);
        ++drawn;
    }

    if (drawn == 0) {
        return 0;
    }
    const std::uint32_t total = time_us_32() - t_start;

    ++g_stats.updates_drawn;
    if (drawn >= 2) {
        ++g_stats.multi_change;
    }
    if (drawn == kEnvElementCount) {
        ++g_stats.all_change;
    }
    g_stats.last_dirty_px = dirty_px;
    if (dirty_px > g_stats.max_dirty_px) {
        g_stats.max_dirty_px = dirty_px;
    }
    g_stats.last_regions = cs.regions;
    g_stats.last_bands = cs.bands;
    g_stats.last_compose_us = cs.compose_us;
    g_stats.last_commit_us = cs.commit_us;
    g_stats.last_total_us = total;
    if (cs.compose_us > g_stats.max_compose_us) {
        g_stats.max_compose_us = cs.compose_us;
    }
    if (cs.commit_us > g_stats.max_commit_us) {
        g_stats.max_commit_us = cs.commit_us;
    }
    if (total > g_stats.max_total_us) {
        g_stats.max_total_us = total;
    }
    g_stats.beam_waits += cs.beam_waits;
    g_stats.beam_wait_us += cs.beam_wait_us;
    if (cs.beam_wait_us > g_stats.max_beam_wait_us) {
        g_stats.max_beam_wait_us = cs.beam_wait_us;
    }
    return drawn;
}

void env_redraw(EnvElement e) {
    ensure_init();
    if (!env_available(e)) {
        return;
    }
    CommitStats cs;
    commit_element(e, g_el[static_cast<int>(e)].phase.frame(), cs);
}

}  // namespace fb
}  // namespace lumen
