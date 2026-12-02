// SPDX-License-Identifier: MIT
// M0-F round 3: the scanout timing arithmetic.
//
// Round 2 published a data-setup figure of "roughly 11 ns" in three documents.
// It was wrong: it assumed the PCLK low phase was a fixed fraction of the pixel
// period, when a PIO fractional divider makes that phase alternate between two
// durations - and the SHORT one is the one that matters. Nothing checked the
// number, so nothing caught it.
//
// These tests check it. They also pin the baseline configuration's figures, so
// the round-3 experiment is a comparison against something fixed rather than
// against a recollection.
//
// What they cannot do: measure anything. Every margin here is arithmetic over a
// description of the hardware. The real setup time at the panel's pins needs an
// oscilloscope, which this project does not have.
#include "lumen/scanout_timing.h"
#include "lumen_test.h"

using namespace lumen;

namespace {

// The configuration the firmware has shipped since M0: 150 MHz system clock,
// divider 4.6875, nominal 16 MHz pixel clock.
constexpr ScanoutTiming kBaseline{};

// The round-3 experiment: the same system clock, an integer divider, 15 MHz.
constexpr ScanoutTiming kInteger5{150000000, 5, 0, 1021, 509, 29, 480, 480};

// A further step, diagnostic only: 12.5 MHz, which drops the refresh rate below
// 50 Hz and may flicker for that reason alone.
constexpr ScanoutTiming kInteger6{150000000, 6, 0, 1021, 509, 29, 480, 480};

// Waveshare's own configuration, for comparison: 240 MHz, divider 7.5.
constexpr ScanoutTiming kVendor240{240000000, 7, 128, 1021, 509, 29, 480, 480};

}  // namespace

// --- The baseline, pinned ------------------------------------------------

LUMEN_TEST(timing, baseline_matches_the_shipped_firmware_constants) {
    // These are the values firmware/hal/display_timing.h asserts at compile
    // time. If either side changes without the other, this fails.
    CHECK_EQ(static_cast<int>(kBaseline.divider_256ths()), 4 * 256 + 176);
    CHECK_EQ(static_cast<int>(kBaseline.sm_clock_milli_hz() / 1000ull), 32000000);
    CHECK_EQ(static_cast<int>(kBaseline.pixel_clock_hz()), 16000000);
    CHECK_EQ(static_cast<int>(kBaseline.line_period_ns()), 31906);
    CHECK_EQ(static_cast<int>(kBaseline.refresh_milli_hz()), 61575);
    CHECK_EQ(static_cast<int>(kBaseline.vblank_micros()), 925);
    CHECK_EQ(static_cast<int>(kBaseline.framebuffer_bytes()), 460800);
}

LUMEN_TEST(timing, the_baseline_divider_is_exactly_representable_but_not_integer) {
    // Both statements are true and they mean different things. The divider
    // represents 4.6875 with no error, so the pixel clock is exactly 16 MHz and
    // does not drift. But it is not an INTEGER, so individual state-machine
    // cycles are not all the same length - which is the entire subject of the
    // round-3 investigation.
    CHECK(divider_is_exact_for(150000000, 32000000));
    CHECK(!kBaseline.divider_is_integer());
    CHECK_EQ(static_cast<int>(kBaseline.pclk_low_cycles_min()), 4);
    CHECK_EQ(static_cast<int>(kBaseline.pclk_low_cycles_max()), 5);
}

LUMEN_TEST(timing, the_baseline_setup_window_alternates_between_two_values) {
    // 6.667 ns per system clock at 150 MHz. The two PCLK low durations are 4
    // and 5 cycles, so whatever the latency is, the two setup windows differ by
    // exactly one system clock.
    CHECK_EQ(static_cast<int>(kBaseline.sys_period_ps()), 6666);
    for (std::uint32_t latency = 2; latency <= 6; ++latency) {
        const int lo = kBaseline.setup_ps_min(latency);
        const int hi = kBaseline.setup_ps_max(latency);
        CHECK_EQ(hi - lo, 6666);
    }
    // At the most likely latency - synchroniser, wait, out - the short window
    // is around zero and the long one around one clock.
    CHECK_EQ(kBaseline.setup_ps_min(4), 0);
    CHECK_EQ(kBaseline.setup_ps_max(4), 6666);
    // And if the latency is a cycle worse than that, the short window is
    // NEGATIVE: the data would change at or after the sampling edge.
    CHECK(kBaseline.setup_ps_min(5) < 0);
}

LUMEN_TEST(timing, the_baseline_jitter_pattern_is_eight_pixels) {
    // 176/256 = 11/16, so the long/short pattern repeats every 16 state-machine
    // cycles - eight pixels - with five of the sixteen being short.
    //
    // The eight-pixel figure is the testable part of the hypothesis: a stripe
    // pattern whose period divides eight has every edge landing on the same
    // point in the pattern.
    CHECK_EQ(static_cast<int>(kBaseline.jitter_period_sm_cycles()), 16);
    CHECK_EQ(static_cast<int>(kBaseline.jitter_period_pixels()), 8);
    CHECK_EQ(static_cast<int>(kBaseline.short_cycles_per_pattern()), 5);
}

// --- The experiment ------------------------------------------------------

LUMEN_TEST(timing, divider_five_gives_fifteen_megahertz_and_no_alternation) {
    CHECK(kInteger5.divider_is_integer());
    CHECK_EQ(static_cast<int>(kInteger5.pixel_clock_hz()), 15000000);
    CHECK_EQ(static_cast<int>(kInteger5.pclk_low_cycles_min()), 5);
    CHECK_EQ(static_cast<int>(kInteger5.pclk_low_cycles_max()), 5);
    CHECK_EQ(static_cast<int>(kInteger5.jitter_period_sm_cycles()), 1);
    CHECK_EQ(static_cast<int>(kInteger5.short_cycles_per_pattern()), 0);
}

LUMEN_TEST(timing, divider_five_refreshes_at_about_fifty_eight_hertz) {
    // The brief expected about 57.7 Hz. Confirmed from the instruction counts
    // rather than from the pixel clock, which is what makes it 57.7 and not 58.
    CHECK_EQ(static_cast<int>(kInteger5.refresh_milli_hz()), 57726);
    CHECK_EQ(static_cast<int>(kInteger5.line_period_ns()), 34033);
    // Above the ~50 Hz threshold where panel flicker becomes a problem in its
    // own right, which is the constraint that rules out the next step down.
    CHECK(kInteger5.refresh_milli_hz() > 50000);
}

LUMEN_TEST(timing, divider_five_setup_equals_the_baseline_best_case_always) {
    // This is the claim the experiment rests on. The integer divider does not
    // create margin out of nothing: it removes the WORSE of the two windows the
    // baseline alternates between, so every pixel gets what only some pixels
    // got before.
    for (std::uint32_t latency = 2; latency <= 6; ++latency) {
        CHECK_EQ(kInteger5.setup_ps_min(latency), kBaseline.setup_ps_max(latency));
        CHECK_EQ(kInteger5.setup_ps_min(latency), kInteger5.setup_ps_max(latency));
        CHECK(kInteger5.setup_ps_min(latency) > kBaseline.setup_ps_min(latency));
    }
}

LUMEN_TEST(timing, divider_five_lengthens_blanking_and_lowers_bandwidth) {
    // Both move in the helpful direction, which is worth recording because it
    // means the change cannot make the staged-update timing worse.
    CHECK(kInteger5.vblank_micros() > kBaseline.vblank_micros());
    CHECK_EQ(static_cast<int>(kInteger5.vblank_micros()), 986);
    CHECK(kInteger5.scanout_bytes_per_second() < kBaseline.scanout_bytes_per_second());
    CHECK(kInteger5.fifo_slack_ns(8) > kBaseline.fifo_slack_ns(8));
}

LUMEN_TEST(timing, divider_six_buys_more_margin_but_drops_below_fifty_hertz) {
    // The dose-response step. Useful as a diagnostic precisely because it is
    // worse in a different way: if 12.5 MHz clears the artefact and 15 MHz does
    // not, the margin is the issue and we know roughly how much is needed.
    CHECK(kInteger6.divider_is_integer());
    CHECK_EQ(static_cast<int>(kInteger6.pixel_clock_hz()), 12500000);
    CHECK(kInteger6.setup_ps_min(4) > kInteger5.setup_ps_min(4));
    CHECK_EQ(kInteger6.setup_ps_min(4) - kInteger5.setup_ps_min(4), 6666);
    // Below the flicker threshold - a confound the owner has to be warned about.
    CHECK(kInteger6.refresh_milli_hz() < 50000);
    CHECK_EQ(static_cast<int>(kInteger6.refresh_milli_hz()), 48105);
}

LUMEN_TEST(timing, each_divider_step_trades_refresh_for_setup_margin) {
    // The shape of the trade, so the choice of 5 is visible as a choice.
    std::uint32_t prev_refresh = 0;
    std::int32_t prev_setup = 0;
    for (std::uint32_t d = 4; d <= 8; ++d) {
        const ScanoutTiming t{150000000, d, 0, 1021, 509, 29, 480, 480};
        if (d > 4) {
            CHECK(t.refresh_milli_hz() < prev_refresh);
            CHECK_EQ(t.setup_ps_min(4) - prev_setup, 6666);
        }
        prev_refresh = t.refresh_milli_hz();
        prev_setup = t.setup_ps_min(4);
    }
}

// --- The manufacturer's configuration ------------------------------------

LUMEN_TEST(timing, the_vendor_configuration_has_a_wider_setup_window_than_either) {
    // Waveshare run the same PIO program at 240 MHz. Their divider is also
    // fractional, so their setup window alternates too - but both of their
    // values are wider than either of ours, because their system clock is
    // faster and the latency that eats into setup is counted in system clocks.
    //
    // This is the comparison that makes the artefact's absence from their demo
    // unsurprising. It is NOT an argument for overclocking, which the project
    // excludes; it is the reason a lower pixel clock at the rated frequency is
    // the available remedy.
    CHECK(!kVendor240.divider_is_integer());
    CHECK_EQ(static_cast<int>(kVendor240.pixel_clock_hz()), 16000000);
    CHECK_EQ(static_cast<int>(kVendor240.sys_period_ps()), 4166);
    CHECK(kVendor240.setup_ps_min(4) > kBaseline.setup_ps_max(4));
    CHECK(kVendor240.setup_ps_min(4) > kInteger5.setup_ps_min(4));
}

LUMEN_TEST(timing, an_integer_divider_at_a_slower_system_clock_is_worse_not_better) {
    // 128 MHz divides by exactly 4 into 32 MHz, giving an integer divider AND
    // the original 16 MHz pixel clock and refresh rate - which sounds strictly
    // better until the arithmetic is done. The latency is counted in system
    // clocks, so slowing the system clock lengthens it, and the setup window
    // ends up narrower than divider 5 at 150 MHz. Recorded so the option is
    // visibly considered rather than overlooked.
    constexpr ScanoutTiming k128{128000000, 4, 0, 1021, 509, 29, 480, 480};
    CHECK(k128.divider_is_integer());
    CHECK_EQ(static_cast<int>(k128.pixel_clock_hz()), 16000000);
    CHECK(k128.refresh_milli_hz() > kInteger5.refresh_milli_hz());
    CHECK(k128.setup_ps_min(4) < kInteger5.setup_ps_min(4));
}

// --- The divider helper --------------------------------------------------

LUMEN_TEST(timing, divider_for_computes_the_shipped_values) {
    std::uint32_t i = 0;
    std::uint32_t f = 0;
    CHECK(divider_for(150000000, 32000000, &i, &f));
    CHECK_EQ(static_cast<int>(i), 4);
    CHECK_EQ(static_cast<int>(f), 176);

    CHECK(divider_for(150000000, 30000000, &i, &f));
    CHECK_EQ(static_cast<int>(i), 5);
    CHECK_EQ(static_cast<int>(f), 0);

    CHECK(divider_for(240000000, 32000000, &i, &f));
    CHECK_EQ(static_cast<int>(i), 7);
    CHECK_EQ(static_cast<int>(f), 128);
}

LUMEN_TEST(timing, divider_for_rejects_the_impossible) {
    std::uint32_t i = 0;
    std::uint32_t f = 0;
    CHECK(!divider_for(150000000, 0, &i, &f));
    CHECK(!divider_for(0, 32000000, &i, &f));
    // A state-machine clock faster than the system clock.
    CHECK(!divider_for(150000000, 200000000, &i, &f));
    // Exactly the system clock is divider 1.0 and is fine.
    CHECK(divider_for(150000000, 150000000, &i, &f));
    CHECK_EQ(static_cast<int>(i), 1);
    CHECK_EQ(static_cast<int>(f), 0);
}

LUMEN_TEST(timing, a_degenerate_configuration_does_not_divide_by_zero) {
    constexpr ScanoutTiming zero{0, 0, 0, 0, 0, 0, 0, 0};
    CHECK_EQ(static_cast<int>(zero.sm_clock_milli_hz()), 0);
    CHECK_EQ(static_cast<int>(zero.pixel_clock_hz()), 0);
    CHECK_EQ(static_cast<int>(zero.line_period_ns()), 0);
    CHECK_EQ(static_cast<int>(zero.refresh_milli_hz()), 0);
    CHECK_EQ(static_cast<int>(zero.vblank_micros()), 0);
    CHECK_EQ(static_cast<int>(zero.sys_period_ps()), 0);
    CHECK_EQ(static_cast<int>(zero.fifo_slack_ns(8)), 0);
}
