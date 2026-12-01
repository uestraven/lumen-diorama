// SPDX-License-Identifier: MIT
// Project LUMEN - runtime memory and system instrumentation.
//
// Every figure here is either measured or explicitly reported as unavailable.
// The M0 brief is specific that unmeasurable metrics must be labelled, not
// guessed, so each accessor below documents what it actually observes.
#ifndef LUMEN_FW_SYSINFO_H
#define LUMEN_FW_SYSINFO_H

#include <cstddef>
#include <cstdint>

namespace lumen {
namespace hal {

// --- Static layout, from linker symbols ---------------------------------
// These come from the symbols the SDK's linker script defines, so they are the
// real addresses in the image that is running, not constants we wrote down.
std::uintptr_t ram_start();
std::uintptr_t ram_end();
std::uintptr_t bss_end();      // end of static data; the heap starts here
std::uintptr_t heap_limit();

std::size_t static_used_bytes();   // .data + .bss, i.e. bss_end - ram_start
std::size_t heap_total_bytes();    // address space between bss_end and heap_limit

// --- Heap ---------------------------------------------------------------
// Current heap high-water mark, from sbrk's break pointer. LUMEN does not
// allocate dynamically after init, so this is expected to be dominated by
// whatever the C library and TinyUSB claim during start-up.
std::size_t heap_used_bytes();
std::size_t heap_free_bytes();

// Largest allocation that currently succeeds. Measured by trying and freeing,
// which is the only way to get a true figure from this allocator. Cheap enough
// to run on demand from the `memory` command but NOT during a benchmark.
std::size_t largest_free_block_bytes();

// --- Stacks -------------------------------------------------------------
// Core 0's stack lives in SCRATCH_Y and core 1's in SCRATCH_X, each a 4 KiB
// non-striped SRAM bank.
std::size_t core0_stack_total_bytes();
std::size_t core1_stack_total_bytes();

// Paint the unused part of the core 0 stack with a known pattern so that a
// high-water mark can be measured later. Must be called early in main(), while
// the stack is shallow; anything already written below the current stack
// pointer is left alone.
void stack_paint();

// High-water mark in bytes, found by scanning for the first word that no longer
// matches the paint pattern. Returns 0 if stack_paint() was never called.
//
// The measurement is a lower bound: a routine that wrote a word equal to the
// pattern would be invisible. The pattern is chosen to make that unlikely.
std::size_t core0_stack_used_bytes();
bool stack_painting_active();

// Core 1 is not started in M0, so its usage is genuinely unknown rather than
// zero. Reported as unavailable.
constexpr bool core1_stack_measurable() { return false; }

// --- Clocks -------------------------------------------------------------
std::uint32_t sys_clock_hz();
std::uint32_t peri_clock_hz();
std::uint32_t usb_clock_hz();

// --- Chip identity ------------------------------------------------------
// 64-bit board identifier, read from flash. Lets a diagnostic log be tied to a
// specific physical board.
void board_id_hex(char* out, std::size_t out_len);

// RP2350 silicon revision from the chip-ID register.
std::uint8_t chip_revision();

// --- Uptime -------------------------------------------------------------
// 64-bit microseconds since boot, so a 30-minute soak - or a 70-minute one -
// cannot wrap. time_us_32() wraps every ~71.6 minutes, which is uncomfortably
// close to the soak duration, so the 64-bit source is used throughout.
std::uint64_t uptime_us();

// Format as "DDd HH:MM:SS" into `out`.
void format_uptime(std::uint64_t micros, char* out, std::size_t out_len);

}  // namespace hal
}  // namespace lumen

#endif  // LUMEN_FW_SYSINFO_H
