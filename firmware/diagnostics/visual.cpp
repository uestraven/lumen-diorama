// SPDX-License-Identifier: MIT
#include "firmware/diagnostics/visual.h"

#include "pico/time.h"

#include "lumen/geometry.h"
#include "lumen/raster.h"
#include "lumen/stats.h"
#include "lumen/still_scene.h"

#include "firmware/hal/backlight.h"
#include "firmware/hal/display_timing.h"
#include "firmware/hal/rgb_scanout.h"
#include "firmware/renderer/framebuffer.h"

namespace lumen {
namespace diag {
namespace {

VisualMode g_mode = VisualMode::kOff;
int g_brightness = 100;
int g_requested_fps = 0;
bool g_vsync = true;

std::uint64_t g_mode_start_us = 0;
std::uint32_t g_frames = 0;
std::uint64_t g_render_total_us = 0;
std::uint32_t g_last_render_us = 0;
std::uint32_t g_max_render_us = 0;
std::uint32_t g_pixels_written = 0;
std::uint32_t g_scanout_at_start = 0;
std::uint32_t g_vblank_waits = 0;

std::uint64_t g_next_due_us = 0;
std::uint32_t g_anim_ms = 0;

// Previous positions, so localized modes can restore exactly what they covered.
Rect g_prev_mover[kStillMoverCount];
Rect g_prev_smoke{};
int g_prev_water_phase = -1;

// V02's brightness steps. Manually selected, never cycled.
constexpr int kV02Steps[4] = {25, 50, 75, 100};
int g_v02_step = 3;  // start at 100% so brightness is judged at maximum

// 100% is the manufacturer's own full-on state (their lcd_flush_rgb example
// uses it), so it is within documented limits. 80% is the gentler value the
// vendor's LVGL demo ships and what LUMEN uses outside these diagnostics.
constexpr int kVisualDefaultBrightness = 100;

void reset_counters(std::uint64_t now_us) {
    g_mode_start_us = now_us;
    g_frames = 0;
    g_render_total_us = 0;
    g_last_render_us = 0;
    g_max_render_us = 0;
    g_pixels_written = 0;
    g_scanout_at_start = hal::scanout_frame_count();
    g_vblank_waits = 0;
    g_next_due_us = now_us;
    g_anim_ms = 0;
    for (int i = 0; i < kStillMoverCount; ++i) {
        g_prev_mover[i] = Rect{};
    }
    g_prev_smoke = Rect{};
    g_prev_water_phase = -1;
}

// Wait for the start of vertical blanking before writing, when enabled.
//
// This is the cheap, safe form of scanout-aware writing: a localized update
// touching a few thousand pixels completes well inside the ~925 us blanking
// interval, so the panel never scans a half-written region. It is NOT a licence
// to redraw a whole frame in blanking - 230,400 pixel writes do not fit, which
// is precisely why the full-redraw modes tear.
void sync_if_requested() {
    if (!g_vsync || !hal::scanout_running()) {
        return;
    }
    if (hal::scanout_wait_vblank(timing::kLinePeriodNs / 1000u * timing::kVTotalLines + 2000u)) {
        ++g_vblank_waits;
    }
}

Surface fb_surface() { return fb::surface(); }

// Count of physical pixels in a logical rect, for the work report.
std::uint32_t logical_area_physical(const Rect& r) {
    const Rect c = clip(r, logical_viewport());
    return c.empty() ? 0u
                     : static_cast<std::uint32_t>(c.w * c.h * kScale * kScale);
}

void compose_full_static(int water_phase) {
    Surface s = fb_surface();
    compose_background(s, water_phase);
}

// --- V03 / V04: full-frame redraw, the behaviour under test --------------

std::uint32_t do_full_redraw(bool with_mover) {
    Surface s = fb_surface();
    const Palette pal = still_palette();
    compose_background(s, 0);
    if (with_mover) {
        draw_mover(s, 0, g_anim_ms, pal);
    }
    return static_cast<std::uint32_t>(kPhysicalWidth) * kPhysicalHeight;
}

// --- V05 / V06 / V07: localized updates ---------------------------------

// Restore the background under `r`, then nothing else. Returns pixels touched.
std::uint32_t restore(const Rect& logical_r, int water_phase) {
    if (logical_r.empty()) {
        return 0;
    }
    Surface s = fb_surface();
    compose_background_region(s, logical_r, water_phase);
    return logical_area_physical(logical_r);
}

std::uint32_t update_localized(int mover_count, bool animate_water, bool smoke) {
    Surface s = fb_surface();
    const Palette pal = still_palette();
    std::uint32_t touched = 0;

    const int water_phase = animate_water ? water_phase_for(g_anim_ms) : 0;

    // Collect the new positions first, so the whole update can be applied in
    // one pass inside a single blanking interval.
    Rect now_mover[kStillMoverCount];
    for (int i = 0; i < mover_count; ++i) {
        now_mover[i] = mover_rect(i, g_anim_ms);
    }

    sync_if_requested();

    // 1. Restore the background where each mover WAS, but only where it is no
    //    longer. Restoring the union would be simpler and would also work; this
    //    keeps the touched area smaller, which is the point of the mode.
    for (int i = 0; i < mover_count; ++i) {
        if (g_prev_mover[i].empty()) {
            continue;
        }
        touched += restore(g_prev_mover[i], water_phase);
    }

    // 2. Animated water, restricted to the pond. A localized animation, NOT a
    //    global palette rotation - the distinction matters, because a global
    //    rotation changes every water pixel on the panel at once and reads as a
    //    flash.
    if (animate_water && water_phase != g_prev_water_phase) {
        touched += restore(pond_logical_rect(), water_phase);
        g_prev_water_phase = water_phase;
    }

    // 3. Chimney smoke, restricted to its column.
    if (smoke) {
        const Rect sr = smoke_logical_rect();
        touched += restore(sr, water_phase);
        const Rect saved = s.set_clip(to_physical(sr));
        draw_smoke(s, g_anim_ms, pal);
        s.set_clip(saved);
        g_prev_smoke = sr;
    }

    // 4. Draw the movers at their new positions.
    for (int i = 0; i < mover_count; ++i) {
        const Rect saved = s.set_clip(to_physical(now_mover[i]));
        draw_mover(s, i, g_anim_ms, pal);
        s.set_clip(saved);
        touched += logical_area_physical(now_mover[i]);
        g_prev_mover[i] = now_mover[i];
    }

    return touched;
}

}  // namespace

const char* visual_mode_name(VisualMode m) {
    switch (m) {
        case VisualMode::kOff: return "off (D01..D07 sequencer active)";
        case VisualMode::kV01Static: return "V01 static image, composed once";
        case VisualMode::kV02Brightness: return "V02 brightness reference";
        case VisualMode::kV03FullRedraw: return "V03 identical full-frame redraw";
        case VisualMode::kV04FullAnim: return "V04 full-frame redraw + 1 sprite";
        case VisualMode::kV05Localized: return "V05 localized animation";
        case VisualMode::kV06Paced: return "V06 localized, paced";
        case VisualMode::kV07Environment: return "V07 environmental animation";
    }
    return "unknown";
}

void visual_init() {
    g_mode = VisualMode::kOff;
    g_brightness = kVisualDefaultBrightness;
    g_requested_fps = 0;
    g_vsync = true;
    g_v02_step = 3;
    reset_counters(time_us_64());
}

bool visual_select(int id) {
    if (id < 0 || id > 7) {
        return false;
    }
    const std::uint64_t now = time_us_64();
    g_mode = static_cast<VisualMode>(id);
    reset_counters(now);

    if (g_mode == VisualMode::kOff) {
        // Hand brightness back to the normal operating level; the D01..D07
        // sequencer manages it from here.
        hal::backlight_set(80);
        return true;
    }

    // Every visual mode starts from a fully composed, unlit, static background
    // at a fixed brightness.
    if (g_mode == VisualMode::kV02Brightness) {
        g_brightness = kV02Steps[g_v02_step];
    }
    hal::backlight_set(g_brightness);
    compose_full_static(0);
    g_prev_water_phase = 0;

    // Seed previous mover rectangles so the first localized update has
    // something correct to restore.
    if (g_mode == VisualMode::kV05Localized || g_mode == VisualMode::kV06Paced) {
        g_prev_mover[0] = mover_rect(0, 0);
        Surface s = fb_surface();
        draw_mover(s, 0, 0, still_palette());
    } else if (g_mode == VisualMode::kV07Environment) {
        Surface s = fb_surface();
        for (int i = 0; i < kStillMoverCount; ++i) {
            g_prev_mover[i] = mover_rect(i, 0);
            draw_mover(s, i, 0, still_palette());
        }
        const Rect sr = smoke_logical_rect();
        const Rect saved = s.set_clip(to_physical(sr));
        draw_smoke(s, 0, still_palette());
        s.set_clip(saved);
        g_prev_smoke = sr;
    }
    return true;
}

VisualMode visual_current() { return g_mode; }
bool visual_active() { return g_mode != VisualMode::kOff; }

void visual_set_brightness(int percent) {
    g_brightness = percent < 0 ? 0 : (percent > 100 ? 100 : percent);
    if (visual_active()) {
        hal::backlight_set(g_brightness);
    }
}
int visual_brightness() { return g_brightness; }

void visual_set_fps(int fps) {
    g_requested_fps = fps < 0 ? 0 : (fps > 120 ? 120 : fps);
    g_next_due_us = time_us_64();
}
int visual_requested_fps() { return g_requested_fps; }

void visual_set_vsync(bool on) { g_vsync = on; }
bool visual_vsync() { return g_vsync; }

void visual_tick(std::uint64_t now_us) {
    if (!visual_active()) {
        return;
    }

    // V01 and V02 compose ONCE and then never touch the framebuffer again.
    // This is the control case: if the panel is unstable here, nothing the
    // renderer does can be responsible.
    if (g_mode == VisualMode::kV01Static || g_mode == VisualMode::kV02Brightness) {
        return;
    }

    // Frame pacing. Monotonic deadlines rather than sleeps, so a slow update
    // does not shift every later deadline.
    if (g_requested_fps > 0) {
        if (now_us < g_next_due_us) {
            return;
        }
        const std::uint64_t period = 1000000ull / static_cast<std::uint32_t>(g_requested_fps);
        g_next_due_us += period;
        // If we have fallen more than one period behind, resynchronise rather
        // than trying to catch up with a burst.
        if (g_next_due_us < now_us) {
            g_next_due_us = now_us + period;
        }
    }

    // Advance animation time by the real interval so movement speed is the same
    // whatever rate the board achieves.
    static std::uint64_t last_anim_us = 0;
    if (last_anim_us == 0) {
        last_anim_us = now_us;
    }
    const std::uint64_t dt_us = now_us - last_anim_us;
    last_anim_us = now_us;
    g_anim_ms += static_cast<std::uint32_t>(dt_us / 1000ull);

    const std::uint32_t t0 = time_us_32();
    std::uint32_t touched = 0;

    switch (g_mode) {
        case VisualMode::kV03FullRedraw:
            touched = do_full_redraw(false);
            break;
        case VisualMode::kV04FullAnim:
            touched = do_full_redraw(true);
            break;
        case VisualMode::kV05Localized:
        case VisualMode::kV06Paced:
            touched = update_localized(1, false, false);
            break;
        case VisualMode::kV07Environment:
            touched = update_localized(kStillMoverCount, true, true);
            break;
        case VisualMode::kOff:
        case VisualMode::kV01Static:
        case VisualMode::kV02Brightness:
            break;
    }

    const std::uint32_t took = time_us_32() - t0;
    ++g_frames;
    g_render_total_us += took;
    g_last_render_us = took;
    if (took > g_max_render_us) {
        g_max_render_us = took;
    }
    g_pixels_written = touched;
}

VisualStats visual_stats() {
    VisualStats s;
    s.frames = g_frames;
    const std::uint64_t now = time_us_64();
    s.elapsed_us = now > g_mode_start_us ? now - g_mode_start_us : 0;
    s.rate_centi_hz = rate_centi_hz(g_frames, s.elapsed_us);
    s.last_render_us = g_last_render_us;
    s.max_render_us = g_max_render_us;
    s.mean_render_us =
        g_frames ? static_cast<std::uint32_t>(g_render_total_us / g_frames) : 0;
    s.pixels_written = g_pixels_written;
    s.scanout_frames = hal::scanout_frame_count() - g_scanout_at_start;
    s.scanout_rate_centi_hz = rate_centi_hz(s.scanout_frames, s.elapsed_us);
    s.vblank_waits = g_vblank_waits;
    s.writes_are_vblank_synced = g_vsync;
    return s;
}

void visual_reset_stats() { reset_counters(time_us_64()); }

}  // namespace diag
}  // namespace lumen
