// SPDX-License-Identifier: MIT
#include "firmware/diagnostics/visual.h"

#include "firmware/diagnostics/scene_objects.h"
#include "firmware/diagnostics/traveler.h"

#include "pico/time.h"

#include "lumen/dirty.h"
#include "lumen/geometry.h"
#include "lumen/raster.h"
#include "lumen/patterns.h"
#include "lumen/stats.h"
#include "lumen/still_patterns.h"
#include "lumen/still_scene.h"

#include "firmware/hal/backlight.h"
#include "firmware/hal/display_timing.h"
#include "firmware/hal/rgb_scanout.h"
#include "firmware/renderer/candidates.h"
#include "firmware/renderer/environment.h"
#include "firmware/renderer/framebuffer.h"
#include "firmware/renderer/staging.h"

namespace lumen {
namespace diag {
namespace {

// --- Workloads ----------------------------------------------------------

struct Workload {
    const char* name;
    const char* description;
    int movers;
    bool overlap;
    bool water;
    bool smoke;
};

// The eight isolation configurations, in the order the owner should try them.
// Each adds exactly one thing to the one before it, except 3 which swaps the
// character paths and 4/5 which test the environment alone.
constexpr Workload kIso[kIsoCount] = {
    {"iso1 one character", "1 character, no water, no smoke. Matches V05's workload.", 1,
     false, false, false},
    {"iso2 three characters, separate paths",
     "3 characters on separate rows - their paths CANNOT overlap.", 3, false, false, false},
    {"iso3 three characters, crossing paths",
     "3 characters in one row band, so they walk through each other.", 3, true, false, false},
    {"iso4 water only", "Animated pond, no characters, no smoke.", 0, false, true, false},
    {"iso5 smoke only", "Chimney smoke, no characters, no water.", 0, false, false, true},
    {"iso6 characters + water",
     "3 characters and the animated pond. Two of the three walk through it.", 3, false, true,
     false},
    {"iso7 characters + smoke", "3 characters and the chimney smoke.", 3, false, false, true},
    {"iso8 full V07 workload", "3 characters, animated pond and chimney smoke.", 3, false,
     true, true},
};

constexpr Workload kWorkloadV05{"V05/V06", "1 character, localized.", 1, false, false, false};

// M1-A performance baseline. Ten characters - two pairs of which share a row
// and therefore cross - plus the animated pond and the chimney smoke.
constexpr Workload kWorkloadBench10{
    "M1-A ten-character benchmark",
    "10 characters with crossing paths, animated pond and smoke. Engineering "
    "test data, NOT the production simulation.",
    kStillMoverCount, false, true, true};

VisualMode g_mode = VisualMode::kOff;
VisualPath g_path = VisualPath::kStaged;
int g_iso = kIsoCount;  // iso8 by default: the configuration that failed
int g_pattern = 0;
int g_candidate = 0;  // 0 = none, 1..3 = A, B, C
std::uint32_t g_candidate_commit_us = 0;
int g_brightness = 100;
int g_requested_fps = 0;
bool g_vsync = true;
bool g_beam_aware = true;

// Scene state. `g_prev` is what the framebuffer currently shows; `g_now` is what
// it should show. Keeping both is what lets the dirty list be computed as a
// difference rather than guessed.
StillSceneState g_prev;
StillSceneState g_now;

std::uint64_t g_mode_start_us = 0;
std::uint32_t g_frames = 0;
std::uint64_t g_total_us_sum = 0;
std::uint64_t g_commit_us_sum = 0;
std::uint32_t g_last_total_us = 0;
std::uint32_t g_max_total_us = 0;
std::uint32_t g_last_wait_us = 0;
std::uint32_t g_last_compose_us = 0;
std::uint32_t g_last_commit_us = 0;
std::uint32_t g_max_commit_us = 0;
std::uint32_t g_pixels_written = 0;
std::uint32_t g_regions = 0;
std::uint32_t g_bands = 0;
bool g_region_overflow = false;
std::uint32_t g_scanout_at_start = 0;
std::uint32_t g_vblank_waits = 0;
std::uint32_t g_beam_waits = 0;
std::uint32_t g_beam_wait_us = 0;
std::uint32_t g_max_beam_wait_us = 0;

std::uint64_t g_next_due_us = 0;
std::uint32_t g_anim_ms = 0;
std::uint64_t g_last_anim_us = 0;

// Legacy-path bookkeeping: where each character was drawn last time.
Rect g_prev_mover[kStillMoverCount];
int g_prev_water_phase = -1;

// V02's brightness steps. Manually selected, never cycled.
constexpr int kV02Steps[4] = {25, 50, 75, 100};
int g_v02_step = 3;  // start at 100% so brightness is judged at maximum

// 100% is the manufacturer's own full-on state (their lcd_flush_rgb example
// uses it), so it is within documented limits. 80% is the gentler value the
// vendor's LVGL demo ships and what LUMEN uses outside these diagnostics.
constexpr int kVisualDefaultBrightness = 100;

Surface fb_surface() { return fb::surface(); }

const Workload& active_workload() {
    if (g_mode == VisualMode::kIsolation) {
        const int n = (g_iso >= 1 && g_iso <= kIsoCount) ? g_iso : kIsoCount;
        return kIso[n - 1];
    }
    if (g_mode == VisualMode::kV07Environment) {
        return kIso[kIsoCount - 1];
    }
    if (g_mode == VisualMode::kBench10) {
        return kWorkloadBench10;
    }
    return kWorkloadV05;
}

StillSceneState state_for(const Workload& w, std::uint32_t ticks_ms) {
    StillSceneState st;
    st.ticks_ms = ticks_ms;
    st.mover_count = w.movers;
    st.overlap_paths = w.overlap;
    st.animate_water = w.water;
    st.animate_smoke = w.smoke;
    return st;
}

void reset_counters(std::uint64_t now_us) {
    g_mode_start_us = now_us;
    g_frames = 0;
    g_total_us_sum = 0;
    g_commit_us_sum = 0;
    g_last_total_us = 0;
    g_max_total_us = 0;
    g_last_wait_us = 0;
    g_last_compose_us = 0;
    g_last_commit_us = 0;
    g_max_commit_us = 0;
    g_pixels_written = 0;
    g_regions = 0;
    g_bands = 0;
    g_region_overflow = false;
    g_scanout_at_start = hal::scanout_frame_count();
    g_vblank_waits = 0;
    g_beam_waits = 0;
    g_beam_wait_us = 0;
    g_max_beam_wait_us = 0;
    g_next_due_us = now_us;
    g_anim_ms = 0;
    g_last_anim_us = 0;
    for (int i = 0; i < kStillMoverCount; ++i) {
        g_prev_mover[i] = Rect{};
    }
    g_prev_water_phase = -1;
}

// Wait for the start of vertical blanking before writing, when enabled.
//
// Returns microseconds spent waiting, which is reported separately from the
// time spent writing. Conflating them is how a 9,358 us measurement came to be
// read as nine milliseconds of framebuffer exposure.
//
// Note what this does and does not buy. An update that fits inside the ~925 us
// blanking interval is never caught half-written. An update that does not fit -
// and a full-frame redraw is 58 times too big - merely starts at a known point
// and then overruns into active scanout exactly as before.
std::uint32_t sync_if_requested() {
    if (!g_vsync || !hal::scanout_running()) {
        return 0;
    }
    const std::uint32_t t0 = time_us_32();
    // One frame of the ACTIVE configuration, plus margin. At 15 MHz a frame is
    // 17.3 ms rather than 16.2, and a timeout sized for the baseline would
    // expire before the vblank it is waiting for.
    const std::uint32_t frame_us = hal::scanout_timing().frame_period_us() + 2000u;
    if (hal::scanout_wait_vblank(frame_us)) {
        ++g_vblank_waits;
    }
    return time_us_32() - t0;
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

// --- The legacy localized path, kept to reproduce the defect -------------

std::uint32_t logical_area_physical(const Rect& r) {
    const Rect c = clip(r, logical_viewport());
    return c.empty() ? 0u : static_cast<std::uint32_t>(c.w * c.h * kScale * kScale);
}

std::uint32_t update_legacy(const StillSceneState& st) {
    Surface s = fb_surface();
    const Palette pal = still_palette();
    std::uint32_t touched = 0;

    const int water_phase = st.water_phase();

    Rect now_mover[kStillMoverCount];
    for (int i = 0; i < st.mover_count; ++i) {
        now_mover[i] = mover_rect_in(st, i);
    }

    // 1. Restore the background where each character WAS - background only,
    //    which is the defect: anything else that happens to be in that
    //    rectangle is erased with it.
    for (int i = 0; i < st.mover_count; ++i) {
        if (g_prev_mover[i].empty()) {
            continue;
        }
        compose_background_region(s, g_prev_mover[i], water_phase);
        touched += logical_area_physical(g_prev_mover[i]);
    }

    // 2. The pond, on a phase change. This write is the one that erases the
    //    characters walking through the pond and does not put them back.
    if (st.animate_water && water_phase != g_prev_water_phase) {
        compose_background_region(s, pond_logical_rect(), water_phase);
        touched += logical_area_physical(pond_logical_rect());
        g_prev_water_phase = water_phase;
    }

    // 3. Chimney smoke.
    if (st.animate_smoke) {
        const Rect sr = smoke_logical_rect();
        compose_background_region(s, sr, water_phase);
        const Rect saved = s.set_clip(to_physical(sr));
        draw_smoke(s, st.ticks_ms, pal);
        s.set_clip(saved);
        touched += logical_area_physical(sr);
    }

    // 4. Draw the characters at their new positions - after all of the above.
    for (int i = 0; i < st.mover_count; ++i) {
        const Rect saved = s.set_clip(to_physical(now_mover[i]));
        draw_mover_in(s, st, i, pal);
        s.set_clip(saved);
        touched += logical_area_physical(now_mover[i]);
        g_prev_mover[i] = now_mover[i];
    }

    return touched;
}

// --- The staged path: the fix -------------------------------------------

void update_staged(const StillSceneState& prev, const StillSceneState& now,
                   fb::CommitStats& cs) {
    DirtyList dirty;
    collect_dirty(prev, now, dirty);
    g_region_overflow = dirty.overflowed();

    const fb::CommitMode mode =
        g_beam_aware ? fb::CommitMode::kBeamAware : fb::CommitMode::kImmediate;

    for (int i = 0; i < dirty.count(); ++i) {
        fb::commit_region(dirty.at(i), now, mode, cs);
    }
}

// Compose the whole scene for the current workload and record it as what the
// framebuffer shows. Used when a mode is selected.
void compose_and_seed(const Workload& w) {
    g_anim_ms = 0;
    g_now = state_for(w, 0);
    g_prev = g_now;
    Surface s = fb_surface();
    compose_scene(s, g_now);
    // Legacy bookkeeping, so the legacy path has correct previous positions.
    for (int i = 0; i < kStillMoverCount; ++i) {
        g_prev_mover[i] = (i < w.movers) ? mover_rect_in(g_now, i) : Rect{};
    }
    g_prev_water_phase = g_now.water_phase();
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
        case VisualMode::kIsolation: return "isolation workload";
        case VisualMode::kPattern: return "static pattern, composed once";
        case VisualMode::kBench10: return "M1-A ten-character benchmark";
        case VisualMode::kCandidate: return "M1-A artistic candidate, composed once";
        case VisualMode::kEnvironment:
            return "M1-A environmental animation on candidate B";
        case VisualMode::kMovingObjects:
            return "M1-A E06-B.1 shared moving-object rendering (PACED)";
        case VisualMode::kTraveler:
            return "M1-A CH02 Traveler pilot, one production character (PACED)";
    }
    return "unknown";
}

const char* visual_path_name(VisualPath p) {
    switch (p) {
        case VisualPath::kLegacy: return "legacy (restore background, then draw sprites)";
        case VisualPath::kStaged: return "staged (compose region complete, then copy in)";
    }
    return "unknown";
}

const char* visual_iso_name(int n) {
    return (n >= 1 && n <= kIsoCount) ? kIso[n - 1].name : "";
}

const char* visual_iso_description(int n) {
    return (n >= 1 && n <= kIsoCount) ? kIso[n - 1].description : "";
}

void visual_init() {
    g_mode = VisualMode::kOff;
    g_path = VisualPath::kStaged;
    g_iso = kIsoCount;
    g_pattern = 0;
    g_brightness = kVisualDefaultBrightness;
    g_requested_fps = 0;
    g_vsync = true;
    g_beam_aware = true;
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

    if (g_mode == VisualMode::kV02Brightness) {
        g_brightness = kV02Steps[g_v02_step];
    }
    hal::backlight_set(g_brightness);

    switch (g_mode) {
        case VisualMode::kV01Static:
        case VisualMode::kV02Brightness:
        case VisualMode::kV03FullRedraw:
        case VisualMode::kV04FullAnim: {
            // Static background with no characters and no animation, matching
            // what V03 then redraws identically.
            Surface s = fb_surface();
            compose_background(s, 0);
            g_prev = StillSceneState{};
            g_now = g_prev;
            break;
        }
        case VisualMode::kV05Localized:
        case VisualMode::kV06Paced:
            compose_and_seed(kWorkloadV05);
            break;
        case VisualMode::kV07Environment:
            compose_and_seed(kIso[kIsoCount - 1]);
            break;
        case VisualMode::kOff:
        case VisualMode::kIsolation:
        case VisualMode::kPattern:
        case VisualMode::kBench10:
        case VisualMode::kCandidate:
        case VisualMode::kEnvironment:
        case VisualMode::kMovingObjects:
        case VisualMode::kTraveler:
            break;
    }
    return true;
}

// The moving-object mode. Lays down the same approved background the
// environment mode does, through the same staging path, so the two are
// comparable pixel for pixel before anything moves.
bool visual_select_objects() {
    if (!fb::env_available(fb::EnvElement::kE01Wheel)) {
        return false;
    }
    g_mode = VisualMode::kMovingObjects;
    reset_counters(time_us_64());
    hal::backlight_set(g_brightness);
    g_candidate_commit_us = fb::candidate_render(fb::Candidate::kB);
    g_candidate = static_cast<int>(fb::Candidate::kB);
    fb::env_reset_stats();
    // Any objects left over from a previous selection are despawned and their
    // rectangles restored, so entering the mode never shows a stale sprite.
    obj_select(ObjScenario::kNone);
    return true;
}

// The Traveler pilot. Lays down the same approved background through the same
// staging path as the environment mode, so the two are comparable before
// anything moves.
bool visual_select_traveler() {
    if (!fb::env_available(fb::EnvElement::kE01Wheel) || !trav_available()) {
        return false;
    }
    g_mode = VisualMode::kTraveler;
    reset_counters(time_us_64());
    hal::backlight_set(g_brightness);
    g_candidate_commit_us = fb::candidate_render(fb::Candidate::kB);
    g_candidate = static_cast<int>(fb::Candidate::kB);
    fb::env_reset_stats();
    // Any leftover object is despawned and its rectangle restored.
    obj_select(ObjScenario::kNone);
    trav_select(TravRoute::kNone);
    return true;
}

bool visual_select_candidate(int n) {
    if (n < 1 || n > fb::kCandidateCount) {
        return false;
    }
    const fb::Candidate c = static_cast<fb::Candidate>(n);
    if (!fb::candidate_available(c)) {
        return false;
    }
    g_mode = VisualMode::kCandidate;
    g_candidate = n;
    reset_counters(time_us_64());
    hal::backlight_set(g_brightness);
    // Composed once, through the staging band, and then never touched again.
    g_candidate_commit_us = fb::candidate_render(c);
    return true;
}

int visual_current_candidate() { return g_candidate; }

bool visual_select_environment() {
    if (!fb::env_available(fb::EnvElement::kE01Wheel)) {
        return false;
    }
    g_mode = VisualMode::kEnvironment;
    reset_counters(time_us_64());
    hal::backlight_set(g_brightness);
    // Candidate B's approved background, composed once through the staging band
    // exactly as `cand b` does. Nothing redraws it afterwards: only the wheel's
    // own 82x81 rectangle is ever written again, which is what makes a flicker
    // anywhere else attributable to something other than this renderer.
    g_candidate_commit_us = fb::candidate_render(fb::Candidate::kB);
    g_candidate = static_cast<int>(fb::Candidate::kB);
    fb::env_reset_stats();
    // The caller decides which elements are on; selecting the mode only lays
    // down the approved still background. `env ...` then switches elements.
    return true;
}

bool visual_select_bench10() {
    g_mode = VisualMode::kBench10;
    g_path = VisualPath::kStaged;
    reset_counters(time_us_64());
    hal::backlight_set(g_brightness);
    compose_and_seed(kWorkloadBench10);
    return true;
}

bool visual_select_iso(int n) {
    if (n < 1 || n > kIsoCount) {
        return false;
    }
    g_mode = VisualMode::kIsolation;
    g_iso = n;
    reset_counters(time_us_64());
    hal::backlight_set(g_brightness);
    compose_and_seed(kIso[n - 1]);
    return true;
}

int visual_current_iso() { return g_iso; }

bool visual_select_pattern(int index) {
    if (index < 0 || index >= static_pattern_count()) {
        return false;
    }
    g_mode = VisualMode::kPattern;
    g_pattern = index;
    reset_counters(time_us_64());
    hal::backlight_set(g_brightness);
    Surface s = fb_surface();
    draw_static_pattern(s, index);
    return true;
}

int visual_current_pattern() { return g_pattern; }

VisualMode visual_current() { return g_mode; }
bool visual_active() { return g_mode != VisualMode::kOff; }

bool visual_is_static_hold() {
    return g_mode == VisualMode::kV01Static || g_mode == VisualMode::kV02Brightness ||
           g_mode == VisualMode::kPattern || g_mode == VisualMode::kCandidate;
}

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

void visual_set_path(VisualPath p) {
    if (p == g_path) {
        return;
    }
    g_path = p;
    // Recompose, so the switch starts from a known-good frame rather than
    // inheriting whatever the other path left behind. Otherwise an artefact
    // from before the switch would be blamed on the path after it.
    if (g_mode == VisualMode::kV05Localized || g_mode == VisualMode::kV06Paced ||
        g_mode == VisualMode::kV07Environment || g_mode == VisualMode::kIsolation) {
        const Workload& w = active_workload();
        reset_counters(time_us_64());
        compose_and_seed(w);
    }
}
VisualPath visual_path() { return g_path; }

void visual_set_beam_aware(bool on) { g_beam_aware = on; }
bool visual_beam_aware() { return g_beam_aware; }

void visual_tick(std::uint64_t now_us) {
    if (!visual_active()) {
        return;
    }

    // Modes that compose once and then hold. The framebuffer is not written
    // again - which `fbhash` can confirm empirically, and which makes these the
    // control case for the shimmer investigation: if the image moves here, the
    // renderer cannot be responsible.
    if (visual_is_static_hold()) {
        return;
    }

    // THE CH02 TRAVELER PILOT - paced, exactly like the mode below. Separate
    // because the Traveler drives CharacterWalk and the synthetic scenarios
    // drive their own tables, and the brief requires the synthetic diagnostics
    // to stay available rather than be replaced.
    if (g_mode == VisualMode::kTraveler) {
        const int regions = trav_step(now_us);
        if (regions < 0) {
            return;   // not due, or no route selected
        }
        ++g_frames;
        const fb::EnvStats& es = fb::env_stats();
        g_last_compose_us = es.last_compose_us;
        g_last_commit_us = es.last_commit_us;
        g_regions = es.last_regions;
        g_bands = es.last_bands;
        g_pixels_written = es.last_merged_px;
        g_region_overflow = es.dirty_overflows > 0;
        if (regions > 0) {
            g_commit_us_sum += es.last_commit_us;
            if (es.last_commit_us > g_max_commit_us) {
                g_max_commit_us = es.last_commit_us;
            }
            g_total_us_sum += es.last_total_us;
            g_last_total_us = es.last_total_us;
            if (es.last_total_us > g_max_total_us) {
                g_max_total_us = es.last_total_us;
            }
        }
        g_beam_waits = es.beam_waits;
        g_beam_wait_us = es.beam_wait_us;
        g_max_beam_wait_us = es.max_beam_wait_us;
        return;
    }

    // THE PACED MOVING-OBJECT MODE - E06-B.1 §13.
    //
    // Deliberately NOT the branch below. obj_step() enforces its own deadline
    // and returns -1 when a step is not due, so the requested rate is a limit
    // this mode respects rather than a target it ignores. Everything the 30 FPS
    // requirement needs - achieved rate, drawn rate, missed deadlines, worst
    // update - is measured there and reported by `scene report`.
    if (g_mode == VisualMode::kMovingObjects) {
        const int regions = obj_step(now_us);
        if (regions < 0) {
            return;  // not due; the pacer is doing its job
        }
        ++g_frames;
        const fb::EnvStats& es = fb::env_stats();
        g_last_compose_us = es.last_compose_us;
        g_last_commit_us = es.last_commit_us;
        g_regions = es.last_regions;
        g_bands = es.last_bands;
        g_pixels_written = es.last_merged_px;
        g_region_overflow = es.dirty_overflows > 0;
        if (regions > 0) {
            g_commit_us_sum += es.last_commit_us;
            if (es.last_commit_us > g_max_commit_us) {
                g_max_commit_us = es.last_commit_us;
            }
            g_total_us_sum += es.last_total_us;
            g_last_total_us = es.last_total_us;
            if (es.last_total_us > g_max_total_us) {
                g_max_total_us = es.last_total_us;
            }
        }
        g_beam_waits = es.beam_waits;
        g_beam_wait_us = es.beam_wait_us;
        g_max_beam_wait_us = es.max_beam_wait_us;
        return;
    }

    // E01 is paced by its own phase clock, not by the frame pacer: the wheel
    // must turn at 3.125 RPM whatever rate the render loop achieves, and it
    // writes nothing at all on the updates where the frame has not changed.
    if (g_mode == VisualMode::kEnvironment) {
        // Each element is paced by its own phase clock, not by the frame pacer:
        // the three rates must stay independent, and nothing is written at all
        // on the updates where no frame changed.
        const int drawn = fb::env_tick(now_us / 1000ull);
        ++g_frames;
        if (drawn > 0) {
            const fb::EnvStats& es = fb::env_stats();
            g_last_compose_us = es.last_compose_us;
            g_last_commit_us = es.last_commit_us;
            g_regions = es.last_regions;
            g_bands = es.last_bands;
            g_pixels_written = es.last_dirty_px;
            g_commit_us_sum += es.last_commit_us;
            if (es.last_commit_us > g_max_commit_us) {
                g_max_commit_us = es.last_commit_us;
            }
            g_beam_waits = es.beam_waits;
            g_beam_wait_us = es.beam_wait_us;
            g_max_beam_wait_us = es.max_beam_wait_us;
            g_total_us_sum += es.last_total_us;
            g_last_total_us = es.last_total_us;
            if (es.last_total_us > g_max_total_us) {
                g_max_total_us = es.last_total_us;
            }
        }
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
        if (g_next_due_us < now_us) {
            g_next_due_us = now_us + period;
        }
    }

    // Advance animation time by the real interval so movement speed is the same
    // whatever rate the board achieves.
    if (g_last_anim_us == 0) {
        g_last_anim_us = now_us;
    }
    const std::uint64_t dt_us = now_us - g_last_anim_us;
    g_last_anim_us = now_us;
    g_anim_ms += static_cast<std::uint32_t>(dt_us / 1000ull);

    const std::uint32_t t_start = time_us_32();
    std::uint32_t wait_us = 0;
    std::uint32_t compose_us = 0;
    std::uint32_t commit_us = 0;
    std::uint32_t touched = 0;
    std::uint32_t regions = 0;
    std::uint32_t bands = 0;

    switch (g_mode) {
        case VisualMode::kV03FullRedraw:
        case VisualMode::kV04FullAnim: {
            wait_us = sync_if_requested();
            const std::uint32_t t0 = time_us_32();
            touched = do_full_redraw(g_mode == VisualMode::kV04FullAnim);
            // A full redraw composes straight into the framebuffer, so all of
            // it is framebuffer exposure. Recorded as commit time, not compose
            // time, because that is what it is.
            commit_us = time_us_32() - t0;
            regions = 1;
            break;
        }
        case VisualMode::kV05Localized:
        case VisualMode::kV06Paced:
        case VisualMode::kV07Environment:
        case VisualMode::kIsolation:
        case VisualMode::kBench10: {
            const Workload& w = active_workload();
            g_prev = g_now;
            g_now = state_for(w, g_anim_ms);

            if (g_path == VisualPath::kLegacy) {
                wait_us = sync_if_requested();
                const std::uint32_t t0 = time_us_32();
                touched = update_legacy(g_now);
                commit_us = time_us_32() - t0;
                regions = 1;
            } else {
                // Composition happens off-screen, so there is nothing to
                // synchronise it with; the vblank wait, when enabled, applies
                // to the commits inside commit_region.
                fb::CommitStats cs;
                wait_us = sync_if_requested();
                update_staged(g_prev, g_now, cs);
                compose_us = cs.compose_us;
                commit_us = cs.commit_us;
                touched = cs.pixels;
                regions = cs.regions;
                bands = cs.bands;
                g_beam_waits += cs.beam_waits;
                g_beam_wait_us += cs.beam_wait_us;
                if (cs.beam_wait_us > g_max_beam_wait_us) {
                    g_max_beam_wait_us = cs.beam_wait_us;
                }
            }
            break;
        }
        case VisualMode::kOff:
        case VisualMode::kV01Static:
        case VisualMode::kV02Brightness:
        case VisualMode::kPattern:
        case VisualMode::kCandidate:
        case VisualMode::kEnvironment:
        // Neither kMovingObjects nor kTraveler reaches here: both return from
        // their own branches above, having already paced themselves and
        // recorded their own figures.
        case VisualMode::kMovingObjects:
        case VisualMode::kTraveler:
            break;
    }

    const std::uint32_t total = time_us_32() - t_start;
    ++g_frames;
    g_total_us_sum += total;
    g_commit_us_sum += commit_us;
    g_last_total_us = total;
    if (total > g_max_total_us) {
        g_max_total_us = total;
    }
    g_last_wait_us = wait_us;
    g_last_compose_us = compose_us;
    g_last_commit_us = commit_us;
    if (commit_us > g_max_commit_us) {
        g_max_commit_us = commit_us;
    }
    g_pixels_written = touched;
    g_regions = regions;
    g_bands = bands;
}

VisualStats visual_stats() {
    VisualStats s;
    s.frames = g_frames;
    const std::uint64_t now = time_us_64();
    s.elapsed_us = now > g_mode_start_us ? now - g_mode_start_us : 0;
    s.rate_centi_hz = rate_centi_hz(g_frames, s.elapsed_us);
    s.last_total_us = g_last_total_us;
    s.max_total_us = g_max_total_us;
    s.mean_total_us =
        g_frames ? static_cast<std::uint32_t>(g_total_us_sum / g_frames) : 0;
    s.last_wait_us = g_last_wait_us;
    s.last_compose_us = g_last_compose_us;
    s.last_commit_us = g_last_commit_us;
    s.max_commit_us = g_max_commit_us;
    s.mean_commit_us =
        g_frames ? static_cast<std::uint32_t>(g_commit_us_sum / g_frames) : 0;
    s.pixels_written = g_pixels_written;
    s.regions = g_regions;
    s.bands = g_bands;
    s.region_overflow = g_region_overflow;
    s.scanout_frames = hal::scanout_frame_count() - g_scanout_at_start;
    s.scanout_rate_centi_hz = rate_centi_hz(s.scanout_frames, s.elapsed_us);
    s.vblank_waits = g_vblank_waits;
    s.beam_waits = g_beam_waits;
    s.beam_wait_us = g_beam_wait_us;
    s.max_beam_wait_us = g_max_beam_wait_us;
    s.writes_are_vblank_synced = g_vsync;
    return s;
}

void visual_select_production() {
    // The staged path and the full environmental workload, at the validated
    // rate. Brightness is the documented operating level rather than the
    // diagnostic 100%: the owner judged brightness acceptable in round 1 and
    // 80% is what the vendor's own demo ships.
    g_path = VisualPath::kStaged;
    g_beam_aware = true;
    g_brightness = patterns::kOperatingBrightnessPercent;
    visual_select(static_cast<int>(VisualMode::kV07Environment));
    visual_set_fps(timing::kProductionTargetFps);
    visual_reset_stats();
}

int visual_production_fps() { return timing::kProductionTargetFps; }

std::uint32_t visual_candidate_commit_us() { return g_candidate_commit_us; }

void visual_reset_stats() { reset_counters(time_us_64()); }

}  // namespace diag
}  // namespace lumen
