// SPDX-License-Identifier: MIT
// Project LUMEN - E01, the Candidate B waterwheel. The first production
// environmental animation.
//
// WHAT MOVES, AND WHAT MUST NOT
//
// One 82 x 81 rectangle at (78, 188) on Candidate B's approved background.
// Sixteen frames, 150 ms each: a 2,400 ms loop which, because the wheel has
// eightfold symmetry, is one eighth of a revolution - so 19.2 s per revolution
// and 3.125 RPM, the owner's approved moderate speed.
//
// Everything else on the panel is untouched. The waterfall and river beside the
// wheel are STILL: no waterfall animation exists yet and none is implied here.
//
// WHY THE TILES ARE OPAQUE AND RAW RGB565
//
// The approved background contains the wheel in one fixed position, so the
// pixels behind it do not exist anywhere and there is nothing to restore when a
// spoke rotates away. Each frame therefore carries the scene behind the wheel
// as well as the wheel itself, and the region is overwritten completely every
// phase - no restore step, so no previous state can leak.
//
// That makes the stationary parts of the tile approved background pixels, which
// must stay byte-identical to the background. The tile holds 2,013 distinct
// RGB565 colours against an indexed ceiling of 256, so an indexed
// representation cannot store them exactly: raw RGB565 is not a preference
// here, it is the only representation that can satisfy the requirement.
// tools/asset_import.py proves the property at build time against an explicit
// permitted-change mask.
//
// HOW IT REACHES THE PANEL
//
// Through the machinery M0 already validated, unchanged: compose the complete
// region into the bounded 11,520-byte staging band, wait for the scanout beam
// to leave the band, copy the band in one pass. The wheel is 82 x 81 at y=188,
// which straddles the 12-row band grid and so commits as EIGHT bands - 4 rows,
// six full bands, then 5 - rather than the seven a band-aligned region would.
//
// The phase is derived from elapsed time rather than counted in updates
// (lumen/anim_phase.h), so the rotation rate is the clock's and not the render
// loop's, and a dirty region is marked ONLY on the updates where the frame
// actually changes - roughly one in 4.5 at 30 FPS.
#ifndef LUMEN_FW_WATERWHEEL_H
#define LUMEN_FW_WATERWHEEL_H

#include <cstdint>

#include "lumen/anim_phase.h"
#include "lumen/geometry.h"

#include "firmware/renderer/staging.h"

namespace lumen {
namespace fb {

// The three approved rotation speeds. Each is the same sixteen frames at a
// different phase duration; the RPM follows from the wheel's eightfold
// symmetry, so one revolution is eight loops.
//
//   slow      250 ms   4,000 ms loop   32.0 s/rev   1.875  RPM
//   moderate  150 ms   2,400 ms loop   19.2 s/rev   3.125  RPM  <- approved
//   fast      100 ms   1,600 ms loop   12.8 s/rev   4.6875 RPM
enum class WheelSpeed : int { kSlow = 0, kModerate, kFast };

constexpr std::uint32_t kWheelSlowMs = 250;
constexpr std::uint32_t kWheelModerateMs = 150;  // the owner's approved speed
constexpr std::uint32_t kWheelFastMs = 100;

const char* wheel_speed_name(WheelSpeed s);
std::uint32_t wheel_speed_period_ms(WheelSpeed s);

// Milli-RPM for a phase duration, so the report can state the mechanical
// rotation rate without floating point. 150 ms -> 3,125.
std::uint32_t wheel_milli_rpm(std::uint32_t period_ms);

// Is the wheel's artwork linked into this build?
bool waterwheel_available();

// The wheel's placement rectangle on the panel, in physical pixels.
Rect waterwheel_rect();

std::uint16_t waterwheel_frames();
std::uint32_t waterwheel_flash_bytes();

// Enable the animation. Composes the current frame once immediately, so the
// wheel appears without waiting for a phase boundary.
void waterwheel_enable();

// Disable the animation and RESTORE THE ORIGINAL BACKGROUND over the wheel's
// rectangle - frame 0 is not the background, it is a rotation phase, so simply
// stopping would leave whichever phase was last drawn frozen on the panel.
void waterwheel_disable();

bool waterwheel_enabled();

void waterwheel_set_speed(WheelSpeed s);
WheelSpeed waterwheel_speed();

void waterwheel_pause();
void waterwheel_resume();
bool waterwheel_paused();

// Hold one frame, for inspecting phases individually. Clamped into the atlas.
void waterwheel_hold(int frame);

int waterwheel_frame();
std::uint32_t waterwheel_phase_changes();

// Advance the phase from the clock and, if the frame changed, compose and
// commit the region. Returns true if the framebuffer was written.
//
// Call this every update. It is cheap when nothing changed: one 64-bit divide
// and a comparison.
bool waterwheel_tick(std::uint64_t now_ms, CommitStats& stats);

// Compose and commit the region unconditionally, at the current frame.
void waterwheel_redraw(CommitStats& stats);

}  // namespace fb
}  // namespace lumen

#endif  // LUMEN_FW_WATERWHEEL_H
