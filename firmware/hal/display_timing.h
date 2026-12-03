// SPDX-License-Identifier: MIT
// Project LUMEN - RGB scanout timing, derived from the PIO programs.
//
// The PIO programs in rgb_scanout.pio generate HSYNC, VSYNC, DE and PCLK in
// software. The porch values below are therefore not panel data-sheet numbers
// we chose to honour: they ARE the timing, because the state machines count
// them out. The arithmetic that converts them to a refresh rate is spelled out
// here so that the figures quoted in the documentation can be checked, and so
// that a change to the .pio file that breaks an assumption fails to compile.
//
// Every value is inherited unchanged from Waveshare's shipping driver. See
// docs/architecture/DISPLAY_ARCHITECTURE.md for why we did not retune them.
#ifndef LUMEN_FW_DISPLAY_TIMING_H
#define LUMEN_FW_DISPLAY_TIMING_H

#include <cstdint>

#include "lumen/geometry.h"
#include "lumen/scanout_timing.h"

namespace lumen {
namespace timing {

// --- Active area ---------------------------------------------------------
constexpr int kActiveWidth = kPhysicalWidth;    // 480
constexpr int kActiveHeight = kPhysicalHeight;  // 480

// --- Pixel clock ---------------------------------------------------------
// 16 MHz, as configured by Waveshare's BSP_LCD_PCLK_FREQ.
constexpr std::uint32_t kPixelClockHz = 16000000;

// The hsync state machine emits one pixel clock period per two of its own
// cycles, so it must run at twice the pixel clock.
constexpr std::uint32_t kHsyncSmClockHz = kPixelClockHz * 2;  // 32 MHz

// System clock. 150 MHz is the RP2350's maximum rated frequency and the
// engineering constraints forbid exceeding it.
//
// Waveshare's own examples call set_sys_clock_khz(240000) - a 60% overclock. We
// do NOT. The divider arithmetic below shows that 150 MHz divides exactly into
// the required state-machine clock, so the overclock is not needed for timing;
// see DISPLAY_ARCHITECTURE.md, "Why Waveshare overclocks and why we do not".
constexpr std::uint32_t kSysClockHz = 150000000;

// PIO clock divider for the hsync state machine. The hardware divider is
// 16.8 fixed point, so a divider is exact only when its fractional part is a
// multiple of 1/256.
//
//   150 000 000 / 32 000 000 = 4.6875 = 4 + 176/256
//
// 176 is an integer, so the divider is EXACT and the pixel clock is exactly
// 16 MHz with no long-term drift. (At Waveshare's 240 MHz the divider is
// 7.5 = 7 + 128/256, also exact; neither frequency is better in that respect.)
// Computed in 64-bit: the numerator (22 000 000 * 256) is 5.6e9 and overflows
// a 32-bit unsigned, which would silently produce a wrong divider.
constexpr std::uint64_t kHsyncDivRemainder = kSysClockHz % kHsyncSmClockHz;        // 22 MHz
constexpr std::uint32_t kHsyncDivInt = kSysClockHz / kHsyncSmClockHz;              // 4
constexpr std::uint32_t kHsyncDivFrac256 =
    static_cast<std::uint32_t>((kHsyncDivRemainder * 256ull) / kHsyncSmClockHz);   // 176
static_assert(kHsyncDivInt == 4, "unexpected integer part of the hsync divider");
static_assert(kHsyncDivFrac256 == 176, "unexpected fractional part");
static_assert((kHsyncDivRemainder * 256ull) % kHsyncSmClockHz == 0,
              "the hsync clock divider must be exactly representable in 16.8 fixed point; "
              "if this fails, the pixel clock will drift and the panel may not lock");

// --- Porches -------------------------------------------------------------
// These mirror the T1/T2/T3 definitions in rgb_scanout.pio. Each PIO loop runs
// T+1 iterations (`set x, T` then a `jmp x--` loop), so the porch in clocks is
// T+1, not T.
constexpr int kHsyncT1 = 9;
constexpr int kHsyncT2 = 7;
constexpr int kHsyncT3 = 9;
constexpr int kVsyncT1 = 7;
constexpr int kVsyncT2 = 2;
constexpr int kVsyncT3 = 17;

constexpr int kHFrontPorch = kHsyncT1 + 1;  // 10 pixel clocks
constexpr int kHSyncWidth = kHsyncT2 + 1;   // 8
constexpr int kHBackPorch = kHsyncT3 + 1;   // 10
constexpr int kVFrontPorch = kVsyncT1 + 1;  // 8 lines
constexpr int kVSyncWidth = kVsyncT2 + 1;   // 3
constexpr int kVBackPorch = kVsyncT3 + 1;   // 18

constexpr int kHTotalPixels = kHFrontPorch + kHSyncWidth + kHBackPorch + kActiveWidth;  // 508
constexpr int kVTotalLines = kVFrontPorch + kVSyncWidth + kVBackPorch + kActiveHeight;  // 509

static_assert(kHTotalPixels == 508, "horizontal total changed");
static_assert(kVTotalLines == 509, "vertical total changed");

// --- Line and frame rate -------------------------------------------------
// The hsync program is not purely a sequence of two-cycle loops: five
// single-cycle instructions (`set x`, `irq set`, `mov x, y`) sit between the
// porch loops. They lengthen each line by 5 state-machine cycles, so the real
// line period is slightly longer than 2 * kHTotalPixels. Counting them matters:
// ignoring them overstates the refresh rate by about 0.5%.
constexpr int kHsyncExtraSmCycles = 5;
constexpr int kLineSmCycles = 2 * kHTotalPixels + kHsyncExtraSmCycles;  // 1021

// Nanoseconds, rounded; used only for human-readable reporting.
constexpr std::uint32_t kLinePeriodNs =
    static_cast<std::uint32_t>((1000000000ull * kLineSmCycles) / kHsyncSmClockHz);  // ~31906

// Refresh rate in millihertz, to avoid floating point in the firmware.
constexpr std::uint32_t kRefreshMilliHz = static_cast<std::uint32_t>(
    (1000ull * kHsyncSmClockHz) / (static_cast<std::uint64_t>(kLineSmCycles) * kVTotalLines));

// Sanity band rather than an exact figure, so a deliberate timing change does
// not have to update a magic number, but an accidental factor-of-two does fail.
static_assert(kRefreshMilliHz > 55000 && kRefreshMilliHz < 70000,
              "expected a refresh rate near 60 Hz");

// --- Vertical blanking ---------------------------------------------------
// The whole-frame DMA completes at the end of the last active line, which is
// the start of the vertical front porch. Everything up to the first active line
// of the next frame is available for re-arming the transfer.
constexpr int kVBlankLines = kVFrontPorch + kVSyncWidth + kVBackPorch;  // 29
constexpr std::uint32_t kVBlankMicros =
    static_cast<std::uint32_t>((static_cast<std::uint64_t>(kVBlankLines) * kLinePeriodNs) /
                               1000u);  // ~925 us

// This is the headroom argument for choosing a single whole-frame DMA over
// Waveshare's mid-frame chunking. With chunking, the DMA must be re-armed from
// an interrupt within the time the PIO TX FIFO can cover - 8 pixels at 16 MHz,
// i.e. 500 ns, or about 75 cycles at 150 MHz including interrupt entry. With a
// whole-frame transfer the deadline is the vertical blanking interval instead:
// roughly 925 us, over 1800x more slack.
static_assert(kVBlankMicros > 500, "vertical blanking should be hundreds of microseconds");

// --- Bandwidth -----------------------------------------------------------
// One 16-bit DMA transfer per pixel.
constexpr std::uint32_t kPixelsPerFrame =
    static_cast<std::uint32_t>(kActiveWidth) * static_cast<std::uint32_t>(kActiveHeight);
constexpr std::uint32_t kFramebufferBytes = kPixelsPerFrame * 2u;
static_assert(kFramebufferBytes == 460800u, "framebuffer is 450 KiB");

// Sustained SRAM read bandwidth consumed by scanout, in bytes per second.
// Quoted in the memory and architecture documents.
constexpr std::uint32_t kScanoutBytesPerSecond = static_cast<std::uint32_t>(
    (static_cast<std::uint64_t>(kFramebufferBytes) * kRefreshMilliHz) / 1000u);

// Peak transfer rate during an active line equals the pixel clock, because the
// PIO consumes exactly one FIFO entry per pixel clock while DE is asserted.
constexpr std::uint32_t kPeakTransfersPerSecond = kPixelClockHz;

// --- Selectable configurations (M0-F round 3) ----------------------------
//
// The timing above is the BASELINE and remains the default. The alternatives
// exist because of one property of the baseline that the arithmetic in
// lumen/scanout_timing.h makes explicit: 4.6875 is exactly representable but is
// not an integer, so the hardware alternates between 4 and 5 system cycles per
// state-machine cycle to achieve the average. The PCLK low phase is one
// state-machine cycle, so the window the panel's data has to settle in
// alternates by one system clock - 6.67 ns - and the short one is whichever
// pixels happen to land on it, in a pattern that repeats every 8 pixels and
// drifts from line to line and frame to frame.
//
// An integer divider removes the alternation. It does not create margin from
// nothing: every pixel gets what only 11 in 16 got before.
//
// The trade is refresh rate. Each step of the divider buys one system clock of
// setup and costs about 9.6 Hz:
//
//   divider 4.6875   16.0 MHz   61.58 Hz   setup alternates, worst case 0 ns
//   divider 5        15.0 MHz   57.73 Hz   constant, 6.67 ns          <- test
//   divider 6        12.5 MHz   48.11 Hz   constant, 13.3 ns          <- below
//                                                                        50 Hz
//
// Divider 5 is the only integer option at 150 MHz that keeps the refresh rate
// above 50 Hz, which is why it is the one proposed. Divider 6 is provided as a
// dose-response diagnostic only: if it clears an artefact that divider 5 does
// not, the margin is the issue and we know roughly how much is needed - at the
// cost of a refresh rate low enough to flicker for unrelated reasons.
//
// All three are rated-frequency operation. The system clock does not change.

constexpr ScanoutTiming kBaselineTiming{kSysClockHz, kHsyncDivInt, kHsyncDivFrac256,
                                        static_cast<std::uint32_t>(kLineSmCycles),
                                        static_cast<std::uint32_t>(kVTotalLines),
                                        static_cast<std::uint32_t>(kVBlankLines),
                                        static_cast<std::uint32_t>(kActiveWidth),
                                        static_cast<std::uint32_t>(kActiveHeight)};

// Cross-check the hand-derived constants above against the engine's arithmetic.
// Either one could be wrong; they are unlikely to be wrong the same way, and the
// engine's version is the one with tests on it.
static_assert(kBaselineTiming.pixel_clock_hz() == kPixelClockHz, "pixel clock disagrees");
static_assert(kBaselineTiming.line_period_ns() == kLinePeriodNs, "line period disagrees");
static_assert(kBaselineTiming.refresh_milli_hz() == kRefreshMilliHz, "refresh disagrees");
static_assert(kBaselineTiming.vblank_micros() == kVBlankMicros, "blanking disagrees");
static_assert(kBaselineTiming.framebuffer_bytes() == kFramebufferBytes, "fb size disagrees");
static_assert(!kBaselineTiming.divider_is_integer(),
              "the baseline divider is fractional; that is the point of the round-3 test");
static_assert(kBaselineTiming.jitter_period_pixels() == 8,
              "the long/short pattern should repeat every 8 pixels");

constexpr ScanoutTiming kInteger15MHzTiming{kSysClockHz, 5, 0,
                                            static_cast<std::uint32_t>(kLineSmCycles),
                                            static_cast<std::uint32_t>(kVTotalLines),
                                            static_cast<std::uint32_t>(kVBlankLines),
                                            static_cast<std::uint32_t>(kActiveWidth),
                                            static_cast<std::uint32_t>(kActiveHeight)};

static_assert(kInteger15MHzTiming.divider_is_integer(), "divider 5 must be integer");
static_assert(kInteger15MHzTiming.pixel_clock_hz() == 15000000u, "expected 15 MHz");
static_assert(kInteger15MHzTiming.refresh_milli_hz() > 50000u,
              "the proposed configuration must stay above 50 Hz");
static_assert(kInteger15MHzTiming.vblank_micros() > kVBlankMicros,
              "a slower pixel clock must lengthen blanking, never shorten it");

constexpr ScanoutTiming kInteger12MHzTiming{kSysClockHz, 6, 0,
                                            static_cast<std::uint32_t>(kLineSmCycles),
                                            static_cast<std::uint32_t>(kVTotalLines),
                                            static_cast<std::uint32_t>(kVBlankLines),
                                            static_cast<std::uint32_t>(kActiveWidth),
                                            static_cast<std::uint32_t>(kActiveHeight)};

static_assert(kInteger12MHzTiming.divider_is_integer(), "divider 6 must be integer");
static_assert(kInteger12MHzTiming.refresh_milli_hz() < 50000u,
              "divider 6 is expected to fall below 50 Hz; it is a diagnostic, not a candidate");

// --- THE PRODUCTION BASELINE (M0 closure candidate) ---------------------
//
// The owner physically validated the 15 MHz integer-divider configuration and
// reported that it eliminated the visible shimmering. It is therefore the
// configuration the firmware selects at boot, with no serial command required.
//
// What that claim does and does not cover, stated here because this is where
// someone will come looking:
//
//   * It is an owner-reported physical observation that the artefact is gone.
//   * It is NOT proof of the electrical mechanism. The setup-window arithmetic
//     below is arithmetic; nothing was measured with an oscilloscope.
//   * It is NOT a claim of panel timing compliance. The ST7701S data sheet is
//     not available to this project, so no figure here can be checked against a
//     manufacturer specification.
//
// The measured refresh rate on hardware was 57.72 Hz against 57.726 Hz
// predicted - which confirms the arithmetic describes the hardware, and says
// nothing about why the artefact went away.
constexpr ScanoutTiming kProductionTiming = kInteger15MHzTiming;

// The application frame rate the owner validated. Provisional: 30 FPS was
// tested and worked, which is not the same as 30 FPS being required.
constexpr int kProductionTargetFps = 30;

// The latency, in system clocks, from the real PCLK falling edge to the pixel
// data being valid on the pads: the GPIO input synchroniser, the cycle the
// `wait` resolves in, the cycle `out pins` executes in, and the pad delay.
//
// Not precisely known, and not measurable without an oscilloscope. Four is the
// value used when a single figure has to be quoted; every report that quotes a
// margin also quotes the range across 3 to 5, because the conclusion that
// matters - that an integer divider removes the shorter of two windows - holds
// for every value in that range.
constexpr std::uint32_t kAssumedSetupLatencyCycles = 4;

}  // namespace timing
}  // namespace lumen

#endif  // LUMEN_FW_DISPLAY_TIMING_H
