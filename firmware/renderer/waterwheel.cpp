// SPDX-License-Identifier: MIT
#include "firmware/renderer/waterwheel.h"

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

// The manifest declares the background first and the wheel second. Asserting
// it here rather than trusting it: the generated header is machine-written, and
// an entry order that silently changed would draw the background as the wheel's
// animation frames and look like an art catastrophe.
static_assert(kEntryCount == 2, "candidate B should hold the background and E01");

constexpr int kBgIndex = 0;
constexpr int kWheelIndex = 1;

static_assert(kEntries[kWheelIndex].frames == 16, "E01 is a sixteen-frame atlas");
static_assert(kEntries[kWheelIndex].frame_width == 82 &&
                  kEntries[kWheelIndex].frame_height == 81,
              "E01 frames are 82x81");
static_assert(kEntries[kWheelIndex].width == 82 && kEntries[kWheelIndex].height == 1296,
              "E01 atlas is 82x1296 - one column, sixteen frames");
static_assert(kEntries[kWheelIndex].origin_x == 78 && kEntries[kWheelIndex].origin_y == 188,
              "E01 sits at (78, 188)");
static_assert(kEntries[kWheelIndex].is_rgb565 == 1,
              "E01 must be raw RGB565: its stationary pixels have to equal the "
              "background exactly, and 2,013 colours cannot be indexed in 256");
static_assert(kEntries[kWheelIndex].opaque == 1, "E01 tiles are complete and opaque");
static_assert(kEntries[kWheelIndex].period_ms == 150,
              "E01's approved phase duration is 150 ms");
static_assert(kEntries[kBgIndex].width == kPhysicalWidth &&
                  kEntries[kBgIndex].height == kPhysicalHeight,
              "candidate B's background must cover the panel");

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
const AssetImage kWheelAtlas = make_rgb565(kWheelIndex);

constexpr int kFw = kEntries[kWheelIndex].frame_width;
constexpr int kFh = kEntries[kWheelIndex].frame_height;
constexpr int kOx = kEntries[kWheelIndex].origin_x;
constexpr int kOy = kEntries[kWheelIndex].origin_y;

PhaseTracker g_phase{AnimPhase{kWheelModerateMs, kEntries[kWheelIndex].frames}};
WheelSpeed g_speed = WheelSpeed::kModerate;
bool g_enabled = false;

// Compose one band of the wheel's region.
//
// The wheel's tiles are OPAQUE and cover the whole rectangle, so the background
// does not strictly need drawing first for the animated case. It is drawn
// anyway, because `ctx` selects between "wheel on top" and "background only"
// and the two paths must produce a region composed the same way - and because a
// band is not cleared before composition, so a path that drew only the wheel
// would depend on the tile covering every pixel of the window, which is a
// property of the artwork rather than of the code.
struct BandCtx {
    int frame;        // -1 means background only, for restoring on disable
};

void compose_band(Surface& stage, const Rect& window, void* ctx) {
    const BandCtx* c = static_cast<const BandCtx*>(ctx);
    draw_asset_region(stage, kBackground, window);
    if (c->frame >= 0) {
        draw_asset_frame(stage, kWheelAtlas, Rect{0, c->frame * kFh, kFw, kFh}, kOx, kOy);
    }
}

void commit(int frame, CommitStats& stats) {
    BandCtx ctx{frame};
    commit_physical_region(Rect{kOx, kOy, kFw, kFh}, compose_band, &ctx,
                           CommitMode::kBeamAware, stats);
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
    // One revolution is eight loops of sixteen frames: the wheel has eightfold
    // rotational symmetry, so 45 degrees of rotation returns it to an identical
    // pose. 60,000 ms per minute, x1000 to keep milli-RPM in integers.
    const std::uint64_t revolution_ms =
        static_cast<std::uint64_t>(period_ms) *
        static_cast<std::uint64_t>(kEntries[kWheelIndex].frames) * 8u;
    return static_cast<std::uint32_t>(60000ull * 1000ull / revolution_ms);
}

bool waterwheel_available() { return kWheelAtlas.valid() && kBackground.valid(); }

Rect waterwheel_rect() { return Rect{kOx, kOy, kFw, kFh}; }

std::uint16_t waterwheel_frames() { return kEntries[kWheelIndex].frames; }

std::uint32_t waterwheel_flash_bytes() { return kEntries[kWheelIndex].bytes; }

void waterwheel_enable() {
    g_enabled = true;
    g_phase.resume();
    g_phase.force_redraw();
}

void waterwheel_disable() {
    g_enabled = false;
    // Restore the original background. Frame 0 is a rotation phase, not the
    // still scene, so stopping without this leaves whichever phase was last
    // drawn frozen on the panel - which looks like a crash rather than like
    // "animation off".
    CommitStats discard;
    commit(-1, discard);
}

bool waterwheel_enabled() { return g_enabled; }

void waterwheel_set_speed(WheelSpeed s) {
    g_speed = s;
    // configure() keeps the current frame, so changing speed does not lurch the
    // wheel back to frame 0.
    g_phase.configure(AnimPhase{wheel_speed_period_ms(s), waterwheel_frames()});
}

WheelSpeed waterwheel_speed() { return g_speed; }

void waterwheel_pause() { g_phase.pause(); }

void waterwheel_resume() {
    g_phase.resume();
    g_phase.force_redraw();
}

bool waterwheel_paused() { return g_phase.paused(); }

void waterwheel_hold(int frame) {
    g_phase.hold(frame);
    g_phase.force_redraw();
}

int waterwheel_frame() { return g_phase.frame(); }

std::uint32_t waterwheel_phase_changes() { return g_phase.changes(); }

bool waterwheel_tick(std::uint64_t now_ms, CommitStats& stats) {
    if (!g_enabled || !waterwheel_available()) {
        return false;
    }
    // Cheap when nothing changed, which is most updates: one 64-bit divide and
    // a comparison. No dirty region is marked and no pixel is written.
    if (!g_phase.advance(now_ms)) {
        return false;
    }
    commit(g_phase.frame(), stats);
    return true;
}

void waterwheel_redraw(CommitStats& stats) {
    if (waterwheel_available()) {
        commit(g_phase.frame(), stats);
    }
}

}  // namespace fb
}  // namespace lumen
