// SPDX-License-Identifier: MIT
// Project LUMEN - bounded dirty-region accumulation and merging.
//
// WHY MERGING IS NOT OPTIONAL
//
// A localized update writes a set of rectangles. If two of those rectangles
// overlap and are composed independently, the overlap is written twice - and
// between the two writes the framebuffer holds whatever the first one left
// there. For a region composed complete (background plus every object
// intersecting it) the second write produces the same pixels, so the end state
// is correct; but the panel is being scanned out continuously, so "the end
// state is correct" is not the property that matters. The region must be written
// once, from a single complete composition.
//
// Merging also bounds the work: three sprites whose rectangles overlap become
// one region, composed once, instead of three regions composed three times with
// the shared pixels paid for repeatedly.
//
// The merge is deliberately a union-to-bounding-box, not an exact set
// difference. A bounding box can be larger than the true dirty area - two
// diagonal sprites merge into a box containing clean pixels between them - but
// recomposing a clean pixel to its current value is harmless, whereas an exact
// region algebra (splitting rectangles into non-overlapping spans) is where
// off-by-one seams come from. Seams are the artefact this whole investigation
// exists to eliminate, so the simpler primitive wins.
#ifndef LUMEN_DIRTY_H
#define LUMEN_DIRTY_H

#include "lumen/geometry.h"

namespace lumen {

// Maximum regions tracked in one update. Fixed at compile time - there is no
// allocation anywhere in the render path.
//
// Ten characters contribute a previous and a current rectangle each, plus the
// pond and the smoke column: 22 before merging. Sized for that, because
// overflow is handled by WIDENING a region - which is correct but does more
// work, and a benchmark that silently did more work than a well-sized list
// would is a benchmark that measures the wrong thing.
constexpr int kMaxDirtyRegions = 24;

// An accumulate-and-merge list of rectangles.
//
// add() merges the new rectangle into any existing one it overlaps, and keeps
// merging transitively: adding a rectangle that bridges two existing ones
// collapses all three into a single region. That transitive step is the part
// that is easy to get wrong and is tested directly.
//
// If the list is full, add() unites the new rectangle with the existing region
// whose union grows the total area least. That degrades gracefully - the update
// gets larger, never incorrect - rather than silently dropping a region, which
// would leave a sprite un-erased.
class DirtyList {
  public:
    void clear() { count_ = 0; overflowed_ = false; }

    // Add a rectangle. Empty rectangles are ignored.
    void add(const Rect& r);

    int count() const { return count_; }
    const Rect& at(int i) const { return regions_[i]; }

    // True if the list ran out of slots and had to widen an existing region.
    // Reported in diagnostics: it means the update is bigger than designed, and
    // for a scene this size it should never happen.
    bool overflowed() const { return overflowed_; }

    // Total area of all regions, in the units the rectangles are expressed in.
    int total_area() const;

    // True if no two regions overlap. The invariant add() maintains; asserted by
    // the tests after randomised insertion orders.
    bool disjoint() const;

  private:
    Rect regions_[kMaxDirtyRegions]{};
    int count_ = 0;
    bool overflowed_ = false;
};

// Do two rectangles share at least one pixel?
bool intersects(const Rect& a, const Rect& b);

}  // namespace lumen

#endif  // LUMEN_DIRTY_H
