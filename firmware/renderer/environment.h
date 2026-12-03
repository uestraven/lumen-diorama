// SPDX-License-Identifier: MIT
// Project LUMEN - the Candidate B environmental animations.
//
// THREE ELEMENTS, THREE CLOCKS, THREE DISJOINT RECTANGLES
//
//   E01  waterwheel        [78,188,82,81]  16 frames  150 ms  2,400 ms loop
//   E02A tailrace          [86,269,61,51]   8 frames  120 ms    960 ms loop
//   E02B downstream wake  [104,320,85,16]  10 frames  160 ms  1,600 ms loop
//
// The rectangles are disjoint - asserted, not assumed - so no two elements can
// ever contend for a pixel and each commits its own region independently. That
// is why this module needs no scheduler: there is nothing to arbitrate.
//
// WHY THE CLOCKS MUST STAY SEPARATE
//
// Each element derives its phase from elapsed time with its own period, so the
// combined pattern repeats only at the least common multiple of the three
// loops - 4,800 ms. Driving them from one counter, or from the application
// update count, would collapse that to a single visible beat and make the
// water pulse in time with the wheel. Moving water in a mill race does not do
// that.
//
// The phase is derived rather than accumulated (lumen/anim_phase.h), so the
// rates are the clock's and not the render loop's, and a region is marked dirty
// ONLY on the updates where that element's frame actually changed.
//
// WHY THE TILES ARE OPAQUE RGB565
//
// Each tile carries the scene behind it as well as the moving water, so a
// region is overwritten completely every phase and there is no restore step to
// get wrong. That makes the tiles' stationary pixels approved background
// pixels, which must stay byte-identical to the background - and the background
// is raw RGB565, so any quantisation would change them. tools/asset_import.py
// proves the property at build time against a per-element permitted-change
// mask: E01 0 violations over 16 frames, E02A 0 over 8, E02B 0 over 10.
//
// DISABLING RESTORES THE BACKGROUND. Frame 0 of each element is an animation
// phase, not the still scene, so stopping without restoring would leave a
// frozen phase on the panel. With all three disabled the framebuffer must be
// identical to static Candidate B, which `fbhash` can prove.
#ifndef LUMEN_FW_ENVIRONMENT_H
#define LUMEN_FW_ENVIRONMENT_H

#include <cstdint>

#include "lumen/anim_phase.h"
#include "lumen/geometry.h"

#include "firmware/renderer/staging.h"

namespace lumen {
namespace fb {

enum class EnvElement : int {
    kE01Wheel = 0,
    kE02Tailrace,
    kE02Wake,
};

constexpr int kEnvElementCount = 3;

// E01's three approved rotation speeds. Each is the same sixteen frames at a
// different phase duration; one revolution is eight loops, because the wheel
// has eightfold rotational symmetry.
//
//   slow      250 ms   4,000 ms loop   32.0 s/rev   1.875  RPM
//   moderate  150 ms   2,400 ms loop   19.2 s/rev   3.125  RPM  <- approved
//   fast      100 ms   1,600 ms loop   12.8 s/rev   4.6875 RPM
enum class WheelSpeed : int { kSlow = 0, kModerate, kFast };

constexpr std::uint32_t kWheelSlowMs = 250;
constexpr std::uint32_t kWheelModerateMs = 150;
constexpr std::uint32_t kWheelFastMs = 100;

const char* wheel_speed_name(WheelSpeed s);
std::uint32_t wheel_speed_period_ms(WheelSpeed s);

// Milli-RPM for a phase duration, so a report can state the mechanical
// rotation rate without floating point. 150 ms -> 3,125.
std::uint32_t wheel_milli_rpm(std::uint32_t period_ms);

const char* env_element_name(EnvElement e);
const char* env_element_id(EnvElement e);  // "e01", "e02a", "e02b"

bool env_available(EnvElement e);
Rect env_rect(EnvElement e);
std::uint16_t env_frames(EnvElement e);
std::uint32_t env_flash_bytes(EnvElement e);
std::uint32_t env_approved_period_ms(EnvElement e);
std::uint32_t env_period_ms(EnvElement e);
std::uint32_t env_loop_ms(EnvElement e);

// Per-element state.
void env_enable(EnvElement e);
void env_disable(EnvElement e);   // restores the approved background over its rect
bool env_enabled(EnvElement e);
int env_frame(EnvElement e);
std::uint32_t env_phase_changes(EnvElement e);
std::uint32_t env_phase_skips(EnvElement e);
bool env_paused(EnvElement e);

void env_pause(EnvElement e);
void env_resume(EnvElement e);
void env_hold(EnvElement e, int frame);   // fixed phase, for deterministic comparison

// All three at once.
void env_enable_all();
void env_disable_all();           // restores static Candidate B over every rect
void env_pause_all();
void env_resume_all();

// Restore every approved default timing, and E01's approved moderate speed.
void env_restore_defaults();

void env_set_wheel_speed(WheelSpeed s);
WheelSpeed env_wheel_speed();

// Combined instrumentation, since the last reset.
struct EnvStats {
    std::uint32_t updates = 0;          // env_tick() calls
    std::uint32_t updates_drawn = 0;    // calls where at least one element drew
    std::uint32_t multi_change = 0;     // calls where two or more changed
    std::uint32_t all_change = 0;       // calls where all three changed
    std::uint32_t last_dirty_px = 0;
    std::uint32_t max_dirty_px = 0;
    std::uint32_t last_regions = 0;
    std::uint32_t last_bands = 0;
    std::uint32_t last_compose_us = 0;
    std::uint32_t last_commit_us = 0;
    std::uint32_t last_total_us = 0;
    std::uint32_t max_compose_us = 0;
    std::uint32_t max_commit_us = 0;
    std::uint32_t max_total_us = 0;
    std::uint32_t beam_waits = 0;
    std::uint32_t beam_wait_us = 0;
    std::uint32_t max_beam_wait_us = 0;
};

const EnvStats& env_stats();
void env_reset_stats();

// Advance every enabled element from the clock and commit the regions whose
// frame changed. Returns the number of elements drawn this call, which is 0 on
// most updates: the shortest phase is 120 ms against a 33 ms update.
int env_tick(std::uint64_t now_ms);

// Compose and commit one element at its current frame, unconditionally.
void env_redraw(EnvElement e);

}  // namespace fb
}  // namespace lumen

#endif  // LUMEN_FW_ENVIRONMENT_H
