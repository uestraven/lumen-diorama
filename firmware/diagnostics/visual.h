// SPDX-License-Identifier: MIT
// Project LUMEN - M0-F controlled visual diagnostics (V01..V07).
//
// Each mode is selected manually and STAYS SELECTED until changed. Nothing
// cycles, nothing fades, no weather, no global palette animation. That is the
// entire point: the D01..D07 sequence animates so much that it cannot answer
// "is the panel stable?", because nothing in it ever holds still.
//
// While a visual mode is active it owns the framebuffer completely - the
// D01..D07 sequencer is suspended, so there is no second writer to confuse the
// result.
#ifndef LUMEN_FW_VISUAL_H
#define LUMEN_FW_VISUAL_H

#include <cstdint>

namespace lumen {
namespace diag {

enum class VisualMode : int {
    kOff = 0,      // hand the framebuffer back to the D01..D07 sequencer
    kV01Static,    // compose once, then never write again
    kV02Brightness,  // static image, manual backlight steps
    kV03FullRedraw,  // identical full-frame redraw, continuously
    kV04FullAnim,    // full-frame redraw + one moving sprite
    kV05Localized,   // localized updates only
    kV06Paced,       // localized updates at a requested frame rate
    kV07Environment, // 3 characters + animated water + chimney smoke, localized
};

const char* visual_mode_name(VisualMode m);

void visual_init();

// Select a mode. Recomposes the background as needed. Returns false for an
// unknown id. `id` is 0 for off, 1..7 for V01..V07.
bool visual_select(int id);

VisualMode visual_current();
bool visual_active();

// Advance the active mode. Called every main-loop iteration; does nothing when
// no visual mode is active. `now_us` is a monotonic microsecond timestamp.
void visual_tick(std::uint64_t now_us);

// --- Manual controls ----------------------------------------------------

// Fixed backlight percentage for visual modes, 0..100. Applied immediately.
void visual_set_brightness(int percent);
int visual_brightness();

// Requested application frame rate for V06 (and V04/V05/V07, which honour it
// when non-zero). 0 means "as fast as possible".
void visual_set_fps(int fps);
int visual_requested_fps();

// --- Measurements -------------------------------------------------------

struct VisualStats {
    std::uint32_t frames = 0;          // application updates performed
    std::uint64_t elapsed_us = 0;      // since the mode was selected
    std::uint32_t rate_centi_hz = 0;   // achieved application rate
    std::uint32_t last_render_us = 0;  // most recent update duration
    std::uint32_t max_render_us = 0;
    std::uint32_t mean_render_us = 0;
    std::uint32_t pixels_written = 0;  // physical pixels touched last update
    std::uint32_t scanout_frames = 0;  // panel frames during the same interval
    std::uint32_t scanout_rate_centi_hz = 0;
    std::uint32_t vblank_waits = 0;    // updates deferred to vertical blanking
    bool writes_are_vblank_synced = false;
};

VisualStats visual_stats();
void visual_reset_stats();

// Whether localized updates wait for vertical blanking before writing.
// On by default for the localized modes; exposed so the owner can A/B it.
void visual_set_vsync(bool on);
bool visual_vsync();

}  // namespace diag
}  // namespace lumen

#endif  // LUMEN_FW_VISUAL_H
