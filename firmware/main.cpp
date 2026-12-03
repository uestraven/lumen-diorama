// SPDX-License-Identifier: MIT
// Project LUMEN - M0 diagnostic firmware entry point.
//
// Boot order matters and is not arbitrary:
//
//   1. Paint the stack, before anything has had a chance to use it deeply, so
//      the high-water measurement covers the whole run.
//   2. Bring up stdio (USB CDC). Non-blocking: we never wait for a host.
//   3. Clear the framebuffer BEFORE scanout starts, so the panel's first frame
//      is a known colour rather than uninitialised SRAM.
//   4. Configure the panel over its slow SPI link, then start scanout. The
//      ST7701S ignores RGB data until Display On has been issued.
//   5. Everything else is optional: a failure in the RTC, the I2C bus or the SD
//      card is reported and the display diagnostics continue regardless.
//
// There is no touchscreen initialisation anywhere in this firmware, and nothing
// in the boot path can block on one. See docs/milestones/M0.md, "Non-touch
// compatibility".
#include <cstdio>

#include "pico/stdlib.h"
#include "pico/time.h"

#include "lumen/color.h"
#include "lumen/patterns.h"

#include "firmware/diagnostics/bench.h"
#include "firmware/diagnostics/console.h"
#include "firmware/diagnostics/runner.h"
#include "firmware/diagnostics/visual.h"
#include "firmware/hal/backlight.h"
#include "firmware/hal/display_timing.h"
#include "firmware/hal/i2c_bus.h"
#include "firmware/hal/signal_tuning.h"
#include "firmware/hal/psram_guard.h"
#include "firmware/hal/rgb_scanout.h"
#include "firmware/hal/rtc.h"
#include "firmware/hal/st7701.h"
#include "firmware/hal/sysinfo.h"
#include "firmware/renderer/framebuffer.h"

namespace {

using namespace lumen;

// Recorded at boot so `info` can report how start-up went even if the terminal
// was attached minutes later.
hal::ScanoutError g_scanout_result = hal::ScanoutError::kOk;
int g_st7701_commands = 0;

// The render loop runs as fast as it can but paces the scene clock to a fixed
// step, so that scene motion is consistent whether the board manages 8 FPS or
// 40. The measured rate is reported separately and is not affected by this.
constexpr std::uint32_t kSceneStepMs = 50;

}  // namespace

int main() {
    // 1. Stack instrumentation first.
    hal::stack_paint();

    // 2. USB CDC. stdio_init_all() returns immediately; no host required.
    stdio_init_all();

    // 3. Deselect the PSRAM footprint before anything else touches the QSPI
    //    bus the firmware executes from. See hal/psram_guard.h.
    hal::psram_guard_deselect();

    //    A known framebuffer before any pixel can be scanned out.
    fb::clear(kBlack);

    // 4. Panel configuration, then scanout, then light.
    //
    // The backlight is brought up OFF and only enabled once scanout is
    // running, so the first thing the owner ever sees is a valid black frame
    // rather than whatever the panel makes of an absent pixel stream.
    hal::backlight_init(0);
    g_st7701_commands = hal::st7701_configure();
    g_scanout_result = hal::scanout_start(fb::pixels());

    // The backlight is enabled EVEN IF scanout failed. A lit but blank panel
    // and a dark panel are different diagnoses - "backlight illuminates but no
    // image appears" versus "the screen remains black" - and the physical
    // validation guide asks the owner to tell us which one they see.
    hal::backlight_set(patterns::kOperatingBrightnessPercent);

    // 5. Optional peripherals. Each failure is recorded, none is fatal.
    // Pad drive strength and slew rate are recorded at their hardware defaults
    // rather than changed. The M0 evidence was gathered with the defaults, and
    // silently altering them here would invalidate the comparison the shimmer
    // investigation depends on. `pads` changes them at run time.
    hal::signal_tuning_init();

    hal::i2c_bus_init();
    hal::rtc_configure();
    // The microSD bus is deliberately NOT brought up here. Nothing needs it
    // until `sd status` or `sd test` is run, and sd::init_card() initialises it
    // lazily. Not configuring SPI1 and driving three pins at boot keeps the
    // set of pins this firmware touches as small as the diagnostics allow,
    // which matters while the non-touch board's pinout is still an assumption.

    diag::bench_init();
    diag::runner_init();
    diag::visual_init();

    // THE PRODUCTION BASELINE IS SELECTED HERE, AT BOOT.
    //
    // M0 closure requires the board to come up in the configuration the owner
    // validated without anyone typing a serial command: the 15 MHz
    // integer-divider pixel clock (chosen in rgb_scanout.cpp, before the first
    // frame) and the staged update path driving the living landscape at 30 FPS.
    //
    // The diagnostics are not removed, only displaced: `visual off` restores the
    // D01..D07 sequencer, `visual path legacy` the superseded update path,
    // `pclk 16` the superseded timing. None of them is the default any more.
    diag::visual_select_production();

    diag::console_init();
    diag::console_banner();

    // Stated on the console at boot so the owner can confirm the baseline
    // without issuing a command - which is itself one of the acceptance items.
    std::printf("production baseline: pixel clock %lu MHz, refresh %lu.%02lu Hz, "
                "staged updates at %d FPS\n",
                static_cast<unsigned long>(hal::scanout_timing().pixel_clock_hz() / 1000000u),
                static_cast<unsigned long>(hal::scanout_timing().refresh_milli_hz() / 1000u),
                static_cast<unsigned long>((hal::scanout_timing().refresh_milli_hz() % 1000u) /
                                           10u),
                diag::visual_production_fps());

    if (g_scanout_result != hal::ScanoutError::kOk) {
        std::printf("FATAL display scanout failed to start: %s\n",
                    hal::scanout_error_name(g_scanout_result));
        std::printf("The non-display diagnostics below still work. The panel will stay dark.\n");
    } else {
        std::printf("display scanout started: %d x %d, %lu Hz nominal, %d init commands\n",
                    timing::kActiveWidth, timing::kActiveHeight,
                    static_cast<unsigned long>(timing::kRefreshMilliHz / 1000u),
                    g_st7701_commands);
    }
    std::printf("\n");

    std::uint32_t last_us = time_us_32();

    // Sub-millisecond remainder, carried between iterations.
    //
    // This matters more than it looks. On a static test such as D01 the loop
    // body is only a few microseconds long, so `delta_us / 1000` is 0 almost
    // every time. Rounding that up to 1 ms - the obvious thing to write - would
    // advance the sequencer by a millisecond every few microseconds, running the
    // test schedule roughly 300x too fast and making every pattern flash past
    // before the owner could photograph it. Accumulating the remainder instead
    // keeps the sequencer on real time regardless of how fast the loop spins.
    std::uint32_t carry_us = 0;

    while (true) {
        const std::uint32_t now_us = time_us_32();
        // Unsigned subtraction is correct across the 32-bit wrap for intervals
        // shorter than ~71 minutes, which a single loop iteration always is.
        const std::uint32_t delta_us = (now_us - last_us) + carry_us;
        last_us = now_us;
        const std::uint32_t delta_ms = delta_us / 1000u;
        carry_us = delta_us % 1000u;

        // A controlled visual mode, when selected, OWNS the framebuffer: the
        // D01..D07 sequencer is suspended so there is no second writer to
        // confuse a stability observation.
        if (diag::visual_active()) {
            diag::visual_tick(time_us_64());
        } else {
            // Display diagnostics: the thing that must keep running. A
            // zero-millisecond tick is valid and cheap - the sequencer still
            // redraws animated tests, and does nothing for static ones.
            diag::runner_tick(delta_ms);
        }

        // D06 is stepped by runner_tick, which records benchmark statistics
        // when the benchmark is running. Nothing extra to do here; stepping the
        // scene a second time would double-count frames.
        (void)kSceneStepMs;

        // Optional bus and flash traffic, to test whether the shimmer depends on
        // contention with the scanout DMA. Off unless `load on` was given, and
        // bounded to a couple of hundred microseconds per iteration so the
        // console stays usable while it runs.
        hal::signal_load_tick();

        // Cheap in the normal case; recovers a scanout that has stopped.
        hal::scanout_health_check();

        diag::console_poll();
        diag::console_periodic(to_ms_since_boot(get_absolute_time()));
    }
}
