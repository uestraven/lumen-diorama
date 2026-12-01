// SPDX-License-Identifier: MIT
#include "firmware/hal/backlight.h"

#include "hardware/clocks.h"
#include "hardware/gpio.h"
#include "hardware/pwm.h"

#include "firmware/hal/board_pins.h"

namespace lumen {
namespace hal {
namespace {

uint g_slice = 0;
uint g_channel = 0;
bool g_ready = false;
int g_percent = 0;

int clamp_percent(int p) { return p < 0 ? 0 : (p > 100 ? 100 : p); }

}  // namespace

void backlight_init(int percent) {
    gpio_set_function(board::kLcdBacklight, GPIO_FUNC_PWM);
    g_slice = pwm_gpio_to_slice_num(board::kLcdBacklight);
    g_channel = pwm_gpio_to_channel(board::kLcdBacklight);

    // clkdiv = f_sys / (f_pwm * wrap). The PWM divider is 8.4 fixed point, so
    // this is approximate; the carrier frequency only needs to be roughly
    // right, unlike the pixel clock.
    const float sys_hz = static_cast<float>(clock_get_hz(clk_sys));
    const float div = sys_hz / static_cast<float>(kBacklightPwmHz * kBacklightPwmWrap);
    pwm_set_clkdiv(g_slice, div);
    pwm_set_wrap(g_slice, kBacklightPwmWrap);
    pwm_set_chan_level(g_slice, g_channel, kBacklightPwmWrap);  // start dark
    pwm_set_enabled(g_slice, true);
    g_ready = true;
    backlight_set(percent);
}

void backlight_set(int percent) {
    if (!g_ready) {
        return;
    }
    const int p = clamp_percent(percent);
    // Inverted duty cycle, matching Waveshare's driver: 100% brightness is a
    // compare level of 0. See the polarity note in board_pins.h - this is the
    // vendor's formula, reproduced rather than re-derived, and P15 verifies it.
    const std::uint16_t level =
        static_cast<std::uint16_t>((kBacklightPwmWrap / 100) * (100 - p));
    pwm_set_chan_level(g_slice, g_channel, level);
    g_percent = p;
}

int backlight_get() { return g_percent; }

bool backlight_available() { return g_ready; }

int backlight_pwm_slice() { return g_ready ? static_cast<int>(g_slice) : -1; }

int backlight_pwm_channel() { return g_ready ? static_cast<int>(g_channel) : -1; }

}  // namespace hal
}  // namespace lumen
