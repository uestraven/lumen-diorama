// SPDX-License-Identifier: MIT
// Project LUMEN - PIO + DMA scanout driver for the ST7701S RGB interface.
//
// Architecture B: one native-resolution RGB565 framebuffer resident in SRAM,
// scanned out continuously by DMA, rendered into directly by the CPU.
// docs/architecture/DISPLAY_ARCHITECTURE.md records why, and what the
// alternatives cost.
//
// The single most important difference from Waveshare's driver: the DMA
// transfers a WHOLE FRAME per transaction, so the completion interrupt fires
// once per frame during vertical blanking (~925 us of slack) rather than
// mid-frame (~500 ns of slack). See display_timing.h.
#ifndef LUMEN_FW_RGB_SCANOUT_H
#define LUMEN_FW_RGB_SCANOUT_H

#include <cstdint>

#include "lumen/color.h"

namespace lumen {
namespace hal {

// Called from the DMA completion interrupt at the start of vertical blanking.
// Runs in interrupt context from RAM; it must be short and must not call into
// flash-resident code or block.
using VBlankCallback = void (*)();

enum class ScanoutError {
    kOk = 0,
    kPioProgramDidNotFit,
    kNoFreeStateMachine,
    kNoFreeDmaChannel,
    kStateMachineConfigRejected,
    kFramebufferMisaligned,
};

const char* scanout_error_name(ScanoutError e);

// Start continuous scanout from `framebuffer`, which must hold
// timing::kPixelsPerFrame RGB565 pixels and must remain valid forever.
//
// Returns kOk on success. On failure, no state machine is left RUNNING and any
// claimed state machine or DMA channel is released - but GPIOs that had already
// been switched to their PIO function are left that way, because a failure late
// in the sequence happens after pio_gpio_init() has run on some display pins.
// Those pins are then driven low by an idle state machine rather than floating,
// which is harmless and better than leaving the panel's control lines undriven.
// The caller can report the fault over serial and still run every non-display
// diagnostic.
ScanoutError scanout_start(Rgb565* framebuffer);

bool scanout_running();

// Install (or clear, with nullptr) the vertical-blanking callback.
void scanout_set_vblank_callback(VBlankCallback cb);

// Frames completed since scanout started. Incremented in the DMA interrupt, so
// this is a direct count of panel refreshes and is the basis for the measured
// LCD refresh rate - as distinct from the application's render rate.
std::uint32_t scanout_frame_count();

// Microsecond timestamp of the most recent vertical-blanking interrupt, from
// time_us_32(). Used to estimate how far down the panel the beam currently is.
std::uint32_t scanout_last_vblank_us();

// DMA error counters. The RP2350 DMA reports a read or write bus error per
// channel; the PIO cannot report a FIFO underrun directly, so an underrun is
// inferred rather than counted (see scanout_underruns_observable()).
std::uint32_t scanout_dma_errors();
bool scanout_underruns_observable();

// Detect and recover from a stalled scanout. Call periodically from the main
// loop; it is cheap and does nothing in the normal case.
//
// Why this exists: a DMA bus error halts the channel, and the channel cannot be
// restarted until its error flag is cleared (RP2350 datasheet 12.6.7.1). The
// completion interrupt normally does that, but if recovery there ever fails the
// channel stays halted, no further interrupt is raised, and the display is dead
// permanently - while the rest of the firmware carries on reporting health. For
// an ornament intended to run unattended for weeks, a failure mode with no
// recovery and no report is not acceptable.
//
// Returns true if a stall was detected and a restart was attempted.
bool scanout_health_check();

// Number of stall recoveries attempted since boot. Non-zero is a finding worth
// reporting even if the display looks fine afterwards.
std::uint32_t scanout_stall_recoveries();

// Which hardware the driver claimed, for the `info` report.
struct ScanoutResources {
    int sync_pio_index = -1;   // PIO block carrying hsync + vsync
    int data_pio_index = -1;   // PIO block carrying rgb + rgb_de
    int hsync_sm = -1;
    int vsync_sm = -1;
    int rgb_sm = -1;
    int rgb_de_sm = -1;
    int dma_channel = -1;
    unsigned gpio_base = 0;
    std::uint32_t pio_instructions_used_sync = 0;
    std::uint32_t pio_instructions_used_data = 0;
};

const ScanoutResources& scanout_resources();

// Block until the next vertical blanking interrupt, or until `timeout_us`
// elapses. Returns true if a new frame boundary was observed.
//
// This is the only vsync synchronisation primitive the hardware gives us: the
// panel has no tearing-effect output, so "wait for vblank" means "wait for the
// scanout DMA to wrap", which this does.
bool scanout_wait_vblank(std::uint32_t timeout_us);

// Microseconds since the last vertical-blanking interrupt. The raw quantity the
// two helpers below are derived from.
std::uint32_t scanout_us_since_vblank();

// Estimated ACTIVE row the panel is currently displaying, 0..479.
//
// Returns -1 while the panel is in vertical blanking, and -1 if scanout is not
// running. The distinction matters: the scanout interrupt fires at the START of
// vertical blanking, so for the first ~925 us of every frame there is no active
// row, and a function that returned 0 there would tell a renderer the beam was
// at the top of the screen when it was not yet drawing at all.
//
// This is the primitive a future renderer uses to draw behind the beam.
int scanout_estimated_active_row();

}  // namespace hal
}  // namespace lumen

#endif  // LUMEN_FW_RGB_SCANOUT_H
