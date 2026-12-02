// SPDX-License-Identifier: MIT
#include "lumen/dirty.h"

namespace lumen {

bool intersects(const Rect& a, const Rect& b) { return !clip(a, b).empty(); }

void DirtyList::add(const Rect& r) {
    if (r.empty()) {
        return;
    }

    Rect pending = r;

    // Merge transitively. Each pass folds in every region the pending rectangle
    // now overlaps; a merge can grow `pending` enough to reach a region that
    // did not overlap before, so the scan repeats until a pass finds nothing.
    // Without the repeat, adding a rectangle that bridges two existing regions
    // would leave two overlapping entries behind.
    bool merged_any = true;
    while (merged_any) {
        merged_any = false;
        for (int i = 0; i < count_;) {
            if (intersects(pending, regions_[i])) {
                pending = unite(pending, regions_[i]);
                regions_[i] = regions_[count_ - 1];
                --count_;
                merged_any = true;
                // Do not advance: the slot now holds a region not yet examined.
            } else {
                ++i;
            }
        }
    }

    if (count_ < kMaxDirtyRegions) {
        regions_[count_++] = pending;
        return;
    }

    // Full. Widen whichever region costs the least extra area. Correctness is
    // preserved (the pixels still get recomposed); only the amount of work
    // grows, and the caller is told through overflowed().
    overflowed_ = true;
    int best = 0;
    int best_growth = -1;
    for (int i = 0; i < count_; ++i) {
        const int growth = unite(pending, regions_[i]).area() - regions_[i].area();
        if (best_growth < 0 || growth < best_growth) {
            best_growth = growth;
            best = i;
        }
    }
    regions_[best] = unite(pending, regions_[best]);

    // Widening can create an overlap with another region, so re-merge.
    const Rect widened = regions_[best];
    regions_[best] = regions_[count_ - 1];
    --count_;
    add(widened);
    overflowed_ = true;
}

int DirtyList::total_area() const {
    int total = 0;
    for (int i = 0; i < count_; ++i) {
        total += regions_[i].area();
    }
    return total;
}

bool DirtyList::disjoint() const {
    for (int i = 0; i < count_; ++i) {
        for (int j = i + 1; j < count_; ++j) {
            if (intersects(regions_[i], regions_[j])) {
                return false;
            }
        }
    }
    return true;
}

}  // namespace lumen
