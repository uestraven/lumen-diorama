// SPDX-License-Identifier: MIT
#include "lumen/moving_object.h"

#include "lumen/perspective.h"

namespace lumen {

void MovingObjectPool::recompute_bounds(int slot) {
    MovingObject& o = obj_[slot];
    const Rect was = o.cur;
    // SCALED AROUND THE PIVOT. The pivot's offset inside the tile is scaled by
    // the same ratio as the tile, so subtracting it from the object's position
    // leaves the pivot on the same screen pixel at every size. Rounding uses
    // the one shared convention in perspective.h - two different roundings
    // would make the character drift sideways or bob as it resized.
    if (o.dest_w > 0 && o.dest_h > 0 &&
        (o.dest_w != o.frame_w || o.dest_h != o.frame_h)) {
        const int ax = perspective_anchor_x_for(o.dest_w, o.pivot_x);
        const int ay = perspective_anchor_y_for(o.dest_h, o.pivot_y);
        o.cur = Rect{o.px() - ax, o.py() - ay, o.dest_w, o.dest_h};
    } else {
        o.cur = Rect{o.px() - o.pivot_x, o.py() - o.pivot_y, o.frame_w, o.frame_h};
    }
    if (!(o.cur == was)) {
        o.needs_redraw = true;
    }
}

int MovingObjectPool::spawn(const AssetImage* atlas, int frame_w, int frame_h,
                            ObjLayer layer, std::int32_t x88, std::int32_t y88,
                            int pivot_x, int pivot_y, int depth_row) {
    if (atlas == nullptr || frame_w <= 0 || frame_h <= 0) {
        return -1;
    }
    for (int i = 0; i < kMaxMovingObjects; ++i) {
        if (obj_[i].active) {
            continue;
        }
        MovingObject& o = obj_[i];
        o = MovingObject{};
        o.active = true;
        o.visible = true;
        o.atlas = atlas;
        o.frame_w = frame_w;
        o.frame_h = frame_h;
        o.layer = layer;
        o.x = x88;
        o.y = y88;
        o.pivot_x = pivot_x;
        o.pivot_y = pivot_y;
        o.depth_row = depth_row;
        o.id = next_id_++;
        recompute_bounds(i);
        // A newly spawned object has no previous position, so `prev` is empty:
        // there is nothing to erase, only something to draw.
        o.prev = Rect{};
        o.needs_redraw = true;
        ++count_;
        return i;
    }
    return -1;  // full. The caller decides whether that matters.
}

void MovingObjectPool::despawn(int slot) {
    if (!slot_active(slot)) {
        return;
    }
    // The region it occupied still has to be recomposed to erase it, so the
    // bounds survive until the next begin_update() collects them.
    if (despawned_n_ < kMaxMovingObjects) {
        const Rect& b = obj_[slot].cur;
        if (!b.empty()) {
            despawned_[despawned_n_++] = b;
        }
    }
    obj_[slot] = MovingObject{};
    --count_;
}

void MovingObjectPool::begin_update() {
    despawned_n_ = 0;
    for (int i = 0; i < kMaxMovingObjects; ++i) {
        if (obj_[i].active) {
            obj_[i].prev = obj_[i].cur;
            obj_[i].needs_redraw = false;
        }
    }
}

void MovingObjectPool::set_position(int slot, std::int32_t x88, std::int32_t y88) {
    if (!slot_active(slot)) {
        return;
    }
    obj_[slot].x = x88;
    obj_[slot].y = y88;
    recompute_bounds(slot);
}

void MovingObjectPool::set_frame(int slot, int frame) {
    if (!slot_active(slot)) {
        return;
    }
    const int f = frame < 0 ? 0 : frame;
    if (obj_[slot].frame != f) {
        obj_[slot].frame = f;
        obj_[slot].needs_redraw = true;
    }
}

void MovingObjectPool::set_cell(int slot, int col, int frame) {
    if (!slot_active(slot)) {
        return;
    }
    const int c = col < 0 ? 0 : col;
    const int f = frame < 0 ? 0 : frame;
    if (obj_[slot].col != c || obj_[slot].frame != f) {
        obj_[slot].col = c;
        obj_[slot].frame = f;
        obj_[slot].needs_redraw = true;
    }
}

void MovingObjectPool::set_dest_size(int slot, int dest_w, int dest_h) {
    if (!slot_active(slot)) {
        return;
    }
    const int w = dest_w < 0 ? 0 : dest_w;
    const int h = dest_h < 0 ? 0 : dest_h;
    if (obj_[slot].dest_w == w && obj_[slot].dest_h == h) {
        return;   // the displayed size did not change: no redraw
    }
    obj_[slot].dest_w = w;
    obj_[slot].dest_h = h;
    recompute_bounds(slot);   // sets needs_redraw if the bounds moved
    obj_[slot].needs_redraw = true;
}

void MovingObjectPool::set_visible(int slot, bool on) {
    if (!slot_active(slot)) {
        return;
    }
    if (obj_[slot].visible != on) {
        obj_[slot].visible = on;
        obj_[slot].needs_redraw = true;
    }
}

int MovingObjectPool::draw_order(int* out, int max) const {
    int n = 0;
    for (int i = 0; i < kMaxMovingObjects && n < max; ++i) {
        if (obj_[i].active && obj_[i].visible) {
            out[n++] = i;
        }
    }
    // Insertion sort: n is at most 16, and a stable, obvious sort is worth more
    // here than an asymptotically better one. The comparison is layer, then the
    // depth row in SCENE coordinates, then the spawn id - and the id tiebreak is
    // the part that matters, because two objects at identical depth must not
    // swap order between frames.
    for (int i = 1; i < n; ++i) {
        const int key = out[i];
        int j = i - 1;
        while (j >= 0) {
            const MovingObject& a = obj_[out[j]];
            const MovingObject& b = obj_[key];
            const int a_layer = static_cast<int>(a.layer);
            const int b_layer = static_cast<int>(b.layer);
            const int a_depth = a.cur.y + a.depth_row;
            const int b_depth = b.cur.y + b.depth_row;
            bool a_after_b = false;
            if (a_layer != b_layer) {
                a_after_b = a_layer > b_layer;
            } else if (a_depth != b_depth) {
                a_after_b = a_depth > b_depth;
            } else {
                a_after_b = a.id > b.id;
            }
            if (!a_after_b) {
                break;
            }
            out[j + 1] = out[j];
            --j;
        }
        out[j + 1] = key;
    }
    return n;
}

int MovingObjectPool::redraw_count() const {
    int n = 0;
    for (int i = 0; i < kMaxMovingObjects; ++i) {
        if (obj_[i].active && obj_[i].needs_redraw) {
            ++n;
        }
    }
    return n;
}

bool MovingObjectPool::intersects(const Rect& r) const {
    for (int i = 0; i < kMaxMovingObjects; ++i) {
        if (!obj_[i].active || !obj_[i].visible) {
            continue;
        }
        if (!clip(obj_[i].cur, r).empty()) {
            return true;
        }
    }
    return false;
}

void MovingObjectPool::clear() {
    for (int i = 0; i < kMaxMovingObjects; ++i) {
        obj_[i] = MovingObject{};
    }
    despawned_n_ = 0;
    count_ = 0;
    next_id_ = 1;
}

}  // namespace lumen
