// SPDX-License-Identifier: MIT
#include "lumen/scene_compositor.h"

namespace lumen {

int env_layers_intersecting(const Rect& region, const EnvLayer* env, int env_count) {
    if (env == nullptr) {
        return 0;
    }
    int n = 0;
    for (int i = 0; i < env_count; ++i) {
        if (env[i].drawable() && !clip(env[i].rect, region).empty()) {
            ++n;
        }
    }
    return n;
}

Rect compose_region(Surface& dst, const Rect& region, const SceneState& st) {
    const Rect target = clip(region, dst.bounds());
    if (target.empty() || st.background == nullptr) {
        return Rect{};
    }

    // Clip once, for the whole composition. Every primitive below then writes
    // only inside the region, so a sprite hanging off the region's edge, or off
    // the panel, costs a clipped blit rather than a special case.
    const Rect saved = dst.set_clip(target);

    // 1. The static background. Always, and first.
    //
    // For a region fully covered by an opaque environmental tile this is
    // redundant - but a staging band is not cleared before composition, and
    // depending on the artwork to cover every pixel is a property of the art
    // rather than of the code. It also makes "no element here" and "an element
    // here" the same path.
    draw_asset_region(dst, *st.background, target);

    // 2. Every enabled environmental layer intersecting the region, at its
    //    CURRENT frame. This is the step whose absence was the defect.
    for (int i = 0; i < st.env_count; ++i) {
        const EnvLayer& e = st.env[i];
        if (!e.drawable()) {
            continue;
        }
        if (clip(e.rect, target).empty()) {
            continue;
        }
        const int fh = e.rect.h;
        draw_asset_frame(dst, *e.atlas, Rect{0, e.frame * fh, e.rect.w, fh},
                         e.rect.x, e.rect.y);
    }

    // 3. Moving sprites, in deterministic draw order, with transparency.
    if (st.objects != nullptr) {
        int order[kMaxMovingObjects];
        const int n = st.objects->draw_order(order, kMaxMovingObjects);
        for (int k = 0; k < n; ++k) {
            const MovingObject& o = st.objects->at(order[k]);
            if (o.atlas == nullptr || clip(o.cur, target).empty()) {
                continue;
            }
            // COLUMN as well as row. A directions-across sheet selects the
            // facing with the column and the gait with the row; hardcoding
            // column 0 here would have rendered every character facing down.
            const Rect src{o.col * o.frame_w, o.frame * o.frame_h,
                           o.frame_w, o.frame_h};
            if (o.dest_w > 0 && o.dest_h > 0 &&
                (o.dest_w != o.frame_w || o.dest_h != o.frame_h)) {
                // PERSPECTIVE. `o.cur` already holds the scaled bounds,
                // positioned around the pivot, so the destination rectangle is
                // simply the object's bounds - and the clip established above
                // means a staging band samples only its own slice.
                draw_asset_frame_scaled(dst, *o.atlas, src, o.cur);
            } else {
                draw_asset_frame(dst, *o.atlas, src, o.cur.x, o.cur.y);
            }
        }
    }

    // 4. Foreground occlusion - NOT IMPLEMENTED. See SceneState::occlusion.
    //    Sprites therefore draw in front of all scenery.

    dst.set_clip(saved);
    return target;
}

}  // namespace lumen
