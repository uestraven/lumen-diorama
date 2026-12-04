// SPDX-License-Identifier: MIT
// Project LUMEN - M0-F controlled visual diagnostics.
//
// Each mode is selected manually and STAYS SELECTED until changed. Nothing
// cycles, nothing fades, no weather, no global palette animation. That is the
// entire point: the D01..D07 sequence animates so much that it cannot answer
// "is the panel stable?", because nothing in it ever holds still.
//
// While a visual mode is active it owns the framebuffer completely - the
// D01..D07 sequencer is suspended, so there is no second writer to confuse the
// result.
//
// WHAT THE SECOND ROUND ADDED
//
// The owner's results were: V01/V02 stable with a slight fine shimmer, V03/V04
// flickering, V05/V06 stable to 60 FPS, V07 characters blinking several times a
// second. That splits into two unrelated defects, and this module serves both:
//
//   Defect A - V07 blinking. An update path that composes each dirty region
//     COMPLETE into a staging buffer and copies the finished result in
//     (VisualPath::kStaged), alongside the original background-restore-then-draw
//     path (kLegacy) so the two can be compared on identical workloads; plus
//     eight isolation workloads that turn the scene's elements on one at a time.
//
//   Defect B - fine shimmer on detail but not on flat colour. A suite of static
//     patterns, each rendered once and held, chosen so that which ones shimmer
//     identifies the cause. See engine/include/lumen/still_patterns.h.
#ifndef LUMEN_FW_VISUAL_H
#define LUMEN_FW_VISUAL_H

#include <cstdint>

namespace lumen {
namespace diag {

enum class VisualMode : int {
    kOff = 0,        // hand the framebuffer back to the D01..D07 sequencer
    kV01Static,      // compose once, then never write again
    kV02Brightness,  // static image, manual backlight steps
    kV03FullRedraw,  // identical full-frame redraw, continuously
    kV04FullAnim,    // full-frame redraw + one moving sprite
    kV05Localized,   // localized updates only
    kV06Paced,       // localized updates at a requested frame rate
    kV07Environment, // 3 characters + animated water + chimney smoke, localized
    kIsolation,      // one of the eight isolation workloads
    kPattern,        // a single static pattern, composed once and held
    kBench10,        // M1-A: ten characters, for the performance baseline
    kCandidate,      // M1-A: one artistic candidate background, composed once
    kTraveler,       // M1-A CH02: the fourteen accepted environmental
                     // animations plus ONE production Traveler on a verified
                     // route. PACED. Not a villager simulation.
    kMovingObjects,  // M1-A E06-B.1: the environment PLUS independently moving
                     // synthetic diagnostic sprites, rendered through the one
                     // shared composer and the one shared dirty list - and
                     // GENUINELY PACED, unlike kEnvironment.
    kEnvironment,    // M1-A E01/E02: candidate B's approved background with
                     // the waterwheel, tailrace and downstream wake animating,
                     // each on its own clock. Nothing else on the panel moves.
};

const char* visual_mode_name(VisualMode m);

// How a localized update reaches the framebuffer.
enum class VisualPath : int {
    // Restore the background under each sprite's old position, then draw the
    // sprites. The original M0-F implementation, kept so the defect can be
    // reproduced on demand and compared against the fix on the same workload.
    //
    // It is incorrect by construction, not by accident: between the restore and
    // the redraw the framebuffer holds a region with a character erased from it,
    // and the panel is reading the framebuffer throughout.
    kLegacy = 0,
    // Compose each merged dirty region complete in a staging buffer, then copy
    // the finished region in. No intermediate state ever reaches the panel.
    kStaged,
};

const char* visual_path_name(VisualPath p);

// Isolation workloads, selected with `visual iso N`. Everything else -
// brightness, frame pacing, artwork, movement timing - is held constant, so the
// first workload in which blinking appears localises the cause.
constexpr int kIsoCount = 8;
const char* visual_iso_name(int n);         // n is 1..kIsoCount
const char* visual_iso_description(int n);

void visual_init();

// Select the validated production baseline: the staged update path, the
// multi-object living landscape, and the frame rate the owner tested.
//
// Called at boot so the board comes up in the configuration that was physically
// validated, with no serial command required. Everything else - the D01..D07
// sequencer, the legacy path, the isolation workloads, the static patterns -
// remains reachable, but none of it is the default any more.
void visual_select_production();

// The frame rate the production baseline requests.
int visual_production_fps();

// Select a mode. Recomposes as needed. Returns false for an unknown id.
// `id` is 0 for off, 1..7 for V01..V07.
bool visual_select(int id);

// Select isolation workload `n` (1..kIsoCount), using the current path.
bool visual_select_iso(int n);
int visual_current_iso();

// Select the M1-A ten-character benchmark.
//
// This is the representative workload the brief requires BEFORE M1-C commits to
// a production renderer: ten characters with overlapping paths, animated water
// and smoke, and dirty-region sizes that vary from frame to frame because the
// characters move at different speeds.
//
// It uses the M0 diagnostic sprites deliberately. They are engineering test
// data, retained for exactly this purpose, and **this benchmark is not a
// measurement of the future ten-villager simulation** - that will have real
// artwork, a simulation step, weather and lighting on top of this.
bool visual_select_bench10();

// Select M1-A artistic candidate 1, 2 or 3 (A, B, C).
//
// The background is composed ONCE and then held: nothing redraws a stationary
// background, and `fbhash` can prove it. No label, border or overlay is drawn -
// the owner is judging the picture, and anything added to it is a thumb on the
// scale.
bool visual_select_candidate(int n);

// Compose candidate B's approved background once, then let the environmental
// elements animate in their own disjoint regions. Everything else on the panel
// is static, which is what makes a flicker in stationary scenery attributable.
//
// Selecting the mode does NOT switch any element on: it lays down the approved
// still scene, which is also the reference image for `fbhash` comparisons.
bool visual_select_environment();
int visual_current_candidate();

// Select the moving-object mode: candidate B's approved background, the
// fourteen accepted environmental elements, and a deterministic scenario of
// synthetic diagnostic sprites moving over them.
//
// Unlike kEnvironment this mode IS frame-paced - see scene_objects.h. The
// scenario is chosen separately with `scene <A..L>`; selecting the mode with no
// scenario active lays down the environment and moves nothing, which is the
// control case.
bool visual_select_objects();

// Select the CH02 Traveler pilot: candidate B's approved background, the
// fourteen accepted environmental animations, and one production Traveler.
// Paced, like kMovingObjects. The route is chosen separately with `trav A|B`.
bool visual_select_traveler();

// Select static pattern `index` (0..static_pattern_count()-1). Renders it once
// and then never writes to the framebuffer again.
bool visual_select_pattern(int index);
int visual_current_pattern();

VisualMode visual_current();
bool visual_active();

// True while the active mode is one that must never write to the framebuffer
// again after its first compose. Used by the console to state plainly whether
// the image on the glass is being held or redrawn.
bool visual_is_static_hold();

// Advance the active mode. Called every main-loop iteration; does nothing when
// no visual mode is active. `now_us` is a monotonic microsecond timestamp.
void visual_tick(std::uint64_t now_us);

// --- Manual controls ----------------------------------------------------

// Fixed backlight percentage for visual modes, 0..100. Applied immediately.
void visual_set_brightness(int percent);
int visual_brightness();

// Requested application frame rate. 0 means "as fast as possible".
void visual_set_fps(int fps);
int visual_requested_fps();

// Whether an update waits for vertical blanking before writing.
void visual_set_vsync(bool on);
bool visual_vsync();

void visual_set_path(VisualPath p);
VisualPath visual_path();

// Whether a staged band waits for the scanout to leave it before being copied.
void visual_set_beam_aware(bool on);
bool visual_beam_aware();

// --- Measurements -------------------------------------------------------

struct VisualStats {
    std::uint32_t frames = 0;         // application updates performed
    std::uint64_t elapsed_us = 0;     // since the mode was selected
    std::uint32_t rate_centi_hz = 0;  // achieved application rate

    // Separated deliberately. The first implementation reported one figure for
    // all of it, and the 9,358 us result was read as nine milliseconds of
    // framebuffer exposure when most of it was a vertical-blanking wait.
    std::uint32_t last_total_us = 0;    // wait + compose + commit
    std::uint32_t max_total_us = 0;
    std::uint32_t mean_total_us = 0;
    std::uint32_t last_wait_us = 0;     // waiting for vblank, writing nothing
    std::uint32_t last_compose_us = 0;  // building the image off-screen
    std::uint32_t last_commit_us = 0;   // THE FRAMEBUFFER WAS BEING WRITTEN
    std::uint32_t max_commit_us = 0;
    std::uint32_t mean_commit_us = 0;

    std::uint32_t pixels_written = 0;  // physical pixels written last update
    std::uint32_t regions = 0;         // merged dirty regions last update
    std::uint32_t bands = 0;           // staging bands committed last update
    bool region_overflow = false;      // dirty list ran out of slots

    std::uint32_t scanout_frames = 0;  // panel frames during the same interval
    std::uint32_t scanout_rate_centi_hz = 0;
    std::uint32_t vblank_waits = 0;
    std::uint32_t beam_waits = 0;

    // Time spent waiting for the scanout to leave a band before copying into
    // it. Counted but never TOTALLED until now, which left a hole in the
    // breakdown: the owner's 60-second run reported a 12,534 us mean total
    // against 3,630 us of vblank wait and 2,748 us of composition, and the
    // 6,156 us residual had nowhere to be attributed. With twelve bands per
    // update and 600 beam waits across 1,827 updates, this is the most likely
    // place most of it went - and now the arithmetic can close instead of being
    // argued about.
    std::uint32_t beam_wait_us = 0;
    std::uint32_t max_beam_wait_us = 0;
    bool writes_are_vblank_synced = false;
};

VisualStats visual_stats();
void visual_reset_stats();

// Microseconds the last candidate composition spent writing to the framebuffer,
// summed across its 40 bands. The composition itself happens off-screen.
std::uint32_t visual_candidate_commit_us();

}  // namespace diag
}  // namespace lumen

#endif  // LUMEN_FW_VISUAL_H
