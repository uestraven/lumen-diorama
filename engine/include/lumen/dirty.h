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
// Ten characters contribute 22 rectangles before merging - a previous and a
// current position each, plus water and smoke. Five environmental elements add
// seven more, which is 27 against the old limit of 24: overflow is handled by
// WIDENING a region, which is correct but does more work, and a renderer that
// silently does more work than a well-sized list would is what this constant
// was raised from 12 to 24 to avoid in the first place.
//
// 40 costs 16 bytes per entry: DirtyList grows from 392 to 648 bytes. The
// increase lands on the STACK rather than in static SRAM, because the only
// instance in the firmware is a local in visual_tick() - core-0 stack
// high-water was 1,776 bytes of 8,192, so +256 takes it to roughly 2,032.
// Static SRAM and the 16 KiB reserve are untouched.
// Approved by the owner, 2026-12-03. docs/art/M1A_ENVIRONMENT_CONTRACT.md §4d.
//
// 40 -> 64, E06-B.1 §7, risk R38. WHY 64 AND NOT MORE
//
// Once moving objects share this list the arithmetic is no longer about
// characters alone. Each moving object contributes TWO rectangles - where it
// was and where it is - and a despawn contributes a third. With fourteen
// environmental elements and the pool bounded at kMaxMovingObjects = 16:
//
//     14 elements + 16 x 2 object rectangles              = 46
//     worst case, every object despawning in one update   = 14 + 16 = 30
//     the two cannot coincide: a despawned object has no current position
//
// So 46 is the ceiling the pool can actually produce, and 40 is below it. 64
// clears it with headroom for the element count to grow without this constant
// being revisited, which is the mistake made twice already (12 -> 24 -> 40).
//
// Cost: 16 bytes per entry, so DirtyList grows from 648 to 1,032 bytes -
// +384 bytes, again on the STACK, because every instance in the firmware is a
// local (one in visual_tick(), one in env_tick(), and they are not live at the
// same time). Measured core-0 high-water with fourteen elements was 2,240 B of
// 8,192; this projects 2,624 B, 32.0%. Static SRAM and the 16 KiB reserve are
// untouched. THE PROJECTION IS ARITHMETIC - the figure must be re-measured on
// hardware with `memory`.
//
// Overflow remains non-corrupting: add() widens an existing region rather than
// dropping one, so an over-full update is LARGER, never wrong. It is also
// detectable - overflowed() is reported through EnvStats::dirty_overflows -
// because an update that silently did more work than a well-sized list would
// is an update that invalidates every measurement taken from it.
constexpr int kMaxDirtyRegions = 64;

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
