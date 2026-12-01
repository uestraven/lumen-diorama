// SPDX-License-Identifier: MIT
#include "lumen/checksum.h"

namespace lumen {
namespace {

// Bitwise (table-free) inner loop. A 1 KiB lookup table would be roughly 8x
// faster, but the SD diagnostic checksums a few kilobytes once, and SRAM is the
// scarcer resource on this board.
inline std::uint32_t crc32_byte(std::uint32_t crc, std::uint8_t byte) {
    crc ^= byte;
    for (int i = 0; i < 8; ++i) {
        const std::uint32_t mask = static_cast<std::uint32_t>(-(static_cast<std::int32_t>(crc & 1u)));
        crc = (crc >> 1) ^ (0xEDB88320u & mask);
    }
    return crc;
}

}  // namespace

std::uint32_t crc32_update(std::uint32_t crc, const void* data, std::size_t len) {
    if (data == nullptr) {
        return crc;
    }
    const std::uint8_t* p = static_cast<const std::uint8_t*>(data);
    for (std::size_t i = 0; i < len; ++i) {
        crc = crc32_byte(crc, p[i]);
    }
    return crc;
}

std::uint32_t crc32(const void* data, std::size_t len) {
    return crc32_final(crc32_update(crc32_init(), data, len));
}

}  // namespace lumen
