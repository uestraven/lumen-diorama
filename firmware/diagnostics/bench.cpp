// SPDX-License-Identifier: MIT
#include "firmware/diagnostics/bench.h"

#include "pico/time.h"

#include "firmware/hal/rgb_scanout.h"
#include "firmware/renderer/framebuffer.h"

namespace lumen {
namespace diag {
namespace {

Scene g_scene;
DurationStats g_render_stats;

bool g_running = false;
bool g_ever_run = false;
std::uint32_t g_frames = 0;
std::uint64_t g_start_us = 0;
std::uint64_t g_stop_us = 0;
std::uint64_t g_render_total_us = 0;
std::uint32_t g_missed = 0;
std::uint32_t g_scanout_frames_at_start = 0;
std::uint32_t g_scanout_frames_at_stop = 0;
int g_last_covered = 0;

// Seed chosen once so that every board runs an identical scene; comparing
// results between boards is only meaningful if the workload matches.
constexpr std::uint32_t kSceneSeed = 0x4C554D45u;  // 'LUME'

}  // namespace

void bench_init() {
    g_scene.init(kSceneSeed);
    g_render_stats.reset();
    g_running = false;
    g_ever_run = false;
    g_frames = 0;
    g_render_total_us = 0;
    g_missed = 0;
    g_last_covered = 0;
}

void bench_start() {
    g_scene.init(kSceneSeed);
    g_render_stats.reset();
    g_frames = 0;
    g_render_total_us = 0;
    g_missed = 0;
    g_start_us = time_us_64();
    g_scanout_frames_at_start = hal::scanout_frame_count();
    g_running = true;
    g_ever_run = true;
}

void bench_stop() {
    if (!g_running) {
        return;
    }
    g_stop_us = time_us_64();
    g_scanout_frames_at_stop = hal::scanout_frame_count();
    g_running = false;
}

bool bench_running() { return g_running; }

const Scene& bench_scene() { return g_scene; }

void bench_render_only(std::uint32_t dt_ms) {
    g_scene.update(dt_ms);
    Surface s = fb::surface();
    g_last_covered = g_scene.render(s);
}

std::uint32_t bench_step(std::uint32_t dt_ms) {
    const std::uint32_t t0 = time_us_32();
    g_scene.update(dt_ms);
    Surface s = fb::surface();
    g_last_covered = g_scene.render(s);
    const std::uint32_t t1 = time_us_32();
    // 32-bit microsecond subtraction is correct across the wrap because the
    // difference is small; the 64-bit clock is used for elapsed totals.
    const std::uint32_t took = t1 - t0;

    if (g_running) {
        g_render_stats.add(took);
        g_render_total_us += took;
        ++g_frames;
        if (took > kTargetFramePeriodUs) {
            ++g_missed;
        }
    }
    return took;
}

BenchSnapshot bench_snapshot() {
    BenchSnapshot s;
    s.running = g_running;
    s.ever_run = g_ever_run;
    if (!g_ever_run) {
        s.target_rate_centi_hz = kTargetSceneRateCentiHz;
        s.histogram_resolution_us = DurationStats::bucket_width_us();
        s.underruns_observable = hal::scanout_underruns_observable();
        return s;
    }

    const std::uint64_t end_us = g_running ? time_us_64() : g_stop_us;
    const std::uint32_t scanout_end =
        g_running ? hal::scanout_frame_count() : g_scanout_frames_at_stop;

    s.frames = g_frames;
    s.elapsed_us = end_us > g_start_us ? (end_us - g_start_us) : 0;

    s.render_rate_centi_hz = rate_centi_hz(g_frames, s.elapsed_us);
    s.render_mean_us = g_render_stats.mean_us();
    s.render_min_us = g_render_stats.min_us();
    s.render_max_us = g_render_stats.max_us();
    s.render_p95_us = g_render_stats.percentile_us(9500);
    s.render_p99_us = g_render_stats.percentile_us(9900);
    s.p95_saturated = g_render_stats.percentile_saturated(9500);
    s.p99_saturated = g_render_stats.percentile_saturated(9900);
    s.histogram_overflow = g_render_stats.overflow();
    s.histogram_resolution_us = DurationStats::bucket_width_us();

    s.scanout_frames = scanout_end - g_scanout_frames_at_start;
    s.scanout_rate_centi_hz = rate_centi_hz(s.scanout_frames, s.elapsed_us);

    s.target_rate_centi_hz = kTargetSceneRateCentiHz;
    s.missed_deadlines = g_missed;

    s.logical_pixels_covered = g_last_covered;
    s.active_particles = g_scene.active_particles();
    s.light_level = g_scene.light();

    if (s.elapsed_us > 0) {
        s.cpu_render_load_centi_pct = static_cast<std::uint32_t>(
            (g_render_total_us * 10000ull) / s.elapsed_us);
    }

    s.dma_errors = hal::scanout_dma_errors();
    s.underruns_observable = hal::scanout_underruns_observable();
    return s;
}

}  // namespace diag
}  // namespace lumen
