// SPDX-License-Identifier: MIT
// Benchmark statistics: mean, extremes, percentiles and rate conversion.
#include "lumen/stats.h"
#include "lumen_test.h"

using namespace lumen;

LUMEN_TEST(stats, empty_reports_zeroes) {
    DurationStats s;
    CHECK_EQ(s.count(), 0u);
    CHECK_EQ(s.min_us(), 0u);
    CHECK_EQ(s.max_us(), 0u);
    CHECK_EQ(s.mean_us(), 0u);
    CHECK_EQ(s.total_us(), 0ull);
    CHECK_EQ(s.percentile_us(9500), 0u);
    CHECK_EQ(s.percentile_us(9900), 0u);
    CHECK_FALSE(s.percentile_saturated(9900));
    CHECK_EQ(s.overflow(), 0u);
}

LUMEN_TEST(stats, single_sample) {
    DurationStats s;
    s.add(1234);
    CHECK_EQ(s.count(), 1u);
    CHECK_EQ(s.min_us(), 1234u);
    CHECK_EQ(s.max_us(), 1234u);
    CHECK_EQ(s.mean_us(), 1234u);
    CHECK_EQ(s.total_us(), 1234ull);
    // 1234 falls in bucket 2 (1000..1499), whose upper bound is 1500.
    CHECK_EQ(s.percentile_us(5000), 1500u);
    CHECK_EQ(s.percentile_us(9900), 1500u);
}

LUMEN_TEST(stats, min_max_and_mean) {
    DurationStats s;
    s.add(100);
    s.add(300);
    s.add(200);
    CHECK_EQ(s.count(), 3u);
    CHECK_EQ(s.min_us(), 100u);
    CHECK_EQ(s.max_us(), 300u);
    CHECK_EQ(s.mean_us(), 200u);
    CHECK_EQ(s.total_us(), 600ull);
}

LUMEN_TEST(stats, mean_rounds_to_nearest) {
    DurationStats s;
    s.add(1);
    s.add(2);
    // 3/2 == 1.5, rounds to 2.
    CHECK_EQ(s.mean_us(), 2u);
    DurationStats t;
    t.add(1);
    t.add(1);
    t.add(2);
    // 4/3 == 1.33, rounds to 1.
    CHECK_EQ(t.mean_us(), 1u);
}

LUMEN_TEST(stats, mean_does_not_overflow_over_a_long_soak) {
    // 30 minutes at 20 FPS is 36 000 frames; a 32-bit sum of 50 ms frames
    // would wrap, so total_us is 64-bit. Push well past that.
    DurationStats s;
    for (int i = 0; i < 200000; ++i) {
        s.add(50000);
    }
    CHECK_EQ(s.count(), 200000u);
    CHECK_EQ(s.total_us(), 10000000000ull);
    CHECK_EQ(s.mean_us(), 50000u);
}

LUMEN_TEST(stats, percentiles_are_bucket_upper_bounds) {
    DurationStats s;
    // 100 samples: 0..99 multiplied by the bucket width so each lands in its
    // own bucket. Sample i is in bucket i, upper bound (i+1)*500.
    for (int i = 0; i < 100; ++i) {
        s.add(static_cast<std::uint32_t>(i) * DurationStats::kBucketWidthUs);
    }
    CHECK_EQ(s.count(), 100u);
    // Nearest-rank, rounding up: p50 is the 50th sample, which is bucket 49.
    CHECK_EQ(s.percentile_us(5000), 50u * DurationStats::kBucketWidthUs);
    CHECK_EQ(s.percentile_us(9500), 95u * DurationStats::kBucketWidthUs);
    CHECK_EQ(s.percentile_us(9900), 99u * DurationStats::kBucketWidthUs);
    CHECK_EQ(s.percentile_us(10000), 100u * DurationStats::kBucketWidthUs);
}

LUMEN_TEST(stats, percentiles_never_understate) {
    // The documented guarantee: a reported percentile is always >= the true
    // value, so the report cannot flatter the hardware.
    DurationStats s;
    for (int i = 0; i < 1000; ++i) {
        s.add(static_cast<std::uint32_t>(40000 + (i % 37) * 123));
    }
    CHECK_GE(s.percentile_us(9500), 40000u);
    CHECK_LE(s.percentile_us(9500), s.max_us() + DurationStats::kBucketWidthUs);
    CHECK_GE(s.percentile_us(9900), s.percentile_us(9500));
    CHECK_GE(s.percentile_us(10000), s.percentile_us(9900));
}

LUMEN_TEST(stats, percentiles_are_monotonic_in_p) {
    DurationStats s;
    for (int i = 0; i < 500; ++i) {
        s.add(static_cast<std::uint32_t>(i * 97));
    }
    std::uint32_t prev = 0;
    for (std::uint32_t p = 0; p <= 10000; p += 250) {
        const std::uint32_t v = s.percentile_us(p);
        CHECK_GE(v, prev);
        prev = v;
    }
}

LUMEN_TEST(stats, skewed_distribution_tail) {
    DurationStats s;
    // 990 fast frames and 10 slow ones: p95 must stay fast, p99 must catch the
    // tail. This is exactly the shape a dropped-frame problem produces.
    for (int i = 0; i < 990; ++i) {
        s.add(10000);
    }
    for (int i = 0; i < 10; ++i) {
        s.add(90000);
    }
    CHECK_EQ(s.count(), 1000u);
    CHECK_LE(s.percentile_us(9500), 10500u);
    CHECK_GE(s.percentile_us(9950), 90000u);
    CHECK_EQ(s.max_us(), 90000u);
}

LUMEN_TEST(stats, overflow_is_counted_and_flagged) {
    DurationStats s;
    s.add(10000);
    s.add(DurationStats::kHistogramLimitUs);       // exactly at the limit
    s.add(DurationStats::kHistogramLimitUs + 500);  // above it
    CHECK_EQ(s.count(), 3u);
    CHECK_EQ(s.overflow(), 2u);
    // Extremes and mean still account for the overflowing samples.
    CHECK_EQ(s.max_us(), DurationStats::kHistogramLimitUs + 500);
    CHECK_EQ(s.min_us(), 10000u);
    // A high percentile falls in the overflow region and must say so.
    CHECK(s.percentile_saturated(9900));
    CHECK_EQ(s.percentile_us(9900), DurationStats::kHistogramLimitUs);
    // A low percentile is still exact.
    CHECK_FALSE(s.percentile_saturated(3000));
}

LUMEN_TEST(stats, reset_clears_everything) {
    DurationStats s;
    for (int i = 0; i < 100; ++i) {
        s.add(static_cast<std::uint32_t>(i * 1000));
    }
    s.add(DurationStats::kHistogramLimitUs + 1);
    s.reset();
    CHECK_EQ(s.count(), 0u);
    CHECK_EQ(s.overflow(), 0u);
    CHECK_EQ(s.min_us(), 0u);
    CHECK_EQ(s.max_us(), 0u);
    CHECK_EQ(s.total_us(), 0ull);
    CHECK_EQ(s.percentile_us(9900), 0u);
}

LUMEN_TEST(stats, zero_duration_samples) {
    DurationStats s;
    s.add(0);
    s.add(0);
    CHECK_EQ(s.min_us(), 0u);
    CHECK_EQ(s.mean_us(), 0u);
    // Bucket 0 upper bound.
    CHECK_EQ(s.percentile_us(5000), DurationStats::kBucketWidthUs);
}

LUMEN_TEST(stats, histogram_covers_the_documented_range) {
    CHECK_EQ(DurationStats::kBucketCount, 256);
    CHECK_EQ(DurationStats::kBucketWidthUs, 500u);
    CHECK_EQ(DurationStats::kHistogramLimitUs, 128000u);
    CHECK_EQ(DurationStats::bucket_width_us(), 500u);
    // 128 ms is comfortably past the 10 FPS (100 ms) acceptance floor.
    CHECK_GT(DurationStats::kHistogramLimitUs, 100000u);
}

// --- Rate conversion ------------------------------------------------------

LUMEN_TEST(rate, known_values) {
    // 20 frames in one second.
    CHECK_EQ(rate_centi_hz(20, 1000000), 2000u);
    // 10 frames in one second.
    CHECK_EQ(rate_centi_hz(10, 1000000), 1000u);
    // 1 frame in 50 ms is 20 FPS.
    CHECK_EQ(rate_centi_hz(1, 50000), 2000u);
    // 61.57 Hz scanout: 6157 frames in 100 s.
    CHECK_EQ(rate_centi_hz(6157, 100000000), 6157u);
}

LUMEN_TEST(rate, fractional_results_round) {
    // 3 frames in 1 s is 3.00 FPS.
    CHECK_EQ(rate_centi_hz(3, 1000000), 300u);
    // 1 frame in 3 s is 0.33 FPS.
    CHECK_EQ(rate_centi_hz(1, 3000000), 33u);
    // 1 frame in 48 ms is 20.83 FPS.
    CHECK_EQ(rate_centi_hz(1, 48000), 2083u);
}

LUMEN_TEST(rate, zero_interval_does_not_divide_by_zero) {
    CHECK_EQ(rate_centi_hz(100, 0), 0u);
    CHECK_EQ(rate_centi_hz(0, 0), 0u);
}

LUMEN_TEST(rate, zero_events) { CHECK_EQ(rate_centi_hz(0, 1000000), 0u); }

LUMEN_TEST(rate, long_soak_does_not_overflow) {
    // 36 000 frames over 30 minutes == 20.00 FPS. The intermediate product is
    // 36 000 * 1e8 == 3.6e12, which needs 64 bits.
    CHECK_EQ(rate_centi_hz(36000, 1800000000ull), 2000u);
}
