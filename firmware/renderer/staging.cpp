// SPDX-License-Identifier: MIT
#include "firmware/renderer/staging.h"

#include "pico/time.h"

#include "lumen/staged_update.h"

#include "firmware/hal/display_timing.h"
#include "firmware/hal/rgb_scanout.h"
#include "firmware/renderer/framebuffer.h"

namespace lumen {
namespace fb {
namespace {

// 32-byte aligned for the same reason as the framebuffer: the copy below moves
// whole words, and an aligned source and destination let the compiler use
// wider loads and stores.
alignas(32) Rgb565 g_stage[static_cast<std::size_t>(kPhysicalWidth) * kStageRows];

static_assert(sizeof(g_stage) == kStageBytes, "staging buffer size changed");

// Wait for the scanout to leave `window`'s rows, if it is inside them.
//
// Bounded: at most the number of rows in the band, one line period each. Returns
// microseconds spent waiting.
std::uint32_t wait_for_beam_to_leave(const Rect& window) {
    if (!hal::scanout_running()) {
        return 0;
    }
    const int row = hal::scanout_estimated_active_row();
    if (row < 0 || row < window.y || row >= window.bottom()) {
        // In blanking, above the band, or below it. All three are safe: the copy
        // takes microseconds and the beam cannot reach the band from above in
        // that time.
        return 0;
    }
    // Inside the band. Wait out the remaining rows plus one line of margin.
    // The line period comes from the ACTIVE scanout timing: at 15 MHz a line is
    // 34.0 us rather than 31.9, and a budget computed from the baseline would
    // expire while the beam was still inside the band.
    const std::uint32_t lines = static_cast<std::uint32_t>(window.bottom() - row) + 1u;
    const std::uint32_t line_us = hal::scanout_timing().line_period_ns() / 1000u + 1u;
    const std::uint32_t budget_us = lines * line_us;
    const std::uint32_t started = time_us_32();
    while (time_us_32() - started < budget_us) {
        const int now = hal::scanout_estimated_active_row();
        if (now < 0 || now < window.y || now >= window.bottom()) {
            break;
        }
        tight_loop_contents();
    }
    return time_us_32() - started;
}

}  // namespace

Surface stage_surface(const Rect& physical_window) {
    Surface s;
    if (!physical_window.empty()) {
        s.pixels = g_stage;
        s.w = physical_window.w < kPhysicalWidth ? physical_window.w : kPhysicalWidth;
        s.h = physical_window.h < kStageRows ? physical_window.h : kStageRows;
        s.stride = kPhysicalWidth;
        s.origin_x = physical_window.x;
        s.origin_y = physical_window.y;
    }
    return s;
}

void commit_region(const Rect& logical_region, const StillSceneState& st, CommitMode mode,
                   CommitStats& stats) {
    const Rect logical = clip(logical_region, logical_viewport());
    if (logical.empty()) {
        return;
    }
    ++stats.regions;

    // Bands are whole logical rows, so the scene can be composed in logical
    // coordinates exactly as a full-frame compose would. The band arithmetic is
    // the engine's and is host-tested; this loop only adds the timing.
    constexpr int kBandLogicalRows = kStageRows / kScale;
    const int bands = band_count(logical, kBandLogicalRows);

    for (int b = 0; b < bands; ++b) {
        const Rect band_logical = band_logical_rect(logical, kBandLogicalRows, b);
        const Rect window = to_physical(band_logical);

        // A staging surface standing in for this window of the framebuffer.
        // origin_* is what makes the scene's own coordinates land in the right
        // place in a buffer that is not the framebuffer.
        Surface s = stage_surface(window);

        const std::uint32_t t0 = time_us_32();
        compose_region(s, band_logical, st);
        const std::uint32_t t1 = time_us_32();
        stats.compose_us += t1 - t0;

        if (mode == CommitMode::kBeamAware) {
            const std::uint32_t waited = wait_for_beam_to_leave(window);
            if (waited > 0) {
                ++stats.beam_waits;
                stats.beam_wait_us += waited;
            }
        }

        Surface dst = fb::surface();
        const std::uint32_t t2 = time_us_32();
        blit_region(dst, s, window);
        stats.commit_us += time_us_32() - t2;

        ++stats.bands;
        stats.pixels += static_cast<std::uint32_t>(window.w) *
                        static_cast<std::uint32_t>(window.h);
    }
}

void commit_physical_region(const Rect& physical_region, ComposeBandFn compose,
                            void* ctx, CommitMode mode, CommitStats& stats) {
    if (compose == nullptr) {
        return;
    }
    const Rect region = clip(physical_region, Rect{0, 0, kPhysicalWidth, kPhysicalHeight});
    if (region.empty()) {
        return;
    }
    ++stats.regions;

    // Bands are aligned to the band grid rather than to the region's own top,
    // so a region starting at an odd row still produces windows the staging
    // buffer can hold and the beam check can reason about.
    std::uint32_t region_commit_us = 0;
    for (int y = region.y; y < region.bottom(); ) {
        const int next = ((y / kStageRows) + 1) * kStageRows;
        const int bottom = next < region.bottom() ? next : region.bottom();
        const Rect window{region.x, y, region.w, bottom - y};

        Surface s = stage_surface(window);

        const std::uint32_t t0 = time_us_32();
        compose(s, window, ctx);
        stats.compose_us += time_us_32() - t0;

        if (mode == CommitMode::kBeamAware) {
            const std::uint32_t waited = wait_for_beam_to_leave(window);
            if (waited > 0) {
                ++stats.beam_waits;
                stats.beam_wait_us += waited;
                if (waited > stats.max_beam_wait_us) {
                    stats.max_beam_wait_us = waited;
                }
            }
        }

        Surface dst = fb::surface();
        const std::uint32_t t2 = time_us_32();
        blit_region(dst, s, window);
        // R46: the per-BAND write is the one that can be compared against the
        // window it used. The sum cannot - see CommitStats.
        const std::uint32_t band_us = time_us_32() - t2;
        stats.commit_us += band_us;
        region_commit_us += band_us;
        if (band_us > stats.max_band_commit_us) {
            stats.max_band_commit_us = band_us;
        }

        ++stats.bands;
        stats.pixels += static_cast<std::uint32_t>(window.w) *
                        static_cast<std::uint32_t>(window.h);
        y = bottom;
    }
    if (region_commit_us > stats.max_region_commit_us) {
        stats.max_region_commit_us = region_commit_us;
    }
}

std::uintptr_t stage_base_address() { return reinterpret_cast<std::uintptr_t>(g_stage); }

}  // namespace fb
}  // namespace lumen
