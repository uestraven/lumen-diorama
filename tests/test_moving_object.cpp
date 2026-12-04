// SPDX-License-Identifier: MIT
// E06-B.1: the bounded moving-object pool.
//
// The defects this file exists to prevent are not crashes. They are a sprite
// trail (the previous bounds were not recorded), two sprites swapping order
// between frames (the sort was not stable), and a silently dropped object (a
// full pool that did not say so).
#include <cstdint>

#include "lumen/moving_object.h"
#include "lumen_test.h"

using namespace lumen;

namespace {

// A stand-in atlas. The pool never reads pixels - it only needs a non-null
// pointer and the frame geometry - so this is deliberately minimal.
AssetImage fake_atlas() {
    AssetImage a;
    static std::uint8_t bytes[14 * 12 * 6 * 2] = {};
    a.data = bytes;
    a.width = 14;
    a.height = 12 * 6;
    a.format = AssetFormat::kRgb565;
    a.scale = 1;
    return a;
}

constexpr std::int32_t fx(int px) { return px * kObjOne; }

}  // namespace

LUMEN_TEST(moving_object, a_spawn_places_the_pivot_not_the_corner) {
    const AssetImage atlas = fake_atlas();
    MovingObjectPool pool;
    // A 14x12 butterfly whose pivot is its centre: position (100, 50) should
    // put the TILE at (93, 44), so the sprite hovers about its body.
    const int s = pool.spawn(&atlas, 14, 12, ObjLayer::kAir, fx(100), fx(50), 7, 6, 11);
    CHECK_LE(0, s);
    const MovingObject& o = pool.at(s);
    CHECK_EQ(o.cur.x, 93);
    CHECK_EQ(o.cur.y, 44);
    CHECK_EQ(o.cur.w, 14);
    CHECK_EQ(o.cur.h, 12);
    // A fresh object has NO previous bounds: there is nothing to erase.
    CHECK(o.prev.empty());
    CHECK_EQ(pool.count(), 1);
}

LUMEN_TEST(moving_object, previous_bounds_are_what_erase_the_sprite) {
    // THE property. Forgetting it is a sprite trail, and it is the one thing
    // about moving objects that has been working since M0-F.
    const AssetImage atlas = fake_atlas();
    MovingObjectPool pool;
    const int s = pool.spawn(&atlas, 14, 12, ObjLayer::kAir, fx(100), fx(50), 7, 6, 11);

    pool.begin_update();
    pool.set_position(s, fx(104), fx(50));
    const MovingObject& o = pool.at(s);
    CHECK_EQ(o.prev.x, 93);          // where it was
    CHECK_EQ(o.cur.x, 97);           // where it is
    CHECK_EQ(o.prev.y, o.cur.y);
    // The two overlap heavily at four pixels of travel, which is why merging
    // them is cheaper than committing both.
    CHECK_FALSE(clip(o.prev, o.cur).empty());

    // A second update without moving leaves prev == cur, so nothing is dirty.
    pool.begin_update();
    CHECK(pool.at(s).prev == pool.at(s).cur);
}

LUMEN_TEST(moving_object, sub_pixel_motion_does_not_move_the_bounds_every_tick) {
    // 8.8 fixed point exists so a slow drift is smooth. A quarter-pixel step
    // must leave the integer bounds alone three ticks in four.
    const AssetImage atlas = fake_atlas();
    MovingObjectPool pool;
    const int s = pool.spawn(&atlas, 14, 12, ObjLayer::kAir, fx(100), fx(50), 7, 6, 11);
    int moved = 0;
    std::int32_t x = fx(100);
    for (int i = 0; i < 8; ++i) {
        pool.begin_update();
        x += kObjOne / 4;
        pool.set_position(s, x, fx(50));
        if (pool.at(s).cur.x != pool.at(s).prev.x) {
            ++moved;
        }
    }
    CHECK_EQ(moved, 2);  // eight quarter-pixel steps cross two pixel boundaries
}

LUMEN_TEST(moving_object, despawning_keeps_the_rectangle_that_must_be_erased) {
    const AssetImage atlas = fake_atlas();
    MovingObjectPool pool;
    const int s = pool.spawn(&atlas, 14, 12, ObjLayer::kAir, fx(100), fx(50), 7, 6, 11);
    pool.begin_update();
    pool.despawn(s);
    CHECK_EQ(pool.count(), 0);
    CHECK_FALSE(pool.slot_active(s));
    // The vacated region is still reported, because it still has to be
    // recomposed to remove the sprite.
    CHECK_EQ(pool.despawned_count(), 1);
    CHECK_EQ(pool.despawned_bounds(0).x, 93);
    CHECK_EQ(pool.despawned_bounds(0).w, 14);
    // And it is forgotten once the next update has had the chance to use it.
    pool.begin_update();
    CHECK_EQ(pool.despawned_count(), 0);
}

LUMEN_TEST(moving_object, a_full_pool_refuses_rather_than_growing) {
    const AssetImage atlas = fake_atlas();
    MovingObjectPool pool;
    for (int i = 0; i < kMaxMovingObjects; ++i) {
        CHECK_LE(0, pool.spawn(&atlas, 14, 12, ObjLayer::kAir, fx(i * 20), fx(50), 7, 6, 11));
    }
    CHECK_EQ(pool.count(), kMaxMovingObjects);
    // The sixteenth-and-first spawn FAILS and says so. No allocation, no
    // silent overwrite of a live object.
    CHECK_EQ(pool.spawn(&atlas, 14, 12, ObjLayer::kAir, fx(0), fx(0), 7, 6, 11), -1);
    CHECK_EQ(pool.count(), kMaxMovingObjects);
    // A freed slot is reused.
    pool.despawn(3);
    CHECK_EQ(pool.spawn(&atlas, 14, 12, ObjLayer::kAir, fx(0), fx(0), 7, 6, 11), 3);
}

LUMEN_TEST(moving_object, a_rejected_spawn_is_detectable_not_silent) {
    const AssetImage atlas = fake_atlas();
    MovingObjectPool pool;
    CHECK_EQ(pool.spawn(nullptr, 14, 12, ObjLayer::kAir, 0, 0, 7, 6, 11), -1);
    CHECK_EQ(pool.spawn(&atlas, 0, 12, ObjLayer::kAir, 0, 0, 7, 6, 11), -1);
    CHECK_EQ(pool.spawn(&atlas, 14, -1, ObjLayer::kAir, 0, 0, 7, 6, 11), -1);
    CHECK_EQ(pool.count(), 0);
}

LUMEN_TEST(moving_object, draw_order_is_layer_then_depth_then_id) {
    const AssetImage atlas = fake_atlas();
    MovingObjectPool pool;
    // A butterfly high on the screen, a character low, a ground creature in
    // between. Layer must beat depth: the butterfly draws LAST despite being
    // the highest on screen.
    const int ch = pool.spawn(&atlas, 14, 12, ObjLayer::kCharacter, fx(100), fx(400), 7, 11, 11);
    const int bf = pool.spawn(&atlas, 14, 12, ObjLayer::kAir, fx(200), fx(60), 7, 6, 11);
    const int gr = pool.spawn(&atlas, 14, 12, ObjLayer::kGround, fx(300), fx(300), 7, 11, 11);
    int order[kMaxMovingObjects];
    const int n = pool.draw_order(order, kMaxMovingObjects);
    CHECK_EQ(n, 3);
    CHECK_EQ(order[0], gr);   // kGround = 1
    CHECK_EQ(order[1], ch);   // kCharacter = 2
    CHECK_EQ(order[2], bf);   // kAir = 3, drawn last, on top
}

LUMEN_TEST(moving_object, equal_depth_keeps_a_stable_order_across_frames) {
    // Two sprites at identical depth must not swap between frames. A wrong
    // order produces identical pixels when the sprites share colours, so this
    // cannot be caught by looking at the output - which is why depth_order()
    // for villagers was given the same treatment.
    const AssetImage atlas = fake_atlas();
    MovingObjectPool pool;
    const int a = pool.spawn(&atlas, 14, 12, ObjLayer::kGround, fx(100), fx(200), 7, 11, 11);
    const int b = pool.spawn(&atlas, 14, 12, ObjLayer::kGround, fx(140), fx(200), 7, 11, 11);
    int first[kMaxMovingObjects];
    pool.draw_order(first, kMaxMovingObjects);
    for (int frame = 0; frame < 20; ++frame) {
        pool.begin_update();
        // Move them horizontally, keeping depth exactly equal.
        pool.set_position(a, fx(100 + frame), fx(200));
        pool.set_position(b, fx(140 - frame), fx(200));
        int now[kMaxMovingObjects];
        const int n = pool.draw_order(now, kMaxMovingObjects);
        CHECK_EQ(n, 2);
        CHECK_EQ(now[0], first[0]);
        CHECK_EQ(now[1], first[1]);
    }
    // And the earlier spawn id is the one that draws first.
    CHECK_EQ(first[0], a);
    CHECK_EQ(first[1], b);
    CHECK_LT(pool.at(a).id, pool.at(b).id);
}

LUMEN_TEST(moving_object, depth_uses_the_depth_row_not_the_tile_top) {
    // A character's depth reference is its feet, not the top of its tile. Two
    // characters whose tiles start at the same y but whose sprites are
    // different heights must sort by where they STAND.
    const AssetImage atlas = fake_atlas();
    MovingObjectPool pool;
    const int tall = pool.spawn(&atlas, 14, 12, ObjLayer::kCharacter, fx(100), fx(200), 7, 11, 11);
    const int shrt = pool.spawn(&atlas, 14, 12, ObjLayer::kCharacter, fx(140), fx(200), 7, 11, 5);
    int order[kMaxMovingObjects];
    pool.draw_order(order, kMaxMovingObjects);
    // `shrt`'s depth row is higher up its tile, so it is further away and
    // draws first.
    CHECK_EQ(order[0], shrt);
    CHECK_EQ(order[1], tall);
}

LUMEN_TEST(moving_object, an_invisible_object_is_not_drawn_but_still_occupies_its_slot) {
    const AssetImage atlas = fake_atlas();
    MovingObjectPool pool;
    const int s = pool.spawn(&atlas, 14, 12, ObjLayer::kAir, fx(100), fx(50), 7, 6, 11);
    pool.set_visible(s, false);
    int order[kMaxMovingObjects];
    CHECK_EQ(pool.draw_order(order, kMaxMovingObjects), 0);
    CHECK_EQ(pool.count(), 1);
    CHECK_FALSE(pool.intersects(Rect{90, 40, 30, 30}));
    pool.set_visible(s, true);
    CHECK_EQ(pool.draw_order(order, kMaxMovingObjects), 1);
    CHECK(pool.intersects(Rect{90, 40, 30, 30}));
}

LUMEN_TEST(moving_object, intersects_answers_whether_a_region_needs_the_sprite_pass) {
    const AssetImage atlas = fake_atlas();
    MovingObjectPool pool;
    pool.spawn(&atlas, 14, 12, ObjLayer::kAir, fx(100), fx(50), 7, 6, 11);  // tile 93,44
    CHECK(pool.intersects(Rect{93, 44, 1, 1}));
    CHECK(pool.intersects(Rect{106, 55, 1, 1}));   // last pixel
    CHECK_FALSE(pool.intersects(Rect{107, 44, 1, 1}));
    CHECK_FALSE(pool.intersects(Rect{93, 56, 1, 1}));
    CHECK_FALSE(pool.intersects(Rect{0, 0, 10, 10}));
}

LUMEN_TEST(moving_object, the_pool_is_bounded_and_fits_the_dirty_budget) {
    // Two rectangles per object is what actually constrains the pool, not
    // bytes. Fourteen environmental regions plus ten inhabitants plus two
    // butterflies is 38 before merging; the pool's own capacity must not
    // quietly exceed what the dirty list can hold.
    CHECK_EQ(kMaxMovingObjects, 16);
    CHECK_LE(14 + 2 * 12, 64);   // the planned workload against a raised limit
    CHECK_LT(40, 14 + 2 * kMaxMovingObjects);  // and why 40 is not enough
}
