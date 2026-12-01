// SPDX-License-Identifier: MIT
// Project LUMEN - D06 performance instrumentation.
//
// The brief is emphatic that the LCD refresh rate and the application render
// rate are different things and must be reported separately. They are measured
// by completely different means here:
//
//   * refresh rate  - counted in the scanout DMA completion interrupt, so it is
//                     a direct count of panel frames.
//   * render rate   - counted in the render loop, i.e. how often we finished
//                     composing a new scene into the framebuffer.
//
// On this architecture the render rate can be far below the refresh rate and the
// display still looks correct: the panel keeps re-scanning whatever the
// framebuffer holds. That is the whole point of Architecture B.
#ifndef LUMEN_FW_BENCH_H
#define LUMEN_FW_BENCH_H

#include <cstdint>

#include "lumen/scene.h"
#include "lumen/stats.h"

namespace lumen {
namespace diag {

struct BenchSnapshot {
    bool running = false;
    bool ever_run = false;

    std::uint32_t frames = 0;
    std::uint64_t elapsed_us = 0;

    // Render timing.
    std::uint32_t render_rate_centi_hz = 0;
    std::uint32_t render_mean_us = 0;
    std::uint32_t render_min_us = 0;
    std::uint32_t render_max_us = 0;
    std::uint32_t render_p95_us = 0;
    std::uint32_t render_p99_us = 0;
    bool p95_saturated = false;
    bool p99_saturated = false;
    std::uint32_t histogram_overflow = 0;
    std::uint32_t histogram_resolution_us = 0;

    // Scanout, measured independently of rendering.
    std::uint32_t scanout_frames = 0;
    std::uint32_t scanout_rate_centi_hz = 0;

    // Deadline tracking against the target scene rate.
    std::uint32_t target_rate_centi_hz = 0;
    std::uint32_t missed_deadlines = 0;

    // Workload shape, so a reported rate can be tied to what was drawn.
    int logical_pixels_covered = 0;
    int active_particles = 0;
    std::uint8_t light_level = 0;

    // CPU occupancy estimate: render time as a fraction of wall time, in
    // hundredths of a percent. This is an estimate, not a measurement - it
    // counts time inside the render call and ignores interrupt time.
    std::uint32_t cpu_render_load_centi_pct = 0;

    std::uint32_t dma_errors = 0;
    bool underruns_observable = false;
};

// Target scene update rate from the brief: 20 FPS desired, 10 FPS floor.
constexpr std::uint32_t kTargetSceneRateCentiHz = 2000;
constexpr std::uint32_t kMinimumSceneRateCentiHz = 1000;

// A frame counts as a missed deadline if it took longer than the target frame
// period.
constexpr std::uint32_t kTargetFramePeriodUs = 50000;

void bench_init();

void bench_start();
void bench_stop();
bool bench_running();

// Advance and redraw the benchmark scene once, recording the time taken.
// Returns the render duration in microseconds.
std::uint32_t bench_step(std::uint32_t dt_ms);

BenchSnapshot bench_snapshot();

// Render the benchmark scene once without recording statistics; used when D06
// is reached through the automatic display cycle rather than `bench start`.
void bench_render_only(std::uint32_t dt_ms);

const Scene& bench_scene();

}  // namespace diag
}  // namespace lumen

#endif  // LUMEN_FW_BENCH_H
