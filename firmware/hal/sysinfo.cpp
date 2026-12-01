// SPDX-License-Identifier: MIT
#include "firmware/hal/sysinfo.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "hardware/clocks.h"
#include "hardware/structs/sysinfo.h"
#include "pico/stdlib.h"
#include "pico/unique_id.h"

namespace lumen {
namespace hal {
namespace {

// newlib declares sbrk in <unistd.h>, but only when __STRICT_ANSI__ is not
// defined. This project compiles with -std=c++17 rather than -std=gnu++17, so
// the declaration is hidden and is provided here instead. sbrk(0) is the only
// portable way to read the current heap break with newlib's allocator.
extern "C" void* sbrk(int increment);

// Linker-defined symbols from the SDK's memmap. Declared as arrays so that
// taking their address gives the symbol value without a load.
extern "C" {
extern char __StackLimit;   // bottom of the core 0 stack region (SCRATCH_Y)
extern char __StackTop;     // top of the core 0 stack
extern char __StackOneTop;  // top of the core 1 stack (SCRATCH_X)
extern char __StackOneBottom;
extern char __bss_end__;
extern char __HeapLimit;
extern char __end__;
}

constexpr std::uintptr_t kRamBase = SRAM_BASE;           // 0x20000000
constexpr std::size_t kRamLength = 512u * 1024;          // striped main SRAM

// Paint pattern for the stack high-water measurement. Chosen so it is not a
// plausible pointer, not a plausible small integer, and not a repeated byte.
constexpr std::uint32_t kStackPaint = 0xC0FFEE5Au;

bool g_painted = false;
std::uintptr_t g_paint_low = 0;
std::uintptr_t g_paint_high = 0;

}  // namespace

std::uintptr_t ram_start() { return kRamBase; }
std::uintptr_t ram_end() { return kRamBase + kRamLength; }
std::uintptr_t bss_end() { return reinterpret_cast<std::uintptr_t>(&__end__); }
std::uintptr_t heap_limit() { return reinterpret_cast<std::uintptr_t>(&__HeapLimit); }

std::size_t static_used_bytes() { return bss_end() - ram_start(); }

std::size_t heap_total_bytes() {
    const std::uintptr_t lo = bss_end();
    const std::uintptr_t hi = heap_limit();
    return hi > lo ? static_cast<std::size_t>(hi - lo) : 0u;
}

std::size_t heap_used_bytes() {
    // sbrk(0) returns the current break, i.e. the top of the allocated heap.
    char* brk = static_cast<char*>(sbrk(0));
    const std::uintptr_t cur = reinterpret_cast<std::uintptr_t>(brk);
    const std::uintptr_t lo = bss_end();
    return cur > lo ? static_cast<std::size_t>(cur - lo) : 0u;
}

std::size_t heap_free_bytes() {
    const std::size_t total = heap_total_bytes();
    const std::size_t used = heap_used_bytes();
    return total > used ? total - used : 0u;
}

std::uintptr_t heap_break() {
    return reinterpret_cast<std::uintptr_t>(sbrk(0));
}

std::size_t probe_largest_free_block_bytes() {
    // Binary search on malloc size. See the warning in the header: this
    // permanently advances the heap break, because newlib's free() never
    // returns address space to the system.
    std::size_t lo = 0;
    std::size_t hi = heap_total_bytes() + 1;
    while (lo + 1 < hi) {
        const std::size_t mid = lo + (hi - lo) / 2;
        void* p = malloc(mid);
        if (p != nullptr) {
            free(p);
            lo = mid;
        } else {
            hi = mid;
        }
    }
    return lo;
}

std::size_t core0_stack_total_bytes() {
    return static_cast<std::size_t>(reinterpret_cast<std::uintptr_t>(&__StackTop) -
                                    reinterpret_cast<std::uintptr_t>(&__StackLimit));
}

std::size_t core1_stack_total_bytes() {
    return static_cast<std::size_t>(reinterpret_cast<std::uintptr_t>(&__StackOneTop) -
                                    reinterpret_cast<std::uintptr_t>(&__StackOneBottom));
}

void stack_paint() {
    const std::uintptr_t limit = reinterpret_cast<std::uintptr_t>(&__StackLimit);
    // Find our own frame's rough position, and stop a safe distance below it so
    // this function's own locals and return address are never overwritten.
    std::uint32_t marker = 0;
    const std::uintptr_t here = reinterpret_cast<std::uintptr_t>(&marker);
    constexpr std::uintptr_t kClearance = 256;
    if (here <= limit + kClearance) {
        return;
    }
    const std::uintptr_t top = (here - kClearance) & ~std::uintptr_t{3};

    std::uint32_t* p = reinterpret_cast<std::uint32_t*>(limit);
    std::uint32_t* const end = reinterpret_cast<std::uint32_t*>(top);
    while (p < end) {
        *p++ = kStackPaint;
    }
    g_paint_low = limit;
    g_paint_high = top;
    g_painted = true;
    // Touch `marker` so it is not optimised away before `here` is taken.
    marker = 1;
    (void)marker;
}

bool stack_painting_active() { return g_painted; }

std::size_t core0_stack_used_bytes() {
    if (!g_painted) {
        return 0;
    }
    // Scan upwards from the painted low address for the first word that has
    // been overwritten. Everything above it has been used at some point.
    const std::uint32_t* p = reinterpret_cast<const std::uint32_t*>(g_paint_low);
    const std::uint32_t* const end = reinterpret_cast<const std::uint32_t*>(g_paint_high);
    while (p < end && *p == kStackPaint) {
        ++p;
    }
    const std::uintptr_t deepest = reinterpret_cast<std::uintptr_t>(p);
    const std::uintptr_t top = reinterpret_cast<std::uintptr_t>(&__StackTop);
    return static_cast<std::size_t>(top - deepest);
}

std::uint32_t sys_clock_hz() { return clock_get_hz(clk_sys); }
std::uint32_t peri_clock_hz() { return clock_get_hz(clk_peri); }
std::uint32_t usb_clock_hz() { return clock_get_hz(clk_usb); }

void board_id_hex(char* out, std::size_t out_len) {
    if (out == nullptr || out_len == 0) {
        return;
    }
    pico_unique_board_id_t id;
    pico_get_unique_board_id(&id);
    static const char kHex[] = "0123456789ABCDEF";
    std::size_t n = 0;
    for (std::size_t i = 0; i < PICO_UNIQUE_BOARD_ID_SIZE_BYTES && n + 2 < out_len; ++i) {
        out[n++] = kHex[(id.id[i] >> 4) & 0xF];
        out[n++] = kHex[id.id[i] & 0xF];
    }
    out[n] = '\0';
}

std::uint8_t chip_revision() {
    const std::uint32_t chip_id = sysinfo_hw->chip_id;
    return static_cast<std::uint8_t>((chip_id & SYSINFO_CHIP_ID_REVISION_BITS) >>
                                     SYSINFO_CHIP_ID_REVISION_LSB);
}

std::uint64_t uptime_us() { return time_us_64(); }

void format_uptime(std::uint64_t micros, char* out, std::size_t out_len) {
    if (out == nullptr || out_len == 0) {
        return;
    }
    const std::uint64_t total_s = micros / 1000000ull;
    const unsigned days = static_cast<unsigned>(total_s / 86400ull);
    const unsigned hours = static_cast<unsigned>((total_s % 86400ull) / 3600ull);
    const unsigned mins = static_cast<unsigned>((total_s % 3600ull) / 60ull);
    const unsigned secs = static_cast<unsigned>(total_s % 60ull);
    std::snprintf(out, out_len, "%ud %02u:%02u:%02u", days, hours, mins, secs);
}

}  // namespace hal
}  // namespace lumen
