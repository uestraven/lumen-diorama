// SPDX-License-Identifier: MIT
#include "lumen/stats.h"

namespace lumen {

void DurationStats::reset() {
    for (int i = 0; i < kBucketCount; ++i) {
        buckets_[i] = 0;
    }
    count_ = 0;
    overflow_ = 0;
    min_ = 0;
    max_ = 0;
    total_ = 0;
}

void DurationStats::add(std::uint32_t micros) {
    if (count_ == 0) {
        min_ = micros;
        max_ = micros;
    } else {
        if (micros < min_) {
            min_ = micros;
        }
        if (micros > max_) {
            max_ = micros;
        }
    }
    ++count_;
    total_ += micros;

    if (micros >= kHistogramLimitUs) {
        ++overflow_;
        return;
    }
    buckets_[micros / kBucketWidthUs]++;
}

std::uint32_t DurationStats::mean_us() const {
    if (count_ == 0) {
        return 0;
    }
    return static_cast<std::uint32_t>((total_ + count_ / 2) / count_);
}

std::uint32_t DurationStats::bucket_at_rank(std::uint64_t rank, bool* saturated) const {
    // `rank` is 1-based: rank 1 is the smallest sample.
    std::uint64_t seen = 0;
    for (int i = 0; i < kBucketCount; ++i) {
        seen += buckets_[i];
        if (seen >= rank) {
            if (saturated != nullptr) {
                *saturated = false;
            }
            return static_cast<std::uint32_t>(i + 1) * kBucketWidthUs;
        }
    }
    if (saturated != nullptr) {
        *saturated = true;
    }
    return kHistogramLimitUs;
}

std::uint32_t DurationStats::percentile_us(std::uint32_t percentile_x100) const {
    if (count_ == 0) {
        return 0;
    }
    // Nearest-rank definition, rounding up, so p100 maps to the last sample.
    const std::uint64_t num = static_cast<std::uint64_t>(count_) * percentile_x100;
    std::uint64_t rank = (num + 9999) / 10000;
    if (rank == 0) {
        rank = 1;
    }
    if (rank > count_) {
        rank = count_;
    }
    return bucket_at_rank(rank, nullptr);
}

bool DurationStats::percentile_saturated(std::uint32_t percentile_x100) const {
    if (count_ == 0) {
        return false;
    }
    const std::uint64_t num = static_cast<std::uint64_t>(count_) * percentile_x100;
    std::uint64_t rank = (num + 9999) / 10000;
    if (rank == 0) {
        rank = 1;
    }
    if (rank > count_) {
        rank = count_;
    }
    bool sat = false;
    bucket_at_rank(rank, &sat);
    return sat;
}

std::uint32_t rate_centi_hz(std::uint32_t events, std::uint64_t elapsed_us) {
    if (elapsed_us == 0) {
        return 0;
    }
    // events / (elapsed_us / 1e6) * 100
    const std::uint64_t num = static_cast<std::uint64_t>(events) * 100000000ull;
    return static_cast<std::uint32_t>((num + elapsed_us / 2) / elapsed_us);
}

}  // namespace lumen
