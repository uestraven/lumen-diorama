// SPDX-License-Identifier: MIT
#include "firmware/hal/rtc.h"

#include "pico/stdlib.h"

#include "firmware/hal/board_pins.h"
#include "firmware/hal/i2c_bus.h"

namespace lumen {
namespace hal {
namespace {

using namespace lumen::pcf85063;

bool g_set_this_session = false;

RtcStatus read_status() {
    RtcStatus st;

    if (!i2c_device_present(board::kRtcAddress)) {
        st.state = RtcState::kAbsent;
        return st;
    }

    std::uint8_t ctrl = 0;
    if (i2c_read_regs(board::kRtcAddress, kControl1, &ctrl, 1)) {
        st.control1 = ctrl;
    }

    std::uint8_t regs[kTimeRegCount] = {};
    if (!i2c_read_regs(board::kRtcAddress, kSeconds, regs, kTimeRegCount)) {
        // The device answered the probe but not the burst read: treat it as a
        // register fault rather than claiming it is absent.
        st.state = RtcState::kInvalidRegisters;
        return st;
    }
    st.raw_seconds = regs[0];

    const DecodeResult d = decode_time(regs);
    st.time = d.time;
    if (d.oscillator_stopped) {
        // Report the stop flag even when the registers decode cleanly: a chip
        // that lost power then kept counting will give a plausible but wrong
        // time, and that is exactly the case the owner must not trust.
        st.state = RtcState::kOscillatorStopped;
    } else if (!d.ok) {
        st.state = RtcState::kInvalidRegisters;
    } else {
        st.state = RtcState::kValid;
    }
    st.set_this_session = g_set_this_session;
    return st;
}

}  // namespace

const char* rtc_state_name(RtcState s) {
    switch (s) {
        case RtcState::kAbsent: return "ABSENT";
        case RtcState::kOscillatorStopped: return "OSCILLATOR_STOPPED";
        case RtcState::kInvalidRegisters: return "INVALID_REGISTERS";
        case RtcState::kValid: return "VALID";
    }
    return "UNKNOWN";
}

RtcStatus rtc_probe() { return read_status(); }

RtcStatus rtc_read() { return read_status(); }

bool rtc_configure() {
    if (!i2c_device_present(board::kRtcAddress)) {
        return false;
    }
    std::uint8_t ctrl = 0;
    if (!i2c_read_regs(board::kRtcAddress, kControl1, &ctrl, 1)) {
        return false;
    }
    // Clear STOP so the clock runs, and clear the 12-hour bit so the hours
    // register is plain BCD 0..23, which is what the codec assumes. EXT_TEST is
    // cleared too: it is a factory test mode that must never be set, and if the
    // register read back as 0xFF (a bus fault that still ACKs) a mask that only
    // cleared STOP and 12/24 would leave EXT_TEST asserted.
    //
    // Every other bit is left exactly as the factory or a previous session set
    // it. In particular CAP_SEL selects the crystal load capacitance, which
    // depends on the fitted crystal; guessing it would degrade timekeeping
    // accuracy.
    constexpr std::uint8_t kClearMask =
        static_cast<std::uint8_t>(kCtrl1Stop | kCtrl1Mode12h | kCtrl1Ext_Test);
    const std::uint8_t want =
        static_cast<std::uint8_t>(ctrl & static_cast<std::uint8_t>(~kClearMask));
    if (want == ctrl) {
        return true;
    }
    return i2c_write_regs(board::kRtcAddress, kControl1, &want, 1);
}

bool rtc_set(const DateTime& utc, DateTime* out_readback, int tolerance_seconds) {
    if (!is_rtc_representable(utc)) {
        return false;
    }
    if (!i2c_device_present(board::kRtcAddress)) {
        return false;
    }

    std::uint8_t regs[kTimeRegCount] = {};
    if (!encode_time(utc, regs)) {
        return false;
    }

    // Stop the counter while the seven registers are written, so a carry cannot
    // land between the seconds and minutes writes and produce a time an hour
    // out. The PCF85063A keeps its oscillator running while STOP is set, so the
    // crystal does not have to restart afterwards.
    std::uint8_t ctrl = 0;
    const bool have_ctrl = i2c_read_regs(board::kRtcAddress, kControl1, &ctrl, 1);
    if (have_ctrl) {
        const std::uint8_t stopped = static_cast<std::uint8_t>(ctrl | kCtrl1Stop);
        i2c_write_regs(board::kRtcAddress, kControl1, &stopped, 1);
    }

    const bool wrote = i2c_write_regs(board::kRtcAddress, kSeconds, regs, kTimeRegCount);

    if (have_ctrl) {
        const std::uint8_t running = static_cast<std::uint8_t>(
            (ctrl & static_cast<std::uint8_t>(~(kCtrl1Stop | kCtrl1Mode12h))));
        i2c_write_regs(board::kRtcAddress, kControl1, &running, 1);
    }

    if (!wrote) {
        return false;
    }

    // Read-back verification, as the brief requires.
    std::uint8_t back[kTimeRegCount] = {};
    if (!i2c_read_regs(board::kRtcAddress, kSeconds, back, kTimeRegCount)) {
        return false;
    }
    const DecodeResult d = decode_time(back);
    if (out_readback != nullptr) {
        *out_readback = d.time;
    }
    if (!d.ok) {
        return false;
    }
    // Writing the seconds register clears the oscillator-stop flag; if it is
    // still set, the write did not take effect the way we expect.
    if (d.oscillator_stopped) {
        return false;
    }

    const std::int64_t want = to_unix_seconds(utc);
    const std::int64_t got = to_unix_seconds(d.time);
    const std::int64_t delta = got > want ? got - want : want - got;
    if (delta > tolerance_seconds) {
        return false;
    }

    g_set_this_session = true;
    return true;
}

}  // namespace hal
}  // namespace lumen
