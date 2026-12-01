// SPDX-License-Identifier: MIT
#include "firmware/diagnostics/runner.h"

#include "lumen/patterns.h"
#include "lumen/raster.h"

#include "firmware/diagnostics/bench.h"
#include "firmware/hal/backlight.h"
#include "firmware/renderer/framebuffer.h"

namespace lumen {
namespace diag {
namespace {

// Fixed simulation time step for D06, independent of how long the frame
// actually took.
//
// A fixed step rather than the real elapsed time is deliberate: it makes the
// benchmark deterministic and therefore comparable between boards and between
// builds. The visual consequence is that if the board renders at 10 FPS the
// scene runs at half speed rather than skipping detail - which is the right
// trade for a measurement, and the measured rate is reported separately and is
// unaffected either way.
//
// The production renderer in M1 will use real elapsed time instead, so that the
// village keeps wall-clock pace.
constexpr std::uint32_t kSceneStepMs = 50;

Sequencer g_seq;
int g_last_drawn_test = -1;
int g_last_drawn_phase = -1;

void draw_current() {
    Surface s = fb::surface();
    const int test = g_seq.test_id();
    const int phase = g_seq.phase();

    switch (static_cast<TestId>(test)) {
        case TestId::kD01SolidColors:
            patterns::draw_d01(s, phase);
            break;
        case TestId::kD02Gradients:
            patterns::draw_d02(s, phase);
            break;
        case TestId::kD03PixelAccuracy:
            patterns::draw_d03(s, phase);
            break;
        case TestId::kD04IntegerScaling:
            patterns::draw_d04(s, phase);
            break;
        case TestId::kD05Motion:
            patterns::draw_d05(s, g_seq.anim_ticks());
            break;
        case TestId::kD06Workload:
            // D06 always draws through bench_step, so what is on screen during
            // the automatic cycle is exactly what `bench start` measures.
            // bench_step only records statistics while the benchmark is
            // running, so this is also the idle path.
            bench_step(kSceneStepMs);
            break;
        case TestId::kD07Backlight:
            // Apply the brightness BEFORE drawing, so the pattern that names a
            // level is already on screen when that level takes effect. The
            // backlight is driven by PWM on a pin the scanout never touches, so
            // changing it cannot disturb the pixel stream.
            patterns::draw_d07(s, phase, patterns::d07_brightness_percent(phase));
            hal::backlight_set(patterns::d07_brightness_percent(phase));
            break;
    }

    g_last_drawn_test = test;
    g_last_drawn_phase = phase;
}

}  // namespace

void runner_init() {
    g_seq = Sequencer{};
    g_last_drawn_test = -1;
    g_last_drawn_phase = -1;
    draw_current();
}

void runner_tick(std::uint32_t dt_ms) {
    const int before = g_seq.test_id();
    const TickResult r = g_seq.tick(dt_ms);

    // Leaving D07 must restore a sensible operating brightness, whatever phase
    // the sequence was interrupted in.
    if (before == static_cast<int>(TestId::kD07Backlight) &&
        g_seq.test_id() != static_cast<int>(TestId::kD07Backlight)) {
        hal::backlight_set(patterns::kOperatingBrightnessPercent);
    }

    const bool position_changed =
        (g_seq.test_id() != g_last_drawn_test) || (g_seq.phase() != g_last_drawn_phase);
    if (r.redraw || position_changed) {
        draw_current();
    }
}

Sequencer& runner_sequencer() { return g_seq; }

bool runner_select(int test_id) {
    const int before = g_seq.test_id();
    if (!g_seq.select(test_id)) {
        return false;
    }
    if (before == static_cast<int>(TestId::kD07Backlight) &&
        test_id != static_cast<int>(TestId::kD07Backlight)) {
        hal::backlight_set(patterns::kOperatingBrightnessPercent);
    }
    draw_current();
    return true;
}

void runner_cycle() { g_seq.cycle(); }
void runner_pause() { g_seq.pause(); }

const char* runner_current_name() { return g_seq.info().name; }

bool runner_on_workload_test() {
    return g_seq.test_id() == static_cast<int>(TestId::kD06Workload);
}

}  // namespace diag
}  // namespace lumen
