// SPDX-License-Identifier: MIT
// CRC-32 verification, checked against published reference values so the
// firmware's output can be reproduced with an independent tool on the host.
#include <cstring>
#include <vector>

#include "lumen/checksum.h"
#include "lumen_test.h"

using namespace lumen;

LUMEN_TEST(crc32, reference_vectors) {
    // Standard CRC-32/ISO-HDLC vectors.
    CHECK_EQ(crc32("", 0), 0x00000000u);
    CHECK_EQ(crc32("a", 1), 0xE8B7BE43u);
    CHECK_EQ(crc32("abc", 3), 0x352441C2u);
    CHECK_EQ(crc32("message digest", 14), 0x20159D7Fu);
    CHECK_EQ(crc32("123456789", 9), 0xCBF43926u);
    CHECK_EQ(crc32("abcdefghijklmnopqrstuvwxyz", 26), 0x4C2750BDu);
}

LUMEN_TEST(crc32, incremental_matches_one_shot) {
    const char* text = "The quick brown fox jumps over the lazy dog";
    const std::size_t n = std::strlen(text);
    const std::uint32_t once = crc32(text, n);

    // Split at every possible point; the incremental result must always agree.
    for (std::size_t split = 0; split <= n; ++split) {
        std::uint32_t c = crc32_init();
        c = crc32_update(c, text, split);
        c = crc32_update(c, text + split, n - split);
        CHECK_EQ(crc32_final(c), once);
    }
}

LUMEN_TEST(crc32, byte_at_a_time_matches) {
    std::vector<std::uint8_t> data(512);
    for (std::size_t i = 0; i < data.size(); ++i) {
        data[i] = static_cast<std::uint8_t>((i * 31 + 7) & 0xFF);
    }
    std::uint32_t c = crc32_init();
    for (std::uint8_t b : data) {
        c = crc32_update(c, &b, 1);
    }
    CHECK_EQ(crc32_final(c), crc32(data.data(), data.size()));
}

LUMEN_TEST(crc32, detects_single_bit_flips) {
    // This is the property the SD read/write test depends on: a corrupted
    // read-back must not produce a matching checksum.
    std::vector<std::uint8_t> data(256);
    for (std::size_t i = 0; i < data.size(); ++i) {
        data[i] = static_cast<std::uint8_t>(i);
    }
    const std::uint32_t ref = crc32(data.data(), data.size());
    int detected = 0;
    for (std::size_t i = 0; i < data.size(); ++i) {
        for (int bit = 0; bit < 8; ++bit) {
            data[i] = static_cast<std::uint8_t>(data[i] ^ (1u << bit));
            if (crc32(data.data(), data.size()) != ref) {
                ++detected;
            }
            data[i] = static_cast<std::uint8_t>(data[i] ^ (1u << bit));
        }
    }
    CHECK_EQ(detected, 256 * 8);
}

LUMEN_TEST(crc32, detects_truncation_and_reordering) {
    const char* a = "lumen-m0-diagnostic";
    CHECK_NE(crc32(a, 19), crc32(a, 18));
    const char* b = "lumen-m0-diagnsotic";  // two characters transposed
    CHECK_NE(crc32(a, 19), crc32(b, 19));
}

LUMEN_TEST(crc32, zero_length_and_null) {
    CHECK_EQ(crc32(nullptr, 0), 0x00000000u);
    // A null pointer with a non-zero length must not dereference it.
    CHECK_EQ(crc32(nullptr, 100), 0x00000000u);
    CHECK_EQ(crc32_update(crc32_init(), nullptr, 50), crc32_init());
}

LUMEN_TEST(crc32, leading_zeroes_are_significant) {
    const std::uint8_t a[2] = {0x00, 0x01};
    const std::uint8_t b[3] = {0x00, 0x00, 0x01};
    CHECK_NE(crc32(a, 2), crc32(b, 3));
}
