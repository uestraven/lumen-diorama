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
VBlankCallback g_vblank_cb = nullptr;
bool g_running = false;
ScanoutResources g_resources;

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

    // A bus error on this channel would mean the framebuffer address went bad;
    // record it rather than silently restarting into the same fault.
    if (dma_channel_hw_addr(static_cast<uint>(chan))->al1_ctrl &
        (DMA_CH0_CTRL_TRIG_READ_ERROR_BITS | DMA_CH0_CTRL_TRIG_WRITE_ERROR_BITS)) {
        g_dma_errors = g_dma_errors + 1;
    }

    // Re-arm for the next frame. The read address is reset to the start of the
    // framebuffer; the transfer count was latched when the channel was
    // configured and is restored by dma_channel_set_read_addr(..., true).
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
    sm_config_set_clkdiv_int_frac(&c, static_cast<std::uint16_t>(timing::kHsyncDivInt),
                                  static_cast<std::uint8_t>(timing::kHsyncDivFrac256));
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
    if (hsync_sm < 0 || vsync_sm < 0 || rgb_de_sm < 0 || rgb_sm < 0) {
        return ScanoutError::kNoFreeStateMachine;
    }

    // pio_add_program returns a negative value if the program does not fit, so
    // the offsets are kept signed until they have been checked.
    const int hsync_off = pio_add_program(kSyncPio, &lumen_hsync_program);
    const int vsync_off = pio_add_program(kSyncPio, &lumen_vsync_program);
    const int rgb_de_off = pio_add_program(kDataPio, &lumen_rgb_de_program);
    const int rgb_off = pio_add_program(kDataPio, &lumen_rgb_program);
    if (hsync_off < 0 || vsync_off < 0 || rgb_de_off < 0 || rgb_off < 0) {
        return ScanoutError::kPioProgramDidNotFit;
    }

    if (!init_hsync(static_cast<uint>(hsync_sm), static_cast<uint>(hsync_off)) ||
        !init_vsync(static_cast<uint>(vsync_sm), static_cast<uint>(vsync_off)) ||
        !init_rgb_de(static_cast<uint>(rgb_de_sm), static_cast<uint>(rgb_de_off)) ||
        !init_rgb(static_cast<uint>(rgb_sm), static_cast<uint>(rgb_off))) {
        return ScanoutError::kStateMachineConfigRejected;
    }

    const int dma_chan = dma_claim_unused_channel(false);
    if (dma_chan < 0) {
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

int scanout_estimated_line() {
    if (!g_running) {
        return -1;
    }
    const std::uint32_t since_us = time_us_32() - g_last_vblank_us;
    // Vertical blanking comes first after the interrupt, then the active lines.
    const std::uint32_t line =
        static_cast<std::uint32_t>((static_cast<std::uint64_t>(since_us) * 1000u) /
                                   timing::kLinePeriodNs);
    if (line >= static_cast<std::uint32_t>(timing::kVTotalLines)) {
        // Either the interrupt has not fired recently or the timestamp wrapped;
        // report the last line rather than an out-of-range value.
        return timing::kVTotalLines - 1;
    }
    return static_cast<int>(line);
}

}  // namespace hal
}  // namespace lumen
