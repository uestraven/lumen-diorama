// SPDX-License-Identifier: MIT
// Project LUMEN - LCD backlight brightness.
#ifndef LUMEN_FW_BACKLIGHT_H
#define LUMEN_FW_BACKLIGHT_H

#include <cstdint>

namespace lumen {
namespace hal {

// PWM carrier frequency and resolution, matching Waveshare's driver: 5 kHz with
// a wrap of 1000, so brightness has 1% granularity. 5 kHz is well above the
// flicker-fusion threshold and well below anything the LED driver would
// struggle to follow.
constexpr std::uint32_t kBacklightPwmHz = 5000;
constexpr std::uint16_t kBacklightPwmWrap = 1000;

void backlight_init(int percent);

// Clamps to 0..100.
void backlight_set(int percent);

int backlight_get();

// True once backlight_init() has run. Brightness control is reported as
// available in the diagnostics only when this is true.
bool backlight_available();

// Which PWM slice and channel the backlight pin resolves to, for the report.
int backlight_pwm_slice();
int backlight_pwm_channel();

}  // namespace hal
}  // namespace lumen

#endif  // LUMEN_FW_BACKLIGHT_H
