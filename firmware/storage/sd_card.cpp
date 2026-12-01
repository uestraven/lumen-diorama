// SPDX-License-Identifier: MIT
#include "firmware/storage/sd_card.h"

#include <cstdio>

#include "hardware/gpio.h"
#include "hardware/spi.h"
#include "pico/stdlib.h"

#include "firmware/hal/board_pins.h"

namespace lumen {
namespace sd {
namespace {

spi_inst_t* const kSpi = spi1;

// SPI-mode pin aliases; see the header for the mapping from the SDIO labels.
constexpr unsigned kPinSck = board::kSdClk;   // GPIO10
constexpr unsigned kPinMosi = board::kSdCmd;  // GPIO11
constexpr unsigned kPinMiso = board::kSdD0;   // GPIO12
constexpr unsigned kPinCs = board::kSdD3;     // GPIO15

// SD cards must be clocked between 100 and 400 kHz during initialisation.
constexpr std::uint32_t kInitClockHz = 400000;
// 12.5 MHz is comfortably inside the 25 MHz SPI-mode limit of every SD card and
// leaves margin for the series resistors on the board's data lines.
constexpr std::uint32_t kRunClockHz = 12500000;

bool g_bus_ready = false;
bool g_card_ready = false;
CardInfo g_info;

void cs_low() {
    gpio_put(kPinCs, 0);
}
void cs_high() {
    gpio_put(kPinCs, 1);
    // One idle byte after deselect, which the SD specification requires so the
    // card can release the bus.
    std::uint8_t ff = 0xFF;
    spi_write_blocking(kSpi, &ff, 1);
}

std::uint8_t xchg(std::uint8_t tx) {
    std::uint8_t rx = 0xFF;
    spi_write_read_blocking(kSpi, &tx, &rx, 1);
    return rx;
}

void skip_bytes(int n) {
    for (int i = 0; i < n; ++i) {
        xchg(0xFF);
    }
}

// CRC7 over the five command bytes. Required for CMD0 and CMD8 even in SPI
// mode, where CRC checking is otherwise off by default.
std::uint8_t crc7(const std::uint8_t* data, int len) {
    std::uint8_t crc = 0;
    for (int i = 0; i < len; ++i) {
        std::uint8_t byte = data[i];
        for (int bit = 0; bit < 8; ++bit) {
            const bool high = ((crc ^ byte) & 0x80u) != 0;
            crc = static_cast<std::uint8_t>(crc << 1);
            if (high) {
                crc ^= 0x09u;
            }
            byte = static_cast<std::uint8_t>(byte << 1);
        }
    }
    return static_cast<std::uint8_t>((crc << 1) | 1u);
}

// Send a command and return R1. 0xFF means no response within the window.
std::uint8_t send_command(std::uint8_t cmd, std::uint32_t arg) {
    std::uint8_t frame[6];
    frame[0] = static_cast<std::uint8_t>(0x40u | cmd);
    frame[1] = static_cast<std::uint8_t>(arg >> 24);
    frame[2] = static_cast<std::uint8_t>(arg >> 16);
    frame[3] = static_cast<std::uint8_t>(arg >> 8);
    frame[4] = static_cast<std::uint8_t>(arg);
    frame[5] = crc7(frame, 5);

    // A card may still be busy from the previous command; one idle byte gives
    // it a clock edge to finish on.
    xchg(0xFF);
    spi_write_blocking(kSpi, frame, 6);

    // R1 arrives within 8 bytes; allow 16 for slow cards.
    for (int i = 0; i < 16; ++i) {
        const std::uint8_t r = xchg(0xFF);
        if ((r & 0x80u) == 0) {
            return r;
        }
    }
    return 0xFF;
}

std::uint8_t send_app_command(std::uint8_t cmd, std::uint32_t arg) {
    // CMD55 marks the next command as application-specific.
    send_command(55, 0);
    return send_command(cmd, arg);
}

// Wait for the 0xFE data token that precedes a data block.
bool wait_data_token(std::uint32_t timeout_ms) {
    const absolute_time_t deadline = make_timeout_time_ms(timeout_ms);
    while (!time_reached(deadline)) {
        const std::uint8_t r = xchg(0xFF);
        if (r == 0xFEu) {
            return true;
        }
        // 0x0X is an error token; anything else is the card still idling.
        if (r != 0xFFu && (r & 0xF0u) == 0x00u) {
            return false;
        }
    }
    return false;
}

bool read_register16(std::uint8_t cmd, std::uint8_t* out) {
    cs_low();
    if (send_command(cmd, 0) != 0x00u) {
        cs_high();
        return false;
    }
    if (!wait_data_token(200)) {
        cs_high();
        return false;
    }
    for (int i = 0; i < 16; ++i) {
        out[i] = xchg(0xFF);
    }
    skip_bytes(2);  // 16-bit CRC, unchecked: CRC is disabled in SPI mode
    cs_high();
    return true;
}

// Decode capacity from the CSD. CSD v2 (SDHC/SDXC) and v1 (SDSC) use entirely
// different fields, which is a classic source of wrong capacities.
void decode_csd(CardInfo* info) {
    const std::uint8_t* c = info->csd;
    const std::uint8_t version = static_cast<std::uint8_t>(c[0] >> 6);
    if (version == 1) {
        // CSD v2: C_SIZE is 22 bits across bytes 7..9.
        const std::uint32_t c_size = (static_cast<std::uint32_t>(c[7] & 0x3Fu) << 16) |
                                     (static_cast<std::uint32_t>(c[8]) << 8) |
                                     static_cast<std::uint32_t>(c[9]);
        info->block_count = (c_size + 1u) * 1024u;
        info->capacity_bytes = static_cast<std::uint64_t>(info->block_count) * kBlockSize;
    } else {
        // CSD v1: capacity = (C_SIZE + 1) * 2^(C_SIZE_MULT + 2) * 2^READ_BL_LEN.
        const std::uint32_t c_size = (static_cast<std::uint32_t>(c[6] & 0x03u) << 10) |
                                     (static_cast<std::uint32_t>(c[7]) << 2) |
                                     (static_cast<std::uint32_t>(c[8]) >> 6);
        const std::uint32_t c_size_mult = static_cast<std::uint32_t>(
            ((c[9] & 0x03u) << 1) | ((c[10] & 0x80u) >> 7));
        const std::uint32_t read_bl_len = static_cast<std::uint32_t>(c[5] & 0x0Fu);
        const std::uint64_t bytes = static_cast<std::uint64_t>(c_size + 1u) *
                                    (1ull << (c_size_mult + 2u)) * (1ull << read_bl_len);
        info->capacity_bytes = bytes;
        info->block_count = static_cast<std::uint32_t>(bytes / kBlockSize);
    }
}

std::uint16_t le16(const std::uint8_t* p) {
    return static_cast<std::uint16_t>(p[0] | (static_cast<std::uint16_t>(p[1]) << 8));
}

std::uint32_t le32(const std::uint8_t* p) {
    return static_cast<std::uint32_t>(p[0]) | (static_cast<std::uint32_t>(p[1]) << 8) |
           (static_cast<std::uint32_t>(p[2]) << 16) | (static_cast<std::uint32_t>(p[3]) << 24);
}

}  // namespace

const char* card_type_name(CardType t) {
    switch (t) {
        case CardType::kNone: return "NONE";
        case CardType::kSdV1: return "SDSC_V1";
        case CardType::kSdV2Byte: return "SDSC_V2";
        case CardType::kSdhc: return "SDHC_SDXC";
    }
    return "UNKNOWN";
}

const char* init_result_name(InitResult r) {
    switch (r) {
        case InitResult::kOk: return "OK";
        case InitResult::kNoResponseToReset: return "NO_RESPONSE_TO_CMD0";
        case InitResult::kUnsupportedVoltage: return "UNSUPPORTED_VOLTAGE";
        case InitResult::kInitTimeout: return "INIT_TIMEOUT";
        case InitResult::kOcrReadFailed: return "OCR_READ_FAILED";
        case InitResult::kCsdReadFailed: return "CSD_READ_FAILED";
        case InitResult::kBlockLenFailed: return "SET_BLOCKLEN_FAILED";
    }
    return "UNKNOWN";
}

void init_bus() {
    if (g_bus_ready) {
        return;
    }
    spi_init(kSpi, kInitClockHz);
    spi_set_format(kSpi, 8, SPI_CPOL_0, SPI_CPHA_0, SPI_MSB_FIRST);
    gpio_set_function(kPinSck, GPIO_FUNC_SPI);
    gpio_set_function(kPinMosi, GPIO_FUNC_SPI);
    gpio_set_function(kPinMiso, GPIO_FUNC_SPI);
    // MISO needs a pull-up so that an empty socket reads as 0xFF rather than
    // floating; without it, "no card" can look like a card returning zeroes.
    gpio_pull_up(kPinMiso);

    gpio_init(kPinCs);
    gpio_set_dir(kPinCs, GPIO_OUT);
    gpio_put(kPinCs, 1);
    g_bus_ready = true;
}

InitResult init_card(CardInfo* out) {
    init_bus();
    g_card_ready = false;
    g_info = CardInfo{};

    spi_set_baudrate(kSpi, kInitClockHz);

    // At least 74 clocks with CS high to let the card's internal controller
    // start, per the SD physical layer specification.
    gpio_put(kPinCs, 1);
    skip_bytes(16);

    // CMD0: GO_IDLE_STATE. Expect R1 == 0x01 (idle).
    bool idle = false;
    for (int attempt = 0; attempt < 16 && !idle; ++attempt) {
        cs_low();
        const std::uint8_t r = send_command(0, 0);
        cs_high();
        if (r == 0x01u) {
            idle = true;
        } else {
            sleep_ms(10);
        }
    }
    if (!idle) {
        // The overwhelmingly common cause is simply that no card is fitted.
        if (out != nullptr) {
            *out = g_info;
        }
        return InitResult::kNoResponseToReset;
    }

    // CMD8: SEND_IF_COND with the 2.7-3.6 V window and a 0xAA check pattern.
    // An illegal-command response means a v1 card.
    bool v2 = false;
    cs_low();
    const std::uint8_t r8 = send_command(8, 0x000001AAu);
    if (r8 == 0x01u) {
        std::uint8_t r7[4];
        for (int i = 0; i < 4; ++i) {
            r7[i] = xchg(0xFF);
        }
        cs_high();
        if ((r7[2] & 0x0Fu) != 0x01u || r7[3] != 0xAAu) {
            return InitResult::kUnsupportedVoltage;
        }
        v2 = true;
    } else {
        cs_high();
        // 0x05 == illegal command: a version 1 card.
        if ((r8 & 0x04u) == 0 && r8 != 0x01u) {
            return InitResult::kNoResponseToReset;
        }
    }

    // ACMD41: SD_SEND_OP_COND, with HCS set for v2 cards. Poll until the card
    // leaves the idle state. The specification allows up to one second.
    const std::uint32_t hcs = v2 ? 0x40000000u : 0u;
    bool ready = false;
    const absolute_time_t deadline = make_timeout_time_ms(1500);
    while (!time_reached(deadline)) {
        cs_low();
        const std::uint8_t r = send_app_command(41, hcs);
        cs_high();
        if (r == 0x00u) {
            ready = true;
            break;
        }
        sleep_ms(10);
    }
    if (!ready) {
        return InitResult::kInitTimeout;
    }

    CardType type = v2 ? CardType::kSdV2Byte : CardType::kSdV1;

    if (v2) {
        // CMD58: READ_OCR. Bit 30 (CCS) distinguishes SDHC/SDXC block
        // addressing from byte addressing.
        cs_low();
        const std::uint8_t r58 = send_command(58, 0);
        if (r58 != 0x00u) {
            cs_high();
            return InitResult::kOcrReadFailed;
        }
        std::uint8_t ocr[4];
        for (int i = 0; i < 4; ++i) {
            ocr[i] = xchg(0xFF);
        }
        cs_high();
        if ((ocr[0] & 0x40u) != 0) {
            type = CardType::kSdhc;
        }
    }

    if (type != CardType::kSdhc) {
        // CMD16: SET_BLOCKLEN. Byte-addressed cards default to 512 but may
        // have been left otherwise; block-addressed cards reject this.
        cs_low();
        const std::uint8_t r16 = send_command(16, kBlockSize);
        cs_high();
        if (r16 != 0x00u) {
            return InitResult::kBlockLenFailed;
        }
    }

    g_info.type = type;

    if (!read_register16(9, g_info.csd)) {
        return InitResult::kCsdReadFailed;
    }
    decode_csd(&g_info);
    g_info.cid_valid = read_register16(10, g_info.cid);

    // Initialisation done: raise the clock for data transfers.
    spi_set_baudrate(kSpi, kRunClockHz);

    g_card_ready = true;
    if (out != nullptr) {
        *out = g_info;
    }
    return InitResult::kOk;
}

bool card_ready() { return g_card_ready; }

const CardInfo& card_info() { return g_info; }

bool read_block(std::uint32_t block, std::uint8_t* out) {
    if (!g_card_ready || out == nullptr) {
        return false;
    }
    // Byte-addressed cards take a byte offset; block-addressed cards take a
    // block index. Getting this wrong reads the wrong sector rather than
    // failing, so it is worth stating explicitly.
    const std::uint32_t arg =
        (g_info.type == CardType::kSdhc) ? block : (block * kBlockSize);

    cs_low();
    if (send_command(17, arg) != 0x00u) {  // CMD17 READ_SINGLE_BLOCK
        cs_high();
        return false;
    }
    if (!wait_data_token(300)) {
        cs_high();
        return false;
    }
    spi_read_blocking(kSpi, 0xFF, out, kBlockSize);
    skip_bytes(2);  // CRC16, unchecked in SPI mode
    cs_high();
    return true;
}

bool describe_filesystem(char* out, std::size_t out_len) {
    if (out == nullptr || out_len < 32) {
        return false;
    }
    out[0] = '\0';
    if (!g_card_ready) {
        std::snprintf(out, out_len, "no card");
        return false;
    }

    std::uint8_t sector[kBlockSize];
    if (!read_block(0, sector)) {
        std::snprintf(out, out_len, "block 0 unreadable");
        return false;
    }

    // Boot signature. Absent on some superfloppy-formatted cards, so its
    // absence is reported rather than treated as an error.
    if (sector[510] != 0x55u || sector[511] != 0xAAu) {
        std::snprintf(out, out_len, "no MBR signature");
        return false;
    }

    // First partition entry starts at offset 0x1BE.
    const std::uint8_t* part = sector + 0x1BE;
    const std::uint8_t ptype = part[4];
    const std::uint32_t lba = le32(part + 8);
    const std::uint32_t sectors = le32(part + 12);

    if (ptype == 0 || sectors == 0) {
        std::snprintf(out, out_len, "MBR present, partition 1 empty");
        return false;
    }

    if (!read_block(lba, sector)) {
        std::snprintf(out, out_len, "type 0x%02X at LBA %lu, BPB unreadable",
                      static_cast<unsigned>(ptype), static_cast<unsigned long>(lba));
        return false;
    }

    // FAT32 boot sectors carry "FAT32" at offset 82; FAT12/16 carry their label
    // at offset 54.
    char label[9] = {};
    const std::uint8_t* src = (sector[82] == 'F') ? (sector + 82) : (sector + 54);
    for (int i = 0; i < 8; ++i) {
        const char ch = static_cast<char>(src[i]);
        label[i] = (ch >= 0x20 && ch < 0x7F) ? ch : ' ';
    }
    const std::uint16_t bytes_per_sector = le16(sector + 11);

    std::snprintf(out, out_len, "part1 type 0x%02X lba %lu sectors %lu fs '%s' bps %u",
                  static_cast<unsigned>(ptype), static_cast<unsigned long>(lba),
                  static_cast<unsigned long>(sectors), label,
                  static_cast<unsigned>(bytes_per_sector));
    return true;
}

}  // namespace sd
}  // namespace lumen
