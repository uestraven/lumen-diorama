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

}  // namespace timing
}  // namespace lumen

#endif  // LUMEN_FW_DISPLAY_TIMING_H
