// SPDX-License-Identifier: MIT
// Project LUMEN - streaming statistics for the render benchmark.
//
// Frame times are accumulated into a fixed histogram rather than a sample
// buffer, so memory use is constant no matter how long the benchmark runs (the
// 30-minute soak test produces ~36 000 samples at 20 FPS; storing them would
// cost 144 KB we do not have).
//
// The cost of that choice is that percentiles are quantised. The accessors
// below return the UPPER bound of the bucket a percentile falls in, so a
// reported p99 is always >= the true p99 and never flatters the result.
// bucket_width_us() is published so reports can state the resolution.
#ifndef LUMEN_STATS_H
#define LUMEN_STATS_H

#include <cstdint>

namespace lumen {

class DurationStats {
  public:
    // 256 buckets x 500 us covers 0..128 ms, which spans everything from a
    // 500 FPS no-op to a frame four times slower than our 10 FPS floor.
    static constexpr int kBucketCount = 256;
    static constexpr std::uint32_t kBucketWidthUs = 500;
    static constexpr std::uint32_t kHistogramLimitUs = kBucketCount * kBucketWidthUs;

    void reset();

    // Record one measurement in microseconds. Samples at or above
    // kHistogramLimitUs are counted in overflow() and still contribute to
    // count/min/max/mean, but cannot refine a percentile beyond the limit.
    void add(std::uint32_t micros);

    std::uint32_t count() const { return count_; }
    std::uint32_t overflow() const { return overflow_; }
    std::uint32_t min_us() const { return count_ ? min_ : 0; }
    std::uint32_t max_us() const { return count_ ? max_ : 0; }
    std::uint64_t total_us() const { return total_; }

    // Arithmetic mean in microseconds, rounded to nearest. 0 when empty.
    std::uint32_t mean_us() const;

    // Upper bound of the bucket containing the requested percentile.
    // `percentile_x100` is in hundredths of a percent-point, i.e. 9500 == p95
    // and 9900 == p99. Returns 0 when empty. When the percentile falls in the
    // overflow region the return value is kHistogramLimitUs and
    // percentile_saturated() reports true.
    std::uint32_t percentile_us(std::uint32_t percentile_x100) const;
    bool percentile_saturated(std::uint32_t percentile_x100) const;

    static constexpr std::uint32_t bucket_width_us() { return kBucketWidthUs; }

  private:
    std::uint32_t bucket_at_rank(std::uint64_t rank, bool* saturated) const;

    std::uint32_t buckets_[kBucketCount] = {};
    std::uint32_t count_ = 0;
    std::uint32_t overflow_ = 0;
    std::uint32_t min_ = 0;
    std::uint32_t max_ = 0;
    std::uint64_t total_ = 0;
};

// Rate in hundredths of a frame per second, computed from a sample count and an
// elapsed interval. Returned as fixed-point so the report can print "19.84 FPS"
// without pulling in floating-point formatting.
// Returns 0 when `elapsed_us` is 0.
std::uint32_t rate_centi_hz(std::uint32_t events, std::uint64_t elapsed_us);

}  // namespace lumen

#endif  // LUMEN_STATS_H
