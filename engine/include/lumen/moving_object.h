// SPDX-License-Identifier: MIT
// Project LUMEN - a bounded pool of independently moving sprites.
//
// ONE REPRESENTATION, THREE EVENTUAL USERS
//
// Butterflies, the ten inhabitants and any future particle are the same thing
// to the renderer: a transparent sprite at a sub-pixel position, showing one
// frame of an atlas, needing its previous and current bounds recomposed. They
// differ only in BEHAVIOUR, which lives outside this file - a villager walks a
// route, a butterfly drifts, and neither belongs in the renderer.
//
// So there is one pool and no per-creature renderer. The assessment that led
// here (docs/architecture/MOVING_OBJECTS.md) found that a wildlife-only sprite
// path would duplicate the character renderer, which is the thing to avoid.
//
// TWO ANCHORS, DELIBERATELY SEPARATE
//
// `pivot` is where the object's position lands on its tile - the visual anchor.
// `depth_row` is the row used for depth sorting. For a walking character both
// are the feet and the distinction is invisible; for a hovering butterfly the
// pivot is the wing root and the depth row is meaningless, which is why `layer`
// exists and is compared first.
//
// The importer's `foot_anchor` serves BOTH purposes and warns when they
// conflict - it requires the anchor to sit on the sprite's lowest drawn row,
// because depth sorting uses it. That warning is correct, and this struct is
// where the two meanings are finally held apart. See
// docs/art/M1A_E06B_CONTRACT.md section 7.
//
// NO ALLOCATION, EVER
//
// The pool is fixed at compile time. A spawn that cannot be satisfied FAILS and
// says so; it does not grow. An invisible butterfly is nothing, and a heap
// allocation in the render path is forbidden.
#ifndef LUMEN_MOVING_OBJECT_H
#define LUMEN_MOVING_OBJECT_H

#include <cstdint>

#include "lumen/asset_image.h"
#include "lumen/dirty.h"
#include "lumen/geometry.h"

namespace lumen {

// Position is 8.8 fixed point in physical pixels, matching Villager in
// scene.h, so sub-pixel motion needs no floating point.
constexpr int kObjShift = 8;
constexpr int kObjOne = 1 << kObjShift;

// Draw-order classes, compared BEFORE depth. A bird is not behind a character
// merely by being higher on the screen.
enum class ObjLayer : std::uint8_t {
    kWaterBelow = 0,   // beneath an opaque water tile - needs a mask-restricted
                       // draw that does not exist yet, so unused
    kGround = 1,       // on the ground plane: low wildlife, small creatures
    kCharacter = 2,    // the inhabitants
    kAir = 3,          // flying: butterflies, birds
};

struct MovingObject {
    bool active = false;
    bool visible = true;

    std::int32_t x = 0;  // 8.8 physical pixels, the PIVOT's position
    std::int32_t y = 0;

    const AssetImage* atlas = nullptr;
    int frame = 0;      // atlas ROW
    int frame_w = 0;
    int frame_h = 0;

    // DESTINATION size in physical pixels. Zero means "the authored size",
    // which is what every unscaled sprite leaves it at - so the perspective
    // engine is opt-in per object and the unscaled path is bit-identical to
    // what it was.
    //
    // The sprite is scaled around its PIVOT, so `cur` is derived from the
    // scaled pivot offset rather than from the authored one. That is the whole
    // of anchor preservation: the ground-contact pixel lands on the same screen
    // pixel whatever the height, and the character does not bob as it walks.
    int dest_w = 0;
    int dest_h = 0;

    // Atlas COLUMN. Zero for a single-column atlas, which is every sprite the
    // diagnostics use.
    //
    // WHY THIS HAD TO BE ADDED. The compositor drew `Rect{0, frame * frame_h,
    // frame_w, frame_h}` - column 0, always - so a DIRECTIONS-ACROSS sheet
    // could not be drawn at all: a character facing left would have rendered
    // facing down. The CH02 Traveler atlas is 4 columns x 9 rows, and this is
    // the one field that makes it addressable. `draw_asset_frame()` already
    // took a source rectangle; only the caller was fixed to column zero.
    int col = 0;

    // The pivot's offset inside the frame. The object's (x, y) places THIS
    // point, so a hovering sprite can pivot about its body.
    int pivot_x = 0;
    int pivot_y = 0;

    // The row inside the frame used for depth sorting, as an offset from the
    // frame's top. For a character this is the lowest drawn row; for a flyer it
    // is not meaningful and `layer` decides instead.
    int depth_row = 0;

    ObjLayer layer = ObjLayer::kGround;
    std::uint16_t id = 0;

    // Integer bounds. `prev` is where the object was when the last update was
    // composed; `cur` is where it is now. BOTH must be recomposed, which is the
    // single most important thing about rendering a moving object and the part
    // that has been working since M0-F.
    Rect prev{};
    Rect cur{};

    // Has anything about this object's APPEARANCE changed since the last
    // begin_update()? Set when the integer bounds move, when the frame changes
    // and when visibility changes - and NOT when the position changes by less
    // than a pixel, because that produces the identical pixels.
    //
    // WITHOUT THIS, A STATIONARY SPRITE REDRAWS FOREVER. The renderer would
    // have to add `prev` unconditionally (it is the erase mechanism and must
    // never be skipped when the object did move), and for a parked object prev
    // equals cur, so its rectangle would be dirty on every single update - a
    // continuous redraw of a part of the scene that is not changing, which is
    // exactly the cost the environment's resting vegetation was engineered to
    // avoid.
    bool needs_redraw = false;

    constexpr int px() const { return x >> kObjShift; }
    constexpr int py() const { return y >> kObjShift; }
};

// Fixed at compile time. Sized for the projected workload - ten inhabitants
// plus two butterflies plus headroom - and asserted against the dirty-region
// budget in dirty.h, because two rectangles per object is what actually
// constrains it.
constexpr int kMaxMovingObjects = 16;

// TWO RECTANGLES PER OBJECT is what actually constrains the pool, so the bound
// is derived from the dirty list rather than guessed. A pool that could
// contribute more rectangles than the list can hold would make overflow -
// region widening, more work, inflated measurements - a routine condition
// instead of an alarm.
static_assert(2 * kMaxMovingObjects <= kMaxDirtyRegions,
              "the object pool can contribute more dirty rectangles than the list holds");

class MovingObjectPool {
  public:
    // Returns the slot index, or -1 when the pool is full. A caller that
    // ignores the -1 silently drops an object, which is the correct behaviour
    // for ambient wildlife and a bug for an inhabitant - so the index is
    // returned rather than a bool.
    int spawn(const AssetImage* atlas, int frame_w, int frame_h, ObjLayer layer,
              std::int32_t x88, std::int32_t y88, int pivot_x, int pivot_y,
              int depth_row);

    // Clears the slot. The object's LAST bounds remain available through
    // despawned_bounds() until the next begin_update(), because the region it
    // occupied still has to be recomposed to erase it.
    void despawn(int slot);

    // Start a new update: every active object's `prev` becomes its `cur`, and
    // the despawn list is cleared. Call once per tick, before moving anything.
    void begin_update();

    // Sub-pixel positions are accepted and stored; the object is marked for
    // redraw only when its INTEGER bounds actually move.
    void set_position(int slot, std::int32_t x88, std::int32_t y88);
    void set_frame(int slot, int frame);
    // Atlas row AND column, for a directions-across sheet. Marks the object for
    // redraw only when either actually changes.
    void set_cell(int slot, int col, int frame);

    // DESTINATION size in physical pixels; 0,0 restores the authored size.
    // Recomputes the bounds around the PIVOT, and marks the object for redraw
    // only when the displayed size actually changes - so a character standing
    // still at one depth costs nothing even with perspective enabled.
    void set_dest_size(int slot, int dest_w, int dest_h);
    void set_visible(int slot, bool on);

    // Does this object need its rectangles recomposed this update? True from a
    // spawn, a bounds change, a frame change or a visibility change; false for
    // a parked object and for sub-pixel motion that moved no pixel.
    bool needs_redraw(int slot) const {
        return slot_active(slot) && obj_[slot].needs_redraw;
    }
    // Objects marked for redraw in this update - the figure that says whether a
    // "nothing is happening" update really costs nothing.
    int redraw_count() const;

    int count() const { return count_; }
    int capacity() const { return kMaxMovingObjects; }
    const MovingObject& at(int slot) const { return obj_[slot]; }
    bool slot_active(int slot) const {
        return slot >= 0 && slot < kMaxMovingObjects && obj_[slot].active;
    }

    // Rectangles vacated by objects despawned since the last begin_update().
    int despawned_count() const { return despawned_n_; }
    const Rect& despawned_bounds(int i) const { return despawned_[i]; }

    // Active, visible slots in deterministic draw order: layer, then the depth
    // row in scene coordinates, then the spawn id. The id tiebreak is what
    // stops two objects at identical depth from swapping order between frames -
    // the same stability depth_order() provides for villagers.
    int draw_order(int* out, int max) const;

    // True when any object's bounds intersect `r` - used to decide whether a
    // region needs the sprite pass at all.
    bool intersects(const Rect& r) const;

    void clear();

  private:
    void recompute_bounds(int slot);

    MovingObject obj_[kMaxMovingObjects]{};
    Rect despawned_[kMaxMovingObjects]{};
    int despawned_n_ = 0;
    int count_ = 0;
    std::uint16_t next_id_ = 1;
};

}  // namespace lumen

#endif  // LUMEN_MOVING_OBJECT_H
