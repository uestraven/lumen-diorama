// SPDX-License-Identifier: MIT
// Project LUMEN - microSD card identification over SPI.
//
// SCOPE, AND WHY IT IS LIMITED
//
// This driver is READ-ONLY and block-level. It can detect a card, identify its
// type, read its capacity from the CSD register, and read individual 512-byte
// blocks. It deliberately does NOT implement a filesystem, and the firmware
// does NOT ship a filesystem write path in M0.
//
// That is a considered decision, not an omission:
//
//   * The M0 brief makes the microSD read/write test optional (P14) and
//     explicitly allows it to be deferred unless the chosen rendering
//     architecture needs a card. Architecture B keeps the framebuffer and all
//     assets in internal SRAM and flash, so it does not.
//   * The alternative was a from-scratch FAT32 writer - cluster allocation, FAT
//     chain updates, directory entry creation - shipped without ever having run
//     on hardware. A bug in that code does not produce a failed test; it
//     corrupts whatever else is on the owner's card. Risking the owner's data
//     to satisfy an optional diagnostic is the wrong trade.
//   * The non-destructive test POLICY (never format, never overwrite, remove
//     only our own file, verify by checksum) is fully implemented and
//     host-tested against mocks in engine/storage.cpp and tests/test_storage.cpp.
//     Only the backend is missing, so adding a filesystem later does not mean
//     rewriting the safety rules.
//
// docs/milestones/M0.md records this as sub-milestone M0-F.
//
// WIRING
//
// The board routes a 4-bit SDIO interface, but the schematic labels the same
// pins with their SPI-mode aliases, which is how dual-mode SD sockets are
// normally wired:
//
//   SDIO_SCK (GPIO10) = SPI SCK      SPI1 SCK function
//   SDIO_CMD (GPIO11) = SPI MOSI     SPI1 TX  function
//   SDIO_D0  (GPIO12) = SPI MISO     SPI1 RX  function
//   SDIO_D3  (GPIO15) = SPI CS       driven as a plain GPIO
//
// GPIO15 is not an SPI1 CSn pin on RP2350, so chip select is software-driven,
// which is normal for SD cards anyway (the protocol needs CS held across
// multi-byte command and response sequences).
//
// There is NO card-detect pin, so "is a card present" can only be answered by
// attempting initialisation.
#ifndef LUMEN_FW_SD_CARD_H
#define LUMEN_FW_SD_CARD_H

#include <cstddef>
#include <cstdint>

namespace lumen {
namespace sd {

enum class CardType {
    kNone,
    kSdV1,      // SDSC, byte addressing
    kSdV2Byte,  // SDSC v2, byte addressing
    kSdhc,      // SDHC/SDXC, block addressing
};

const char* card_type_name(CardType t);

enum class InitResult {
    kOk,
    kNoResponseToReset,      // CMD0 never produced an idle response
    kUnsupportedVoltage,     // CMD8 rejected our voltage window
    kInitTimeout,            // ACMD41 never left the busy state
    kOcrReadFailed,          // CMD58 failed
    kCsdReadFailed,          // CMD9 failed
    kBlockLenFailed,         // CMD16 failed on a byte-addressed card
};

const char* init_result_name(InitResult r);

struct CardInfo {
    CardType type = CardType::kNone;
    std::uint64_t capacity_bytes = 0;
    std::uint32_t block_count = 0;
    std::uint8_t csd[16] = {};
    std::uint8_t cid[16] = {};
    bool cid_valid = false;
};

constexpr std::size_t kBlockSize = 512;

// Bring up SPI1 and the chip-select pin. Safe to call when no card is fitted.
void init_bus();

// Attempt card initialisation. This is the presence test.
InitResult init_card(CardInfo* out);

// True if init_card() last returned kOk.
bool card_ready();
const CardInfo& card_info();

// Read one 512-byte block. Returns false on any protocol or CRC failure.
bool read_block(std::uint32_t block, std::uint8_t* out);

// Human-readable summary of the first partition, parsed read-only from the MBR
// and the FAT boot sector. Lets `sd status` tell the owner whether the card
// carries a filesystem LUMEN would later be able to use, without writing
// anything. `out` must hold at least 96 bytes.
bool describe_filesystem(char* out, std::size_t out_len);

}  // namespace sd
}  // namespace lumen

#endif  // LUMEN_FW_SD_CARD_H
