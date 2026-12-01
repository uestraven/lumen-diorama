// SPDX-License-Identifier: MIT
// Project LUMEN - CRC-32 used to verify the microSD read/write diagnostic.
//
// Standard CRC-32 (IEEE 802.3): reflected, polynomial 0xEDB88320, initial value
// 0xFFFFFFFF, final XOR 0xFFFFFFFF. That is the same variant as zlib's crc32
// and `cksum -a crc32b`, so the owner can independently verify a value printed
// by the firmware against a file on their computer.
#ifndef LUMEN_CHECKSUM_H
#define LUMEN_CHECKSUM_H

#include <cstddef>
#include <cstdint>

namespace lumen {

// Incremental CRC-32, so a large file can be checked without buffering it.
// Start with crc32_init(), feed chunks, then finalise.
constexpr std::uint32_t crc32_init() { return 0xFFFFFFFFu; }

std::uint32_t crc32_update(std::uint32_t crc, const void* data, std::size_t len);

constexpr std::uint32_t crc32_final(std::uint32_t crc) { return crc ^ 0xFFFFFFFFu; }

// One-shot convenience wrapper.
std::uint32_t crc32(const void* data, std::size_t len);

}  // namespace lumen

#endif  // LUMEN_CHECKSUM_H
