// SPDX-License-Identifier: MIT
// Project LUMEN - compose any region of the scene from the CURRENT state.
//
// THE DEFECT THIS EXISTS TO PREVENT
//
// Before this, each environmental element committed its own rectangle with a
// composer that took ONE atlas and ONE frame index:
//
//     draw background
//     draw this element's current frame
//
// Correct for that element's own rectangle, and wrong for every other region.
// Asked to recompose an arbitrary region - which is what erasing a moving
// sprite requires - it names no atlas and so draws THE STATIC BACKGROUND ONLY.
//
// A butterfly leaving a position over the animated flowers would therefore
// leave a rectangle of frozen, out-of-phase artwork behind it, correcting
// itself only when that element's phase next changed: up to 4.8 s for the pool
// and 6 s for the canopy. Measured, a 14x12 sprite overlaps an animated
// rectangle in 26.7% of its possible positions, and the single most natural
// place for a butterfly - the flowers - is one of them.
//
// THE RULE
//
//   Never restore an animated region from its static background alone while
//   that element is enabled. Compose the region COMPLETE, from the current
//   scene state, every time.
//
// That is the M0-F conclusion extended rather than revised: a dirty region was
// already composed complete, background-then-content, never
// background-then-wait-then-content. What changes is the scope of "complete" -
// from *background plus one element* to *background plus every intersecting
// element plus every intersecting sprite*.
//
// WHY THIS LIVES IN engine/
//
// It has no SDK dependency, so the host can run it. That is what makes the
// reference comparison in tests/test_scene_compositor.cpp possible: the same
// function composes one staging band on the device and the whole 480x480 scene
// on the host, and an incremental render can be compared against a full one
// pixel for pixel. Nothing about pixel correctness is left to visual
// inspection.
#ifndef LUMEN_SCENE_COMPOSITOR_H
#define LUMEN_SCENE_COMPOSITOR_H

#include <cstdint>

#include "lumen/asset_image.h"
#include "lumen/geometry.h"
#include "lumen/moving_object.h"
#include "lumen/raster.h"

namespace lumen {

// One animated environmental element, as the compositor needs to see it.
//
// Deliberately a flat description rather than a pointer into the renderer's
// state: the host tests build these by hand, and the firmware fills them in
// from its own table. Neither needs to know about the other.
struct EnvLayer {
    const AssetImage* atlas = nullptr;  // the element's frame atlas, or null
    Rect rect{};                        // where it sits on the panel
    int frame = 0;                      // its CURRENT frame, not frame 0
    bool enabled = false;

    constexpr bool drawable() const {
        return enabled && atlas != nullptr && !rect.empty();
    }
};

// Everything the compositor needs to reproduce any region of the scene.
struct SceneState {
    const AssetImage* background = nullptr;
    const EnvLayer* env = nullptr;
    int env_count = 0;
    const MovingObjectPool* objects = nullptr;  // optional

    // Foreground occlusion is NOT IMPLEMENTED. The importer emits a packed
    // one-bit-per-pixel mask (`occlusion_mask`), no renderer has ever read one,
    // and no candidate supplies one. The hook is named here so the composition
    // order is documented and the extension point is obvious - and so nobody
    // concludes from its absence that sprites are correctly occluded.
    //
    // While this is null, DIAGNOSTIC SPRITES RENDER IN FRONT OF ALL SCENERY.
    const AssetImage* occlusion = nullptr;
};

// Compose `region` complete into `dst`, from the current scene state.
//
// `dst` may be the framebuffer or a staging band; `Surface` carries its own
// scene origin, so the identical call produces identical pixels either way.
// The region is clipped to the surface, so a partially off-screen sprite or a
// region hanging off an edge is handled here rather than by every caller.
//
// Order, exactly:
//   1. the static background
//   2. every ENABLED environmental layer intersecting the region, at its
//      CURRENT frame, in layer-array order
//   3. every ACTIVE, VISIBLE moving object intersecting the region, in
//      deterministic draw order, with transparency
//   4. foreground occlusion - NOT IMPLEMENTED, see SceneState::occlusion
//
// Returns the rectangle actually touched, empty when nothing was.
Rect compose_region(Surface& dst, const Rect& region, const SceneState& st);

// How many environmental layers intersect `region`. Exposed because it is the
// figure that decides whether a region is cheap or expensive, and because the
// measured distribution - 73.3% of sprite positions touch none, 24.6% one,
// 2.1% two, none three - is worth being able to assert.
int env_layers_intersecting(const Rect& region, const EnvLayer* env, int env_count);

}  // namespace lumen

#endif  // LUMEN_SCENE_COMPOSITOR_H
