// SPDX-License-Identifier: MIT
#include "firmware/hal/psram_guard.h"

#include "hardware/gpio.h"

#include "firmware/hal/board_pins.h"

namespace lumen {
namespace hal {
namespace {

bool g_applied = false;

}  // namespace

void psram_guard_deselect() {
    gpio_init(board::kQspiSs2);
    gpio_set_dir(board::kQspiSs2, GPIO_OUT);
    gpio_put(board::kQspiSs2, 1);  // high = deselected
    g_applied = true;
}

bool psram_guard_applied() { return g_applied; }

}  // namespace hal
}  // namespace lumen
