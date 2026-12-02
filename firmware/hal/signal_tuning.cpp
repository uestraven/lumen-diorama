// SPDX-License-Identifier: MIT
#include "firmware/hal/signal_tuning.h"

#include "hardware/gpio.h"
#include "hardware/structs/bus_ctrl.h"
#include "pico/time.h"

#include "firmware/hal/board_pins.h"

namespace lumen {
namespace hal {
namespace {

int g_drive_ma = 4;       // the RP2350 pad default
bool g_slew_fast = false;  // the RP2350 pad default
bool g_dma_high = false;
bool g_load = false;
std::uint32_t g_bursts = 0;
std::uint32_t g_checksum = 0;

// Scratch for the load generator's SRAM traffic. Deliberately small and
// deliberately NOT the framebuffer.
std::uint32_t g_load_scratch[256];

// Every display pin whose edges the panel samples or is clocked by.
void for_each_display_pin(void (*fn)(unsigned)) {
    fn(board::kLcdDe);
    fn(board::kLcdVsync);
    fn(board::kLcdHsync);
    fn(board::kLcdPclk);
    for (unsigned i = 0; i < board::kLcdDataBits; ++i) {
        fn(board::kLcdData0 + i);
    }
}

enum gpio_drive_strength g_pending_drive = GPIO_DRIVE_STRENGTH_4MA;
enum gpio_slew_rate g_pending_slew = GPIO_SLEW_RATE_SLOW;

void apply_drive(unsigned pin) { gpio_set_drive_strength(pin, g_pending_drive); }
void apply_slew(unsigned pin) { gpio_set_slew_rate(pin, g_pending_slew); }

}  // namespace

void signal_tuning_init() {
    // Record the hardware defaults rather than imposing values: the M0 evidence
    // was gathered with the defaults, and changing them silently would
    // invalidate the comparison this round depends on.
    g_drive_ma = 4;
    g_slew_fast = false;
    g_dma_high = false;
    g_load = false;
    g_bursts = 0;
    g_checksum = 0;
    g_pending_drive = GPIO_DRIVE_STRENGTH_4MA;
    g_pending_slew = GPIO_SLEW_RATE_SLOW;
    for_each_display_pin(apply_drive);
    for_each_display_pin(apply_slew);
}

bool signal_set_drive_ma(int ma) {
    switch (ma) {
        case 2: g_pending_drive = GPIO_DRIVE_STRENGTH_2MA; break;
        case 4: g_pending_drive = GPIO_DRIVE_STRENGTH_4MA; break;
        case 8: g_pending_drive = GPIO_DRIVE_STRENGTH_8MA; break;
        case 12: g_pending_drive = GPIO_DRIVE_STRENGTH_12MA; break;
        default: return false;
    }
    g_drive_ma = ma;
    for_each_display_pin(apply_drive);
    return true;
}

int signal_drive_ma() { return g_drive_ma; }

void signal_set_slew_fast(bool fast) {
    g_slew_fast = fast;
    g_pending_slew = fast ? GPIO_SLEW_RATE_FAST : GPIO_SLEW_RATE_SLOW;
    for_each_display_pin(apply_slew);
}

bool signal_slew_fast() { return g_slew_fast; }

void signal_set_dma_priority_high(bool high) {
    g_dma_high = high;
    // BUSCTRL PRIORITY: raising DMA_R and DMA_W puts the DMA's reads and writes
    // above the processors in bus arbitration. The scanout DMA reads SRAM once
    // per pixel and must never be late; the processor being made to wait a cycle
    // is not observable to anything.
    if (high) {
        bus_ctrl_hw->priority =
            BUSCTRL_BUS_PRIORITY_DMA_R_BITS | BUSCTRL_BUS_PRIORITY_DMA_W_BITS;
    } else {
        bus_ctrl_hw->priority = 0;
    }
}

bool signal_dma_priority_high() { return g_dma_high; }

void signal_set_load(bool on) { g_load = on; }
bool signal_load() { return g_load; }

void signal_load_tick() {
    if (!g_load) {
        return;
    }
    ++g_bursts;

    // About 200 microseconds of mixed traffic: SRAM read-modify-write plus a
    // strided walk over flash that defeats the XIP cache, which is the pattern
    // most likely to starve another master on the bus.
    const std::uint32_t started = time_us_32();
    std::uint32_t acc = g_checksum;
    const volatile std::uint8_t* flash = reinterpret_cast<const volatile std::uint8_t*>(
        static_cast<std::uintptr_t>(0x10000000u));
    std::uint32_t offset = 0;
    while (time_us_32() - started < 200u) {
        for (int i = 0; i < 64; ++i) {
            const std::size_t slot = static_cast<std::size_t>(i) & 0xFFu;
            g_load_scratch[slot] = g_load_scratch[slot] * 1664525u + 1013904223u;
            acc += g_load_scratch[slot];
            // Stride by more than a cache line so successive reads miss.
            acc += flash[offset];
            offset = (offset + 1024u) & 0x000FFFFFu;  // stay inside the 16 MB device
        }
    }
    g_checksum = acc;
}

std::uint32_t signal_load_bursts() { return g_bursts; }
std::uint32_t signal_load_checksum() { return g_checksum; }

}  // namespace hal
}  // namespace lumen
