// SPDX-License-Identifier: MIT
// Project LUMEN - the single native-resolution framebuffer.
//
// 480 x 480 RGB565 = 460 800 bytes = 450 KiB, STATICALLY allocated.
//
// Static rather than malloc'd, which is what Waveshare's driver does, for three
// reasons:
//
//   1. It cannot fail at run time. A 450 KiB malloc that returns null on a
//      520 KiB part is a plausible failure, and the vendor driver's response is
//      to printf and return - leaving the display driver half-initialised.
//   2. It appears in the linker map with its exact size, so the memory budget
//      in docs/architecture/MEMORY_BUDGET.md is derived from the build output
//      rather than asserted.
//   3. It makes the remaining SRAM a compile-time quantity, so the static
//      assertion below fails the build rather than the board if something grows
//      past the safety margin.
#ifndef LUMEN_FW_FRAMEBUFFER_H
#define LUMEN_FW_FRAMEBUFFER_H

#include <cstddef>
#include <cstdint>

#include "lumen/color.h"
#include "lumen/geometry.h"
#include "lumen/raster.h"

#include "firmware/hal/board_pins.h"

namespace lumen {
namespace fb {

constexpr std::size_t kPixelCount =
    static_cast<std::size_t>(kPhysicalWidth) * static_cast<std::size_t>(kPhysicalHeight);
constexpr std::size_t kByteCount = kPixelCount * sizeof(Rgb565);

static_assert(kByteCount == 460800u, "framebuffer must be 450 KiB");

// Provisional minimum uncommitted SRAM after all accounted static allocations,
// per the M0 brief. Enforced at link time by scripts/check_memory.py against
// the real map file; restated here so the intent is visible in the source.
constexpr std::size_t kSafetyMarginBytes = 16u * 1024;

// The framebuffer lives in the 512 KiB striped main SRAM region. The two 4 KiB
// non-striped banks (SRAM8/SRAM9) hold the core 1 and core 0 stacks and are not
// available for it.
static_assert(kByteCount + kSafetyMarginBytes < board::kMainSramBytes,
              "framebuffer plus the safety margin must fit in main SRAM");

// Accessors. Returning a Surface rather than a raw pointer means every drawing
// call goes through the clipped engine primitives.
Surface surface();
Rgb565* pixels();

// Fill the whole framebuffer. Used at boot so the panel never shows
// uninitialised SRAM, and between diagnostic phases.
void clear(Rgb565 colour);

// Address range, for the memory report.
std::uintptr_t base_address();

// CRC-32 of the entire framebuffer.
//
// Reads 460,800 bytes and writes nothing, so taking it does not disturb a mode
// that is holding a static image - which is the point. Two identical values
// taken a few seconds apart are empirical proof that the firmware is not
// touching the framebuffer, which is what turns "V01 does not write again"
// from a claim about the source into a measurement.
std::uint32_t checksum();

// Remember a checksum so the next one can be compared against it.
void remember_checksum(std::uint32_t crc);
std::uint32_t last_checksum();
bool checksum_taken();

}  // namespace fb
}  // namespace lumen

#endif  // LUMEN_FW_FRAMEBUFFER_H
