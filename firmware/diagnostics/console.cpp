// SPDX-License-Identifier: MIT
#include "firmware/diagnostics/console.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "pico/stdio.h"
#include "pico/stdio_usb.h"
#include "pico/stdlib.h"

#include "lumen/calendar.h"
#include "lumen/command.h"
#include "lumen/diag_assets.h"
#include "lumen/diag_sequence.h"
#include "lumen/patterns.h"
#include "lumen/still_patterns.h"
#include "lumen/storage.h"

#include "firmware/diagnostics/bench.h"
#include "firmware/diagnostics/runner.h"
#include "lumen/dirty.h"

#include "firmware/diagnostics/diag_sprites.h"
#include "firmware/diagnostics/scene_objects.h"
#include "firmware/diagnostics/traveler.h"
#include "firmware/diagnostics/visual.h"
#include "firmware/hal/signal_tuning.h"
#include "firmware/renderer/candidates.h"
#include "firmware/renderer/environment.h"
#include "firmware/renderer/staging.h"
#include "firmware/hal/backlight.h"
#include "firmware/hal/board_pins.h"
#include "firmware/hal/display_timing.h"
#include "firmware/hal/i2c_bus.h"
#include "firmware/hal/psram_guard.h"
#include "firmware/hal/rgb_scanout.h"
#include "firmware/hal/rtc.h"
#include "firmware/hal/st7701.h"
#include "firmware/hal/sysinfo.h"
#include "firmware/lumen_build_info.h"
#include "firmware/renderer/framebuffer.h"
#include "firmware/storage/sd_backend.h"
#include "firmware/storage/sd_card.h"

namespace lumen {
namespace diag {
namespace {

LineReader g_reader;
bool g_was_connected = false;
std::uint32_t g_last_heartbeat_ms = 0;
std::uint32_t g_last_clock_report_ms = 0;

constexpr std::uint32_t kHeartbeatIntervalMs = 5000;
constexpr std::uint32_t kClockReportIntervalMs = 30000;

// Diagnostic verbosity.
//
// `quiet` prints nothing unsolicited at all, which is what a production build
// will eventually default to - a desk ornament that chatters into a serial port
// nobody is reading is just burning cycles. `normal` is the M0 behaviour and
// remains the default for this diagnostic firmware, because the owner's
// validation evidence comes out of that stream. `verbose` adds the update
// timing breakdown for when something is being chased.
enum class LogLevel : int { kQuiet = 0, kNormal, kVerbose };
LogLevel g_log_level = LogLevel::kNormal;

const char* log_level_name(LogLevel l) {
    switch (l) {
        case LogLevel::kQuiet: return "quiet (nothing unsolicited)";
        case LogLevel::kNormal: return "normal (heartbeat + clock)";
        case LogLevel::kVerbose: return "verbose (heartbeat + timing breakdown)";
    }
    return "unknown";
}

// The storage test needs 2 x kPayloadBytes of scratch (4 KiB). That is NOT a
// static array: the read/write test is deferred in M0, and reserving 4 KiB of a
// 44 KiB remaining-SRAM budget for a feature that cannot run would be wasteful.
// It is allocated from the heap at the point of use instead, and the test
// reports a clean failure if the allocation does not succeed. It cannot live on
// the stack either: the core 0 stack is only 4 KiB in total.

// Print a centi-unit fixed-point value as "NN.NN".
void print_centi(const char* label, std::uint32_t centi, const char* unit) {
    std::printf("%-28s %lu.%02lu %s\n", label, static_cast<unsigned long>(centi / 100),
                static_cast<unsigned long>(centi % 100), unit);
}

void print_kv_u32(const char* label, std::uint32_t v, const char* unit) {
    std::printf("%-28s %lu %s\n", label, static_cast<unsigned long>(v), unit);
}

void print_kv_str(const char* label, const char* v) { std::printf("%-28s %s\n", label, v); }

void print_rule() {
    std::printf("------------------------------------------------------------\n");
}

// --- individual report sections -----------------------------------------

void report_firmware() {
    print_rule();
    std::printf("LUMEN M0 DIAGNOSTICS\n");
    print_rule();
    print_kv_str("firmware", LUMEN_FIRMWARE_NAME " " LUMEN_FIRMWARE_VERSION);
    print_kv_str("git commit", LUMEN_GIT_COMMIT_STR);
    print_kv_str("git branch", LUMEN_GIT_BRANCH_STR);
    print_kv_str("git tree", LUMEN_GIT_DIRTY_STR);
    print_kv_str("pico sdk", LUMEN_PICO_SDK_VERSION_STR);
    print_kv_str("compiler", LUMEN_COMPILER_STR);
    print_kv_str("build type", LUMEN_BUILD_TYPE_STR);
    print_kv_str("board header", LUMEN_PICO_BOARD_STR);
    print_kv_str("platform", LUMEN_PICO_PLATFORM_STR);
}

void report_hardware() {
    print_rule();
    std::printf("HARDWARE\n");
    print_rule();
    char idbuf[24] = {};
    hal::board_id_hex(idbuf, sizeof idbuf);
    print_kv_str("board unique id", idbuf);
    print_kv_u32("chip revision", hal::chip_revision(), "");
    print_kv_u32("sys clock", hal::sys_clock_hz() / 1000000u, "MHz");
    print_kv_u32("peri clock", hal::peri_clock_hz() / 1000000u, "MHz");
    print_kv_u32("usb clock", hal::usb_clock_hz() / 1000000u, "MHz");
    print_kv_str("overclocked", hal::sys_clock_hz() > 150000000u ? "YES (UNEXPECTED)" : "no");
    print_kv_u32("flash", board::kFlashBytes / (1024u * 1024u), "MB");
    print_kv_u32("sram total", board::kTotalSramBytes / 1024u, "KiB");
    print_kv_str("psram footprint (GPIO47)",
                 hal::psram_guard_applied()
                     ? "driven high (deselected); PSRAM not used and not required"
                     : "NOT DESELECTED");

    print_kv_u32("st7701 init commands", static_cast<std::uint32_t>(hal::st7701_command_count()),
                 "");
    std::printf("%-28s 0x%02X (RGB666 input, 16 of 18 lines wired = RGB565)\n",
                "st7701 colmod", static_cast<unsigned>(hal::kColmod));

    print_kv_str("backlight control",
                 hal::backlight_available() ? "available (PWM)" : "UNAVAILABLE");
    if (hal::backlight_available()) {
        print_kv_u32("backlight brightness", static_cast<std::uint32_t>(hal::backlight_get()),
                     "%");
        std::printf("%-28s slice %d channel %d (polarity UNVERIFIED, see P15)\n",
                    "backlight pwm", hal::backlight_pwm_slice(), hal::backlight_pwm_channel());
    }

    // I2C inventory. A missing RTC or an unexpected device is exactly the kind
    // of thing the owner needs to see.
    std::uint8_t addrs[16] = {};
    const int n = hal::i2c_scan(addrs, 16);
    std::printf("%-28s %d device(s):", "i2c1 scan", n);
    for (int i = 0; i < n && i < 16; ++i) {
        std::printf(" 0x%02X", static_cast<unsigned>(addrs[i]));
    }
    std::printf("\n");
    print_kv_str("i2c 0x51 (rtc)", hal::i2c_device_present(board::kRtcAddress) ? "present"
                                                                              : "ABSENT");
    print_kv_str("i2c 0x6A/0x6B (imu)",
                 (hal::i2c_device_present(board::kImuAddressL) ||
                  hal::i2c_device_present(board::kImuAddressH))
                     ? "present"
                     : "absent");
    print_kv_str("i2c 0x5D (touch)",
                 hal::i2c_device_present(board::kTouchAddress)
                     ? "PRESENT - this looks like the TOUCH variant"
                     : "absent (expected: non-touch board)");
}

void report_display() {
    print_rule();
    std::printf("DISPLAY SCANOUT\n");
    print_rule();
    print_kv_str("scanout", hal::scanout_running() ? "running" : "NOT RUNNING");
    const hal::ScanoutResources& r = hal::scanout_resources();
    std::printf("%-28s pio%d sm%d (hsync) sm%d (vsync)\n", "sync state machines",
                r.sync_pio_index, r.hsync_sm, r.vsync_sm);
    std::printf("%-28s pio%d sm%d (rgb) sm%d (de)\n", "data state machines",
                r.data_pio_index, r.rgb_sm, r.rgb_de_sm);
    print_kv_u32("pio gpio base", r.gpio_base, "");
    print_kv_u32("pio instr (sync blk)", r.pio_instructions_used_sync, "of 32");
    print_kv_u32("pio instr (data blk)", r.pio_instructions_used_data, "of 32");
    print_kv_u32("dma channel", static_cast<std::uint32_t>(r.dma_channel), "");
    print_kv_u32("dma transfers/frame", timing::kPixelsPerFrame, "x 16-bit");
    const ScanoutTiming& t = hal::scanout_timing();
    print_kv_str("pixel clock configuration", hal::pixel_clock_name(hal::scanout_pixel_clock()));
    print_kv_u32("pixel clock", t.pixel_clock_hz() / 1000000u, "MHz");
    std::printf("%-28s %d x %d active, %d x %d total\n", "timing", timing::kActiveWidth,
                timing::kActiveHeight, timing::kHTotalPixels, timing::kVTotalLines);
    std::printf("%-28s hfp %d hsw %d hbp %d / vfp %d vsw %d vbp %d\n", "porches",
                timing::kHFrontPorch, timing::kHSyncWidth, timing::kHBackPorch,
                timing::kVFrontPorch, timing::kVSyncWidth, timing::kVBackPorch);
    print_centi("nominal refresh", t.refresh_milli_hz() / 10u, "Hz (computed)");
    print_kv_u32("vblank window", t.vblank_micros(), "us");
    print_kv_u32("scanout bandwidth", t.scanout_bytes_per_second() / 1024u, "KiB/s");
    print_kv_u32("line period", t.line_period_ns(), "ns");
    print_kv_str("pio divider", t.divider_is_integer() ? "integer - PCLK phases are all equal"
                                                       : "fractional - PCLK phases alternate");
    print_kv_u32("frames scanned out", hal::scanout_frame_count(), "");
    print_kv_u32("dma errors", hal::scanout_dma_errors(), "");
    print_kv_u32("stall recoveries", hal::scanout_stall_recoveries(),
                 "(non-zero is a finding)");
    print_kv_str("fifo underruns", hal::scanout_underruns_observable()
                                       ? "counted"
                                       : "UNAVAILABLE (no PIO underrun status bit)");
}

void report_memory() {
    print_rule();
    std::printf("MEMORY\n");
    print_rule();
    std::printf("%-28s 0x%08lX\n", "ram base", static_cast<unsigned long>(hal::ram_start()));
    std::printf("%-28s 0x%08lX\n", "ram end", static_cast<unsigned long>(hal::ram_end()));
    std::printf("%-28s 0x%08lX\n", "framebuffer base",
                static_cast<unsigned long>(fb::base_address()));
    print_kv_u32("framebuffer", static_cast<std::uint32_t>(fb::kByteCount) / 1024u, "KiB");
    // Labelled precisely, because the linker-derived and runtime figures
    // measure different things and the difference used to look like a
    // discrepancy. __end__ sits at the START of the .heap section, so this
    // figure EXCLUDES the 2 KiB reserved minimum heap that the section-size sum
    // in scripts/check_memory.py includes. See docs/architecture/MEMORY_BUDGET.md.
    print_kv_u32("static below heap", static_cast<std::uint32_t>(hal::static_used_bytes()),
                 "bytes (to __end__, excl. reserved heap)");
    // Base and limit alongside the free figure, per the owner's direction for
    // R26. Two unexplained discrepancies have now been recorded between a
    // change in static size and the change in the free figure - 116 bytes in
    // M1-A, 8 bytes with E01 - and neither could be attributed because the
    // report gave a free total and nothing to subtract it from. With the
    // addresses printed, the next one can be.
    std::printf("%-28s 0x%08lx\n", "heap base (__end__)",
                static_cast<unsigned long>(hal::bss_end()));
    std::printf("%-28s 0x%08lx\n", "heap limit (__HeapLimit)",
                static_cast<unsigned long>(hal::heap_limit()));
    print_kv_u32("heap region", static_cast<std::uint32_t>(hal::heap_total_bytes()),
                 "bytes (__end__ to __HeapLimit)");
    print_kv_u32("heap used", static_cast<std::uint32_t>(hal::heap_used_bytes()), "bytes");
    print_kv_u32("heap free", static_cast<std::uint32_t>(hal::heap_free_bytes()), "bytes");
    std::printf("%-28s %s\n", "largest free block",
                "not probed - use `memory probe` (it raises the heap high water)");
    // 8 KiB, not the 4 KiB that PICO_STACK_SIZE requests: core 1 is never
    // started, so its stack section is zero bytes and __StackLimit lands at the
    // base of SCRATCH_X, giving core 0 the whole contiguous scratch region.
    // Starting core 1 in a later milestone would halve this.
    print_kv_u32("core0 stack usable", static_cast<std::uint32_t>(hal::core0_stack_total_bytes()),
                 "bytes (both scratch banks; core 1 unused)");
    if (hal::stack_painting_active()) {
        print_kv_u32("core0 stack high water",
                     static_cast<std::uint32_t>(hal::core0_stack_used_bytes()),
                     "bytes (lower bound)");
    } else {
        print_kv_str("core0 stack high water", "UNAVAILABLE (paint not applied)");
    }
    print_kv_u32("core1 stack size", static_cast<std::uint32_t>(hal::core1_stack_total_bytes()),
                 "bytes");
    print_kv_str("core1 stack high water", "UNAVAILABLE (core 1 not started in M0)");
    print_kv_u32("flash assets (tiles)", static_cast<std::uint32_t>(assets::kTileBytes),
                 "bytes");
    print_kv_u32("flash assets (sprites)", static_cast<std::uint32_t>(assets::kSpriteBytes),
                 "bytes");
    print_kv_u32("safety margin target", static_cast<std::uint32_t>(fb::kSafetyMarginBytes),
                 "bytes");
}

void report_rtc() {
    print_rule();
    std::printf("RTC (PCF85063A, UTC)\n");
    print_rule();
    const hal::RtcStatus st = hal::rtc_read();
    print_kv_str("state", hal::rtc_state_name(st.state));
    if (st.state == hal::RtcState::kValid || st.state == hal::RtcState::kOscillatorStopped) {
        char buf[32];
        if (format_iso8601_utc(st.time, buf, sizeof buf) > 0) {
            print_kv_str("time (utc)", buf);
        } else {
            print_kv_str("time (utc)", "unrepresentable");
        }
        static const char* kDays[7] = {"Sunday",   "Monday", "Tuesday", "Wednesday",
                                       "Thursday", "Friday", "Saturday"};
        const int dow = day_of_week(st.time);
        print_kv_str("weekday", (dow >= 0 && dow < 7) ? kDays[dow] : "?");
        print_kv_str("leap year", is_leap_year(st.time.year) ? "yes" : "no");
        print_kv_u32("days in month",
                     static_cast<std::uint32_t>(days_in_month(st.time.year, st.time.month)),
                     "");
    }
    if (st.state == hal::RtcState::kOscillatorStopped) {
        std::printf("  WARNING: the oscillator-stop flag is set. The reported time is NOT\n"
                    "  trustworthy. Set it with: rtc set YYYY-MM-DDTHH:MM:SSZ\n");
        if (!st.set_this_session) {
            // The common case, and the one the owner hit. Say what it means
            // here rather than leaving it to a document: the chip sets this flag
            // when its oscillator has been interrupted and never clears it
            // itself, so seeing it after a power cycle on a board with nothing
            // on BAT1 is the EXPECTED result, not a fault.
            std::printf("\n"
                        "  This is expected if no backup cell is fitted. The PCF85063A has a\n"
                        "  single supply pin: it keeps time only while it is powered. This\n"
                        "  board brings a backup in on the BAT1 connector (SH1.0, 2-pin,\n"
                        "  through a 1N5819 diode and a 100K resistor). With nothing\n"
                        "  connected there, the clock stops whenever USB power is removed and\n"
                        "  this flag is set on every power-up.\n"
                        "\n"
                        "  It is NOT a firmware fault: boot writes only Control_1, never the\n"
                        "  seconds register, so it cannot clear this flag or disturb a clock\n"
                        "  that is still running. `rtc set` clears it and verifies that it\n"
                        "  cleared.\n"
                        "\n"
                        "  To test retention:  rtc set <now>  ->  unplug 30 s  ->  rtc get\n"
                        "  VALID and advanced  = retention works, a cell is fitted.\n"
                        "  OSCILLATOR_STOPPED  = no retention. Expected without a cell.\n");
        }
    }
    std::printf("%-28s 0x%02X\n", "control_1", static_cast<unsigned>(st.control1));
    print_kv_str("  bit 5 STOP", (st.control1 & 0x20u) ? "SET - counter halted" : "clear");
    print_kv_str("  bit 1 12/24h", (st.control1 & 0x02u) ? "12-hour (UNEXPECTED)" : "24-hour");
    print_kv_str("set this session", st.set_this_session ? "yes" : "no");
    print_kv_str("backup connector", "BAT1, SH1.0 2-pin, via 1N5819 + 100K (schematic)");
    print_kv_str("backup cell fitted",
                 "UNVERIFIED - not electrically detectable; needs a physical test");
    print_kv_str("retention requirement",
                 "a cell on BAT1; the RTC has no separate backup supply pin");
}

void report_storage() {
    print_rule();
    std::printf("STORAGE (microSD)\n");
    print_rule();
    const sd::InitResult r = sd::card_ready() ? sd::InitResult::kOk : sd::init_card(nullptr);
    print_kv_str("card detect pin", "NONE on this board; presence inferred from init");
    print_kv_str("init result", sd::init_result_name(r));
    if (r == sd::InitResult::kOk) {
        const sd::CardInfo& info = sd::card_info();
        print_kv_str("card type", sd::card_type_name(info.type));
        print_kv_u32("capacity", static_cast<std::uint32_t>(info.capacity_bytes / (1024ull * 1024ull)),
                     "MiB");
        print_kv_u32("blocks", info.block_count, "x 512 bytes");
        char fsbuf[112] = {};
        sd::describe_filesystem(fsbuf, sizeof fsbuf);
        print_kv_str("filesystem (read-only)", fsbuf);
    } else {
        print_kv_str("card", "absent or not responding (this is not a failure)");
    }
    print_kv_str("read/write test",
                 fwstorage::read_write_supported() ? "available" : "DEFERRED");
    if (!fwstorage::read_write_supported()) {
        std::printf("  reason: %s\n", fwstorage::read_write_unsupported_reason());
    }
}

// One short phrase naming what the panel is actually showing.
//
// The heartbeat and `status` both use it, so they cannot disagree.
void describe_active_workload(char* out, std::size_t cap) {
    if (out == nullptr || cap == 0) {
        return;
    }
    if (!visual_active()) {
        std::snprintf(out, cap, "test=%s phase=%d/%d", runner_current_name(),
                      runner_sequencer().phase() + 1,
                      runner_sequencer().info().phase_count);
        return;
    }
    switch (visual_current()) {
        case VisualMode::kIsolation:
            std::snprintf(out, cap, "mode=iso%d path=%s fps=%d", visual_current_iso(),
                          visual_path() == VisualPath::kStaged ? "staged" : "legacy",
                          visual_requested_fps());
            return;
        case VisualMode::kPattern:
            std::snprintf(out, cap, "mode=pat:%s held",
                          static_pattern_name(visual_current_pattern()));
            return;
        case VisualMode::kCandidate:
            std::snprintf(out, cap, "mode=cand%c held",
                          'A' + static_cast<char>(visual_current_candidate() - 1));
            return;
        case VisualMode::kEnvironment: {
            // One line naming which elements are live and where each is, so a
            // heartbeat in the log is enough to reconstruct what was on screen.
            int on = 0;
            for (int i = 0; i < fb::kEnvElementCount; ++i) {
                if (fb::env_enabled(static_cast<fb::EnvElement>(i))) {
                    ++on;
                }
            }
            std::snprintf(out, cap, "mode=env on=%d e01=%d e02a=%d e02b=%d %s%s",
                          on, fb::env_frame(fb::EnvElement::kE01Wheel),
                          fb::env_frame(fb::EnvElement::kE02Tailrace),
                          fb::env_frame(fb::EnvElement::kE02Wake),
                          fb::wheel_speed_name(fb::env_wheel_speed()),
                          fb::env_paused(fb::EnvElement::kE01Wheel) ? " paused" : "");
            return;
        }
        case VisualMode::kTraveler: {
            // One line naming the route, the facing, the gait row and the
            // achieved paced rate. This mode DOES pace itself, so the rate is
            // an application rate (risk R25).
            const TravStats& ts = trav_stats();
            const CharacterWalk& w = trav_walk();
            static const char* kFace[4] = {"dn", "lt", "rt", "up"};
            std::snprintf(out, cap, "mode=trav rt=%s %s r=%d req=%d ach=%lu.%02lu reg=%lu",
                          trav_route_id(trav_current()),
                          kFace[static_cast<int>(w.facing())], w.row(), trav_fps(),
                          static_cast<unsigned long>(ts.achieved_centi_fps / 100u),
                          static_cast<unsigned long>(ts.achieved_centi_fps % 100u),
                          static_cast<unsigned long>(ts.last_regions));
            return;
        }
        case VisualMode::kMovingObjects: {
            // The paced mode's one-line state: which scenario, how many objects,
            // the requested rate and the achieved one. `scene report` has the
            // rest. The rate here is `steps/elapsed` for a mode that genuinely
            // paces itself, so unlike the environment line it IS an application
            // rate (risk R25).
            const ObjStats& os = obj_stats();
            std::snprintf(out, cap, "mode=obj sc=%s obj=%d req=%d ach=%lu.%02lu r=%lu",
                          obj_scenario_id(obj_current()), obj_pool().count(), obj_fps(),
                          static_cast<unsigned long>(os.achieved_centi_fps / 100u),
                          static_cast<unsigned long>(os.achieved_centi_fps % 100u),
                          static_cast<unsigned long>(os.last_regions));
            return;
        }
        case VisualMode::kBench10:
            std::snprintf(out, cap, "mode=bench10 path=%s fps=%d",
                          visual_path() == VisualPath::kStaged ? "staged" : "legacy",
                          visual_requested_fps());
            return;
        case VisualMode::kV01Static:
        case VisualMode::kV02Brightness:
            // Composed once and held: no update path or rate applies.
            std::snprintf(out, cap, "mode=V0%d held", static_cast<int>(visual_current()));
            return;
        case VisualMode::kOff:
            // visual_active() already excluded this. Listed so -Wswitch-enum
            // keeps this function honest when a mode is added.
            std::snprintf(out, cap, "mode=off");
            return;
        case VisualMode::kV03FullRedraw:
        case VisualMode::kV04FullAnim:
        case VisualMode::kV05Localized:
        case VisualMode::kV06Paced:
        case VisualMode::kV07Environment:
            std::snprintf(out, cap, "mode=V0%d path=%s fps=%d",
                          static_cast<int>(visual_current()),
                          visual_path() == VisualPath::kStaged ? "staged" : "legacy",
                          visual_requested_fps());
            return;
    }
}

void report_visual() {
    print_rule();
    std::printf("CONTROLLED VISUAL DIAGNOSTICS (M0-F)\n");
    print_rule();
    print_kv_str("mode", visual_mode_name(visual_current()));
    print_kv_u32("backlight", static_cast<std::uint32_t>(visual_brightness()), "%");
    if (visual_requested_fps() > 0) {
        print_kv_u32("requested rate", static_cast<std::uint32_t>(visual_requested_fps()),
                     "FPS");
    } else {
        print_kv_str("requested rate", "unpaced (as fast as possible)");
    }
    print_kv_str("writes synced to vblank", visual_vsync() ? "yes" : "no");
    print_kv_str("update path", visual_path_name(visual_path()));
    print_kv_str("staged commits wait for the beam", visual_beam_aware() ? "yes" : "no");
    if (visual_current() == VisualMode::kIsolation) {
        print_kv_str("isolation workload", visual_iso_name(visual_current_iso()));
        std::printf("    %s\n", visual_iso_description(visual_current_iso()));
    }
    if (visual_current() == VisualMode::kPattern) {
        const int pi = visual_current_pattern();
        Rgb565 ca = 0;
        Rgb565 cb = 0;
        static_pattern_colors(pi, &ca, &cb);
        std::printf("  %-34s %s\n", "static pattern", static_pattern_name(pi));
        std::printf("    %s\n", static_pattern_purpose(pi));
        std::printf("  %-34s 0x%04X / 0x%04X\n", "RGB565 values", ca, cb);
        std::printf("  %-34s %d physical px\n", "feature size",
                    static_pattern_feature_px(pi));
        std::printf("  %-34s %d x %d physical\n", "rendered at", kPhysicalWidth,
                    kPhysicalHeight);
    }
    print_kv_str("framebuffer is being held, not redrawn",
                 visual_is_static_hold() ? "yes - use `fbhash` to confirm" : "no");

    if (!visual_active()) {
        print_kv_str("note", "no visual mode selected; use `visual 1`..`visual 7`");
        return;
    }
    const VisualStats v = visual_stats();
    print_kv_u32("application updates", v.frames, "");
    print_kv_u32("elapsed", static_cast<std::uint32_t>(v.elapsed_us / 1000ull), "ms");
    print_centi("application rate", v.rate_centi_hz, "FPS");
    print_rule();
    std::printf("LCD scanout, measured independently of rendering\n");
    print_kv_u32("  panel frames", v.scanout_frames, "");
    print_centi("  measured refresh", v.scanout_rate_centi_hz, "Hz");
    print_rule();
    // Split deliberately. Only the commit figure is time during which the
    // framebuffer was being written and therefore exposed to the scanout; the
    // wait is time spent writing nothing, and composing happens off-screen in
    // the staged path. The first M0-F build reported only the sum, and its
    // 9,358 us result was read as nine milliseconds of exposure when most of it
    // was a vertical-blanking wait.
    print_kv_u32("update total, last", v.last_total_us, "us");
    print_kv_u32("update total, mean", v.mean_total_us, "us");
    print_kv_u32("update total, worst", v.max_total_us, "us");
    print_kv_u32("  of which vblank wait", v.last_wait_us, "us (writes nothing)");
    print_kv_u32("  of which compose", v.last_compose_us, "us (off-screen)");
    print_kv_u32("  of which framebuffer write", v.last_commit_us, "us (EXPOSED)");
    print_kv_u32("framebuffer write, mean", v.mean_commit_us, "us");
    print_kv_u32("framebuffer write, worst", v.max_commit_us, "us");
    print_kv_u32("blanking interval available", hal::scanout_timing().vblank_micros(), "us");
    std::printf("  %-34s %s\n", "worst write fits in blanking",
                v.max_commit_us <= hal::scanout_timing().vblank_micros()
                    ? "yes"
                    : "NO - writes overrun into "
                                                              "active scanout");
    print_kv_u32("dirty regions last update", v.regions, "");
    print_kv_u32("staging bands last update", v.bands, "");
    if (v.region_overflow) {
        print_kv_str("dirty list", "OVERFLOWED - regions were widened; report this");
    }
    print_kv_u32("pixels written last", v.pixels_written, "of 230400");
    if (v.pixels_written > 0) {
        print_centi("  as a share of the panel",
                    static_cast<std::uint32_t>((static_cast<std::uint64_t>(v.pixels_written) *
                                                10000ull) /
                                               230400ull),
                    "%");
    }
    print_kv_u32("vblank waits", v.vblank_waits, "");
    print_kv_u32("beam waits", v.beam_waits, "");
    print_kv_u32("  beam wait total", v.beam_wait_us, "us");
    print_kv_u32("  beam wait, worst update", v.max_beam_wait_us, "us");
    if (v.frames > 0) {
        print_kv_u32("  beam wait, mean per update", v.beam_wait_us / v.frames, "us");
    }
    print_kv_u32("dma errors", hal::scanout_dma_errors(), "");
    print_kv_u32("stall recoveries", hal::scanout_stall_recoveries(), "");
    std::printf("  %-34s %s\n", "note",
                "zero DMA errors means the transfers completed. It is not");
    std::printf("  %-34s %s\n", "", "evidence that the picture looked right.");
}

// The M1-A ten-character performance baseline report.
//
// Every metric the M1-A brief asks for, in one block, so the owner can paste it
// back as a single artefact. Deliberately explicit about what it is NOT.
// Per-element environmental report. Serial only, like every other report
// here: diagnostic controls must not put a menu or a label on the panel,
// because the owner is looking at a diorama.
void report_env_element(fb::EnvElement e) {
    const Rect r = fb::env_rect(e);
    const std::uint32_t pm = fb::env_period_ms(e);
    std::printf("  %-22s %s%s\n", fb::env_element_name(e),
                fb::env_enabled(e) ? "animating" : "disabled",
                fb::env_paused(e) ? ", PAUSED" : "");
    std::printf("      frame %d of %d   rect [%d,%d,%d,%d] = %d px\n",
                fb::env_frame(e), static_cast<int>(fb::env_frames(e)),
                r.x, r.y, r.w, r.h, r.w * r.h);
    std::printf("      phase %lums  cycle %lums  changes %lu  skipped %lu\n",
                static_cast<unsigned long>(pm),
                static_cast<unsigned long>(fb::env_loop_ms(e)),
                static_cast<unsigned long>(fb::env_phase_changes(e)),
                static_cast<unsigned long>(fb::env_phase_skips(e)));
    // E05 separates five quantities that are one thing for E01-E04, so a
    // diagnostic that printed only "frame n of m" could not tell "resting" from
    // "stuck". See engine/include/lumen/anim_phase.h.
    if (fb::env_sequence_steps(e) > 0) {
        const int ph = fb::env_logical_phase(e);
        const std::uint16_t steps = fb::env_sequence_steps(e);
        std::printf("      logical phase %d of %d -> displayed frame %d\n",
                    ph, static_cast<int>(steps), fb::env_frame(e));
        std::printf("      %lums gust (%d x %lums) + %lums resting hold\n",
                    static_cast<unsigned long>(
                        static_cast<std::uint32_t>(steps) * pm),
                    static_cast<int>(steps), static_cast<unsigned long>(pm),
                    static_cast<unsigned long>(fb::env_rest_hold_ms(e)));
        std::printf("      %s now; avoided redraws %lu\n",
                    fb::env_frame(e) == 0 ? "AT REST" : "moving",
                    static_cast<unsigned long>(fb::env_avoided_redraws(e)));
        std::printf("      %d source frames -> %d distinct runtime frames,"
                    " %lu B saved\n",
                    static_cast<int>(fb::env_source_frames(e)),
                    static_cast<int>(fb::env_frames(e)),
                    static_cast<unsigned long>(fb::env_dedup_saved_bytes(e)));
        if (fb::env_phase_offset_ms(e) != 0) {
            std::printf("      cycle offset %lums, so it does not move in step"
                        " with its siblings\n",
                        static_cast<unsigned long>(fb::env_phase_offset_ms(e)));
        }
        if (fb::env_rest_hold_ms(e) % pm != 0) {
            std::printf("      the hold is NOT a whole number of phases"
                        " (%lu/%lu); carried exactly\n",
                        static_cast<unsigned long>(fb::env_rest_hold_ms(e)),
                        static_cast<unsigned long>(pm));
        }
        std::printf("      resting frame 0 is byte-identical to the approved\n");
        std::printf("      background: proven at build time, whole rectangle\n");
    }
    if (e == fb::EnvElement::kE01Wheel) {
        const std::uint32_t mrpm = fb::wheel_milli_rpm(pm);
        std::printf("      %s, %lu.%03lu RPM%s\n",
                    fb::wheel_speed_name(fb::env_wheel_speed()),
                    static_cast<unsigned long>(mrpm / 1000u),
                    static_cast<unsigned long>(mrpm % 1000u),
                    fb::env_wheel_speed() == fb::WheelSpeed::kModerate
                        ? " (owner-approved)" : "");
    }
    std::printf("      atlas %lu B flash, raw RGB565 opaque tiles, 0 B SRAM\n",
                static_cast<unsigned long>(fb::env_flash_bytes(e)));
    if (e == fb::EnvElement::kE04Smoke) {
        std::printf("      composited offline from binary-alpha source; no\n");
        std::printf("      runtime alpha, no particles, no sprite positioning\n");
        std::printf("      activation seam for M4: %s (continuous in M1-A)\n",
                    fb::env_smoke_active() ? "active" : "inactive");
    }
    if (pm != fb::env_approved_period_ms(e)) {
        std::printf("      NOTE timing differs from the approved %lums\n",
                    static_cast<unsigned long>(fb::env_approved_period_ms(e)));
    }
}

// THE COMPACT REPORT - risk R47.
//
// `env status` is about 150 lines and the three report commands together are
// over 200. A burst that long into a terminal with bounded scrollback loses the
// MIDDLE, which is where the simultaneity counters live - and nothing indicates
// that anything was lost. The owner's twelve-element session supplied 25 figures
// and lost eight, and seven of those eight were being printed.
//
// So this is the capturable format: about 25 lines, abbreviated keys, two
// elements per line, no prose, no rules, a fixed field order so a partial
// capture can still be read positionally - and a terminating END marker, which
// is the most valuable line in it, because it makes truncation DETECTABLE
// rather than silent.
//
// `env status` is unchanged and remains the readable report. Two audiences, two
// formats.
// --- The CH02 Traveler pilot reports ----------------------------------

const char* kFaceName[4] = {"down", "left", "right", "up"};

void report_traveler_status() {
    const TravStats& ts = trav_stats();
    const CharacterWalk& w = trav_walk();
    const fb::EnvStats& es = fb::env_stats();
    std::printf("CH02 Traveler pilot - M1-A, one production character\n");
    std::printf("  mode        %s\n", visual_current() == VisualMode::kTraveler
                                          ? "ACTIVE (paced)" : "not selected");
    std::printf("  artwork     %s\n", trav_available()
                                          ? "linked: 128x432, 32x48 frames, 4 dirs, 9 rows"
                                          : "NOT LINKED INTO THIS BUILD");
    std::printf("  route       %s  %s\n", trav_route_id(trav_current()),
                trav_route_name(trav_current()));
    std::printf("  segment     %d of %d   laps %lu   idle periods %lu\n",
                trav_segment() + 1, trav_segment_count(),
                static_cast<unsigned long>(ts.laps),
                static_cast<unsigned long>(ts.idle_periods));
    std::printf("\nThe character now\n");
    std::printf("  facing      %s (atlas column %d)\n",
                kFaceName[static_cast<int>(w.facing())],
                static_cast<int>(w.facing()));
    std::printf("  atlas row   %d   %s\n", w.row(),
                w.walking() ? "walking" : "IDLE");
    std::printf("  gait phase  %d of %d\n", w.walk_phase(), kWalkRows);
    std::printf("  anchor      %d,%d  (+%d/256, +%d/256 sub-pixel)\n",
                w.px(), w.py(), static_cast<int>(w.x() & (kObjOne - 1)),
                static_cast<int>(w.y() & (kObjOne - 1)));
    std::printf("  distance    %lu px walked\n",
                static_cast<unsigned long>(ts.distance_px));
    std::printf("  animated elements under the SPRITE: %d\n",
                trav_elements_under_sprite());
    std::printf("\nCalibration - NONE of this touches the approved artwork\n");
    std::printf("  cycle       %lu ms\n",
                static_cast<unsigned long>(trav_cycle_ms()));
    std::printf("  stride      down %d  left %d  right %d  up %d px/cycle\n",
                trav_stride(Facing::kDown), trav_stride(Facing::kLeft),
                trav_stride(Facing::kRight), trav_stride(Facing::kUp));
    std::printf("  speed       down %d  left %d  right %d  up %d px/s\n",
                static_cast<int>(w.reference_speed(Facing::kDown) >> 8),
                static_cast<int>(w.reference_speed(Facing::kLeft) >> 8),
                static_cast<int>(w.reference_speed(Facing::kRight) >> 8),
                static_cast<int>(w.reference_speed(Facing::kUp) >> 8));
    std::printf("  hysteresis  %d px of ground before the facing turns\n",
                trav_hysteresis_px());
    std::printf("  worst slide %d.%02d px per frame horizontally"
                " (stride/8; NOT zero)\n",
                static_cast<int>(w.max_slide_q8(Facing::kRight) >> 8),
                static_cast<int>(((w.max_slide_q8(Facing::kRight) & 0xFF) * 100) / 256));
    std::printf("  the artwork implies 32-38 px/cycle for left/right, so at a\n");
    std::printf("  40 px stride the residual slide is about 0.63 px/frame.\n");
    std::printf("\nGait accounting\n");
    std::printf("  advances %lu  skipped %lu  turns %lu  turns suppressed %lu\n",
                static_cast<unsigned long>(ts.gait_advances),
                static_cast<unsigned long>(ts.gait_skipped),
                static_cast<unsigned long>(ts.facing_changes),
                static_cast<unsigned long>(ts.facing_suppressed));
    std::printf("\nPacing - THIS MODE ENFORCES ITS DEADLINE\n");
    std::printf("  requested   %lu FPS   budget %lu us\n",
                static_cast<unsigned long>(ts.requested_fps),
                static_cast<unsigned long>(ts.requested_fps > 0
                                               ? 1000000u / ts.requested_fps : 0));
    std::printf("  achieved    %lu.%02lu/s    drawn %lu.%02lu/s\n",
                static_cast<unsigned long>(ts.achieved_centi_fps / 100u),
                static_cast<unsigned long>(ts.achieved_centi_fps % 100u),
                static_cast<unsigned long>(ts.committed_centi_fps / 100u),
                static_cast<unsigned long>(ts.committed_centi_fps % 100u));
    std::printf("  missed      %lu deadline(s), worst %lu us late\n",
                static_cast<unsigned long>(ts.missed_deadlines),
                static_cast<unsigned long>(ts.worst_overrun_us));
    std::printf("  update      last %lu worst %lu mean %lu us\n",
                static_cast<unsigned long>(ts.last_update_us),
                static_cast<unsigned long>(ts.max_update_us),
                static_cast<unsigned long>(ts.steps > 0
                                               ? ts.update_us_sum / ts.steps : 0));
    std::printf("\nThe shared dirty list and the framebuffer\n");
    std::printf("  regions     last %lu worst %lu committed, worst %lu contributed,"
                " limit %d\n",
                static_cast<unsigned long>(ts.last_regions),
                static_cast<unsigned long>(ts.max_regions),
                static_cast<unsigned long>(ts.max_regions_before_merge),
                kMaxDirtyRegions);
    std::printf("  area        last %lu worst %lu px of 230400\n",
                static_cast<unsigned long>(ts.last_dirty_px),
                static_cast<unsigned long>(ts.max_dirty_px));
    std::printf("  overflows   %lu   disjoint %s\n",
                static_cast<unsigned long>(ts.overflows),
                es.dirty_not_disjoint == 0 ? "yes" : "NO");
    std::printf("  fb write    band %lu region %lu sum %lu us, blanking %lu us\n",
                static_cast<unsigned long>(es.max_band_commit_us),
                static_cast<unsigned long>(es.max_region_commit_us),
                static_cast<unsigned long>(es.max_commit_us),
                static_cast<unsigned long>(hal::scanout_timing().vblank_micros()));
    std::printf("  env skipped poses this run: %lu\n",
                static_cast<unsigned long>(ts.env_skipped_poses));
    std::printf("\nPerspective - CH02-P2\n");
    std::printf("  state       %s%s\n",
                trav_perspective_on() ? "ENABLED" : "disabled",
                trav_fixed_height() > 0 ? "  (overridden by a FIXED height)" : "");
    std::printf("  displayed   %dx%d px  (%d%% of the authored 32x48)\n",
                trav_displayed_width(), trav_displayed_height(),
                trav_displayed_percent());
    std::printf("  height range %d..%d px  = %d%%..%d%% of authored\n",
                trav_min_height(), trav_max_height(),
                trav_perspective().percent_of_authored(trav_min_height()),
                trav_perspective().percent_of_authored(trav_max_height()));
    std::printf("  depth points far y=%d  near y=%d  UNITY y=%d\n",
                trav_far_y(), trav_near_y(), trav_unity_y());
    std::printf("  unity y=%d is MEASURED: the cottage door is 54 px tall for\n",
                trav_unity_y());
    std::printf("  a ~1.9 m door = 28.4 px/m, and the character's own scale is\n");
    std::printf("  48 px / 1.7 m = 28.2 px/m. They agree within 1%%.\n");
    std::printf("  THE GRADIENT IS NOT MEASURED - it is the provisional range.\n");
    std::printf("  steps       %d distinct heights, about %d ground rows each\n",
                trav_perspective().height_steps(),
                trav_perspective().rows_per_step());
    std::printf("  hysteresis  %d ground rows before the size changes\n",
                trav_scale_hysteresis());
    std::printf("  fixed       %d  (0 = follow the depth mapping)\n",
                trav_fixed_height());
    std::printf("  changes %lu  suppressed %lu  heights seen %lu..%lu\n",
                static_cast<unsigned long>(ts.scale_changes),
                static_cast<unsigned long>(ts.scale_suppressed),
                static_cast<unsigned long>(ts.min_height_seen),
                static_cast<unsigned long>(ts.max_height_seen));
    std::printf("\nFOREGROUND OCCLUSION IS NOT IMPLEMENTED: the Traveler draws in\n");
    std::printf("FRONT of all scenery. Both routes avoid occluders by design.\n");
}

// Compact, capturable, terminated by END - risk R47's mechanism reused.
void report_traveler_brief() {
    const TravStats& ts = trav_stats();
    const CharacterWalk& w = trav_walk();
    const fb::EnvStats& es = fb::env_stats();
    const std::uint32_t vb = hal::scanout_timing().vblank_micros();
    std::printf("TRAVBRIEF rt %s seg %d/%d up %lus\n",
                trav_route_id(trav_current()), trav_segment() + 1,
                trav_segment_count(),
                static_cast<unsigned long>(hal::uptime_us() / 1000000ull));
    std::printf("char face %d row %d phase %d/%d at %d,%d dist %lu els %d\n",
                static_cast<int>(w.facing()), w.row(), w.walk_phase(), kWalkRows,
                w.px(), w.py(), static_cast<unsigned long>(ts.distance_px),
                trav_elements_under_sprite());
    std::printf("cal cycle %lu stride %d/%d/%d/%d hyst %d\n",
                static_cast<unsigned long>(trav_cycle_ms()),
                trav_stride(Facing::kDown), trav_stride(Facing::kLeft),
                trav_stride(Facing::kRight), trav_stride(Facing::kUp),
                trav_hysteresis_px());
    std::printf("gait adv %lu skip %lu turn %lu supp %lu laps %lu idle %lu\n",
                static_cast<unsigned long>(ts.gait_advances),
                static_cast<unsigned long>(ts.gait_skipped),
                static_cast<unsigned long>(ts.facing_changes),
                static_cast<unsigned long>(ts.facing_suppressed),
                static_cast<unsigned long>(ts.laps),
                static_cast<unsigned long>(ts.idle_periods));
    std::printf("paced yes req %lu ach %lu.%02lu drawn %lu.%02lu\n",
                static_cast<unsigned long>(ts.requested_fps),
                static_cast<unsigned long>(ts.achieved_centi_fps / 100u),
                static_cast<unsigned long>(ts.achieved_centi_fps % 100u),
                static_cast<unsigned long>(ts.committed_centi_fps / 100u),
                static_cast<unsigned long>(ts.committed_centi_fps % 100u));
    std::printf("steps %lu cmt %lu miss %lu late %luus\n",
                static_cast<unsigned long>(ts.steps),
                static_cast<unsigned long>(ts.steps_committed),
                static_cast<unsigned long>(ts.missed_deadlines),
                static_cast<unsigned long>(ts.worst_overrun_us));
    std::printf("upd last %luus worst %luus mean %luus budget %luus\n",
                static_cast<unsigned long>(ts.last_update_us),
                static_cast<unsigned long>(ts.max_update_us),
                static_cast<unsigned long>(ts.steps > 0
                                               ? ts.update_us_sum / ts.steps : 0),
                static_cast<unsigned long>(ts.requested_fps > 0
                                               ? 1000000u / ts.requested_fps : 0));
    std::printf("reg last %lu post %lu pre %lu lim %d ovf %lu ndj %lu\n",
                static_cast<unsigned long>(ts.last_regions),
                static_cast<unsigned long>(ts.max_regions),
                static_cast<unsigned long>(ts.max_regions_before_merge),
                kMaxDirtyRegions, static_cast<unsigned long>(ts.overflows),
                static_cast<unsigned long>(es.dirty_not_disjoint));
    std::printf("px last %lu worst %lu of 230400\n",
                static_cast<unsigned long>(ts.last_dirty_px),
                static_cast<unsigned long>(ts.max_dirty_px));
    std::printf("fbw band %luus region %luus sum %luus blank %luus\n",
                static_cast<unsigned long>(es.max_band_commit_us),
                static_cast<unsigned long>(es.max_region_commit_us),
                static_cast<unsigned long>(es.max_commit_us),
                static_cast<unsigned long>(vb));
    std::printf("bandfits %s SUMISNOTCONTAINMENT\n",
                es.max_band_commit_us <= vb ? "yes" : "NO");
    std::printf("beam n %lu band %luus upd %luus\n",
                static_cast<unsigned long>(es.beam_waits),
                static_cast<unsigned long>(es.max_beam_wait_us),
                static_cast<unsigned long>(es.max_update_beam_wait_us));
    std::printf("envskip %lu dmaerr %lu stall %lu\n",
                static_cast<unsigned long>(ts.env_skipped_poses),
                static_cast<unsigned long>(hal::scanout_dma_errors()),
                static_cast<unsigned long>(hal::scanout_stall_recoveries()));
    const std::uint32_t hfree = static_cast<std::uint32_t>(hal::heap_free_bytes());
    std::printf("mem static %lu stack %lu/%lu heapfree %lu resv %lu\n",
                static_cast<unsigned long>(hal::static_used_bytes()),
                static_cast<unsigned long>(hal::core0_stack_used_bytes()),
                static_cast<unsigned long>(hal::core0_stack_total_bytes()),
                static_cast<unsigned long>(hfree),
                static_cast<unsigned long>(hfree > 16384u ? hfree - 16384u : 0u));
    std::printf("persp %s fixed %d disp %dx%d pct %d\n",
                trav_perspective_on() ? "on" : "off", trav_fixed_height(),
                trav_displayed_width(), trav_displayed_height(),
                trav_displayed_percent());
    std::printf("pcal range %d-%d far %d near %d unity %d hyst %d steps %d\n",
                trav_min_height(), trav_max_height(), trav_far_y(),
                trav_near_y(), trav_unity_y(), trav_scale_hysteresis(),
                trav_perspective().height_steps());
    std::printf("pscale chg %lu supp %lu seen %lu-%lu\n",
                static_cast<unsigned long>(ts.scale_changes),
                static_cast<unsigned long>(ts.scale_suppressed),
                static_cast<unsigned long>(ts.min_height_seen),
                static_cast<unsigned long>(ts.max_height_seen));
    std::printf("occlusion NOTIMPLEMENTED artwork LOCKED36\n");
    std::printf("END\n");
}

// --- The moving-object reports - E06-B.1 §14 ---------------------------

void report_scene_list() {
    std::printf("Moving-object scenarios. Each one's motion is a pure function\n");
    std::printf("of a step counter, so a re-run is identical and a defect is\n");
    std::printf("reproducible. Select with `scene <letter>`.\n\n");
    for (int i = 0; i < kObjScenarioCount; ++i) {
        const ObjScenario s =
            static_cast<ObjScenario>(static_cast<int>(ObjScenario::kA) + i);
        std::printf("  %s  %s\n", obj_scenario_id(s), obj_scenario_name(s));
        std::printf("     %s\n", obj_scenario_purpose(s));
    }
    std::printf("\n  off  despawn everything; the environment is left untouched\n");
    std::printf("\nThe sprites are SYNTHETIC DIAGNOSTIC PATTERNS at butterfly\n");
    std::printf("scale (%dx%d) and inhabitant scale (%dx%d). They are not\n",
                kDiagSmallW, kDiagSmallH, kDiagLargeW, kDiagLargeH);
    std::printf("artwork and must not be presented as production butterflies.\n");
    std::printf("Scenario L is an ENGINEERING STRESS TEST, not a performance claim.\n");
}

void report_object(int slot) {
    const MovingObject& o = obj_pool().at(slot);
    const char* layer = "?";
    switch (o.layer) {
        case ObjLayer::kWaterBelow: layer = "water-below (unused)"; break;
        case ObjLayer::kGround: layer = "ground"; break;
        case ObjLayer::kCharacter: layer = "character"; break;
        case ObjLayer::kAir: layer = "air"; break;
    }
    std::printf("object %d  id %u  %s  %s\n", slot, static_cast<unsigned>(o.id),
                o.visible ? "visible" : "HIDDEN", layer);
    // 8.8 fixed point, printed as whole pixels and 256ths, so sub-pixel motion
    // is visible rather than rounded away.
    std::printf("  pos %d+%d/256, %d+%d/256  frame %d  tile %dx%d\n", o.px(),
                static_cast<int>(o.x & (kObjOne - 1)), o.py(),
                static_cast<int>(o.y & (kObjOne - 1)), o.frame, o.frame_w,
                o.frame_h);
    // THE PIVOT AND THE DEPTH REFERENCE ARE DIFFERENT NUMBERS. For a character
    // they coincide; for a flyer they do not, and conflating them is the defect
    // the importer's foot_anchor warning is about.
    std::printf("  pivot %d,%d (visual anchor)  depth row %d (sort reference)\n",
                o.pivot_x, o.pivot_y, o.depth_row);
    std::printf("  cur  %d,%d %dx%d\n", o.cur.x, o.cur.y, o.cur.w, o.cur.h);
    std::printf("  prev %d,%d %dx%d%s\n", o.prev.x, o.prev.y, o.prev.w, o.prev.h,
                o.prev.empty() ? "  (empty - nothing to erase)" : "");
    std::printf("  animated elements under it: %d\n", obj_elements_under(slot));
}

void report_objects() {
    const MovingObjectPool& p = obj_pool();
    std::printf("Pool: %d of %d slots active, %d dirty rectangles per object\n",
                p.count(), p.capacity(), 2);
    std::printf("Scenario %s  %s\n", obj_scenario_id(obj_current()),
                obj_scenario_name(obj_current()));
    if (p.count() == 0) {
        std::printf("  (nothing spawned; `scene <A..L>` selects a scenario)\n");
        return;
    }
    std::printf("slot  id  lay  pos          frame  cur rect          els\n");
    for (int i = 0; i < p.capacity(); ++i) {
        if (!p.slot_active(i)) {
            continue;
        }
        const MovingObject& o = p.at(i);
        std::printf("%4d %3u  %3d  %4d,%-4d %6d  %4d,%-4d %3dx%-3d %3d%s\n", i,
                    static_cast<unsigned>(o.id), static_cast<int>(o.layer), o.px(),
                    o.py(), o.frame, o.cur.x, o.cur.y, o.cur.w, o.cur.h,
                    obj_elements_under(i), o.visible ? "" : "  HIDDEN");
    }
    std::printf("`object <slot>` for one in full, pivot and depth separately.\n");
}

void report_scene_status() {
    const ObjStats& os = obj_stats();
    const fb::EnvStats& es = fb::env_stats();
    std::printf("Shared moving-object rendering - M1-A E06-B.1\n");
    std::printf("  mode        %s\n", visual_current() == VisualMode::kMovingObjects
                                          ? "ACTIVE (paced)"
                                          : "not selected");
    std::printf("  scenario    %s  %s\n", obj_scenario_id(obj_current()),
                obj_scenario_name(obj_current()));
    std::printf("  objects     %d of %d  (pool is fixed; a full pool refuses a "
                "spawn)\n", obj_pool().count(), obj_pool().capacity());
    std::printf("\nPacing - THIS MODE ENFORCES ITS DEADLINE, unlike `env`\n");
    std::printf("  requested   %lu FPS\n", static_cast<unsigned long>(os.requested_fps));
    std::printf("  achieved    %lu.%02lu/s   steps that ran / elapsed\n",
                static_cast<unsigned long>(os.achieved_centi_fps / 100u),
                static_cast<unsigned long>(os.achieved_centi_fps % 100u));
    std::printf("  drawn       %lu.%02lu/s   steps that wrote at least one region\n",
                static_cast<unsigned long>(os.committed_centi_fps / 100u),
                static_cast<unsigned long>(os.committed_centi_fps % 100u));
    std::printf("  missed      %lu deadline(s), worst %lu us late\n",
                static_cast<unsigned long>(os.missed_deadlines),
                static_cast<unsigned long>(os.worst_overrun_us));
    std::printf("  steps       %lu (%lu committed) over %lu s\n",
                static_cast<unsigned long>(os.steps),
                static_cast<unsigned long>(os.steps_committed),
                static_cast<unsigned long>(os.elapsed_us / 1000000ull));
    std::printf("\nPer-update cost\n");
    std::printf("  update      last %lu us, worst %lu us, mean %lu us\n",
                static_cast<unsigned long>(os.last_update_us),
                static_cast<unsigned long>(os.max_update_us),
                static_cast<unsigned long>(os.steps > 0 ? os.update_us_sum / os.steps
                                                        : 0));
    std::printf("  budget      %d us at %lu FPS\n",
                os.requested_fps > 0 ? static_cast<int>(1000000u / os.requested_fps)
                                     : 0,
                static_cast<unsigned long>(os.requested_fps));
    std::printf("\nThe shared dirty list\n");
    std::printf("  regions     last %lu, worst %lu committed, worst %lu contributed\n",
                static_cast<unsigned long>(os.last_regions),
                static_cast<unsigned long>(os.max_regions),
                static_cast<unsigned long>(os.max_regions_before_merge));
    std::printf("  limit       %d  (kMaxDirtyRegions)\n", kMaxDirtyRegions);
    std::printf("  area        last %lu px, worst %lu px of 230400\n",
                static_cast<unsigned long>(os.last_dirty_px),
                static_cast<unsigned long>(os.max_dirty_px));
    std::printf("  overflows   %lu   must be 0; a widened region does more work\n",
                static_cast<unsigned long>(os.overflows));
    std::printf("  disjoint    %s   two overlapping committed regions would write "
                "a pixel twice\n",
                es.dirty_not_disjoint == 0 ? "yes" : "NO");
    std::printf("\nFramebuffer exposure - three durations, R46\n");
    std::printf("  worst band    %lu us  (comparable to the %lu us blanking)\n",
                static_cast<unsigned long>(es.max_band_commit_us),
                static_cast<unsigned long>(hal::scanout_timing().vblank_micros()));
    std::printf("  worst region  %lu us\n",
                static_cast<unsigned long>(es.max_region_commit_us));
    std::printf("  worst sum     %lu us  NOT comparable to one blanking interval\n",
                static_cast<unsigned long>(es.max_commit_us));
    std::printf("\nPool and environment\n");
    std::printf("  spawns %lu  despawns %lu  REFUSED %lu  peak objects %lu\n",
                static_cast<unsigned long>(os.spawns),
                static_cast<unsigned long>(os.despawns),
                static_cast<unsigned long>(os.refused_spawns),
                static_cast<unsigned long>(os.max_objects));
    std::printf("  skipped poses this scenario: %lu  (a stutter the mean hides)\n",
                static_cast<unsigned long>(os.skipped_poses));
    std::printf("\nOcclusion is NOT IMPLEMENTED: diagnostic sprites render IN "
                "FRONT of all scenery.\n");
}

// The capturable form. Compact, abbreviated, and terminated by END so that a
// truncated capture is detectable rather than silent - risk R47.
void report_scene_brief() {
    const ObjStats& os = obj_stats();
    const fb::EnvStats& es = fb::env_stats();
    const std::uint32_t vb = hal::scanout_timing().vblank_micros();
    std::printf("SCENEBRIEF sc %s obj %d/%d up %lus\n", obj_scenario_id(obj_current()),
                obj_pool().count(), obj_pool().capacity(),
                static_cast<unsigned long>(hal::uptime_us() / 1000000ull));
    std::printf("paced yes req %lu ach %lu.%02lu drawn %lu.%02lu\n",
                static_cast<unsigned long>(os.requested_fps),
                static_cast<unsigned long>(os.achieved_centi_fps / 100u),
                static_cast<unsigned long>(os.achieved_centi_fps % 100u),
                static_cast<unsigned long>(os.committed_centi_fps / 100u),
                static_cast<unsigned long>(os.committed_centi_fps % 100u));
    std::printf("steps %lu cmt %lu miss %lu late %luus\n",
                static_cast<unsigned long>(os.steps),
                static_cast<unsigned long>(os.steps_committed),
                static_cast<unsigned long>(os.missed_deadlines),
                static_cast<unsigned long>(os.worst_overrun_us));
    std::printf("upd last %luus worst %luus mean %luus budget %luus\n",
                static_cast<unsigned long>(os.last_update_us),
                static_cast<unsigned long>(os.max_update_us),
                static_cast<unsigned long>(os.steps > 0 ? os.update_us_sum / os.steps
                                                        : 0),
                static_cast<unsigned long>(os.requested_fps > 0
                                               ? 1000000u / os.requested_fps
                                               : 0));
    std::printf("reg last %lu post %lu pre %lu lim %d ovf %lu ndj %lu\n",
                static_cast<unsigned long>(os.last_regions),
                static_cast<unsigned long>(os.max_regions),
                static_cast<unsigned long>(os.max_regions_before_merge),
                kMaxDirtyRegions, static_cast<unsigned long>(os.overflows),
                static_cast<unsigned long>(es.dirty_not_disjoint));
    std::printf("px last %lu worst %lu of 230400\n",
                static_cast<unsigned long>(os.last_dirty_px),
                static_cast<unsigned long>(os.max_dirty_px));
    std::printf("fbw band %luus region %luus sum %luus blank %luus\n",
                static_cast<unsigned long>(es.max_band_commit_us),
                static_cast<unsigned long>(es.max_region_commit_us),
                static_cast<unsigned long>(es.max_commit_us),
                static_cast<unsigned long>(vb));
    std::printf("bandfits %s SUMISNOTCONTAINMENT\n",
                es.max_band_commit_us <= vb ? "yes" : "NO");
    std::printf("beam n %lu band %luus upd %luus\n",
                static_cast<unsigned long>(es.beam_waits),
                static_cast<unsigned long>(es.max_beam_wait_us),
                static_cast<unsigned long>(es.max_update_beam_wait_us));
    std::printf("pool sp %lu dsp %lu refused %lu peak %lu skips %lu\n",
                static_cast<unsigned long>(os.spawns),
                static_cast<unsigned long>(os.despawns),
                static_cast<unsigned long>(os.refused_spawns),
                static_cast<unsigned long>(os.max_objects),
                static_cast<unsigned long>(os.skipped_poses));
    std::printf("dmaerr %lu stall %lu static %lu stack %lu/%lu\n",
                static_cast<unsigned long>(hal::scanout_dma_errors()),
                static_cast<unsigned long>(hal::scanout_stall_recoveries()),
                static_cast<unsigned long>(hal::static_used_bytes()),
                static_cast<unsigned long>(hal::core0_stack_used_bytes()),
                static_cast<unsigned long>(hal::core0_stack_total_bytes()));
    std::printf("sprites SYNTHETIC notart occlusion NOTIMPLEMENTED\n");
    std::printf("END\n");
}

void report_env_brief() {
    const fb::EnvStats& st = fb::env_stats();
    const VisualStats v = visual_stats();
    const std::uint32_t vb = hal::scanout_timing().vblank_micros();
    int on = 0;
    for (int i = 0; i < fb::kEnvElementCount; ++i) {
        if (fb::env_enabled(static_cast<fb::EnvElement>(i))) {
            ++on;
        }
    }
    std::printf("ENVBRIEF el %d/%d up %lus\n", on, fb::kEnvElementCount,
                static_cast<unsigned long>(hal::uptime_us() / 1000000ull));
    // R25: three different rates, none of them "FPS". Environment mode is
    // UNPACED - visual_tick() returns before the frame pacer - so `ticks` is a
    // free-running loop count and only `drawn` describes the workload.
    std::printf("ticks %lu drawn %lu avoided %lu panelfr %lu\n",
                static_cast<unsigned long>(st.updates),
                static_cast<unsigned long>(st.updates_drawn),
                static_cast<unsigned long>(st.avoided),
                static_cast<unsigned long>(v.scanout_frames));
    std::printf("tickrate %lu.%02lu/s panelrate %lu.%02lu/s UNPACED notfps\n",
                static_cast<unsigned long>(v.rate_centi_hz / 100u),
                static_cast<unsigned long>(v.rate_centi_hz % 100u),
                static_cast<unsigned long>(v.scanout_rate_centi_hz / 100u),
                static_cast<unsigned long>(v.scanout_rate_centi_hz % 100u));
    std::printf("fwd %lu nat %lu fwdupd %lu natall %lu most %lu natmost %lu\n",
                static_cast<unsigned long>(st.forced_draws),
                static_cast<unsigned long>(st.natural_draws),
                static_cast<unsigned long>(st.forced_updates),
                static_cast<unsigned long>(st.natural_all_change),
                static_cast<unsigned long>(st.max_simultaneous),
                static_cast<unsigned long>(st.max_natural_simultaneous));
    std::printf("dirty last %lu worst %lu fwd %lu nat %lu of 230400\n",
                static_cast<unsigned long>(st.last_dirty_px),
                static_cast<unsigned long>(st.max_dirty_px),
                static_cast<unsigned long>(st.max_forced_dirty_px),
                static_cast<unsigned long>(st.max_natural_dirty_px));
    std::printf("regions %lu bands %lu compose worst %luus\n",
                static_cast<unsigned long>(st.last_regions),
                static_cast<unsigned long>(st.last_bands),
                static_cast<unsigned long>(st.max_compose_us));
    // E06-B.1 §5, §7: the SHARED dirty list. `pre` is rectangles contributed,
    // `post` what was committed after merging; with no moving objects they are
    // equal, because the fourteen element rectangles are disjoint. `ovf` must be
    // zero - a widened region does more work and inflates every figure above -
    // and `ndj` must be zero, because two overlapping committed regions means a
    // pixel written twice in one update.
    std::printf("shared pre %lu post %lu obj %lu px %lu lim %d ovf %lu ndj %lu\n",
                static_cast<unsigned long>(st.max_regions_before_merge),
                static_cast<unsigned long>(st.max_merged_regions),
                static_cast<unsigned long>(st.max_obj_regions),
                static_cast<unsigned long>(st.max_merged_px), kMaxDirtyRegions,
                static_cast<unsigned long>(st.dirty_overflows),
                static_cast<unsigned long>(st.dirty_not_disjoint));
    // R46: three write durations. The SUM cannot be compared against one
    // blanking interval; the per-band maximum can.
    std::printf("fbw band %luus region %luus sum %luus blank %luus\n",
                static_cast<unsigned long>(st.max_band_commit_us),
                static_cast<unsigned long>(st.max_region_commit_us),
                static_cast<unsigned long>(st.max_commit_us),
                static_cast<unsigned long>(vb));
    std::printf("bandfits %s SUMISNOTCONTAINMENT\n",
                st.max_band_commit_us <= vb ? "yes" : "NO");
    std::printf("beam n %lu tot %luus band %luus upd %luus\n",
                static_cast<unsigned long>(st.beam_waits),
                static_cast<unsigned long>(st.beam_wait_us),
                static_cast<unsigned long>(st.max_beam_wait_us),
                static_cast<unsigned long>(st.max_update_beam_wait_us));
    std::printf("upd worst %luus dmaerr %lu stall %lu ovf %lu\n",
                static_cast<unsigned long>(st.max_total_us),
                static_cast<unsigned long>(hal::scanout_dma_errors()),
                static_cast<unsigned long>(hal::scanout_stall_recoveries()),
                static_cast<unsigned long>(v.region_overflow ? 1u : 0u));
    const std::uint32_t hfree = static_cast<std::uint32_t>(hal::heap_free_bytes());
    std::printf("heap base %08lX lim %08lX used %lu free %lu\n",
                static_cast<unsigned long>(hal::bss_end()),
                static_cast<unsigned long>(hal::heap_limit()),
                static_cast<unsigned long>(hal::heap_used_bytes()),
                static_cast<unsigned long>(hfree));
    std::printf("static %lu stack %lu/%lu resv %lu\n",
                static_cast<unsigned long>(hal::static_used_bytes()),
                static_cast<unsigned long>(hal::core0_stack_used_bytes()),
                static_cast<unsigned long>(hal::core0_stack_total_bytes()),
                static_cast<unsigned long>(hfree > 16384u ? hfree - 16384u : 0u));
    std::printf("period %lums breeze %s\n",
                static_cast<unsigned long>(fb::env_combined_period_ms()),
                fb::env_breeze_coordinated() ? "ok" : "BROKEN");
    // Two elements per line, so fourteen fit in seven.
    for (int i = 0; i < fb::kEnvElementCount; i += 2) {
        for (int k = 0; k < 2 && i + k < fb::kEnvElementCount; ++k) {
            const fb::EnvElement e = static_cast<fb::EnvElement>(i + k);
            std::printf("%-6s %c ch %5lu sk %3lu av %5lu f %d/%-2d%s",
                        fb::env_element_id(e),
                        fb::env_enabled(e) ? (fb::env_paused(e) ? 'P' : '+') : '-',
                        static_cast<unsigned long>(fb::env_phase_changes(e)),
                        static_cast<unsigned long>(fb::env_phase_skips(e)),
                        static_cast<unsigned long>(fb::env_avoided_redraws(e)),
                        fb::env_frame(e), static_cast<int>(fb::env_frames(e)),
                        k == 0 ? "  " : "");
        }
        std::printf("\n");
    }
    std::printf("END\n");
}

// The combined environmental report: every metric the brief asks for, in one
// block, so the owner can paste it back as a single artefact.
void report_environment() {
    print_rule();
    std::printf("ENVIRONMENTAL ANIMATION - candidate B\n");
    print_rule();
    std::uint32_t flash = 0;
    std::uint32_t area = 0;
    for (int i = 0; i < fb::kEnvElementCount; ++i) {
        const fb::EnvElement e = static_cast<fb::EnvElement>(i);
        if (!fb::env_available(e)) {
            std::printf("  %-22s NOT LINKED\n", fb::env_element_name(e));
            continue;
        }
        report_env_element(e);
        flash += fb::env_flash_bytes(e);
        const Rect r = fb::env_rect(e);
        area += static_cast<std::uint32_t>(r.w) * static_cast<std::uint32_t>(r.h);
    }
    print_rule();
    const fb::EnvStats& st = fb::env_stats();
    print_kv_u32("env updates", st.updates, "");
    print_kv_u32("  with a redraw", st.updates_drawn, "");
    print_kv_u32("  two or more changed", st.multi_change, "");
    print_kv_u32("  every element changed", st.all_change, "");
    print_kv_u32("  most in one update", st.max_simultaneous, "elements");
    // The sequence mechanism's return, measured rather than claimed: logical
    // phase transitions that resolved to the frame already displayed, so no
    // region was marked and no pixel was written.
    print_kv_u32("  avoided redraws (rest)", st.avoided, "");
    print_kv_u32("dirty px, last", st.last_dirty_px, "");
    print_kv_u32("dirty px, worst", st.max_dirty_px, "");
    print_centi("  worst share of panel",
                static_cast<std::uint32_t>((static_cast<std::uint64_t>(st.max_dirty_px) *
                                            10000ull) / 230400ull), "%");
    print_kv_u32("regions, last", st.last_regions, "");
    print_kv_u32("bands, last", st.last_bands, "");
    print_rule();
    print_kv_u32("compose, last", st.last_compose_us, "us");
    print_kv_u32("compose, worst", st.max_compose_us, "us");
    print_kv_u32("fb write, last", st.last_commit_us, "us");
    print_kv_u32("fb write, worst", st.max_commit_us, "us");
    print_kv_u32("total update, last", st.last_total_us, "us");
    print_kv_u32("total update, worst", st.max_total_us, "us");
    print_kv_u32("blanking interval", hal::scanout_timing().vblank_micros(), "us");
    std::printf("  worst write fits in blanking   %s\n",
                st.max_commit_us < hal::scanout_timing().vblank_micros() ? "yes" : "NO");
    print_kv_u32("beam waits", st.beam_waits, "");
    print_kv_u32("beam wait, worst", st.max_beam_wait_us, "us");
    print_rule();
    print_kv_u32("dma errors", hal::scanout_dma_errors(), "");
    print_kv_u32("stall recoveries", hal::scanout_stall_recoveries(), "");
    print_rule();
    print_kv_u32("animation flash", flash, "bytes");
    print_kv_u32("max unmerged dirty area", area, "px");
    print_centi("  share of panel",
                static_cast<std::uint32_t>((static_cast<std::uint64_t>(area) *
                                            10000ull) / 230400ull), "%");
    print_kv_u32("combined pattern", fb::env_combined_period_ms(), "ms");
    std::printf("  current timing   %s%s\n",
                fb::env_current_timing_name(fb::env_current_timing()),
                fb::env_current_timing() == fb::CurrentTiming::kApproved200
                    ? " (approved default)" : " (EXPERIMENT)");
    std::printf("  The clocks are independent; the combined period above is the\n");
    std::printf("  LCM of every element's loop, computed rather than written down.\n");
    std::printf("  SRAM for animation assets: 0 bytes - read from flash in place\n");
    print_rule();
    std::printf("  Stationary scenery inside every tile is byte-identical to\n");
    std::printf("  the approved background, proven at BUILD time against a\n");
    std::printf("  per-element permitted-change mask. The three rectangles are\n");
    std::printf("  disjoint - all 66 pairs, asserted at compile time.\n");
    std::printf("  The three E05 vegetation elements also prove their RESTING\n");
    std::printf("  frame equals the approved background over the whole\n");
    std::printf("  rectangle, so resting costs nothing and restoration is exact.\n");
    std::printf("  Disjointness resolves pixel OWNERSHIP only. It does not bound\n");
    std::printf("  per-update cost: the worst case above is a measurement to make,\n");
    std::printf("  not a conclusion to draw from the geometry.\n");
    print_rule();
}

// The M1-A candidate report. Serial only - nothing is ever drawn over the
// artwork, because the owner is judging the picture.
void report_candidates() {
    print_rule();
    std::printf("M1-A ARTISTIC CANDIDATES\n");
    print_rule();
    const int active = (visual_current() == VisualMode::kCandidate)
                           ? visual_current_candidate()
                           : 0;
    std::uint32_t total_flash = 0;
    for (int n = 1; n <= fb::kCandidateCount; ++n) {
        const fb::Candidate c = static_cast<fb::Candidate>(n);
        const AssetImage& img = fb::candidate_image(c);
        const std::uint32_t bytes = fb::candidate_flash_bytes(c);
        total_flash += bytes;
        std::printf("  %c %-26s %s\n", (n == active) ? '*' : ' ', fb::candidate_name(c),
                    fb::candidate_available(c) ? "" : "NOT LINKED");
        std::printf("      %s\n", fb::candidate_description(c));
        std::printf("      authored %dx%d, scale %dx, %s, %lu B flash\n", img.width,
                    img.height, img.scale,
                    img.format == AssetFormat::kIndexed8 ? "indexed 8bpp" : "raw RGB565",
                    static_cast<unsigned long>(bytes));
        if (img.format == AssetFormat::kIndexed8) {
            std::printf("      palette %d entries\n", img.palette_size);
        }
    }
    print_rule();
    print_kv_u32("candidate flash total", total_flash, "bytes");
    print_centi("  share of 16 MB",
                static_cast<std::uint32_t>((static_cast<std::uint64_t>(total_flash) *
                                            10000ull) / 16777216ull),
                "%");
    print_kv_str("SRAM cost of the artwork", "0 bytes - read from flash in place");
    if (active != 0) {
        print_kv_u32("last composition, framebuffer write", visual_candidate_commit_us(),
                     "us across 40 bands");
        print_kv_str("state", "composed once and held; `fbhash` twice will confirm");
    } else {
        print_kv_str("state", "no candidate selected; use `cand a`, `cand b` or `cand c`");
    }
    print_rule();
    std::printf("PRELIMINARY ARTWORK, accepted for physical comparison only. The\n");
    std::printf("backgrounds are BOX-resampled from generated source illustrations,\n");
    std::printf("so the native-authorship requirement is NOT met. No characters,\n");
    std::printf("water phases or occlusion masks were supplied. No artistic\n");
    std::printf("resolution strategy has been selected.\n");
}

void report_bench10() {
    print_rule();
    std::printf("M1-A TEN-CHARACTER PERFORMANCE BASELINE\n");
    print_rule();
    if (visual_current() != VisualMode::kBench10) {
        print_kv_str("state", "not selected - run `visual bench` first");
        return;
    }
    const VisualStats v = visual_stats();
    const ScanoutTiming& t = hal::scanout_timing();

    print_kv_str("workload", "10 characters, crossing paths, animated pond and smoke");
    print_kv_str("update path", visual_path_name(visual_path()));
    print_kv_u32("characters", static_cast<std::uint32_t>(kStillMoverCount), "");
    print_rule();
    std::printf("Rate\n");
    print_kv_u32("  application updates", v.frames, "");
    print_kv_u32("  elapsed", static_cast<std::uint32_t>(v.elapsed_us / 1000ull), "ms");
    print_centi("  application rate", v.rate_centi_hz, "FPS");
    print_kv_u32("  requested rate", static_cast<std::uint32_t>(visual_requested_fps()),
                 "FPS (0 = unpaced)");
    print_kv_u32("  panel frames", v.scanout_frames, "");
    print_centi("  measured refresh", v.scanout_rate_centi_hz, "Hz");
    print_rule();
    std::printf("Update duration\n");
    print_kv_u32("  total, mean", v.mean_total_us, "us");
    print_kv_u32("  total, worst", v.max_total_us, "us");
    print_kv_u32("  total, last", v.last_total_us, "us");
    print_kv_u32("  composition (off-screen), last", v.last_compose_us, "us");
    print_kv_u32("  framebuffer write, last", v.last_commit_us, "us");
    print_kv_u32("  framebuffer write, mean", v.mean_commit_us, "us");
    print_kv_u32("  framebuffer write, worst", v.max_commit_us, "us");
    print_kv_u32("  vertical-blank wait, last", v.last_wait_us, "us");
    print_kv_u32("  beam wait, total", v.beam_wait_us, "us");
    print_kv_u32("  beam wait, worst update", v.max_beam_wait_us, "us");
    if (v.frames > 0) {
        print_kv_u32("  beam wait, mean per update", v.beam_wait_us / v.frames, "us");
    }
    print_kv_u32("  blanking available", t.vblank_micros(), "us");
    std::printf("  %-34s %s\n", "  worst write fits in blanking",
                v.max_commit_us <= t.vblank_micros() ? "yes" : "NO");
    print_rule();
    std::printf("Dirty regions\n");
    print_kv_u32("  merged regions, last update", v.regions, "");
    print_kv_u32("  staging bands, last update", v.bands, "");
    print_kv_u32("  pixels written, last update", v.pixels_written, "of 230400");
    if (v.pixels_written > 0) {
        print_centi("  area as a share of the panel",
                    static_cast<std::uint32_t>(
                        (static_cast<std::uint64_t>(v.pixels_written) * 10000ull) / 230400ull),
                    "%");
    }
    if (v.region_overflow) {
        print_kv_str("  dirty list", "OVERFLOWED - report this");
    }
    print_rule();
    std::printf("Integrity and memory\n");
    print_kv_u32("  dma errors", hal::scanout_dma_errors(), "");
    print_kv_u32("  stall recoveries", hal::scanout_stall_recoveries(), "");
    print_kv_u32("  heap free", static_cast<std::uint32_t>(hal::heap_free_bytes()), "bytes");
    print_kv_u32("  heap used", static_cast<std::uint32_t>(hal::heap_used_bytes()), "bytes");
    if (hal::stack_painting_active()) {
        print_kv_u32("  core0 stack high water",
                     static_cast<std::uint32_t>(hal::core0_stack_used_bytes()),
                     "bytes (lower bound)");
    } else {
        print_kv_str("  core0 stack high water", "unavailable (stack not painted)");
    }
    print_rule();
    std::printf("THIS IS NOT A MEASUREMENT OF THE PRODUCTION SIMULATION.\n");
    std::printf("Ten diagnostic sprites over diagnostic scenery, with no simulation\n");
    std::printf("step, no weather, no lighting transitions and no production artwork.\n");
    std::printf("It is the engineering floor M1-C has to beat, not the ceiling it has\n");
    std::printf("to reach. The 10 FPS requirement, 20 FPS desired figure and 30 FPS\n");
    std::printf("provisional target all still refer to the representative workload.\n");
}

void report_signal() {
    print_rule();
    std::printf("SIGNAL PARAMETERS (M0-F shimmer investigation)\n");
    print_rule();
    print_kv_u32("pad drive strength", static_cast<std::uint32_t>(hal::signal_drive_ma()),
                 "mA (default 4)");
    print_kv_str("pad slew rate", hal::signal_slew_fast() ? "fast" : "slow (default)");
    print_kv_str("scanout DMA bus priority",
                 hal::signal_dma_priority_high() ? "high" : "default");
    print_kv_str("bus load generator", hal::signal_load() ? "ON" : "off");
    if (hal::signal_load()) {
        print_kv_u32("  load bursts", hal::signal_load_bursts(), "");
        std::printf("  %-34s 0x%08lX\n", "  load checksum",
                    static_cast<unsigned long>(hal::signal_load_checksum()));
    }
    print_rule();
    std::printf("Panel data bus\n");
    print_kv_u32("  data lines driven", static_cast<std::uint32_t>(board::kLcdDataBits),
                 "of the panel's 18");
    print_kv_str("  undriven panel inputs", "LCD_R0 and LCD_B0 - not wired to any GPIO");
    print_kv_str("  COLMOD programmed", "0x60 (18-bit RGB666 input)");
    print_kv_str("  effective format", "RGB565");
    print_rule();
    std::printf("Pixel clock, and the data setup window\n");
    const ScanoutTiming& t = hal::scanout_timing();
    print_kv_str("  configuration", hal::pixel_clock_name(hal::scanout_pixel_clock()));
    print_kv_u32("  system clock", timing::kSysClockHz / 1000000u,
                 "MHz (rated maximum, not overclocked)");
    print_kv_u32("  pixel clock", t.pixel_clock_hz() / 1000000u, "MHz");
    print_centi("  computed refresh", t.refresh_milli_hz() / 10u, "Hz");
    std::printf("  %-34s %lu + %lu/256\n", "  pclk generator divider",
                static_cast<unsigned long>(t.div_int),
                static_cast<unsigned long>(t.div_frac256));
    print_kv_str("  data state machine clock", "system clock, divider 1.0");
    print_rule();
    std::printf("PCLK low phase - the window the data has to settle in\n");
    if (t.divider_is_integer()) {
        std::printf("  %-34s %lu system cycles, EVERY cycle\n", "  duration",
                    static_cast<unsigned long>(t.pclk_low_cycles_min()));
        print_kv_str("  variation", "none - the divider is an integer");
    } else {
        std::printf("  %-34s %lu or %lu system cycles, alternating\n", "  duration",
                    static_cast<unsigned long>(t.pclk_low_cycles_min()),
                    static_cast<unsigned long>(t.pclk_low_cycles_max()));
        std::printf("  %-34s %lu of every %lu are the SHORT kind\n", "  variation",
                    static_cast<unsigned long>(t.short_cycles_per_pattern()),
                    static_cast<unsigned long>(t.jitter_period_sm_cycles()));
        std::printf("  %-34s %lu pixels\n", "  pattern repeats every",
                    static_cast<unsigned long>(t.jitter_period_pixels()));
    }
    std::printf("  %-34s %lu ps\n", "  system clock period",
                static_cast<unsigned long>(t.sys_period_ps()));
    print_rule();
    std::printf("CALCULATED setup margin, for latencies of 3 to 5 system cycles\n");
    for (std::uint32_t l = 3; l <= 5; ++l) {
        std::printf("  latency %lu cycles: %6ld ps .. %6ld ps\n",
                    static_cast<unsigned long>(l),
                    static_cast<long>(t.setup_ps_min(l)), static_cast<long>(t.setup_ps_max(l)));
    }
    std::printf("\n");
    std::printf("  These figures are ARITHMETIC over the PIO programs, NOT measurements.\n");
    std::printf("  Measuring the real setup time at the panel's pins needs an\n");
    std::printf("  oscilloscope or logic analyser; this project has neither. The\n");
    std::printf("  exact latency - input synchroniser, wait, out, pad delay - is not\n");
    std::printf("  known to better than a cycle or two, which is why a range is given.\n");
    std::printf("  What holds across the whole range: an integer divider removes the\n");
    std::printf("  shorter of the two windows. See M0F_TIMING_INVESTIGATION.md.\n");
    print_rule();
    std::printf("Nothing here writes to the panel's registers. Voltage, charge-pump,\n");
    std::printf("gamma and inversion settings are exactly as the manufacturer's\n");
    std::printf("initialisation sequence left them.\n");
}

void report_framebuffer_hash() {
    print_rule();
    std::printf("FRAMEBUFFER CHECKSUM\n");
    print_rule();
    const std::uint32_t crc = fb::checksum();
    std::printf("  %-34s 0x%08lX\n", "CRC-32 of 460800 bytes",
                static_cast<unsigned long>(crc));
    const std::uint32_t prev = fb::last_checksum();
    const bool have_prev = fb::checksum_taken();
    if (have_prev) {
        std::printf("  %-34s 0x%08lX\n", "previous value",
                    static_cast<unsigned long>(prev));
        std::printf("  %-34s %s\n", "framebuffer since last check",
                    prev == crc ? "UNCHANGED" : "CHANGED");
    } else {
        print_kv_str("previous value", "none yet - run `fbhash` again to compare");
    }
    fb::remember_checksum(crc);
    std::printf("\n");
    std::printf("Two identical values taken a while apart prove the firmware is not\n");
    std::printf("writing to the framebuffer. If the image still shimmers while this\n");
    std::printf("value is constant, the cause is downstream of the framebuffer and\n");
    std::printf("nothing the renderer does can be responsible.\n");
}

void report_diagnostics() {
    print_rule();
    std::printf("DIAGNOSTIC SEQUENCE\n");
    print_rule();
    Sequencer& q = runner_sequencer();
    print_kv_str("current test", runner_current_name());
    print_kv_u32("phase", static_cast<std::uint32_t>(q.phase() + 1), "");
    print_kv_u32("phases in test", static_cast<std::uint32_t>(q.info().phase_count), "");
    const char* mode = "?";
    switch (q.mode()) {
        case SequencerMode::kCycle: mode = "cycle"; break;
        case SequencerMode::kHold: mode = "hold"; break;
        case SequencerMode::kPaused: mode = "paused"; break;
    }
    print_kv_str("mode", mode);
    print_kv_u32("cycles completed", q.cycles_completed(), "");
}

void report_bench() {
    print_rule();
    std::printf("BENCHMARK (D06 representative workload)\n");
    print_rule();
    const BenchSnapshot s = bench_snapshot();
    if (!s.ever_run) {
        print_kv_str("state", "never run - use `bench start`");
        print_centi("target scene rate", s.target_rate_centi_hz, "FPS");
        return;
    }
    print_kv_str("state", s.running ? "running" : "stopped");
    print_kv_u32("render frames", s.frames, "");
    print_kv_u32("elapsed", static_cast<std::uint32_t>(s.elapsed_us / 1000ull), "ms");
    print_rule();
    std::printf("Scene update / render rate (what the CPU achieved)\n");
    print_centi("  scene update rate", s.render_rate_centi_hz, "FPS");
    print_centi("  target", s.target_rate_centi_hz, "FPS");
    print_centi("  minimum acceptable", kMinimumSceneRateCentiHz, "FPS");
    print_kv_str("  meets target",
                 s.render_rate_centi_hz >= s.target_rate_centi_hz ? "yes" : "no");
    print_kv_str("  meets minimum",
                 s.render_rate_centi_hz >= kMinimumSceneRateCentiHz ? "yes" : "no");
    print_rule();
    std::printf("LCD scanout refresh rate (independent of rendering)\n");
    print_kv_u32("  panel frames", s.scanout_frames, "");
    print_centi("  measured refresh", s.scanout_rate_centi_hz, "Hz");
    print_centi("  computed refresh", hal::scanout_timing().refresh_milli_hz() / 10u, "Hz");
    print_rule();
    std::printf("Render time distribution\n");
    print_kv_u32("  average", s.render_mean_us, "us");
    print_kv_u32("  best case", s.render_min_us, "us");
    print_kv_u32("  worst case", s.render_max_us, "us");
    std::printf("%-28s %lu us%s\n", "  95th percentile",
                static_cast<unsigned long>(s.render_p95_us),
                s.p95_saturated ? " (SATURATED: >= histogram limit)" : "");
    std::printf("%-28s %lu us%s\n", "  99th percentile",
                static_cast<unsigned long>(s.render_p99_us),
                s.p99_saturated ? " (SATURATED: >= histogram limit)" : "");
    print_kv_u32("  histogram resolution", s.histogram_resolution_us, "us");
    print_kv_u32("  samples above limit", s.histogram_overflow, "");
    std::printf("  note: percentiles are bucket UPPER bounds, so they never understate.\n");
    print_rule();
    print_kv_u32("missed deadlines", s.missed_deadlines, "frames over 50 ms");
    print_centi("cpu load (render only)", s.cpu_render_load_centi_pct, "%");
    print_kv_u32("logical px covered", static_cast<std::uint32_t>(s.logical_pixels_covered),
                 "per frame");
    print_kv_u32("active particles", static_cast<std::uint32_t>(s.active_particles), "");
    print_kv_u32("light level", s.light_level, "/255");
    print_kv_u32("dma errors", s.dma_errors, "");
    print_kv_str("fifo underruns", s.underruns_observable ? "counted" : "UNAVAILABLE");
}

// Explicit, opt-in heap probe.
//
// Kept out of the routine report because newlib's free() never returns address
// space to the system: probing advances the heap break permanently, and every
// later heap reading would reflect that. Printing the break before and after
// makes the cost visible instead of silently corrupting the next measurement.
void cmd_memory_probe() {
    print_rule();
    std::printf("HEAP PROBE\n");
    print_rule();
    std::printf("WARNING: this permanently raises the heap high-water mark, because\n");
    std::printf("newlib's free() does not return address space to the system. Run it\n");
    std::printf("AFTER recording heap figures for P09, not before.\n\n");

    const std::uintptr_t before = hal::heap_break();
    const std::size_t largest = hal::probe_largest_free_block_bytes();
    const std::uintptr_t after = hal::heap_break();

    print_kv_u32("largest free block", static_cast<std::uint32_t>(largest), "bytes");
    std::printf("%-28s 0x%08lX\n", "heap break before",
                static_cast<unsigned long>(before));
    std::printf("%-28s 0x%08lX\n", "heap break after",
                static_cast<unsigned long>(after));
    print_kv_u32("heap break moved by", static_cast<std::uint32_t>(after - before), "bytes");
    print_kv_u32("heap free now", static_cast<std::uint32_t>(hal::heap_free_bytes()), "bytes");
    std::printf("\nReboot the board to restore the original heap state.\n");
}

void report_uptime() {
    char buf[32];
    hal::format_uptime(hal::uptime_us(), buf, sizeof buf);
    print_kv_str("uptime", buf);
    print_kv_u32("uptime seconds", static_cast<std::uint32_t>(hal::uptime_us() / 1000000ull),
                 "s");
}

void print_help() {
    print_rule();
    std::printf("COMMANDS\n");
    print_rule();
    std::printf("  help                        list these commands\n");
    std::printf("  info                        firmware and hardware information\n");
    std::printf("  status                      runtime health summary\n");
    std::printf("  display cycle               resume automatic test cycling\n");
    std::printf("  display pause               hold the current test and phase\n");
    std::printf("  display test D01..D07       run one display test\n");
    std::printf("  bench start                 begin the representative benchmark\n");
    std::printf("  bench stop                  end the benchmark\n");
    std::printf("  bench report                print benchmark results\n");
    std::printf("  rtc get                     read the RTC (UTC)\n");
    std::printf("  rtc set YYYY-MM-DDTHH:MM:SSZ  set the RTC from a UTC timestamp\n");
    std::printf("  sd status                   report microSD card state\n");
    std::printf("  sd test                     non-destructive storage test\n");
    print_rule();
    std::printf("  CONTROLLED VISUAL DIAGNOSTICS (M0-F)\n");
    std::printf("  visual 1 | V01              static image, composed once\n");
    std::printf("  visual 2 | V02              brightness reference\n");
    std::printf("  visual 3 | V03              identical full-frame redraw\n");
    std::printf("  visual 4 | V04              full-frame redraw + 1 sprite\n");
    std::printf("  visual 5 | V05              localized animation\n");
    std::printf("  visual 6 | V06              localized, paced (use `fps`)\n");
    std::printf("  visual 7 | V07              environmental animation\n");
    std::printf("  visual off                  resume D01..D07 cycling\n");
    std::printf("  visual status               mode, rates and pixel counts\n");
    std::printf("  visual vsync on | off       sync localized writes to blanking\n");
    std::printf("  visual iso [1..8]           isolation workloads; no argument lists them\n");
    std::printf("  visual bench [status]       M1-A ten-character performance baseline\n");
    print_rule();
    std::printf("M1-A ARTISTIC COMPARISON\n");
    std::printf("  cand a | b | c              show one candidate background, held\n");
    std::printf("  cand status                 all three, with flash and format detail\n");
    std::printf("  env on | off                all three environmental elements\n");
    std::printf("  env e02 on | off            both E02 water elements\n");
    std::printf("  env e03 on | off            all five E03 water elements\n");
    std::printf("  env currents 200 | 280      approved default | slower experiment\n");
    std::printf("  e03a1|e03a2|e03a3 <cmd>     approach | middle | outflow current\n");
    std::printf("  e03b | e03c <cmd>           bridge channel | pool reflections\n");
    std::printf("  e04 | smoke <cmd>           chimney smoke (continuous)\n");
    std::printf("  e05a | willow <cmd>        willow fronds (rests)\n");
    std::printf("  e05c | flowers <cmd>       flowers (rests)\n");
    std::printf("  a1 | a2 | a3 <cmd>         E06-A canopy: main, tip, lower\n");
    std::printf("  env e06a|breeze|canopy on|off   the passing breeze, all three\n");
    std::printf("  env e05 | veg on|off       willow and flowers\n");
    std::printf("  env brief                  compact telemetry, ~25 lines, END marker\n");
    std::printf("  env status                  combined performance report\n");
    std::printf("  env defaults                restore every approved timing\n");
    std::printf("  e01 | e02a | e02b <cmd>     one element: on, off, pause [n],\n");
    std::printf("                              resume, status\n");
    std::printf("  wheel ...                   retained E01 alias, as before\n");
    std::printf("  e01 slow|moderate|fast      1.875 | 3.125 | 4.6875 RPM\n");
    std::printf("  visual path legacy | staged how a localized update reaches the panel\n");
    std::printf("  visual beam on | off        staged commits wait for the scanout\n");
    print_rule();
    std::printf("CH02 TRAVELER PILOT (M1-A) - PACED, ONE PRODUCTION CHARACTER\n");
    std::printf("  trav A                      4 directions, clear of animated rects\n");
    std::printf("  trav C                      DEPTH SWEEP, far to near, 261 rows\n");
    std::printf("  trav S                      four standing depths, for comparison\n");
    std::printf("  trav persp on | off         character depth perspective\n");
    std::printf("  trav persp status           scale, range, depth points\n");
    std::printf("  trav persp range <lo> <hi>  destination heights in px, 42 54\n");
    std::printf("  trav persp depth <f> <n> <u>  far, near and UNITY ground rows\n");
    std::printf("  trav persp hyst <rows>      ground before the size changes\n");
    std::printf("  trav persp fixed <h>        hold one size; 0 = follow depth\n");
    std::printf("  trav persp defaults         perspective off, 42..54, unity 243\n");
    std::printf("  trav B                      sprite over the flowers and pool\n");
    std::printf("  trav off                    remove the Traveler, restore the scene\n");
    std::printf("  trav fps <n>                requested rate, ENFORCED; 0 = unpaced\n");
    std::printf("  trav cycle <ms>             walk cycle, approved reference 1200\n");
    std::printf("  trav stride <dir> <px>      per-cycle stride; artwork implies 32-38\n");
    std::printf("  trav hyst <px>              ground before the facing turns\n");
    std::printf("  trav defaults               back to 1200 ms and 14/40/40/12\n");
    std::printf("  trav reset                  re-seed and zero the statistics\n");
    std::printf("  trav status | trav report    readable | capturable, END marker\n");
    std::printf("  Calibration NEVER modifies the approved 36-frame artwork.\n");
    std::printf("  Occlusion is NOT implemented: the Traveler draws in front.\n");
    print_rule();
    std::printf("SHARED MOVING-OBJECT RENDERING (M1-A E06-B.1) - PACED\n");
    std::printf("  scene list                  the twelve scenarios and what each proves\n");
    std::printf("  scene <A..L>                select one; selects the paced mode too\n");
    std::printf("  scene off                   despawn everything, restore the scenery\n");
    std::printf("  scene fps <n>               requested rate, ENFORCED; 0 = unpaced\n");
    std::printf("  scene reset                 re-seed and zero the statistics\n");
    std::printf("  scene status                the readable report\n");
    std::printf("  scene report                compact, capturable, END marker\n");
    std::printf("  object | object <slot>      the pool, or one object in full\n");
    std::printf("  Sprites are SYNTHETIC DIAGNOSTIC PATTERNS, not artwork.\n");
    std::printf("  Occlusion is NOT implemented: sprites draw in front of scenery.\n");
    print_rule();
    std::printf("SHIMMER INVESTIGATION (M0-F, defect B)\n");
    std::printf("  pat list                    the static pattern suite\n");
    std::printf("  pat <name> | <index>        render one pattern once and hold it\n");
    std::printf("  fbhash                      CRC-32 of the framebuffer; run twice\n");
    std::printf("  signal                      pad, bus and pixel-clock parameters\n");
    std::printf("  pads drive 2|4|8|12         pad drive strength on the display pins\n");
    std::printf("  pads slew fast | slow       pad slew rate on the display pins\n");
    std::printf("  busprio high | default      scanout DMA bus priority\n");
    std::printf("  load on | off               generate bus traffic to compete with DMA\n");
    std::printf("  log quiet | normal | verbose unsolicited output level\n");
    std::printf("  pclk 16 | 15 | 12           pixel clock: baseline, integer divider,\n");
    std::printf("                              or the low diagnostic rate\n");
    std::printf("  bl <0..100>                 fixed backlight percentage\n");
    std::printf("  fps <0..120>                requested rate; 0 = unpaced\n");
    print_rule();
    std::printf("  memory                      memory instrumentation\n");
    std::printf("  memory probe                largest allocatable block (PERTURBS the heap)\n");
    std::printf("  uptime                      operating time\n");
    std::printf("  report                      consolidated diagnostic report\n");
    print_rule();
    std::printf("  Display tests: D01 solid colours, D02 gradients, D03 pixel\n");
    std::printf("  addressing, D04 2x scaling, D05 motion, D06 workload, D07 backlight.\n");
}

void cmd_status() {
    print_rule();
    std::printf("STATUS\n");
    print_rule();
    report_uptime();
    print_kv_str("scanout", hal::scanout_running() ? "running" : "NOT RUNNING");
    print_kv_u32("panel frames", hal::scanout_frame_count(), "");
    print_kv_u32("dma errors", hal::scanout_dma_errors(), "");
    print_kv_u32("stall recoveries", hal::scanout_stall_recoveries(), "");
    // The same description the heartbeat prints, so the two cannot disagree -
    // which they did before R24 was fixed.
    char what[72];
    describe_active_workload(what, sizeof what);
    print_kv_str("showing", what);
    print_kv_str("benchmark", bench_running() ? "running" : "idle");
    print_kv_str("log level", log_level_name(g_log_level));
    const hal::RtcStatus rtc = hal::rtc_read();
    print_kv_str("rtc", hal::rtc_state_name(rtc.state));
    print_kv_u32("heap free", static_cast<std::uint32_t>(hal::heap_free_bytes()), "bytes");
    if (hal::stack_painting_active()) {
        print_kv_u32("core0 stack used",
                     static_cast<std::uint32_t>(hal::core0_stack_used_bytes()), "bytes");
    }
}

void cmd_rtc_get() {
    const hal::RtcStatus st = hal::rtc_read();
    char buf[32] = "unavailable";
    if (st.state == hal::RtcState::kValid || st.state == hal::RtcState::kOscillatorStopped) {
        format_iso8601_utc(st.time, buf, sizeof buf);
    }
    std::printf("rtc %s %s\n", hal::rtc_state_name(st.state), buf);
    if (st.state == hal::RtcState::kOscillatorStopped) {
        std::printf("rtc WARNING oscillator-stop flag set; time is not trustworthy\n");
    }
}

void cmd_rtc_set(const char* iso) {
    DateTime want;
    if (!parse_iso8601_utc(iso, &want)) {
        std::printf("rtc ERROR could not parse '%s'\n", iso);
        std::printf("rtc expected exactly YYYY-MM-DDTHH:MM:SSZ, e.g. 2026-12-01T09:30:15Z\n");
        return;
    }
    if (!is_rtc_representable(want)) {
        std::printf("rtc ERROR year out of range; the PCF85063A covers 2000-2099\n");
        return;
    }
    DateTime back{};
    const bool ok = hal::rtc_set(want, &back);
    char wbuf[32] = {};
    char bbuf[32] = {};
    format_iso8601_utc(want, wbuf, sizeof wbuf);
    if (format_iso8601_utc(back, bbuf, sizeof bbuf) == 0) {
        std::strncpy(bbuf, "unreadable", sizeof bbuf - 1);
    }
    if (ok) {
        std::printf("rtc OK wrote %s, read back %s\n", wbuf, bbuf);
    } else {
        std::printf("rtc FAILED wrote %s, read back %s\n", wbuf, bbuf);
        std::printf("rtc the read-back did not verify; the clock may not be set\n");
    }
}

void cmd_sd_test() {
    if (!fwstorage::read_write_supported()) {
        std::printf("sd test DEFERRED\n");
        std::printf("sd reason: %s\n", fwstorage::read_write_unsupported_reason());
        std::printf("sd the card was NOT written to, formatted, or modified in any way.\n");
        // Still report what the read-only path can establish, so the command is
        // not a dead end.
        report_storage();
        return;
    }
    // Reached only once a filesystem backend exists; the policy below is already
    // host-tested.
    constexpr std::size_t kScratchBytes = 2 * storage::kPayloadBytes;
    void* scratch = std::malloc(kScratchBytes);
    if (scratch == nullptr) {
        std::printf("sd test FAILED could not allocate %u bytes of scratch\n",
                    static_cast<unsigned>(kScratchBytes));
        return;
    }
    const std::uint32_t unique = static_cast<std::uint32_t>(hal::uptime_us() & 0xFFFFFFFFu);
    const storage::TestReport rep =
        storage::run_test(fwstorage::backend(), unique, scratch, kScratchBytes);
    std::free(scratch);
    std::printf("sd test %s path=%s bytes=%lu crc_w=%08lX crc_r=%08lX removed=%s\n",
                storage::status_name(rep.status), rep.path,
                static_cast<unsigned long>(rep.bytes),
                static_cast<unsigned long>(rep.crc_written),
                static_cast<unsigned long>(rep.crc_read), rep.removed ? "yes" : "no");
}

// Dispatch a tokenized command. Returns false if unrecognised.
bool dispatch(const Tokens& t) {
    const char* c0 = t.arg(0);
    if (c0 == nullptr) {
        return true;
    }

    if (iequals(c0, "help") || iequals(c0, "?")) {
        print_help();
        return true;
    }
    if (iequals(c0, "info")) {
        report_firmware();
        report_hardware();
        report_display();
        return true;
    }
    if (iequals(c0, "status")) {
        cmd_status();
        return true;
    }
    if (iequals(c0, "visual") || iequals(c0, "v")) {
        const char* c1 = t.arg(1);
        if (c1 == nullptr) {
            report_visual();
            return true;
        }
        if (iequals(c1, "status")) {
            report_visual();
            return true;
        }
        if (iequals(c1, "off")) {
            visual_select(0);
            std::printf("visual OK off; D01..D07 sequencer resumed, backlight 80%%\n");
            return true;
        }
        if (iequals(c1, "bench")) {
            const char* c2 = t.arg(2);
            if (c2 != nullptr && iequals(c2, "status")) {
                report_bench10();
                return true;
            }
            visual_select_bench10();
            std::printf("visual OK M1-A ten-character benchmark\n");
            std::printf("  10 characters with crossing paths, animated pond and smoke.\n");
            std::printf("  path: %s\n", visual_path_name(visual_path()));
            std::printf("  Let it settle, then `visual bench status` for the full report.\n");
            std::printf("  Use `fps 0` for the unpaced ceiling, or `fps 30` for the\n");
            std::printf("  provisional target.\n");
            return true;
        }
        if (iequals(c1, "iso")) {
            const char* c2 = t.arg(2);
            if (c2 == nullptr) {
                std::printf("ISOLATION WORKLOADS - `visual iso N`\n");
                for (int n = 1; n <= kIsoCount; ++n) {
                    std::printf("  %d  %-38s %s\n", n, visual_iso_name(n),
                                visual_iso_description(n));
                }
                std::printf("\nEach adds one thing to the one before it. Report the "
                            "FIRST one that blinks.\n");
                return true;
            }
            int n = 0;
            if (!parse_uint(c2, kIsoCount, &n) || !visual_select_iso(n)) {
                std::printf("visual ERROR expected `visual iso 1`..`visual iso %d`\n",
                            kIsoCount);
                return true;
            }
            std::printf("visual OK %s\n", visual_iso_name(n));
            std::printf("  %s\n", visual_iso_description(n));
            std::printf("  path: %s\n", visual_path_name(visual_path()));
            return true;
        }
        if (iequals(c1, "path")) {
            const char* c2 = t.arg(2);
            if (c2 == nullptr) {
                std::printf("visual path is %s\n", visual_path_name(visual_path()));
                return true;
            }
            if (iequals(c2, "legacy")) {
                visual_set_path(VisualPath::kLegacy);
                std::printf("visual OK path legacy\n");
                std::printf("  Background is restored under each sprite, then the "
                            "sprites are drawn.\n");
                std::printf("  This is the implementation that blinked. Expect the "
                            "defect to return.\n");
                return true;
            }
            if (iequals(c2, "staged")) {
                visual_set_path(VisualPath::kStaged);
                std::printf("visual OK path staged\n");
                std::printf("  Each region is composed complete off-screen, then "
                            "copied in whole.\n");
                return true;
            }
            std::printf("visual ERROR expected 'legacy' or 'staged'\n");
            return true;
        }
        if (iequals(c1, "beam")) {
            const char* c2 = t.arg(2);
            if (c2 == nullptr) {
                std::printf("visual beam is %s\n", visual_beam_aware() ? "on" : "off");
                return true;
            }
            if (iequals(c2, "on") || iequals(c2, "off")) {
                const bool on = iequals(c2, "on");
                visual_set_beam_aware(on);
                std::printf("visual OK beam %s: staged commits %s\n", on ? "on" : "off",
                            on ? "wait for the scanout to leave the band"
                               : "are copied immediately");
                return true;
            }
            std::printf("visual ERROR expected 'on' or 'off'\n");
            return true;
        }
        if (iequals(c1, "vsync")) {
            const char* c2 = t.arg(2);
            if (c2 == nullptr) {
                std::printf("visual vsync is %s\n", visual_vsync() ? "on" : "off");
                return true;
            }
            if (iequals(c2, "on")) {
                visual_set_vsync(true);
                std::printf("visual OK vsync on: localized writes wait for blanking\n");
                return true;
            }
            if (iequals(c2, "off")) {
                visual_set_vsync(false);
                std::printf("visual OK vsync off: writes happen immediately\n");
                return true;
            }
            std::printf("visual ERROR expected 'on' or 'off'\n");
            return true;
        }
        // Accept both `visual 3` and `visual V03`.
        int id = -1;
        if (!parse_uint(c1, 7, &id)) {
            id = parse_test_id(c1);
            if (id > 7) {
                id = -1;
            }
        }
        if (id < 0) {
            std::printf("visual ERROR expected 0..7, V01..V07, 'off', 'iso', 'path', "
                        "'beam', 'vsync' or "
                        "'status'\n");
            return true;
        }
        if (!visual_select(id)) {
            std::printf("visual ERROR no such mode\n");
            return true;
        }
        std::printf("visual OK %s\n", visual_mode_name(visual_current()));
        if (id >= 1) {
            std::printf("visual backlight %d%%, vsync %s, rate %s\n", visual_brightness(),
                        visual_vsync() ? "on" : "off",
                        visual_requested_fps() > 0 ? "paced" : "unpaced");
        }
        return true;
    }

    // `env` drives all three elements; `wheel` is retained as the E01 facade
    // the owner's earlier procedure uses, so every existing E01 command still
    // works exactly as it did.
    if (iequals(c0, "env") || iequals(c0, "wheel") || iequals(c0, "e01") ||
        iequals(c0, "e02a") || iequals(c0, "e02b") || iequals(c0, "e03a1") ||
        iequals(c0, "e03a2") || iequals(c0, "e03a3") || iequals(c0, "e03b") ||
        iequals(c0, "e03c") || iequals(c0, "e04") || iequals(c0, "smoke") ||
        iequals(c0, "e05a") || iequals(c0, "e05c") ||
        iequals(c0, "willow") || iequals(c0, "flowers") ||
        iequals(c0, "a1") || iequals(c0, "a2") || iequals(c0, "a3")) {
        const bool scoped = !iequals(c0, "env");
        int argi = 1;
        fb::EnvElement el = fb::EnvElement::kE01Wheel;
        bool all = !scoped;
        fb::EnvGroup group = fb::EnvGroup::kAll;
        bool grouped = false;

        if (scoped) {
            el = iequals(c0, "e02a")  ? fb::EnvElement::kE02Tailrace
               : iequals(c0, "e02b")  ? fb::EnvElement::kE02Wake
               : iequals(c0, "e03a1") ? fb::EnvElement::kE03Approach
               : iequals(c0, "e03a2") ? fb::EnvElement::kE03Middle
               : iequals(c0, "e03a3") ? fb::EnvElement::kE03Outflow
               : iequals(c0, "e03b")  ? fb::EnvElement::kE03Bridge
               : iequals(c0, "e03c")  ? fb::EnvElement::kE03Pool
               : (iequals(c0, "e04") || iequals(c0, "smoke"))
                                      ? fb::EnvElement::kE04Smoke
               : (iequals(c0, "e05a") || iequals(c0, "willow"))
                                      ? fb::EnvElement::kE05Willow
               : iequals(c0, "a1")    ? fb::EnvElement::kE06ACanopyMain
               : iequals(c0, "a2")    ? fb::EnvElement::kE06ACanopyTip
               : iequals(c0, "a3")    ? fb::EnvElement::kE06ACanopyLower
               : (iequals(c0, "e05c") || iequals(c0, "flowers"))
                                      ? fb::EnvElement::kE05Flowers
                                      : fb::EnvElement::kE01Wheel;
        } else {
            const char* a1 = t.arg(1);
            if (a1 != nullptr) {
                if (iequals(a1, "e01") || iequals(a1, "wheel")) {
                    el = fb::EnvElement::kE01Wheel; all = false; argi = 2;
                } else if (iequals(a1, "e02a") || iequals(a1, "tailrace")) {
                    el = fb::EnvElement::kE02Tailrace; all = false; argi = 2;
                } else if (iequals(a1, "e02b") || iequals(a1, "wake")) {
                    el = fb::EnvElement::kE02Wake; all = false; argi = 2;
                } else if (iequals(a1, "e03a1") || iequals(a1, "approach")) {
                    el = fb::EnvElement::kE03Approach; all = false; argi = 2;
                } else if (iequals(a1, "e03a2") || iequals(a1, "middle")) {
                    el = fb::EnvElement::kE03Middle; all = false; argi = 2;
                } else if (iequals(a1, "e03a3") || iequals(a1, "outflow")) {
                    el = fb::EnvElement::kE03Outflow; all = false; argi = 2;
                } else if (iequals(a1, "e03b") || iequals(a1, "bridge")) {
                    el = fb::EnvElement::kE03Bridge; all = false; argi = 2;
                } else if (iequals(a1, "e03c") || iequals(a1, "pool")) {
                    el = fb::EnvElement::kE03Pool; all = false; argi = 2;
                } else if (iequals(a1, "e04") || iequals(a1, "smoke")) {
                    el = fb::EnvElement::kE04Smoke; all = false; argi = 2;
                } else if (iequals(a1, "e05a") || iequals(a1, "willow")) {
                    el = fb::EnvElement::kE05Willow; all = false; argi = 2;
                } else if (iequals(a1, "a1")) {
                    el = fb::EnvElement::kE06ACanopyMain; all = false; argi = 2;
                } else if (iequals(a1, "a2")) {
                    el = fb::EnvElement::kE06ACanopyTip; all = false; argi = 2;
                } else if (iequals(a1, "a3")) {
                    el = fb::EnvElement::kE06ACanopyLower; all = false; argi = 2;
                } else if (iequals(a1, "e05c") || iequals(a1, "flowers")) {
                    el = fb::EnvElement::kE05Flowers; all = false; argi = 2;
                } else if (iequals(a1, "e02") || iequals(a1, "e03")
                           || iequals(a1, "e05") || iequals(a1, "veg")
                           || iequals(a1, "e06a") || iequals(a1, "breeze")
                           || iequals(a1, "canopy")) {
                    group = iequals(a1, "e02") ? fb::EnvGroup::kE02
                          : iequals(a1, "e03") ? fb::EnvGroup::kE03
                          : (iequals(a1, "e05") || iequals(a1, "veg"))
                              ? fb::EnvGroup::kE05
                              : fb::EnvGroup::kE06A;
                    grouped = true; all = false; argi = 2;
                } else if (iequals(a1, "currents") || iequals(a1, "timing")) {
                    // The 200 ms / 280 ms directional-current experiment.
                    const char* a2 = t.arg(2);
                    if (a2 == nullptr) {
                        std::printf("env currents is %s; combined pattern %lums\n",
                                    fb::env_current_timing_name(fb::env_current_timing()),
                                    static_cast<unsigned long>(fb::env_combined_period_ms()));
                        return true;
                    }
                    if (iequals(a2, "200") || iequals(a2, "default") ||
                        iequals(a2, "approved")) {
                        fb::env_set_current_timing(fb::CurrentTiming::kApproved200);
                    } else if (iequals(a2, "280") || iequals(a2, "slow") ||
                               iequals(a2, "experiment")) {
                        fb::env_set_current_timing(fb::CurrentTiming::kExperimental280);
                    } else {
                        std::printf("env currents ERROR expected 200 or 280\n");
                        return true;
                    }
                    std::printf("env currents %s; combined pattern %lums%s\n",
                                fb::env_current_timing_name(fb::env_current_timing()),
                                static_cast<unsigned long>(fb::env_combined_period_ms()),
                                fb::env_current_timing() == fb::CurrentTiming::kApproved200
                                    ? " (approved default)"
                                    : " (EXPERIMENT, not an approved replacement)");
                    return true;
                }
            }
        }

        const char* cmd = t.arg(argi);

        // R47: the compact, capturable report. `env brief` only - a per-element
        // brief would defeat the point.
        if (cmd != nullptr && all && (iequals(cmd, "brief") || iequals(cmd, "b"))) {
            report_env_brief();
            return true;
        }
        if (cmd == nullptr || iequals(cmd, "status")) {
            if (all) {
                report_environment();
            } else {
                report_env_element(el);
            }
            return true;
        }
        if (!fb::env_available(el)) {
            std::printf("%s ERROR artwork is not linked into this build\n", c0);
            return true;
        }
        if (iequals(cmd, "on") || iequals(cmd, "start")) {
            // Lay down the approved still background first if we are not
            // already showing it, so an element never animates over whatever
            // diagnostic happened to be on screen.
            if (visual_current() != VisualMode::kEnvironment) {
                if (!visual_select_environment()) {
                    std::printf("%s ERROR could not select the environment mode\n", c0);
                    return true;
                }
            }
            if (grouped) {
                fb::env_group_enable(group);
                std::printf("env %s ON\n", fb::env_group_name(group));
                return true;
            }
            if (all) {
                fb::env_enable_all();
                std::printf("env ON all %d elements\n", fb::kEnvElementCount);
            } else if (el == fb::EnvElement::kE04Smoke) {
                // Through the activation seam, so a future time-of-day policy
                // replaces this caller rather than the renderer.
                fb::env_smoke_set_active(true);
                std::printf("e04 ON continuous chimney smoke\n");
                return true;
            } else {
                fb::env_enable(el);
                std::printf("%s ON %s\n", fb::env_element_id(el),
                            fb::env_element_name(el));
            }
            return true;
        }
        if (iequals(cmd, "off") || iequals(cmd, "stop")) {
            // Restores the approved background over each rectangle, so the
            // panel shows the still scene rather than a frozen phase.
            if (grouped) {
                fb::env_group_disable(group);
                std::printf("env %s OFF; background restored over its rects\n",
                            fb::env_group_name(group));
                return true;
            }
            if (all) {
                fb::env_disable_all();
                std::printf("env OFF all elements; original candidate B "
                            "background restored\n");
            } else if (el == fb::EnvElement::kE04Smoke) {
                fb::env_smoke_set_active(false);
                const Rect r = fb::env_rect(el);
                std::printf("e04 OFF background restored over [%d,%d,%d,%d]\n",
                            r.x, r.y, r.w, r.h);
                return true;
            } else {
                fb::env_disable(el);
                const Rect r = fb::env_rect(el);
                std::printf("%s OFF background restored over [%d,%d,%d,%d]\n",
                            fb::env_element_id(el), r.x, r.y, r.w, r.h);
            }
            return true;
        }
        if (iequals(cmd, "pause") || iequals(cmd, "hold")) {
            const char* n = t.arg(argi + 1);
            if (n != nullptr && !all) {
                int frame = 0;
                if (!parse_uint(n, fb::env_frames(el) - 1, &frame)) {
                    std::printf("%s ERROR expected a frame 0..%d\n",
                                fb::env_element_id(el),
                                static_cast<int>(fb::env_frames(el)) - 1);
                    return true;
                }
                fb::env_hold(el, frame);
                fb::env_redraw(el);
                std::printf("%s PAUSED frame=%d/%d\n", fb::env_element_id(el), frame,
                            static_cast<int>(fb::env_frames(el)));
                return true;
            }
            if (all) {
                fb::env_pause_all();
                std::printf("env PAUSED all elements\n");
            } else {
                fb::env_pause(el);
                fb::env_redraw(el);
                std::printf("%s PAUSED frame=%d/%d\n", fb::env_element_id(el),
                            fb::env_frame(el),
                            static_cast<int>(fb::env_frames(el)));
            }
            return true;
        }
        if (iequals(cmd, "resume") || iequals(cmd, "play")) {
            if (all) {
                fb::env_resume_all();
                std::printf("env RESUMED all elements\n");
            } else {
                fb::env_resume(el);
                std::printf("%s RESUMED\n", fb::env_element_id(el));
            }
            return true;
        }
        if (iequals(cmd, "defaults") || iequals(cmd, "default")) {
            fb::env_restore_defaults();
            std::printf("env DEFAULTS restored: E01 150ms/moderate 3.125 RPM, "
                        "E02-A 120ms, E02-B 160ms\n");
            return true;
        }
        if (iequals(cmd, "reset")) {
            fb::env_reset_stats();
            std::printf("env stats reset\n");
            return true;
        }
        // E01 speed selection, retained from the original E01 command set.
        if (iequals(cmd, "slow") || iequals(cmd, "moderate") ||
            iequals(cmd, "normal") || iequals(cmd, "fast")) {
            if (el != fb::EnvElement::kE01Wheel) {
                std::printf("%s ERROR speed selection applies to E01 only\n",
                            fb::env_element_id(el));
                return true;
            }
            const fb::WheelSpeed sp = iequals(cmd, "slow") ? fb::WheelSpeed::kSlow
                                    : iequals(cmd, "fast") ? fb::WheelSpeed::kFast
                                                           : fb::WheelSpeed::kModerate;
            fb::env_set_wheel_speed(sp);
            const std::uint32_t pm = fb::wheel_speed_period_ms(sp);
            const std::uint32_t mrpm = fb::wheel_milli_rpm(pm);
            std::printf("e01 SPEED %s phase=%lums loop=%lums %lu.%03lu RPM%s\n",
                        fb::wheel_speed_name(sp),
                        static_cast<unsigned long>(pm),
                        static_cast<unsigned long>(pm * 16u),
                        static_cast<unsigned long>(mrpm / 1000u),
                        static_cast<unsigned long>(mrpm % 1000u),
                        sp == fb::WheelSpeed::kModerate ? " (approved)" : "");
            return true;
        }
        std::printf("%s ERROR expected on|off|pause [n]|resume|status|defaults|"
                    "reset%s\n", c0,
                    (all || el == fb::EnvElement::kE01Wheel)
                        ? "|slow|moderate|fast" : "");
        return true;
    }

    // --- THE CH02 TRAVELER PILOT -----------------------------------------
    if (iequals(c0, "trav") || iequals(c0, "traveler")) {
        const char* c1 = t.arg(1);
        if (c1 == nullptr || iequals(c1, "status")) {
            report_traveler_status();
            return true;
        }
        if (iequals(c1, "report") || iequals(c1, "brief")) {
            report_traveler_brief();
            return true;
        }
        if (iequals(c1, "reset")) {
            trav_reset();
            std::printf("trav OK route %s re-seeded, statistics zeroed\n",
                        trav_route_id(trav_current()));
            return true;
        }
        if (iequals(c1, "off") || iequals(c1, "none")) {
            trav_select(TravRoute::kNone);
            std::printf("trav OK the Traveler is removed and its rectangle "
                        "restored; the environment is untouched\n");
            return true;
        }
        if (iequals(c1, "fps")) {
            const char* c2 = t.arg(2);
            if (c2 == nullptr) {
                std::printf("trav ERROR expected a frame rate, 0 for unpaced\n");
                return true;
            }
            const int fps = std::atoi(c2);
            if (fps < 0 || fps > 120) {
                std::printf("trav ERROR frame rate out of range 0..120\n");
                return true;
            }
            trav_set_fps(fps);
            std::printf("trav OK requesting %d FPS%s\n", fps,
                        fps == 0 ? " - UNPACED, comparison only" : ", ENFORCED");
            return true;
        }
        if (iequals(c1, "cycle")) {
            const char* c2 = t.arg(2);
            const int ms = (c2 == nullptr) ? 0 : std::atoi(c2);
            if (ms < 200 || ms > 5000) {
                std::printf("trav ERROR cycle must be 200..5000 ms "
                            "(approved reference 1200)\n");
                return true;
            }
            trav_set_cycle_ms(static_cast<std::uint32_t>(ms));
            std::printf("trav OK cycle %d ms. THE ARTWORK IS UNCHANGED - this "
                        "only alters how fast the world moves per cycle\n", ms);
            return true;
        }
        if (iequals(c1, "stride")) {
            const char* c2 = t.arg(2);
            const char* c3 = t.arg(3);
            if (c2 == nullptr || c3 == nullptr) {
                std::printf("trav ERROR usage: trav stride down|left|right|up <px>\n");
                return true;
            }
            Facing f = Facing::kDown;
            if (iequals(c2, "down")) {
                f = Facing::kDown;
            } else if (iequals(c2, "left")) {
                f = Facing::kLeft;
            } else if (iequals(c2, "right")) {
                f = Facing::kRight;
            } else if (iequals(c2, "up")) {
                f = Facing::kUp;
            } else {
                std::printf("trav ERROR '%s' is not a direction\n", c2);
                return true;
            }
            const int px = std::atoi(c3);
            if (px < 1 || px > 120) {
                std::printf("trav ERROR stride must be 1..120 px per cycle\n");
                return true;
            }
            trav_set_stride(f, px);
            std::printf("trav OK %s stride %d px/cycle -> %d px/s, worst slide "
                        "%d.%02d px/frame\n", c2, px,
                        static_cast<int>(trav_walk().reference_speed(f) >> 8),
                        static_cast<int>(trav_walk().max_slide_q8(f) >> 8),
                        static_cast<int>(((trav_walk().max_slide_q8(f) & 0xFF)
                                          * 100) / 256));
            std::printf("  the artwork implies 32-38 px/cycle for left/right\n");
            return true;
        }
        if (iequals(c1, "hyst")) {
            const char* c2 = t.arg(2);
            const int px = (c2 == nullptr) ? -1 : std::atoi(c2);
            if (px < 0 || px > 40) {
                std::printf("trav ERROR hysteresis must be 0..40 px of ground\n");
                return true;
            }
            trav_set_hysteresis_px(px);
            std::printf("trav OK %d px of ground before the facing turns\n", px);
            return true;
        }
        if (iequals(c1, "persp")) {
            const char* c2 = t.arg(2);
            if (c2 == nullptr || iequals(c2, "status")) {
                std::printf("trav persp %s  displayed %dx%d (%d%%)  range %d..%d"
                            "  far %d near %d unity %d  hyst %d  fixed %d\n",
                            trav_perspective_on() ? "ENABLED" : "disabled",
                            trav_displayed_width(), trav_displayed_height(),
                            trav_displayed_percent(), trav_min_height(),
                            trav_max_height(), trav_far_y(), trav_near_y(),
                            trav_unity_y(), trav_scale_hysteresis(),
                            trav_fixed_height());
                return true;
            }
            if (iequals(c2, "on") || iequals(c2, "off")) {
                trav_perspective_enable(iequals(c2, "on"));
                std::printf("trav OK perspective %s%s\n",
                            trav_perspective_on() ? "ENABLED" : "disabled",
                            trav_perspective_on()
                                ? ", heights 42..54 px over y 193..436"
                                : ", the character is drawn at its authored 32x48");
                return true;
            }
            if (iequals(c2, "range")) {
                const char* a = t.arg(3);
                const char* b = t.arg(4);
                if (a == nullptr || b == nullptr) {
                    std::printf("trav ERROR usage: trav persp range <min_h> <max_h>"
                                "  (heights in px; 42 54 is the default)\n");
                    return true;
                }
                const int lo = std::atoi(a);
                const int hi = std::atoi(b);
                trav_set_height_range(lo, hi);
                if (trav_min_height() != lo || trav_max_height() != hi) {
                    std::printf("trav ERROR rejected; need 8 <= min <= max <= 96\n");
                    return true;
                }
                std::printf("trav OK heights %d..%d px = %d%%..%d%% of authored,"
                            " %d distinct steps\n", lo, hi,
                            trav_perspective().percent_of_authored(lo),
                            trav_perspective().percent_of_authored(hi),
                            trav_perspective().height_steps());
                return true;
            }
            if (iequals(c2, "depth")) {
                const char* a = t.arg(3);
                const char* b = t.arg(4);
                const char* c = t.arg(5);
                if (a == nullptr || b == nullptr || c == nullptr) {
                    std::printf("trav ERROR usage: trav persp depth <far_y> "
                                "<near_y> <unity_y>   (193 436 243 is default;"
                                " unity 243 is MEASURED from the cottage door)\n");
                    return true;
                }
                trav_set_depth_points(std::atoi(a), std::atoi(b), std::atoi(c));
                std::printf("trav OK far y=%d near y=%d unity y=%d, about %d"
                            " ground rows per height step\n", trav_far_y(),
                            trav_near_y(), trav_unity_y(),
                            trav_perspective().rows_per_step());
                if (trav_unity_y() != kMeasuredUnityY) {
                    std::printf("  NOTE unity moved off the measured door"
                                " threshold (%d)\n", kMeasuredUnityY);
                }
                return true;
            }
            if (iequals(c2, "hyst")) {
                const char* a = t.arg(3);
                const int rows = (a == nullptr) ? -1 : std::atoi(a);
                if (rows < 0 || rows > 40) {
                    std::printf("trav ERROR hysteresis must be 0..40 ground rows\n");
                    return true;
                }
                trav_set_scale_hysteresis(rows);
                std::printf("trav OK %d ground rows before the displayed size"
                            " changes\n", rows);
                return true;
            }
            if (iequals(c2, "fixed")) {
                const char* a = t.arg(3);
                const int h = (a == nullptr) ? -1 : std::atoi(a);
                if (h != 0 && (h < 8 || h > 96)) {
                    std::printf("trav ERROR fixed height must be 0 (follow the"
                                " depth mapping) or 8..96 px\n");
                    return true;
                }
                trav_set_fixed_height(h);
                if (h == 0) {
                    std::printf("trav OK following the depth mapping again\n");
                } else {
                    std::printf("trav OK held at %dx%d px (%d%%) - walk the same"
                                " route and compare\n", perspective_width_for(h),
                                h, trav_perspective().percent_of_authored(h));
                }
                return true;
            }
            if (iequals(c2, "defaults")) {
                trav_perspective_defaults();
                std::printf("trav OK perspective restored to its defaults:"
                            " DISABLED, 42..54 px over y 193..436, unity 243\n");
                return true;
            }
            std::printf("trav ERROR expected on, off, status, range, depth,"
                        " hyst, fixed or defaults\n");
            return true;
        }
        if (iequals(c1, "defaults")) {
            trav_restore_projected();
            std::printf("trav OK restored the projected reference: 1200 ms "
                        "cycle, stride 14/40/40/12\n");
            return true;
        }
        const TravRoute rt = trav_route_from_letter(c1[0]);
        if (c1[1] != '\0' || rt == TravRoute::kNone) {
            std::printf("trav ERROR expected A, B, C, S, off, status, report, "
                        "reset, fps, cycle, stride, hyst, persp or defaults\n");
            return true;
        }
        if (!trav_available()) {
            std::printf("trav ERROR the CH02 artwork is not linked into this build\n");
            return true;
        }
        if (visual_current() != VisualMode::kTraveler) {
            if (!visual_select_traveler()) {
                std::printf("trav ERROR candidate B artwork is not linked into "
                            "this build\n");
                return true;
            }
            std::printf("trav NOTE selected the paced Traveler mode and laid "
                        "down candidate B\n");
        }
        trav_select(rt);
        std::printf("trav OK route %s - %s\n", trav_route_id(rt),
                    trav_route_name(rt));
        std::printf("  %s\n", trav_route_purpose(rt));
        std::printf("  %d segments, requesting %d FPS, PACED\n",
                    trav_segment_count(), trav_fps());
        std::printf("  ONE production Traveler. No schedule, no task, no "
                    "autonomous behaviour.\n");
        return true;
    }

    // --- THE SHARED MOVING-OBJECT MODE - E06-B.1 §14 ---------------------
    if (iequals(c0, "scene") || iequals(c0, "obj")) {
        const char* c1 = t.arg(1);
        if (c1 == nullptr || iequals(c1, "status")) {
            report_scene_status();
            return true;
        }
        if (iequals(c1, "list")) {
            report_scene_list();
            return true;
        }
        if (iequals(c1, "report") || iequals(c1, "brief")) {
            report_scene_brief();
            return true;
        }
        if (iequals(c1, "reset")) {
            obj_reset();
            std::printf("scene OK reset scenario %s, statistics zeroed\n",
                        obj_scenario_id(obj_current()));
            return true;
        }
        if (iequals(c1, "fps")) {
            const char* c2 = t.arg(2);
            if (c2 == nullptr) {
                std::printf("scene ERROR expected a frame rate, 0 for unpaced\n");
                return true;
            }
            const int fps = std::atoi(c2);
            if (fps < 0 || fps > 120) {
                std::printf("scene ERROR frame rate out of range 0..120\n");
                return true;
            }
            obj_set_fps(fps);
            if (fps == 0) {
                std::printf("scene OK UNPACED - for comparison only; the 30 FPS "
                            "requirement needs the paced figure\n");
            } else {
                std::printf("scene OK requesting %d FPS (period %d us), ENFORCED\n",
                            fps, 1000000 / fps);
            }
            return true;
        }
        if (iequals(c1, "off") || iequals(c1, "none")) {
            obj_select(ObjScenario::kNone);
            std::printf("scene OK every object despawned and its rectangle "
                        "restored; the environment is untouched\n");
            return true;
        }
        if (c1[0] == '\0' || c1[1] != '\0') {
            std::printf("scene ERROR expected a letter A..L, or off/list/report/"
                        "reset/fps\n");
            return true;
        }
        const ObjScenario sc = obj_scenario_from_letter(c1[0]);
        if (sc == ObjScenario::kNone) {
            std::printf("scene ERROR '%s' is not a scenario; A..L or off\n", c1);
            return true;
        }
        // The mode must be active for the scenario to be driven, and selecting
        // it lays down the approved background - so do it here rather than
        // leaving the owner to discover that nothing moves.
        if (visual_current() != VisualMode::kMovingObjects) {
            if (!visual_select_objects()) {
                std::printf("scene ERROR candidate B artwork is not linked into "
                            "this build\n");
                return true;
            }
            std::printf("scene NOTE selected the paced moving-object mode and laid "
                        "down candidate B\n");
        }
        obj_select(sc);
        std::printf("scene OK %s - %s\n", obj_scenario_id(sc), obj_scenario_name(sc));
        std::printf("  %s\n", obj_scenario_purpose(sc));
        std::printf("  %d object(s), requesting %d FPS, PACED\n", obj_pool().count(),
                    obj_fps());
        std::printf("  SYNTHETIC DIAGNOSTIC SPRITES - not artwork, not butterflies,\n");
        std::printf("  not candidates for anything. See diag_sprites.h.\n");
        if (obj_elements_under(0) > 0) {
            std::printf("  the first sprite currently overlaps %d animated "
                        "element(s)\n", obj_elements_under(0));
        }
        return true;
    }

    if (iequals(c0, "object")) {
        const char* c1 = t.arg(1);
        if (c1 == nullptr) {
            report_objects();
            return true;
        }
        const int slot = std::atoi(c1);
        if (!obj_pool().slot_active(slot)) {
            std::printf("object ERROR slot %d is not active; `object` lists them\n",
                        slot);
            return true;
        }
        report_object(slot);
        return true;
    }

    if (iequals(c0, "cand") || iequals(c0, "candidate")) {
        const char* c1 = t.arg(1);
        if (c1 == nullptr || iequals(c1, "status") || iequals(c1, "list")) {
            report_candidates();
            return true;
        }
        int n = 0;
        if (iequals(c1, "a") || iequals(c1, "1")) {
            n = 1;
        } else if (iequals(c1, "b") || iequals(c1, "2")) {
            n = 2;
        } else if (iequals(c1, "c") || iequals(c1, "3")) {
            n = 3;
        } else {
            std::printf("cand ERROR expected 'a', 'b', 'c' or 'status'\n");
            return true;
        }
        if (!visual_select_candidate(n)) {
            std::printf("cand ERROR candidate %c is not linked into this build\n",
                        static_cast<char>('A' + n - 1));
            return true;
        }
        const fb::Candidate c = static_cast<fb::Candidate>(n);
        std::printf("cand OK %s\n", fb::candidate_name(c));
        std::printf("  %s\n", fb::candidate_description(c));
        std::printf("  composed once through the staging band, now held.\n");
        std::printf("  framebuffer write: %lu us across 40 bands\n",
                    static_cast<unsigned long>(visual_candidate_commit_us()));
        std::printf("  backlight %d%%, pixel clock %lu MHz - identical for all three.\n",
                    visual_brightness(),
                    static_cast<unsigned long>(
                        hal::scanout_timing().pixel_clock_hz() / 1000000u));
        return true;
    }

    if (iequals(c0, "pat") || iequals(c0, "pattern")) {
        const char* c1 = t.arg(1);
        if (c1 == nullptr || iequals(c1, "list")) {
            std::printf("STATIC PATTERNS - `pat <name>`\n");
            std::printf("Each is rendered ONCE in physical pixels and then held.\n\n");
            std::printf("  %-3s %-12s %-20s %-6s %s\n", "#", "name", "probes", "feat",
                        "RGB565");
            for (int i = 0; i < static_pattern_count(); ++i) {
                Rgb565 ca = 0;
                Rgb565 cb = 0;
                static_pattern_colors(i, &ca, &cb);
                std::printf("  %-3d %-12s %-20s %-6d 0x%04X/0x%04X\n", i,
                            static_pattern_name(i),
                            shimmer_probe_name(static_pattern_probe(i)),
                            static_pattern_feature_px(i), ca, cb);
            }
            std::printf("\nThe decisive pair is vstripe1 against hstripe1: same spatial\n");
            std::printf("frequency, opposite orientation. See\n");
            std::printf("docs/milestones/M0F_SHIMMER_INVESTIGATION.md.\n");
            return true;
        }
        int index = static_pattern_by_name(c1);
        if (index < 0) {
            int n = 0;
            if (parse_uint(c1, static_pattern_count() - 1, &n)) {
                index = n;
            }
        }
        if (index < 0 || !visual_select_pattern(index)) {
            std::printf("pat ERROR no such pattern; `pat list` shows them all\n");
            return true;
        }
        Rgb565 ca = 0;
        Rgb565 cb = 0;
        static_pattern_colors(index, &ca, &cb);
        std::printf("pat OK %s\n", static_pattern_name(index));
        std::printf("  %s\n", static_pattern_purpose(index));
        std::printf("  probes      %s\n", shimmer_probe_name(static_pattern_probe(index)));
        std::printf("  RGB565      0x%04X / 0x%04X\n", ca, cb);
        std::printf("  feature     %d physical pixel(s)\n",
                    static_pattern_feature_px(index));
        std::printf("  rendered    %d x %d physical, once, then held\n", kPhysicalWidth,
                    kPhysicalHeight);
        std::printf("  backlight   %d%% fixed, no palette animation\n",
                    visual_brightness());
        return true;
    }

    if (iequals(c0, "fbhash")) {
        report_framebuffer_hash();
        return true;
    }

    if (iequals(c0, "signal")) {
        report_signal();
        return true;
    }

    if (iequals(c0, "pads")) {
        const char* c1 = t.arg(1);
        const char* c2 = t.arg(2);
        if (c1 == nullptr) {
            std::printf("pads drive %d mA, slew %s\n", hal::signal_drive_ma(),
                        hal::signal_slew_fast() ? "fast" : "slow");
            std::printf("  `pads drive 2|4|8|12`, `pads slew fast|slow`\n");
            return true;
        }
        if (iequals(c1, "drive")) {
            int ma = 0;
            if (c2 == nullptr || !parse_uint(c2, 12, &ma) || !hal::signal_set_drive_ma(ma)) {
                std::printf("pads ERROR expected 2, 4, 8 or 12\n");
                return true;
            }
            std::printf("pads OK drive %d mA on the 16 data lines, PCLK, DE, HSYNC "
                        "and VSYNC\n",
                        ma);
            std::printf("  If the shimmer IMPROVES with more drive, it is marginal data "
                        "setup.\n");
            std::printf("  If it gets WORSE, it is coupling into the panel's two "
                        "undriven inputs.\n");
            return true;
        }
        if (iequals(c1, "slew")) {
            if (c2 == nullptr || (!iequals(c2, "fast") && !iequals(c2, "slow"))) {
                std::printf("pads ERROR expected 'fast' or 'slow'\n");
                return true;
            }
            hal::signal_set_slew_fast(iequals(c2, "fast"));
            std::printf("pads OK slew %s\n", hal::signal_slew_fast() ? "fast" : "slow");
            return true;
        }
        std::printf("pads ERROR expected 'drive' or 'slew'\n");
        return true;
    }

    if (iequals(c0, "log")) {
        const char* c1 = t.arg(1);
        if (c1 == nullptr || iequals(c1, "status")) {
            std::printf("log is %s\n", log_level_name(g_log_level));
            std::printf("  `log quiet` nothing unsolicited · `log normal` heartbeat + "
                        "clock · `log verbose` adds timing\n");
            return true;
        }
        if (iequals(c1, "quiet")) {
            g_log_level = LogLevel::kQuiet;
        } else if (iequals(c1, "normal")) {
            g_log_level = LogLevel::kNormal;
        } else if (iequals(c1, "verbose")) {
            g_log_level = LogLevel::kVerbose;
        } else {
            std::printf("log ERROR expected 'quiet', 'normal' or 'verbose'\n");
            return true;
        }
        std::printf("log OK %s\n", log_level_name(g_log_level));
        if (g_log_level == LogLevel::kQuiet) {
            std::printf("  Reports on request still work: `status`, `report`, `memory`,\n");
            std::printf("  `visual status`. A production build will default to this.\n");
        }
        return true;
    }

    if (iequals(c0, "pclk")) {
        const char* c1 = t.arg(1);
        const ScanoutTiming& cur = hal::scanout_timing();
        if (c1 == nullptr || iequals(c1, "status")) {
            std::printf("pclk is %s\n", hal::pixel_clock_name(hal::scanout_pixel_clock()));
            std::printf("  refresh %lu.%02lu Hz, line %lu ns, blanking %lu us\n",
                        static_cast<unsigned long>(cur.refresh_milli_hz() / 1000u),
                        static_cast<unsigned long>((cur.refresh_milli_hz() % 1000u) / 10u),
                        static_cast<unsigned long>(cur.line_period_ns()),
                        static_cast<unsigned long>(cur.vblank_micros()));
            std::printf("  `pclk 16` baseline, `pclk 15` integer divider, "
                        "`pclk 12` diagnostic\n");
            std::printf("  `signal` shows the setup-window arithmetic.\n");
            return true;
        }
        hal::PixelClock want = hal::PixelClock::k16MHz;
        if (iequals(c1, "16")) {
            want = hal::PixelClock::k16MHz;
        } else if (iequals(c1, "15")) {
            want = hal::PixelClock::k15MHz;
        } else if (iequals(c1, "12") || iequals(c1, "12.5")) {
            want = hal::PixelClock::k12MHz;
        } else {
            std::printf("pclk ERROR expected 16, 15 or 12\n");
            return true;
        }
        if (!hal::scanout_set_pixel_clock(want)) {
            std::printf("pclk ERROR scanout is not running\n");
            return true;
        }
        const ScanoutTiming& now = hal::scanout_timing();
        std::printf("pclk OK %s\n", hal::pixel_clock_name(hal::scanout_pixel_clock()));
        std::printf("  refresh      %lu.%02lu Hz\n",
                    static_cast<unsigned long>(now.refresh_milli_hz() / 1000u),
                    static_cast<unsigned long>((now.refresh_milli_hz() % 1000u) / 10u));
        std::printf("  line period  %lu ns\n",
                    static_cast<unsigned long>(now.line_period_ns()));
        std::printf("  blanking     %lu us\n",
                    static_cast<unsigned long>(now.vblank_micros()));
        std::printf("  pclk low     %lu%s system cycles\n",
                    static_cast<unsigned long>(now.pclk_low_cycles_min()),
                    now.divider_is_integer() ? " (every cycle)" : " or one more, alternating");
        std::printf("  One malformed frame at the moment of the change is expected;\n");
        std::printf("  the panel re-locks by the next VSYNC. Nothing was reinitialised\n");
        std::printf("  and the panel's registers were not touched.\n");
        if (want == hal::PixelClock::k12MHz) {
            std::printf("  WARNING: below 50 Hz. This configuration may flicker for that\n");
            std::printf("  reason alone, independently of the artefact under test. It is a\n");
            std::printf("  dose-response diagnostic, not a candidate.\n");
        }
        return true;
    }

    if (iequals(c0, "busprio")) {
        const char* c1 = t.arg(1);
        if (c1 == nullptr) {
            std::printf("busprio is %s\n",
                        hal::signal_dma_priority_high() ? "high" : "default");
            return true;
        }
        if (iequals(c1, "high") || iequals(c1, "on")) {
            hal::signal_set_dma_priority_high(true);
            std::printf("busprio OK high: the scanout DMA now wins bus arbitration "
                        "against the CPU\n");
            return true;
        }
        if (iequals(c1, "default") || iequals(c1, "off")) {
            hal::signal_set_dma_priority_high(false);
            std::printf("busprio OK default\n");
            return true;
        }
        std::printf("busprio ERROR expected 'high' or 'default'\n");
        return true;
    }

    if (iequals(c0, "load")) {
        const char* c1 = t.arg(1);
        if (c1 == nullptr) {
            std::printf("load is %s (%lu bursts)\n", hal::signal_load() ? "on" : "off",
                        static_cast<unsigned long>(hal::signal_load_bursts()));
            return true;
        }
        if (iequals(c1, "on") || iequals(c1, "off")) {
            const bool on = iequals(c1, "on");
            hal::signal_set_load(on);
            std::printf("load OK %s\n", on ? "on" : "off");
            if (on) {
                std::printf("  Flash and SRAM traffic now competes with the scanout "
                            "DMA.\n");
                std::printf("  If the shimmer gets worse, it is FIFO starvation. If it "
                            "is unchanged,\n");
                std::printf("  bus contention is not the cause. Try it with `pat "
                            "vstripe1` held.\n");
            }
            return true;
        }
        std::printf("load ERROR expected 'on' or 'off'\n");
        return true;
    }

    if (iequals(c0, "bl") || iequals(c0, "brightness")) {
        const char* c1 = t.arg(1);
        int pct = 0;
        if (c1 == nullptr || !parse_uint(c1, 100, &pct)) {
            std::printf("bl ERROR expected a percentage 0..100, e.g. `bl 75`\n");
            return true;
        }
        visual_set_brightness(pct);
        if (!visual_active()) {
            hal::backlight_set(pct);
        }
        std::printf("bl OK %d%% (pwm %lu Hz, wrap %u, active low)\n", pct,
                    static_cast<unsigned long>(hal::kBacklightPwmHz),
                    static_cast<unsigned>(hal::kBacklightPwmWrap));
        return true;
    }

    if (iequals(c0, "fps")) {
        const char* c1 = t.arg(1);
        int n = 0;
        if (c1 == nullptr) {
            std::printf("fps is %d (0 = unpaced)\n", visual_requested_fps());
            return true;
        }
        if (!parse_uint(c1, 120, &n)) {
            std::printf("fps ERROR expected 0..120, e.g. `fps 15` (0 = unpaced)\n");
            return true;
        }
        visual_set_fps(n);
        visual_reset_stats();
        if (n == 0) {
            std::printf("fps OK unpaced; statistics reset\n");
        } else {
            std::printf("fps OK %d requested; statistics reset\n", n);
        }
        return true;
    }

    if (iequals(c0, "memory")) {
        const char* c1 = t.arg(1);
        if (c1 == nullptr) {
            report_memory();
            return true;
        }
        if (iequals(c1, "probe")) {
            cmd_memory_probe();
            return true;
        }
        std::printf("memory ERROR unknown subcommand '%s'; expected 'probe'\n", c1);
        return true;
    }
    if (iequals(c0, "uptime")) {
        report_uptime();
        return true;
    }
    if (iequals(c0, "report")) {
        console_report();
        return true;
    }

    if (iequals(c0, "display")) {
        const char* c1 = t.arg(1);
        if (c1 == nullptr) {
            std::printf("display ERROR expected 'cycle', 'pause' or 'test Dnn'\n");
            return true;
        }
        if (iequals(c1, "cycle")) {
            runner_cycle();
            std::printf("display OK cycling\n");
            return true;
        }
        if (iequals(c1, "pause")) {
            runner_pause();
            std::printf("display OK paused on %s\n", runner_current_name());
            return true;
        }
        if (iequals(c1, "test")) {
            const char* c2 = t.arg(2);
            if (c2 == nullptr) {
                std::printf("display ERROR expected a test id, e.g. D01\n");
                return true;
            }
            const int id = parse_test_id(c2);
            if (id < 0) {
                std::printf("display ERROR '%s' is not a test id; expected Dnn\n", c2);
                return true;
            }
            if (!runner_select(id)) {
                std::printf("display ERROR no such test D%02d; valid range is D%02d..D%02d\n",
                            id, kFirstTestId, kLastTestId);
                return true;
            }
            std::printf("display OK holding %s\n", runner_current_name());
            return true;
        }
        std::printf("display ERROR unknown subcommand '%s'\n", c1);
        return true;
    }

    if (iequals(c0, "bench")) {
        const char* c1 = t.arg(1);
        if (c1 == nullptr) {
            std::printf("bench ERROR expected 'start', 'stop' or 'report'\n");
            return true;
        }
        if (iequals(c1, "start")) {
            // The benchmark only means anything while D06 is the thing being
            // drawn, so select it rather than silently measuring a colour fill.
            runner_select(static_cast<int>(TestId::kD06Workload));
            bench_start();
            std::printf("bench OK started; D06 selected. Periodic output is suppressed\n");
            std::printf("bench while running so that serial I/O does not distort results.\n");
            return true;
        }
        if (iequals(c1, "stop")) {
            bench_stop();
            std::printf("bench OK stopped\n");
            report_bench();
            return true;
        }
        if (iequals(c1, "report")) {
            report_bench();
            return true;
        }
        std::printf("bench ERROR unknown subcommand '%s'\n", c1);
        return true;
    }

    if (iequals(c0, "rtc")) {
        const char* c1 = t.arg(1);
        if (c1 == nullptr) {
            std::printf("rtc ERROR expected 'get' or 'set <timestamp>'\n");
            return true;
        }
        if (iequals(c1, "get")) {
            cmd_rtc_get();
            return true;
        }
        if (iequals(c1, "set")) {
            const char* c2 = t.arg(2);
            if (c2 == nullptr) {
                std::printf("rtc ERROR expected a timestamp, e.g. 2026-12-01T09:30:15Z\n");
                return true;
            }
            if (t.arg(3) != nullptr) {
                std::printf("rtc ERROR too many arguments; the timestamp must not contain "
                            "spaces\n");
                return true;
            }
            cmd_rtc_set(c2);
            return true;
        }
        std::printf("rtc ERROR unknown subcommand '%s'\n", c1);
        return true;
    }

    if (iequals(c0, "sd")) {
        const char* c1 = t.arg(1);
        if (c1 == nullptr) {
            std::printf("sd ERROR expected 'status' or 'test'\n");
            return true;
        }
        if (iequals(c1, "status")) {
            report_storage();
            return true;
        }
        if (iequals(c1, "test")) {
            cmd_sd_test();
            return true;
        }
        std::printf("sd ERROR unknown subcommand '%s'\n", c1);
        return true;
    }

    return false;
}

void handle_line(const char* line) {
    // tokenize() splits in place, so work on a copy; `line` belongs to the
    // reader and is needed intact for the error message.
    char buf[kMaxCommandLine + 1];
    std::strncpy(buf, line, sizeof buf - 1);
    buf[sizeof buf - 1] = '\0';

    const Tokens t = tokenize(buf);
    if (t.too_many) {
        std::printf("ERROR too many arguments (limit %d)\n", kMaxTokens);
        return;
    }
    if (t.argc == 0) {
        return;
    }
    if (!dispatch(t)) {
        std::printf("ERROR unknown command '%s'; type 'help'\n", t.arg(0));
    }
}

}  // namespace

void console_init() {
    g_reader.reset();
    g_was_connected = false;
    g_last_heartbeat_ms = 0;
    g_last_clock_report_ms = 0;
}

bool console_connected() { return stdio_usb_connected(); }

void console_banner() {
    std::printf("\n");
    report_firmware();
    std::printf("\nType 'help' for commands. Display diagnostics are already running;\n");
    std::printf("no terminal is required for them to continue.\n\n");
}

void console_report() {
    report_firmware();
    report_hardware();
    report_display();
    report_memory();
    report_rtc();
    report_storage();
    report_diagnostics();
    report_visual();
    report_bench();
    print_rule();
    report_uptime();
    print_rule();
    std::printf("END OF REPORT\n");
    print_rule();
}

int console_poll() {
    int executed = 0;
    // getchar_timeout_us(0) is the SDK's non-blocking read. Bounded iteration
    // count so a host that floods the port cannot starve the render loop.
    for (int i = 0; i < 64; ++i) {
        const int ch = getchar_timeout_us(0);
        if (ch == PICO_ERROR_TIMEOUT || ch < 0) {
            break;
        }
        const LineStatus st = g_reader.push(static_cast<char>(ch));
        switch (st) {
            case LineStatus::kReady:
                handle_line(g_reader.line());
                g_reader.reset();
                ++executed;
                break;
            case LineStatus::kOverflow:
                std::printf("ERROR line too long (limit %d characters); input discarded\n",
                            kMaxCommandLine);
                g_reader.reset();
                break;
            case LineStatus::kEmpty:
                g_reader.reset();
                break;
            case LineStatus::kIncomplete:
                break;
        }
    }
    return executed;
}

void console_periodic(std::uint32_t now_ms) {
    const bool connected = stdio_usb_connected();
    if (connected && !g_was_connected) {
        // A terminal just attached. Reprint the banner so the owner is not
        // looking at a blank screen, and reset the reader in case a partial
        // line was left over.
        g_reader.reset();
        console_banner();
    }
    g_was_connected = connected;

    // Serial output costs time and would show up in the frame-time histogram,
    // so nothing unsolicited is printed while measuring.
    if (bench_running()) {
        return;
    }

    if (g_log_level == LogLevel::kQuiet) {
        return;
    }

    if (now_ms - g_last_heartbeat_ms >= kHeartbeatIntervalMs) {
        g_last_heartbeat_ms = now_ms;
        char up[32];
        hal::format_uptime(hal::uptime_us(), up, sizeof up);

        // R24: report what is ACTUALLY on the panel.
        //
        // This line used to print `test=` and `phase=` from the D01..D07
        // sequencer unconditionally. The production baseline boots into a visual
        // mode, which SUSPENDS that sequencer - main.cpp only ticks it when no
        // visual mode is active - so the heartbeat reported a frozen test name
        // while the living landscape was on screen. The owner spotted it in a
        // log. The live fields were always correct; only the label lied.
        char what[72];
        describe_active_workload(what, sizeof what);

        std::printf("[%s] %s panel_frames=%lu dma_err=%lu heap_free=%lu\n", up, what,
                    static_cast<unsigned long>(hal::scanout_frame_count()),
                    static_cast<unsigned long>(hal::scanout_dma_errors()),
                    static_cast<unsigned long>(hal::heap_free_bytes()));

        if (g_log_level == LogLevel::kVerbose && visual_active()) {
            const VisualStats v = visual_stats();
            std::printf("    rate=%lu.%02lu fps update_mean=%luus write_worst=%luus "
                        "regions=%lu bands=%lu beam_wait_mean=%luus\n",
                        static_cast<unsigned long>(v.rate_centi_hz / 100u),
                        static_cast<unsigned long>(v.rate_centi_hz % 100u),
                        static_cast<unsigned long>(v.mean_total_us),
                        static_cast<unsigned long>(v.max_commit_us),
                        static_cast<unsigned long>(v.regions),
                        static_cast<unsigned long>(v.bands),
                        static_cast<unsigned long>(v.frames ? v.beam_wait_us / v.frames : 0u));
        }
    }

    if (now_ms - g_last_clock_report_ms >= kClockReportIntervalMs) {
        g_last_clock_report_ms = now_ms;
        cmd_rtc_get();
    }
}

}  // namespace diag
}  // namespace lumen
