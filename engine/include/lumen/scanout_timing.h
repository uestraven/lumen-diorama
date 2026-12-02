// SPDX-License-Identifier: MIT
// Project LUMEN - the arithmetic of RGB scanout timing, as pure integer maths.
//
// WHY THIS IS IN THE ENGINE
//
// These numbers are the whole argument for the M0-F round-3 experiment: whether
// the pixel clock's half-period is constant or alternates, and how much data
// setup time that leaves before the panel samples. Round 2 asserted a figure for
// that margin which was wrong - it assumed the PCLK low phase was a fixed
// fraction of the pixel period, when in fact a PIO fractional divider makes it
// alternate between two durations. An untested number in a document is how that
// happens, so the arithmetic lives here with tests on it.
//
// Nothing here knows what a PIO is. It is integer maths over a description of
// one, and it is checked against the firmware's own compile-time constants so
// the two cannot drift.
//
// WHAT IT CANNOT DO
//
// Every "setup margin" below is CALCULATED, not measured. Measuring one needs an
// oscilloscope or a logic analyser on the panel's data and clock lines, and this
// project has neither. The GPIO input synchroniser latency, the pad output
// delay and the panel's required setup time are all unknown to within a cycle
// or two, which is why every figure is given as a range over the plausible
// latency rather than as a single value.
#ifndef LUMEN_SCANOUT_TIMING_H
#define LUMEN_SCANOUT_TIMING_H

#include <cstdint>

namespace lumen {

// A PIO-generated RGB scanout configuration.
//
// The pixel clock is produced by a state machine whose active-region loop is two
// instructions - one driving PCLK low, one driving it high - so the state
// machine runs at twice the pixel clock and each PCLK phase lasts exactly one
// state-machine cycle. That single fact is what makes the divider's fractional
// part visible as a change in the setup window.
struct ScanoutTiming {
    std::uint32_t sys_clock_hz = 150000000;

    // PIO clock divider, 16.8 fixed point: the state machine advances one
    // instruction every (div_int + div_frac256/256) system cycles.
    std::uint32_t div_int = 4;
    std::uint32_t div_frac256 = 176;

    // State-machine cycles per line, including the instructions between the
    // porch loops. Taken from the PIO program, not assumed.
    std::uint32_t line_sm_cycles = 1021;

    std::uint32_t v_total_lines = 509;
    std::uint32_t v_blank_lines = 29;
    std::uint32_t active_width = 480;
    std::uint32_t active_height = 480;

    // --- Divider ---------------------------------------------------------

    // A 16.8 divider represents (int + frac/256) exactly by construction, so
    // "exact" here means something narrower and more useful: that every state
    // machine cycle is the SAME number of system cycles. A non-zero fractional
    // part makes the hardware alternate between div_int and div_int + 1 system
    // cycles to achieve the average, and it is that alternation - not any
    // frequency error - that this investigation is about.
    constexpr bool divider_is_integer() const { return div_frac256 == 0; }

    constexpr std::uint32_t divider_256ths() const { return div_int * 256u + div_frac256; }

    // State-machine clock in millihertz, so a fractional divider's exact rate
    // survives integer arithmetic.
    constexpr std::uint64_t sm_clock_milli_hz() const {
        return divider_256ths() == 0u
                   ? 0ull
                   : (static_cast<std::uint64_t>(sys_clock_hz) * 256ull * 1000ull) /
                         divider_256ths();
    }

    // Pixel clock in millihertz. Two state-machine cycles per pixel.
    constexpr std::uint64_t pixel_clock_milli_hz() const { return sm_clock_milli_hz() / 2ull; }
    constexpr std::uint32_t pixel_clock_hz() const {
        return static_cast<std::uint32_t>(pixel_clock_milli_hz() / 1000ull);
    }

    // --- Line, frame, blanking -------------------------------------------

    constexpr std::uint32_t line_period_ns() const {
        const std::uint64_t sm = sm_clock_milli_hz();
        return sm == 0ull ? 0u
                          : static_cast<std::uint32_t>(
                                (1000000000000ull * line_sm_cycles) / sm);
    }

    constexpr std::uint32_t refresh_milli_hz() const {
        const std::uint64_t denom =
            static_cast<std::uint64_t>(line_sm_cycles) * v_total_lines;
        return denom == 0ull ? 0u
                             : static_cast<std::uint32_t>(sm_clock_milli_hz() / denom);
    }

    constexpr std::uint32_t frame_period_us() const {
        return static_cast<std::uint32_t>(
            (static_cast<std::uint64_t>(v_total_lines) * line_period_ns()) / 1000ull);
    }

    constexpr std::uint32_t vblank_micros() const {
        return static_cast<std::uint32_t>(
            (static_cast<std::uint64_t>(v_blank_lines) * line_period_ns()) / 1000ull);
    }

    // --- Bandwidth --------------------------------------------------------

    constexpr std::uint32_t pixels_per_frame() const { return active_width * active_height; }
    constexpr std::uint32_t framebuffer_bytes() const { return pixels_per_frame() * 2u; }

    constexpr std::uint32_t scanout_bytes_per_second() const {
        return static_cast<std::uint32_t>(
            (static_cast<std::uint64_t>(framebuffer_bytes()) * refresh_milli_hz()) / 1000ull);
    }

    // --- The data setup window -------------------------------------------
    //
    // THIS IS THE POINT OF THE WHOLE STRUCT.
    //
    // The data state machine waits for PCLK to go low, then drives the next
    // pixel, then waits for PCLK to go high - which is the edge the panel
    // samples on. So the time the data has to settle is the PCLK LOW duration
    // minus however long it takes the state machine to notice the falling edge
    // and get the data onto the pads.
    //
    // The PCLK low duration is one state-machine cycle. With an integer divider
    // that is exactly div_int system cycles, every time. With a fractional
    // divider the hardware alternates between div_int and div_int + 1 system
    // cycles, so the setup window alternates too - and the short one is the one
    // that matters, because a marginal setup time only has to be violated
    // sometimes to produce an intermittent artefact.

    constexpr std::uint32_t pclk_low_cycles_min() const { return div_int; }
    constexpr std::uint32_t pclk_low_cycles_max() const {
        return divider_is_integer() ? div_int : div_int + 1u;
    }

    constexpr std::uint32_t sys_period_ps() const {
        return sys_clock_hz == 0u ? 0u
                                  : static_cast<std::uint32_t>(1000000000000ull / sys_clock_hz);
    }

    // Setup margin in picoseconds, signed: a negative value means the data is
    // driven at or after the sampling edge.
    //
    // `latency_cycles` is the system clocks from the real PCLK falling edge to
    // the data being valid on the pads: the GPIO input synchroniser, the cycle
    // the `wait` resolves in, the cycle `out pins` executes in, and the pad
    // delay. It is not precisely known - hence a parameter rather than a
    // constant, and hence the convention of quoting a range.
    constexpr std::int32_t setup_ps_min(std::uint32_t latency_cycles) const {
        return (static_cast<std::int32_t>(pclk_low_cycles_min()) -
                static_cast<std::int32_t>(latency_cycles)) *
               static_cast<std::int32_t>(sys_period_ps());
    }
    constexpr std::int32_t setup_ps_max(std::uint32_t latency_cycles) const {
        return (static_cast<std::int32_t>(pclk_low_cycles_max()) -
                static_cast<std::int32_t>(latency_cycles)) *
               static_cast<std::int32_t>(sys_period_ps());
    }

    // Hold margin: after the sampling edge the data stays put until the state
    // machine notices the NEXT falling edge, which is the PCLK high duration
    // plus the same latency. So hold is always comfortable - it is setup that
    // the latency eats into, which is why this investigation is about setup.
    constexpr std::int32_t hold_ps_min(std::uint32_t latency_cycles) const {
        return (static_cast<std::int32_t>(pclk_low_cycles_min()) +
                static_cast<std::int32_t>(latency_cycles)) *
               static_cast<std::int32_t>(sys_period_ps());
    }

    // How many state-machine cycles the fractional divider's long/short pattern
    // takes to repeat, and the same figure in pixels.
    //
    // This is the spatial period of the artefact the alternation would produce.
    // For frac = 176 it is 16 state-machine cycles - 8 pixels - which means a
    // test pattern whose period divides 8 pixels has every one of its edges
    // landing on the same point in the pattern, every line. A pattern whose
    // period does NOT divide 8 spreads its edges across the pattern instead.
    // That difference is a prediction this model makes and panel-side
    // explanations do not.
    constexpr std::uint32_t jitter_period_sm_cycles() const {
        if (divider_is_integer()) {
            return 1u;
        }
        // 256 / gcd(frac, 256)
        std::uint32_t a = div_frac256;
        std::uint32_t b = 256u;
        while (a != 0u) {
            const std::uint32_t t = b % a;
            b = a;
            a = t;
        }
        return 256u / b;
    }
    constexpr std::uint32_t jitter_period_pixels() const {
        return jitter_period_sm_cycles() / 2u;
    }

    // Of every jitter_period_sm_cycles() state-machine cycles, how many are the
    // SHORT kind - the ones with the compressed setup window.
    constexpr std::uint32_t short_cycles_per_pattern() const {
        if (divider_is_integer()) {
            return 0u;
        }
        return jitter_period_sm_cycles() -
               (jitter_period_sm_cycles() * div_frac256) / 256u;
    }

    // --- DMA pacing -------------------------------------------------------

    // Time the PIO TX FIFO can cover if the DMA stops, in nanoseconds.
    // `fifo_entries` is 8 with both FIFOs joined.
    constexpr std::uint32_t fifo_slack_ns(std::uint32_t fifo_entries) const {
        const std::uint64_t pclk_milli = pixel_clock_milli_hz();
        return pclk_milli == 0ull
                   ? 0u
                   : static_cast<std::uint32_t>((1000000000000ull * fifo_entries) /
                                                pclk_milli);
    }
};

// Compute the 16.8 divider for a requested state-machine clock, rounding the
// fractional part DOWN so the resulting clock is never faster than asked for.
// Returns false if the request cannot be met at all.
constexpr bool divider_for(std::uint32_t sys_clock_hz, std::uint32_t sm_clock_hz,
                           std::uint32_t* div_int, std::uint32_t* div_frac256) {
    if (sm_clock_hz == 0u || sys_clock_hz == 0u || sm_clock_hz > sys_clock_hz) {
        return false;
    }
    const std::uint32_t i = sys_clock_hz / sm_clock_hz;
    const std::uint64_t rem = sys_clock_hz % sm_clock_hz;
    const std::uint32_t f = static_cast<std::uint32_t>((rem * 256ull) / sm_clock_hz);
    if (i == 0u || i > 65535u) {
        return false;
    }
    if (div_int != nullptr) {
        *div_int = i;
    }
    if (div_frac256 != nullptr) {
        *div_frac256 = f;
    }
    return true;
}

// Is (int + frac/256) an exact representation of sys/sm, with no rounding?
constexpr bool divider_is_exact_for(std::uint32_t sys_clock_hz, std::uint32_t sm_clock_hz) {
    if (sm_clock_hz == 0u) {
        return false;
    }
    const std::uint64_t rem = static_cast<std::uint64_t>(sys_clock_hz % sm_clock_hz);
    return (rem * 256ull) % sm_clock_hz == 0ull;
}

}  // namespace lumen

#endif  // LUMEN_SCANOUT_TIMING_H
