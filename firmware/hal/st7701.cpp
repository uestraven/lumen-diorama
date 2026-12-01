// SPDX-License-Identifier: MIT
//
// The register sequence below is reproduced from Waveshare's bsp_st7701.c
// (BSD-3-Clause), shipped in the RP2350-Touch-LCD-4 demo package. See
// docs/hardware/SOURCES.md.
//
// It is copied verbatim and deliberately so. The gamma tables, charge-pump
// levels and panel-specific "extended command" blocks (0xE0..0xED) are tuned
// for this exact panel module by its manufacturer; they are not derivable from
// the ST7701S data sheet, and getting them wrong produces anything from a
// colour cast to no image at all. There is no way to retune them without the
// hardware in front of us, so M0 does not try.
#include "firmware/hal/st7701.h"

#include "hardware/gpio.h"
#include "pico/stdlib.h"

#include "firmware/hal/board_pins.h"

namespace lumen {
namespace hal {
namespace {

struct Command {
    std::uint8_t reg;
    const std::uint8_t* data;
    std::uint8_t data_bytes;
    std::uint16_t delay_ms;
};

// Command payloads, kept as separate const arrays so the whole table lives in
// flash.
const std::uint8_t kCmdFF_page10[] = {0x77, 0x01, 0x00, 0x00, 0x10};
const std::uint8_t kCmdC0[] = {0x3B, 0x00};
const std::uint8_t kCmdC1[] = {0x0D, 0x02};
const std::uint8_t kCmdC2[] = {0x31, 0x05};
const std::uint8_t kCmdCD[] = {0x08};
const std::uint8_t kCmdB0_gamma_pos[] = {0x00, 0x11, 0x18, 0x0E, 0x11, 0x06, 0x07, 0x08,
                                         0x07, 0x22, 0x04, 0x12, 0x0F, 0xAA, 0x31, 0x18};
const std::uint8_t kCmdB1_gamma_neg[] = {0x00, 0x11, 0x19, 0x0E, 0x12, 0x07, 0x08, 0x08,
                                         0x08, 0x22, 0x04, 0x11, 0x11, 0xA9, 0x32, 0x18};
const std::uint8_t kCmdFF_page11[] = {0x77, 0x01, 0x00, 0x00, 0x11};
const std::uint8_t kCmdB0_vop[] = {0x60};     // Vop = 4.7375 V
const std::uint8_t kCmdB1_vcom[] = {0x32};    // VCOM
const std::uint8_t kCmdB2_vgh[] = {0x07};     // VGH = 15 V
const std::uint8_t kCmdB3[] = {0x80};
const std::uint8_t kCmdB5_vgl[] = {0x49};     // VGL = -10.17 V
const std::uint8_t kCmdB7[] = {0x85};
const std::uint8_t kCmdB8_avdd[] = {0x21};    // AVDD = 6.6 V, AVCL = -4.6 V
const std::uint8_t kCmdC1_page11[] = {0x78};
const std::uint8_t kCmdC2_page11[] = {0x78};
const std::uint8_t kCmdE0[] = {0x00, 0x1B, 0x02};
const std::uint8_t kCmdE1[] = {0x08, 0xA0, 0x00, 0x00, 0x07, 0xA0,
                               0x00, 0x00, 0x00, 0x44, 0x44};
const std::uint8_t kCmdE2[] = {0x11, 0x11, 0x44, 0x44, 0xED, 0xA0,
                               0x00, 0x00, 0xEC, 0xA0, 0x00, 0x00};
const std::uint8_t kCmdE3[] = {0x00, 0x00, 0x11, 0x11};
const std::uint8_t kCmdE4[] = {0x44, 0x44};
const std::uint8_t kCmdE5[] = {0x0A, 0xE9, 0xD8, 0xA0, 0x0C, 0xEB, 0xD8, 0xA0,
                               0x0E, 0xED, 0xD8, 0xA0, 0x10, 0xEF, 0xD8, 0xA0};
const std::uint8_t kCmdE6[] = {0x00, 0x00, 0x11, 0x11};
const std::uint8_t kCmdE7[] = {0x44, 0x44};
const std::uint8_t kCmdE8[] = {0x09, 0xE8, 0xD8, 0xA0, 0x0B, 0xEA, 0xD8, 0xA0,
                               0x0D, 0xEC, 0xD8, 0xA0, 0x0F, 0xEE, 0xD8, 0xA0};
const std::uint8_t kCmdEB[] = {0x02, 0x00, 0xE4, 0xE4, 0x88, 0x00, 0x40};
const std::uint8_t kCmdEC[] = {0x3C, 0x00};
const std::uint8_t kCmdED[] = {0xAB, 0x89, 0x76, 0x54, 0x02, 0xFF, 0xFF, 0xFF,
                               0xFF, 0xFF, 0xFF, 0x20, 0x45, 0x67, 0x98, 0xBA};
const std::uint8_t kCmdFF_page13[] = {0x77, 0x01, 0x00, 0x00, 0x13};
const std::uint8_t kCmdE5_page13[] = {0xE4};
const std::uint8_t kCmdFF_page00[] = {0x77, 0x01, 0x00, 0x00, 0x00};
const std::uint8_t kCmdColmod[] = {kColmod};

const Command kInitSequence[] = {
    // Enter the vendor command set, page 0x10.
    {0xFF, kCmdFF_page10, 5, 0},
    // 0xC0 LNESET: (0x3B + 1) * 8 == 480 display lines. This is where the
    // panel's 480-line height is actually configured.
    {0xC0, kCmdC0, 2, 0},
    // 0xC1 PORCTRL: the panel's own VBP (0x0D == 13) and VFP (0x02 == 2).
    // These do NOT match the porches our PIO generates (18 and 8). That is
    // expected: the interface is driven in DE mode, where the controller takes
    // the active window from the DE signal and its internal porch registers
    // only matter in HV sync mode. Recorded as a documented discrepancy in
    // docs/hardware/HARDWARE_REFERENCE.md rather than "corrected" blind.
    {0xC1, kCmdC1, 2, 0},
    {0xC2, kCmdC2, 2, 0},
    {0xCD, kCmdCD, 1, 0},
    {0xB0, kCmdB0_gamma_pos, 16, 0},
    {0xB1, kCmdB1_gamma_neg, 16, 0},

    // Page 0x11: power and voltage levels.
    {0xFF, kCmdFF_page11, 5, 0},
    {0xB0, kCmdB0_vop, 1, 0},
    {0xB1, kCmdB1_vcom, 1, 0},
    {0xB2, kCmdB2_vgh, 1, 0},
    {0xB3, kCmdB3, 1, 0},
    {0xB5, kCmdB5_vgl, 1, 0},
    {0xB7, kCmdB7, 1, 0},
    {0xB8, kCmdB8_avdd, 1, 0},
    {0xC1, kCmdC1_page11, 1, 0},
    {0xC2, kCmdC2_page11, 1, 0},

    // Panel-specific gate and source timing.
    {0xE0, kCmdE0, 3, 0},
    {0xE1, kCmdE1, 11, 0},
    {0xE2, kCmdE2, 12, 0},
    {0xE3, kCmdE3, 4, 0},
    {0xE4, kCmdE4, 2, 0},
    {0xE5, kCmdE5, 16, 0},
    {0xE6, kCmdE6, 4, 0},
    {0xE7, kCmdE7, 2, 0},
    {0xE8, kCmdE8, 16, 0},
    {0xEB, kCmdEB, 7, 0},
    {0xEC, kCmdEC, 2, 0},
    {0xED, kCmdED, 16, 0},

    // Page 0x13: VAP/VAN.
    {0xFF, kCmdFF_page13, 5, 0},
    {0xE5, kCmdE5_page13, 1, 0},

    // Back to the standard command set.
    {0xFF, kCmdFF_page00, 5, 0},

    // 0x21 Display Inversion On, required for this IPS module.
    {0x21, nullptr, 0, 0},
    // 0x3A COLMOD: 18-bit RGB666 input; see kColmod in the header.
    {0x3A, kCmdColmod, 1, 0},
    // 0x11 Sleep Out. The data sheet requires 120 ms before further commands.
    {0x11, nullptr, 0, 120},
    // 0x29 Display On.
    {0x29, nullptr, 0, 120},
};

constexpr int kInitSequenceLength = static_cast<int>(sizeof(kInitSequence) / sizeof(Command));

// Half-period of the bit-banged configuration clock. Waveshare uses 100 us,
// giving a 5 kHz clock and making the whole sequence take roughly 0.3 s. That
// is wasteful but harmless, and the ST7701S has no documented minimum clock
// rate, so slowing down is the safe direction. Kept at 100 us: the one thing
// worse than a slow boot is a panel that intermittently fails to initialise
// because we shaved setup time we cannot measure.
constexpr unsigned kSpiHalfPeriodUs = 100;

// Write one 9-bit word: bit 8 is the data/command flag, bits 7..0 the payload.
void spi_write9(std::uint16_t word) {
    for (int bit = 8; bit >= 0; --bit) {
        gpio_put(board::kLcdSda, ((word >> bit) & 1u) != 0u);
        gpio_put(board::kLcdSck, 1);
        sleep_us(kSpiHalfPeriodUs);
        gpio_put(board::kLcdSck, 0);
        sleep_us(kSpiHalfPeriodUs);
    }
}

void spi_write_command(std::uint8_t reg) { spi_write9(static_cast<std::uint16_t>(reg)); }

void spi_write_data(std::uint8_t data) {
    spi_write9(static_cast<std::uint16_t>(data) | 0x0100u);
}

void spi_pins_init() {
    gpio_init(board::kLcdCs);
    gpio_init(board::kLcdSck);
    gpio_init(board::kLcdSda);
    gpio_set_dir(board::kLcdCs, GPIO_OUT);
    gpio_set_dir(board::kLcdSck, GPIO_OUT);
    gpio_set_dir(board::kLcdSda, GPIO_OUT);
    gpio_put(board::kLcdCs, 1);
    gpio_put(board::kLcdSck, 0);
}

}  // namespace

void st7701_reset() {
    gpio_init(board::kLcdReset);
    gpio_set_dir(board::kLcdReset, GPIO_OUT);
    gpio_put(board::kLcdReset, 1);
    sleep_ms(20);
    gpio_put(board::kLcdReset, 0);
    sleep_ms(20);
    gpio_put(board::kLcdReset, 1);
    sleep_ms(200);
}

int st7701_command_count() { return kInitSequenceLength; }

int st7701_configure() {
    spi_pins_init();
    st7701_reset();

    int sent = 0;
    for (const Command& cmd : kInitSequence) {
        gpio_put(board::kLcdCs, 0);
        spi_write_command(cmd.reg);
        for (std::uint8_t i = 0; i < cmd.data_bytes; ++i) {
            spi_write_data(cmd.data[i]);
        }
        if (cmd.delay_ms > 0) {
            sleep_ms(cmd.delay_ms);
        }
        gpio_put(board::kLcdCs, 1);
        ++sent;
    }
    return sent;
}

}  // namespace hal
}  // namespace lumen
