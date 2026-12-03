// SPDX-License-Identifier: MIT
#include "firmware/hal/rgb_scanout.h"

#include "hardware/clocks.h"
#include "hardware/dma.h"
#include "hardware/gpio.h"
#include "hardware/irq.h"
#include "hardware/pio.h"
#include "hardware/sync.h"
#include "pico/time.h"

#include "firmware/hal/board_pins.h"
#include "firmware/hal/display_timing.h"
// pioasm emits C-style designated initializers, which are a C++20 extension.
// The generated header is build output, not something we can change, so the
// diagnostic is suppressed for exactly this include rather than project-wide.
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wc++20-extensions"
#include "rgb_scanout.pio.h"
#pragma GCC diagnostic pop

namespace lumen {
namespace hal {
namespace {

// PIO allocation.
//
// pio0 is deliberately left completely free. The microSD interface on this
// board is 4-bit SDIO on GPIO10..15, which is outside the GPIO 16..47 window
// that the display forces on whichever PIO blocks it uses - so an SDIO driver
// has no choice but to use pio0. Burning a spare state machine on pio1 or pio2
// for something else would make SD support impossible later.
PIO const kSyncPio = pio1;  // hsync + vsync
PIO const kDataPio = pio2;  // rgb + rgb_de

// Both display PIO blocks must address GPIO 20..39, which spans the 32-pin
// window only if the base is 16 (covering 16..47).
constexpr unsigned kPioGpioBase = 16;
static_assert(board::kLcdDe >= kPioGpioBase, "DE must be inside the PIO window");
static_assert(board::kLcdData0 + board::kLcdDataBits - 1 < kPioGpioBase + 32,
              "the LCD data bus must fit inside a single 32-pin PIO window");

// Scanout state. Everything the interrupt touches is volatile and lives in
// RAM-resident code; see the __no_inline_not_in_flash_func handler below.
Rgb565* g_framebuffer = nullptr;
volatile std::uint32_t g_frame_count = 0;
volatile std::uint32_t g_last_vblank_us = 0;
volatile std::uint32_t g_dma_errors = 0;
volatile std::uint32_t g_stall_recoveries = 0;
VBlankCallback g_vblank_cb = nullptr;
bool g_running = false;
ScanoutResources g_resources;

// The active scanout timing. Every derived figure is read from here, so a
// report cannot quote the baseline while the board runs the experiment.
// Initialised to the PRODUCTION configuration, not the baseline, so the first
// frame the panel ever shows is the validated one. init_hsync() reads the
// divider from here, so this is the only place the boot-time choice is made.
PixelClock g_pixel_clock = kProductionPixelClock;
ScanoutTiming g_timing = timing::kProductionTiming;

// Shared DMA IRQ index. DMA_IRQ_1 is used so that DMA_IRQ_0, which the SDK's
// own helpers default to, stays available for a future SD driver.
constexpr unsigned kDmaIrqIndex = 1;

void __no_inline_not_in_flash_func(dma_vblank_handler)() {
    const int chan = g_resources.dma_channel;
    if (chan < 0) {
        return;
    }
    if (!dma_channel_get_irq1_status(static_cast<uint>(chan))) {
        return;
    }
    dma_channel_acknowledge_irq1(static_cast<uint>(chan));

    // Bus error recovery.
    //
    // This is not optional bookkeeping. RP2350 datasheet 12.6.7.1: "the DMA
    // refuses to restart the offending channel until its error status is
    // cleared by writing 1 to the relevant error flag." Without the clear
    // below, the re-arm at the end of this handler would silently do nothing
    // and the display would stay frozen for good - with the firmware still
    // happily counting frames.
    //
    // 12.6.7.2 gives the required order, which is followed exactly:
    //   1. poll for BUSY low, so in-flight transfers have drained,
    //   2. clear the error flags by writing 1 to EACH set flag (both READ and
    //      WRITE can be set simultaneously and both must be cleared),
    //   3. only then restart the channel.
    //
    // al1_ctrl is the non-triggering CTRL alias, so writing it cannot itself
    // restart the channel; writing back the value just read clears exactly the
    // error bits that were set and leaves every other field as it was.
    //
    // 12.6.7.1 also guarantees "bus errors always cause the channel's interrupt
    // request to be asserted", so this handler is reached on an error and the
    // recovery path can run at all.
    constexpr std::uint32_t kErrBits =
        DMA_CH0_CTRL_TRIG_READ_ERROR_BITS | DMA_CH0_CTRL_TRIG_WRITE_ERROR_BITS;
    const std::uint32_t ctrl = dma_channel_hw_addr(static_cast<uint>(chan))->al1_ctrl;
    if ((ctrl & kErrBits) != 0u) {
        g_dma_errors = g_dma_errors + 1;
        // Bounded spin: the datasheet notes BUSY is normally already low by the
        // time the handler runs, but that it can overlap. An unbounded wait in
        // an interrupt handler would be worse than a missed frame, so give up
        // after a short while and let the next completion try again.
        for (int i = 0; i < 1000 && dma_channel_is_busy(static_cast<uint>(chan)); ++i) {
            tight_loop_contents();
        }
        dma_channel_hw_addr(static_cast<uint>(chan))->al1_ctrl = ctrl;
    }

    // Re-arm for the next frame.
    //
    // The read address is reset to the start of the framebuffer. The transfer
    // count does NOT need rewriting: RP2350 datasheet 12.6.2 - "Each time the
    // channel starts a new transfer sequence, the most recent value written to
    // TRANS_COUNT is copied to the live [counter]... If the channel is
    // triggered multiple times without intervening writes to TRANS_COUNT, it
    // performs the same number of transfers." dma_channel_set_read_addr with
    // trigger=true writes READ_ADDR_TRIG (alias 3), which starts the channel.
    dma_channel_set_read_addr(static_cast<uint>(chan), g_framebuffer, true);

    g_frame_count = g_frame_count + 1;
    g_last_vblank_us = time_us_32();

    if (g_vblank_cb != nullptr) {
        g_vblank_cb();
    }
}

// --- State machine setup -------------------------------------------------
// Each helper returns false if pio_sm_init rejects the configuration, which on
// RP2350B happens when the requested pins are not reachable from the block's
// GPIO base.

bool init_hsync(uint sm, uint offset) {
    pio_sm_config c = lumen_hsync_program_get_default_config(offset);
    // Joining the two 4-entry FIFOs is harmless here (this program never
    // receives) and costs nothing.
    sm_config_set_fifo_join(&c, PIO_FIFO_JOIN_TX);
    // Side-set covers HSYNC then PCLK, in that bit order.
    sm_config_set_sideset_pins(&c, board::kLcdHsync);
    // From the active configuration, not the compile-time constant: if scanout
    // is ever restarted after the pixel clock was changed, it must come back up
    // at the selected rate rather than silently reverting.
    sm_config_set_clkdiv_int_frac(&c, static_cast<std::uint16_t>(g_timing.div_int),
                                  static_cast<std::uint8_t>(g_timing.div_frac256));
    pio_gpio_init(kSyncPio, board::kLcdHsync);
    pio_gpio_init(kSyncPio, board::kLcdPclk);
    pio_sm_set_consecutive_pindirs(kSyncPio, sm, board::kLcdHsync, 2, true);
    return pio_sm_init(kSyncPio, sm, offset, &c) == PICO_OK;
}

bool init_vsync(uint sm, uint offset) {
    pio_sm_config c = lumen_vsync_program_get_default_config(offset);
    sm_config_set_fifo_join(&c, PIO_FIFO_JOIN_TX);
    sm_config_set_sideset_pins(&c, board::kLcdVsync);
    // Runs at the full system clock: it only ever waits on IRQ 2 from hsync,
    // so its own clock rate just determines how quickly it reacts.
    sm_config_set_clkdiv(&c, 1.0f);
    pio_gpio_init(kSyncPio, board::kLcdVsync);
    pio_sm_set_consecutive_pindirs(kSyncPio, sm, board::kLcdVsync, 1, true);
    return pio_sm_init(kSyncPio, sm, offset, &c) == PICO_OK;
}

bool init_rgb_de(uint sm, uint offset) {
    pio_sm_config c = lumen_rgb_de_program_get_default_config(offset);
    sm_config_set_fifo_join(&c, PIO_FIFO_JOIN_TX);
    sm_config_set_sideset_pins(&c, board::kLcdDe);
    // This program reads VSYNC, HSYNC and PCLK as inputs. The `wait ... pin N`
    // indices in the program are relative to the IN base, which must therefore
    // be the PIO GPIO base. The SDK defaults it to exactly that on RP2350B, but
    // setting it explicitly is what the SDK documentation recommends and makes
    // the program's pin numbering self-evident.
    sm_config_set_in_pins(&c, kPioGpioBase);
    sm_config_set_clkdiv(&c, 1.0f);
    pio_gpio_init(kDataPio, board::kLcdDe);
    pio_sm_set_consecutive_pindirs(kDataPio, sm, board::kLcdDe, 1, true);
    return pio_sm_init(kDataPio, sm, offset, &c) == PICO_OK;
}

bool init_rgb(uint sm, uint offset) {
    pio_sm_config c = lumen_rgb_program_get_default_config(offset);
    // The data path is the only FIFO under DMA pressure, so joining both FIFOs
    // into an 8-entry TX FIFO doubles the slack the DMA has to keep up. The
    // program never uses `in`, so nothing is lost.
    sm_config_set_fifo_join(&c, PIO_FIFO_JOIN_TX);
    sm_config_set_out_pins(&c, board::kLcdData0, board::kLcdDataBits);
    sm_config_set_in_pins(&c, kPioGpioBase);
    sm_config_set_clkdiv(&c, 1.0f);
    for (unsigned i = 0; i < board::kLcdDataBits; ++i) {
        pio_gpio_init(kDataPio, board::kLcdData0 + i);
    }
    pio_sm_set_consecutive_pindirs(kDataPio, sm, board::kLcdData0,
                                   static_cast<uint>(board::kLcdDataBits), true);
    return pio_sm_init(kDataPio, sm, offset, &c) == PICO_OK;
}

}  // namespace

const char* scanout_error_name(ScanoutError e) {
    switch (e) {
        case ScanoutError::kOk: return "OK";
        case ScanoutError::kPioProgramDidNotFit: return "PIO_PROGRAM_DID_NOT_FIT";
        case ScanoutError::kNoFreeStateMachine: return "NO_FREE_STATE_MACHINE";
        case ScanoutError::kNoFreeDmaChannel: return "NO_FREE_DMA_CHANNEL";
        case ScanoutError::kStateMachineConfigRejected: return "SM_CONFIG_REJECTED";
        case ScanoutError::kFramebufferMisaligned: return "FRAMEBUFFER_MISALIGNED";
    }
    return "UNKNOWN";
}

ScanoutError scanout_start(Rgb565* framebuffer) {
    if (g_running) {
        return ScanoutError::kOk;
    }
    if (framebuffer == nullptr) {
        return ScanoutError::kFramebufferMisaligned;
    }
    // 16-bit DMA requires half-word alignment at minimum; the framebuffer is
    // declared 4-byte aligned so that the renderer can also write pixel pairs
    // as 32-bit stores.
    if ((reinterpret_cast<std::uintptr_t>(framebuffer) & 0x3u) != 0) {
        return ScanoutError::kFramebufferMisaligned;
    }

    g_framebuffer = framebuffer;

    // Both display blocks address GPIOs above 31, so the window must start at
    // 16 for each of them.
    pio_set_gpio_base(kSyncPio, kPioGpioBase);
    pio_set_gpio_base(kDataPio, kPioGpioBase);

    // Claim state machines. pio_claim_unused_sm with required=false lets us
    // report a clean error instead of panicking.
    const int hsync_sm = pio_claim_unused_sm(kSyncPio, false);
    const int vsync_sm = pio_claim_unused_sm(kSyncPio, false);
    const int rgb_de_sm = pio_claim_unused_sm(kDataPio, false);
    const int rgb_sm = pio_claim_unused_sm(kDataPio, false);

    // Release whatever was claimed, so a failure does not strand a state
    // machine or a DMA channel that a later subsystem might need.
    const auto release_all = [&](int dma_chan) {
        if (hsync_sm >= 0) pio_sm_unclaim(kSyncPio, static_cast<uint>(hsync_sm));
        if (vsync_sm >= 0) pio_sm_unclaim(kSyncPio, static_cast<uint>(vsync_sm));
        if (rgb_de_sm >= 0) pio_sm_unclaim(kDataPio, static_cast<uint>(rgb_de_sm));
        if (rgb_sm >= 0) pio_sm_unclaim(kDataPio, static_cast<uint>(rgb_sm));
        if (dma_chan >= 0) dma_channel_unclaim(static_cast<uint>(dma_chan));
    };

    if (hsync_sm < 0 || vsync_sm < 0 || rgb_de_sm < 0 || rgb_sm < 0) {
        release_all(-1);
        return ScanoutError::kNoFreeStateMachine;
    }

    // pio_add_program returns a negative value if the program does not fit, so
    // the offsets are kept signed until they have been checked.
    const int hsync_off = pio_add_program(kSyncPio, &lumen_hsync_program);
    const int vsync_off = pio_add_program(kSyncPio, &lumen_vsync_program);
    const int rgb_de_off = pio_add_program(kDataPio, &lumen_rgb_de_program);
    const int rgb_off = pio_add_program(kDataPio, &lumen_rgb_program);
    if (hsync_off < 0 || vsync_off < 0 || rgb_de_off < 0 || rgb_off < 0) {
        release_all(-1);
        return ScanoutError::kPioProgramDidNotFit;
    }

    if (!init_hsync(static_cast<uint>(hsync_sm), static_cast<uint>(hsync_off)) ||
        !init_vsync(static_cast<uint>(vsync_sm), static_cast<uint>(vsync_off)) ||
        !init_rgb_de(static_cast<uint>(rgb_de_sm), static_cast<uint>(rgb_de_off)) ||
        !init_rgb(static_cast<uint>(rgb_sm), static_cast<uint>(rgb_off))) {
        release_all(-1);
        return ScanoutError::kStateMachineConfigRejected;
    }

    const int dma_chan = dma_claim_unused_channel(false);
    if (dma_chan < 0) {
        release_all(-1);
        return ScanoutError::kNoFreeDmaChannel;
    }

    g_resources.sync_pio_index = static_cast<int>(pio_get_index(kSyncPio));
    g_resources.data_pio_index = static_cast<int>(pio_get_index(kDataPio));
    g_resources.hsync_sm = hsync_sm;
    g_resources.vsync_sm = vsync_sm;
    g_resources.rgb_sm = rgb_sm;
    g_resources.rgb_de_sm = rgb_de_sm;
    g_resources.dma_channel = dma_chan;
    g_resources.gpio_base = kPioGpioBase;
    g_resources.pio_instructions_used_sync =
        lumen_hsync_program.length + lumen_vsync_program.length;
    g_resources.pio_instructions_used_data =
        lumen_rgb_de_program.length + lumen_rgb_program.length;

    // --- DMA: one whole frame per transaction ---------------------------
    dma_channel_config c = dma_channel_get_default_config(static_cast<uint>(dma_chan));
    channel_config_set_transfer_data_size(&c, DMA_SIZE_16);
    channel_config_set_read_increment(&c, true);
    channel_config_set_write_increment(&c, false);
    channel_config_set_dreq(&c, pio_get_dreq(kDataPio, static_cast<uint>(rgb_sm), true));
    dma_channel_configure(static_cast<uint>(dma_chan), &c,
                          &kDataPio->txf[static_cast<uint>(rgb_sm)],  // write address
                          framebuffer,                                // read address
                          timing::kPixelsPerFrame,                    // 230 400 transfers
                          false);                                     // do not start yet

    dma_channel_set_irq1_enabled(static_cast<uint>(dma_chan), true);
    irq_set_exclusive_handler(DMA_IRQ_0 + kDmaIrqIndex, dma_vblank_handler);
    irq_set_enabled(DMA_IRQ_0 + kDmaIrqIndex, true);

    // --- Prime the state machines --------------------------------------
    // Each program pulls one word giving the relevant extent minus one, because
    // a `jmp x--` loop runs count+1 times.
    constexpr std::uint32_t kWidthMinusOne = static_cast<std::uint32_t>(timing::kActiveWidth - 1);
    constexpr std::uint32_t kHeightMinusOne =
        static_cast<std::uint32_t>(timing::kActiveHeight - 1);
    pio_sm_put_blocking(kSyncPio, static_cast<uint>(hsync_sm), kWidthMinusOne);
    pio_sm_put_blocking(kSyncPio, static_cast<uint>(vsync_sm), kHeightMinusOne);
    pio_sm_put_blocking(kDataPio, static_cast<uint>(rgb_de_sm), kHeightMinusOne);
    pio_sm_put_blocking(kDataPio, static_cast<uint>(rgb_sm), kWidthMinusOne);

    // Enable each pair atomically so the two state machines in a block start on
    // the same cycle; the data pair must be running before the sync pair, so
    // that rgb_de is already waiting when the first VSYNC pulse arrives.
    pio_enable_sm_mask_in_sync(kDataPio, (1u << static_cast<uint>(rgb_de_sm)) |
                                             (1u << static_cast<uint>(rgb_sm)));
    pio_enable_sm_mask_in_sync(kSyncPio, (1u << static_cast<uint>(hsync_sm)) |
                                             (1u << static_cast<uint>(vsync_sm)));

    // Start the first transfer. From here the DMA is self-sustaining: every
    // completion re-arms it from the interrupt handler.
    dma_channel_set_read_addr(static_cast<uint>(dma_chan), framebuffer, true);

    g_running = true;
    return ScanoutError::kOk;
}

bool scanout_running() { return g_running; }

void scanout_set_vblank_callback(VBlankCallback cb) {
    const std::uint32_t save = save_and_disable_interrupts();
    g_vblank_cb = cb;
    restore_interrupts(save);
}

std::uint32_t scanout_frame_count() { return g_frame_count; }

std::uint32_t scanout_last_vblank_us() { return g_last_vblank_us; }

std::uint32_t scanout_dma_errors() { return g_dma_errors; }

bool scanout_health_check() {
    if (!g_running) {
        return false;
    }
    // A frame takes ~16.2 ms. Allow a generous multiple before concluding the
    // scanout has stopped, so a long interrupt-disabled section or a slow
    // console command cannot trigger a spurious "recovery".
    constexpr std::uint32_t kStallTimeoutUs = 250000;  // ~15 frames

    const std::uint32_t frames = g_frame_count;
    const std::uint32_t now = time_us_32();

    static std::uint32_t last_seen_frames = 0;
    static std::uint32_t last_progress_us = 0;
    static bool initialised = false;

    if (!initialised) {
        initialised = true;
        last_seen_frames = frames;
        last_progress_us = now;
        return false;
    }
    if (frames != last_seen_frames) {
        last_seen_frames = frames;
        last_progress_us = now;
        return false;
    }
    if ((now - last_progress_us) < kStallTimeoutUs) {
        return false;
    }

    // The frame counter has not advanced for ~15 frame times. Apply the same
    // documented recovery the interrupt handler uses, then restart.
    const int chan = g_resources.dma_channel;
    if (chan >= 0) {
        constexpr std::uint32_t kErrBits =
            DMA_CH0_CTRL_TRIG_READ_ERROR_BITS | DMA_CH0_CTRL_TRIG_WRITE_ERROR_BITS;
        const std::uint32_t ctrl = dma_channel_hw_addr(static_cast<uint>(chan))->al1_ctrl;
        if ((ctrl & kErrBits) != 0u) {
            for (int i = 0; i < 1000 && dma_channel_is_busy(static_cast<uint>(chan)); ++i) {
                tight_loop_contents();
            }
            dma_channel_hw_addr(static_cast<uint>(chan))->al1_ctrl = ctrl;
        }
        dma_channel_set_read_addr(static_cast<uint>(chan), g_framebuffer, true);
    }
    g_stall_recoveries = g_stall_recoveries + 1;
    last_progress_us = now;
    return true;
}

std::uint32_t scanout_stall_recoveries() { return g_stall_recoveries; }

bool scanout_underruns_observable() {
    // The PIO has no TX-underrun status bit, and because the `rgb` program uses
    // a blocking `pull` an underrun stalls the state machine rather than
    // emitting a wrong pixel. The visible effect is a short horizontal smear,
    // which the operator sees but the firmware cannot count. Reported honestly
    // as unavailable rather than as zero.
    return false;
}

const ScanoutResources& scanout_resources() { return g_resources; }

bool scanout_wait_vblank(std::uint32_t timeout_us) {
    if (!g_running) {
        return false;
    }
    const std::uint32_t start_frame = g_frame_count;
    const absolute_time_t deadline = make_timeout_time_us(timeout_us);
    while (g_frame_count == start_frame) {
        if (time_reached(deadline)) {
            return false;
        }
        tight_loop_contents();
    }
    return true;
}

std::uint32_t scanout_us_since_vblank() {
    if (!g_running) {
        return 0;
    }
    return time_us_32() - g_last_vblank_us;
}

const char* pixel_clock_name(PixelClock p) {
    switch (p) {
        case PixelClock::k16MHz: return "16 MHz, divider 4.6875 (baseline, fractional)";
        case PixelClock::k15MHz: return "15 MHz, divider 5 (integer)";
        case PixelClock::k12MHz: return "12.5 MHz, divider 6 (integer, below 50 Hz)";
    }
    return "unknown";
}

bool scanout_set_pixel_clock(PixelClock p) {
    if (!g_running || g_resources.hsync_sm < 0) {
        return false;
    }
    switch (p) {
        case PixelClock::k16MHz: g_timing = timing::kBaselineTiming; break;
        case PixelClock::k15MHz: g_timing = timing::kInteger15MHzTiming; break;
        case PixelClock::k12MHz: g_timing = timing::kInteger12MHzTiming; break;
    }
    g_pixel_clock = p;

    const uint sm = static_cast<uint>(g_resources.hsync_sm);
    // Write the divider, then restart its fractional accumulator so the new
    // value takes effect from a known state instead of from whatever phase the
    // old one had reached. Only this state machine is touched: the other three
    // follow its outputs and the DMA is paced by the data FIFO, so they adopt
    // the new rate without being disturbed.
    pio_sm_set_clkdiv_int_frac(kSyncPio, sm, static_cast<std::uint16_t>(g_timing.div_int),
                               static_cast<std::uint8_t>(g_timing.div_frac256));
    pio_sm_clkdiv_restart(kSyncPio, sm);
    return true;
}

PixelClock scanout_pixel_clock() { return g_pixel_clock; }

const ScanoutTiming& scanout_timing() { return g_timing; }

int scanout_estimated_active_row() {
    if (!g_running) {
        return -1;
    }
    const std::uint32_t since_us = scanout_us_since_vblank();
    // The interrupt fires at the start of the vertical front porch, so the
    // frame begins with kVBlankLines of blanking and only then the active rows.
    // Live line period: at 15 MHz a line is 34.0 us, not 31.9, and a beam-aware
    // commit that used the baseline figure would be wrong by 7% - enough to
    // write into the band it was trying to avoid.
    const std::uint32_t line =
        static_cast<std::uint32_t>((static_cast<std::uint64_t>(since_us) * 1000u) /
                                   g_timing.line_period_ns());
    if (line < static_cast<std::uint32_t>(timing::kVBlankLines)) {
        return -1;  // still in vertical blanking: there is no active row
    }
    const std::uint32_t row = line - static_cast<std::uint32_t>(timing::kVBlankLines);
    if (row >= static_cast<std::uint32_t>(timing::kActiveHeight)) {
        // Either the interrupt is overdue or the caller is being asked at the
        // very end of a frame; clamp rather than return an out-of-range row.
        return timing::kActiveHeight - 1;
    }
    return static_cast<int>(row);
}

}  // namespace hal
}  // namespace lumen
