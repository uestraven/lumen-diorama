// SPDX-License-Identifier: MIT
// Project LUMEN - the geometry and the copy used by a staged region update.
//
// These two pieces live in the engine, not the firmware, because they are the
// parts that can be wrong in a way only a test will catch: an off-by-one in the
// band split leaves an unwritten row, and an off-by-one in the copy writes
// outside the region. Both produce exactly the kind of seam this investigation
// is trying to eliminate.
//
// The firmware wraps them with the parts that cannot be host-tested - the
// staging buffer itself, the microsecond timing and the scanout position - but
// the arithmetic the panel actually depends on is the arithmetic the tests
// exercise.
#ifndef LUMEN_STAGED_UPDATE_H
#define LUMEN_STAGED_UPDATE_H

#include "lumen/geometry.h"
#include "lumen/raster.h"

namespace lumen {

// How many bands a region splits into, given a band height in LOGICAL rows.
// Returns 0 for an empty region or a non-positive band height.
int band_count(const Rect& logical_region, int band_logical_rows);

// Band `i` of `logical_region`, in logical coordinates. The last band is short
// when the region's height is not a multiple of the band height. Returns an
// empty rectangle for an out-of-range index.
Rect band_logical_rect(const Rect& logical_region, int band_logical_rows, int i);

// Copy `physical` from `src` to `dst`. Both surfaces are addressed in scene
// coordinates, so a staging surface with a non-zero origin copies to the right
// place in the framebuffer without the caller translating anything.
//
// The rectangle is clipped against both surfaces' bounds, so a partly
// out-of-range request copies the overlap and nothing else. Clip rectangles are
// deliberately ignored: this is a copy of finished pixels, not a drawing
// operation, and the clip has already done its work during composition.
void blit_region(Surface& dst, const Surface& src, const Rect& physical);

}  // namespace lumen

#endif  // LUMEN_STAGED_UPDATE_H
