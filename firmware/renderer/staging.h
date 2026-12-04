// SPDX-License-Identifier: MIT
// Project LUMEN - bounded staging buffer for atomic region updates.
//
// THE PROBLEM THIS SOLVES
//
// The RGB interface has no frame memory: the scanout DMA is reading the
// framebuffer continuously, forever, and there is no point at which it is not.
// Any sequence of writes to the framebuffer is therefore visible to the panel in
// whatever intermediate states it passes through. The vertical blanking interval
// is about 925 us, so only an update that completes within 925 us of the vblank
// interrupt is guaranteed never to be caught half-done - and the M0-F
// measurement of a localized update was 9,358 us, ten times that.
//
// Composing into the framebuffer necessarily passes through a state where
// something has been erased and not yet replaced. That is what the owner saw as
// characters blinking.
//
// Composing into a staging buffer does not. The region is built off-screen,
// where nothing is reading it and its duration does not matter, and then copied
// into the framebuffer in one pass. The framebuffer transitions directly from
// the old content to the new content; there is no erased state at all. The copy
// IS exposed to the scanout, but a copy is short (a few microseconds for a
// sprite footprint) and its worst case is a one-frame tear within a band - old
// content above, new content below - which for a sprite that moved one or two
// pixels is not perceptible.
//
// MEMORY
//
// Bounded by construction: one band, kStageRows physical rows of the full panel
// width, allocated statically. Regions taller than one band are committed band
// by band. A second full-resolution framebuffer would cost 460,800 bytes and is
// explicitly out of scope; this costs 11,520.
#ifndef LUMEN_FW_STAGING_H
#define LUMEN_FW_STAGING_H

#include <cstddef>
#include <cstdint>

#include "lumen/color.h"
#include "lumen/geometry.h"
#include "lumen/raster.h"
#include "lumen/still_scene.h"

namespace lumen {
namespace fb {

// Band height in PHYSICAL rows.
//
// Even, so a band always covers whole logical rows - the scene is composed in
// logical coordinates and a half-logical-row band could not be composed at all.
// Twelve rows is six logical rows, which is a quarter of a character sprite, so
// a sprite update is three or four bands and the pond is eleven.
constexpr int kStageRows = 12;
static_assert(kStageRows % kScale == 0, "a band must cover whole logical rows");

constexpr std::size_t kStageBytes =
    static_cast<std::size_t>(kPhysicalWidth) * kStageRows * sizeof(Rgb565);
static_assert(kStageBytes == 11520u, "staging buffer size changed; update the memory budget");

// How a finished band is handed to the framebuffer.
enum class CommitMode : std::uint8_t {
    // Copy as soon as the band is composed. Shortest possible update, with a
    // small chance that the scanout is inside the band during the copy, whose
    // worst case is one torn frame in that band.
    kImmediate,
    // If the scanout is currently inside the band, wait for it to leave before
    // copying. Bounded by kStageRows line periods - about 388 us - and makes a
    // torn band impossible rather than unlikely.
    kBeamAware,
};

// Statistics for one commit_region() call, so the report can separate the time
// spent composing (off-screen, harmless) from the time the framebuffer was
// actually being written (exposed to the panel). The first implementation
// measured only their sum, which is why a 9,358 us figure was read as nine
// milliseconds of exposure when most of it was a vblank wait.
// THREE WRITE DURATIONS, NOT ONE - risk R46.
//
// `commit_us` is the SUM across every band of every region in one call. A
// region is written band by band and EACH BAND independently waits for the
// scanout beam to leave it, so that sum is distributed across as many windows
// as there are bands - up to fourteen regions and dozens of bands in a busy
// update. Comparing it against ONE 986 us blanking interval therefore compares
// two different things, and the measured 873 us at twelve elements was read
// that way until this was separated out.
//
// So the per-BAND maximum is the figure that can be compared against the
// window it actually used, and the per-REGION maximum is what a single
// element's commit costs. Neither replaces the other and the sum is still
// reported, because the total exposure of one update is a real quantity too.
struct CommitStats {
    std::uint32_t regions = 0;
    std::uint32_t bands = 0;
    std::uint32_t pixels = 0;        // physical pixels copied into the framebuffer
    std::uint32_t compose_us = 0;    // time spent building bands off-screen
    std::uint32_t commit_us = 0;     // SUM of framebuffer-write time, all bands
    std::uint32_t max_band_commit_us = 0;    // worst SINGLE band write
    std::uint32_t max_region_commit_us = 0;  // worst SINGLE region, all its bands
    std::uint32_t beam_waits = 0;    // bands that waited for the beam to pass
    std::uint32_t beam_wait_us = 0;
    std::uint32_t max_beam_wait_us = 0;      // worst SINGLE band wait
};

// Compose `logical_region` complete, off-screen, and copy it into the
// framebuffer band by band. Accumulates into `stats`.
void commit_region(const Rect& logical_region, const StillSceneState& st, CommitMode mode,
                   CommitStats& stats);

// A surface over the staging buffer standing in for `physical_window` of the
// framebuffer, addressed in scene coordinates.
//
// `physical_window` must be no wider than the panel and no taller than
// kStageRows; a larger request is clamped, because silently writing past the
// band would corrupt whatever follows it in SRAM.
//
// Exposed so a caller that composes something other than the diagnostic scene -
// the M1-A candidate backgrounds, for instance - uses the same buffer and the
// same addressing rather than a second copy of this logic.
Surface stage_surface(const Rect& physical_window);

// Compose an arbitrary PHYSICAL region band by band and commit it.
//
// `commit_region()` above composes the diagnostic scene; this is the same
// machinery - the same bounded band, the same beam-aware wait, the same
// one-pass copy - with the composition left to the caller. An environmental
// element supplies a function that fills one band window, and gets atomicity
// and beam awareness for free rather than reimplementing them.
//
// `compose` must fill the whole window: the band is NOT cleared first, so a
// partial fill leaves whatever the previous band left behind. That is the same
// contract compose_region() honours, and the reason environmental elements
// draw the background before they draw themselves.
using ComposeBandFn = void (*)(Surface& stage, const Rect& physical_window, void* ctx);

void commit_physical_region(const Rect& physical_region, ComposeBandFn compose,
                            void* ctx, CommitMode mode, CommitStats& stats);

// Address of the staging buffer, for the memory report.
std::uintptr_t stage_base_address();

}  // namespace fb
}  // namespace lumen

#endif  // LUMEN_FW_STAGING_H
