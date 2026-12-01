// SPDX-License-Identifier: MIT
#include "firmware/renderer/framebuffer.h"

namespace lumen {
namespace fb {
namespace {

// 32-byte aligned. Only 2-byte alignment is strictly required for the 16-bit
// scanout DMA, but aligning generously lets the renderer write pixel pairs as
// 32-bit stores and keeps the start of the buffer off a bank boundary
// mid-word. The symbol name is deliberately searchable in the linker map.
alignas(32) Rgb565 g_lumen_framebuffer[kPixelCount];

static_assert(sizeof(g_lumen_framebuffer) == kByteCount, "framebuffer size changed");

}  // namespace

Surface surface() {
    Surface s;
    s.pixels = g_lumen_framebuffer;
    s.w = kPhysicalWidth;
    s.h = kPhysicalHeight;
    s.stride = kPhysicalWidth;
    return s;
}

Rgb565* pixels() { return g_lumen_framebuffer; }

void clear(Rgb565 colour) {
    // A plain loop; the compiler vectorises this into word stores at -O2 and
    // there is no DMA-to-SRAM memset worth the channel on this part.
    for (std::size_t i = 0; i < kPixelCount; ++i) {
        g_lumen_framebuffer[i] = colour;
    }
}

std::uintptr_t base_address() {
    return reinterpret_cast<std::uintptr_t>(g_lumen_framebuffer);
}

}  // namespace fb
}  // namespace lumen
