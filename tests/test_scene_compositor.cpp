// SPDX-License-Identifier: MIT
// E06-B.1: the shared compositor, and the incremental renderer that drives it.
//
// WHAT THIS FILE PROVES, AND WHAT IT DOES NOT
//
// `compose_region()` can produce any region of the scene from the current
// state. Apply it to the WHOLE screen and you have the scene as it should look;
// apply it to a set of dirty rectangles and you have what the renderer actually
// does. Those two must agree pixel for pixel, always.
//
// So the central test here is not "does the compositor draw a sprite" - it is
// "does the DIRTY-REGION BOOKKEEPING ever miss a pixel". That is the defect
// class that matters: a stale animated background, a sprite trail, a region
// forgotten when two things changed at once. Comparing incremental against full
// catches all of them and cannot be fooled by a plausible-looking frame.
//
// It does NOT prove the compositor against an independent implementation - both
// sides call the same function, deliberately, because that is what makes the
// comparison a bookkeeping test. The compositor's own behaviour (transparency,
// order, clipping, which frame) is asserted directly in the first group below.
#include <cstdint>
#include <vector>

#include "lumen/character_walk.h"
#include "lumen/dirty.h"
#include "lumen/perspective.h"
#include "lumen/moving_object.h"
#include "lumen/scene_compositor.h"
#include "lumen_test.h"

using namespace lumen;

namespace {

constexpr int kW = kPhysicalWidth;
constexpr int kH = kPhysicalHeight;
constexpr Rgb565 kNever = 0x0001;  // a value nothing legitimately writes

// A framebuffer-sized surface.
struct Frame {
    std::vector<Rgb565> px;
    Surface s;
    explicit Frame(Rgb565 fill = kNever)
        : px(static_cast<std::size_t>(kW) * kH, fill) {
        s.pixels = px.data();
        s.w = kW;
        s.h = kH;
        s.stride = kW;
    }
    Rgb565 at(int x, int y) const {
        return px[static_cast<std::size_t>(y) * kW + static_cast<std::size_t>(x)];
    }
    bool operator==(const Frame& o) const { return px == o.px; }
};

// A background whose every pixel encodes its own coordinates, so a pixel
// restored from the wrong place is a specific wrong number rather than
// "something looks off".
struct Bg {
    std::vector<std::uint8_t> bytes;
    AssetImage img;
    Bg() : bytes(static_cast<std::size_t>(kW) * kH * 2) {
        for (int y = 0; y < kH; ++y) {
            for (int x = 0; x < kW; ++x) {
                const Rgb565 v = expected(x, y);
                const std::size_t i = (static_cast<std::size_t>(y) * kW + x) * 2;
                bytes[i] = static_cast<std::uint8_t>(v & 0xFF);
                bytes[i + 1] = static_cast<std::uint8_t>(v >> 8);
            }
        }
        img.data = bytes.data();
        img.width = kW;
        img.height = kH;
        img.format = AssetFormat::kRgb565;
        img.scale = 1;
    }
    static Rgb565 expected(int x, int y) {
        return static_cast<Rgb565>((((x * 31 + y * 17) & 0x7FFE) | 0x8000));
    }
};

// An RGB565 frame atlas standing in for an environmental element. Every pixel
// encodes (frame, x, y), so a region drawn from the WRONG FRAME is detectable -
// which is the whole point of this file.
struct EnvAtlas {
    std::vector<std::uint8_t> bytes;
    AssetImage img;
    int fw, fh, frames;
    EnvAtlas(int w, int h, int n) : fw(w), fh(h), frames(n) {
        bytes.resize(static_cast<std::size_t>(w) * h * n * 2);
        for (int f = 0; f < n; ++f) {
            for (int y = 0; y < h; ++y) {
                for (int x = 0; x < w; ++x) {
                    const Rgb565 v = expected(f, x, y);
                    const std::size_t i =
                        ((static_cast<std::size_t>(f) * h + y) * w + x) * 2;
                    bytes[i] = static_cast<std::uint8_t>(v & 0xFF);
                    bytes[i + 1] = static_cast<std::uint8_t>(v >> 8);
                }
            }
        }
        img.data = bytes.data();
        img.width = w;
        img.height = h * n;
        img.format = AssetFormat::kRgb565;
        img.scale = 1;
    }
    static Rgb565 expected(int f, int x, int y) {
        return static_cast<Rgb565>(0x1000 | ((f * 601 + x * 13 + y * 7) & 0x0FFF));
    }
};

// An INDEXED sprite with a transparency key, which is what a butterfly will be.
// Palette entry 0 is the key; the body is a solid shape so coverage is easy to
// assert.
struct Sprite {
    std::vector<std::uint8_t> idx;
    std::vector<Rgb565> pal;
    AssetImage img;
    int fw, fh, frames;
    Sprite(int w, int h, int n, int inset = 2) : fw(w), fh(h), frames(n) {
        idx.resize(static_cast<std::size_t>(w) * h * n, 0);
        pal = {0x0000, 0xF81F, 0x07E0, 0x001F, 0xFFE0, 0xF800, 0x07FF};
        for (int f = 0; f < n; ++f) {
            for (int y = 0; y < h; ++y) {
                for (int x = 0; x < w; ++x) {
                    // Opaque in a central block that shifts with the frame, so
                    // a frame change alters the pixels without moving the tile.
                    const bool body = x >= inset && x < w - inset &&
                                      y >= inset + (f % 2) && y < h - inset;
                    idx[(static_cast<std::size_t>(f) * h + y) * w + x] =
                        body ? static_cast<std::uint8_t>(1 + (f % 6)) : 0;
                }
            }
        }
        img.data = idx.data();
        img.width = w;
        img.height = h * n;
        img.format = AssetFormat::kIndexed8;
        img.palette = pal.data();
        img.palette_size = static_cast<int>(pal.size());
        img.transparent_index = 0;
        img.scale = 1;
    }
};

// A DIRECTIONS-ACROSS sheet: 4 columns x 9 rows, like the CH02 Traveler's
// 128x432 atlas. Every pixel encodes (col, row, x, y), so a frame drawn from
// the wrong COLUMN - a character facing the wrong way - is a specific wrong
// number rather than something that merely looks odd.
struct Sheet {
    std::vector<std::uint8_t> idx;
    std::vector<Rgb565> pal;
    AssetImage img;
    int fw, fh, cols, rows;
    Sheet(int w, int h, int c, int r) : fw(w), fh(h), cols(c), rows(r) {
        idx.resize(static_cast<std::size_t>(w) * c * h * r, 0);
        // 1 + (col*rows + row) % 60 distinct non-key entries.
        pal.resize(64);
        pal[0] = 0x0000;
        for (std::size_t i = 1; i < pal.size(); ++i) {
            pal[i] = static_cast<Rgb565>(0x2000 | (i * 977u & 0x1FFF));
        }
        for (int cc = 0; cc < c; ++cc) {
            for (int rr = 0; rr < r; ++rr) {
                const std::uint8_t v =
                    static_cast<std::uint8_t>(1 + ((cc * r + rr) % 60));
                for (int y = 0; y < h; ++y) {
                    for (int x = 0; x < w; ++x) {
                        // Opaque in a block inset by 2, so the tile corners are
                        // the transparency key and a trail cannot hide.
                        const bool body = x >= 2 && x < w - 2 && y >= 2 && y < h - 2;
                        idx[(static_cast<std::size_t>(rr * h + y)) * (w * c)
                            + cc * w + x] = body ? v : 0;
                    }
                }
            }
        }
        img.data = idx.data();
        img.width = w * c;
        img.height = h * r;
        img.format = AssetFormat::kIndexed8;
        img.palette = pal.data();
        img.palette_size = static_cast<int>(pal.size());
        img.transparent_index = 0;
        img.scale = 1;
    }
    Rgb565 colour(int col, int row) const {
        return pal[1 + ((col * rows + row) % 60)];
    }
};

// The scene under test: a background, three environmental layers at the real
// approved geometry, and a pool.
struct Scene {
    Bg bg;
    EnvAtlas flowers{40, 35, 9};     // e05_flowers  [144,432,40,35]
    EnvAtlas pool_tile{88, 22, 8};   // e03_c_pool   [83,368,88,22]
    EnvAtlas canopy{92, 48, 9};      // e06a_main    [126,26,92,48]
    EnvLayer env[3]{};
    MovingObjectPool objects;

    Scene() {
        env[0] = EnvLayer{&flowers.img, Rect{144, 432, 40, 35}, 0, true};
        env[1] = EnvLayer{&pool_tile.img, Rect{83, 368, 88, 22}, 0, true};
        env[2] = EnvLayer{&canopy.img, Rect{126, 26, 92, 48}, 0, true};
    }
    SceneState state() const {
        SceneState st;
        st.background = &bg.img;
        st.env = env;
        st.env_count = 3;
        st.objects = &objects;
        return st;
    }
};

// Compose the WHOLE screen from the current state: the reference.
void render_full(Frame& f, const Scene& sc) {
    compose_region(f.s, Rect{0, 0, kW, kH}, sc.state());
}

// Apply the renderer's incremental algorithm for one update, then assert the
// result equals a full render of the same state. Returns the regions committed.
int render_incremental_and_check(Frame& f, Scene& sc, const DirtyList& dirty,
                                 const char* what) {
    for (int i = 0; i < dirty.count(); ++i) {
        compose_region(f.s, dirty.at(i), sc.state());
    }
    Frame ref;
    render_full(ref, sc);
    std::size_t bad = 0;
    int first_x = -1, first_y = -1;
    for (int y = 0; y < kH; ++y) {
        for (int x = 0; x < kW; ++x) {
            if (f.at(x, y) != ref.at(x, y)) {
                if (bad == 0) {
                    first_x = x;
                    first_y = y;
                }
                ++bad;
            }
        }
    }
    if (bad != 0) {
        std::printf("          %s: %zu pixel(s) differ, first at (%d, %d)\n", what,
                    bad, first_x, first_y);
    }
    CHECK_EQ(static_cast<int>(bad), 0);
    return dirty.count();
}

constexpr std::int32_t fx(int px) { return px * kObjOne; }

}  // namespace

// --- the compositor's own behaviour, asserted directly -------------------

LUMEN_TEST(scene_compositor, a_region_with_no_element_is_pure_background) {
    Scene sc;
    Frame f;
    const Rect r{300, 200, 40, 30};
    CHECK_EQ(env_layers_intersecting(r, sc.env, 3), 0);
    compose_region(f.s, r, sc.state());
    for (int y = r.y; y < r.bottom(); ++y) {
        for (int x = r.x; x < r.right(); ++x) {
            CHECK_EQ(static_cast<int>(f.at(x, y)), static_cast<int>(Bg::expected(x, y)));
        }
    }
    // And nothing outside it was touched.
    CHECK_EQ(static_cast<int>(f.at(r.x - 1, r.y)), static_cast<int>(kNever));
    CHECK_EQ(static_cast<int>(f.at(r.right(), r.y)), static_cast<int>(kNever));
}

LUMEN_TEST(scene_compositor, an_element_is_drawn_at_its_CURRENT_frame) {
    // THE defect this whole refactor exists to prevent. A region recomposed
    // while an element is on frame 5 must show frame 5 - not the background,
    // and not frame 0.
    Scene sc;
    sc.env[0].frame = 5;
    Frame f;
    compose_region(f.s, Rect{144, 432, 40, 35}, sc.state());
    for (int y = 0; y < 35; ++y) {
        for (int x = 0; x < 40; ++x) {
            CHECK_EQ(static_cast<int>(f.at(144 + x, 432 + y)),
                     static_cast<int>(EnvAtlas::expected(5, x, y)));
        }
    }
    // Composing the same region at frame 0 gives different pixels, so the
    // check above is not vacuous.
    sc.env[0].frame = 0;
    Frame g;
    compose_region(g.s, Rect{144, 432, 40, 35}, sc.state());
    CHECK_NE(static_cast<int>(f.at(160, 440)), static_cast<int>(g.at(160, 440)));
}

LUMEN_TEST(scene_compositor, a_disabled_element_leaves_the_static_background) {
    Scene sc;
    sc.env[0].enabled = false;
    Frame f;
    compose_region(f.s, Rect{144, 432, 40, 35}, sc.state());
    for (int y = 432; y < 467; ++y) {
        for (int x = 144; x < 184; ++x) {
            CHECK_EQ(static_cast<int>(f.at(x, y)), static_cast<int>(Bg::expected(x, y)));
        }
    }
}

LUMEN_TEST(scene_compositor, a_region_touching_two_elements_draws_both) {
    // Two elements, one region. The measured distribution says two is the
    // maximum a 14x12 sprite can touch, but the loop is general.
    Scene sc;
    sc.env[0] = EnvLayer{&sc.flowers.img, Rect{100, 100, 40, 35}, 2, true};
    sc.env[1] = EnvLayer{&sc.pool_tile.img, Rect{150, 100, 88, 22}, 3, true};
    const Rect r{90, 95, 160, 50};
    CHECK_EQ(env_layers_intersecting(r, sc.env, 3), 2);
    Frame f;
    compose_region(f.s, r, sc.state());
    CHECK_EQ(static_cast<int>(f.at(120, 110)), static_cast<int>(EnvAtlas::expected(2, 20, 10)));
    CHECK_EQ(static_cast<int>(f.at(170, 110)), static_cast<int>(EnvAtlas::expected(3, 20, 10)));
    CHECK_EQ(static_cast<int>(f.at(95, 97)), static_cast<int>(Bg::expected(95, 97)));
}

LUMEN_TEST(scene_compositor, a_sprite_is_transparent_where_its_key_index_is) {
    Scene sc;
    Sprite sp(14, 12, 4);
    const int s = sc.objects.spawn(&sp.img, 14, 12, ObjLayer::kAir, fx(307), fx(206), 7, 6, 11);
    CHECK_LE(0, s);
    const Rect b = sc.objects.at(s).cur;   // 300,200,14,12
    CHECK(b == (Rect{300, 200, 14, 12}));
    Frame f;
    compose_region(f.s, Rect{295, 195, 30, 25}, sc.state());
    // Frame 0's body is inset by 2 on all sides, so the tile's corner is the
    // key and must still show the background.
    CHECK_EQ(static_cast<int>(f.at(300, 200)), static_cast<int>(Bg::expected(300, 200)));
    // And the centre is opaque sprite.
    CHECK_EQ(static_cast<int>(f.at(307, 206)), static_cast<int>(sp.pal[1]));
}

LUMEN_TEST(scene_compositor, a_sprite_over_an_element_shows_the_element_around_it) {
    // The composition order that matters: background, then the element at its
    // current frame, then the sprite on top.
    Scene sc;
    sc.env[0].frame = 4;
    Sprite sp(14, 12, 4);
    sc.objects.spawn(&sp.img, 14, 12, ObjLayer::kAir, fx(160), fx(445), 7, 6, 11);
    Frame f;
    compose_region(f.s, Rect{144, 432, 40, 35}, sc.state());
    // Sprite centre: the sprite.
    CHECK_EQ(static_cast<int>(f.at(160, 445)), static_cast<int>(sp.pal[1]));
    // Inside the element but outside the sprite: the ELEMENT at frame 4 -
    // not the background, which is the defect.
    CHECK_EQ(static_cast<int>(f.at(146, 434)), static_cast<int>(EnvAtlas::expected(4, 2, 2)));
    CHECK_NE(static_cast<int>(f.at(146, 434)), static_cast<int>(Bg::expected(146, 434)));
}

LUMEN_TEST(scene_compositor, overlapping_sprites_compose_in_draw_order) {
    Scene sc;
    Sprite a(14, 12, 4), b(14, 12, 4);
    const int lo = sc.objects.spawn(&a.img, 14, 12, ObjLayer::kGround, fx(207), fx(206), 7, 6, 11);
    const int hi = sc.objects.spawn(&b.img, 14, 12, ObjLayer::kAir, fx(211), fx(206), 7, 6, 11);
    CHECK_LE(0, lo);
    CHECK_LE(0, hi);
    Frame f;
    compose_region(f.s, Rect{190, 190, 50, 40}, sc.state());
    // Where they overlap, the kAir sprite wins because it draws last.
    CHECK_EQ(static_cast<int>(f.at(211, 206)), static_cast<int>(b.pal[1]));
}

LUMEN_TEST(scene_compositor, a_partially_off_screen_sprite_is_clipped_not_wrapped) {
    Scene sc;
    Sprite sp(14, 12, 4);
    // Pivot at (3, 6) of a 14-wide tile placed at x = 0 puts the tile at -3.
    const int s = sc.objects.spawn(&sp.img, 14, 12, ObjLayer::kAir, fx(0), fx(206), 3, 6, 11);
    CHECK_EQ(sc.objects.at(s).cur.x, -3);
    Frame f;
    const Rect touched = compose_region(f.s, Rect{-10, 195, 40, 25}, sc.state());
    CHECK_EQ(touched.x, 0);                      // clipped to the surface
    // The right-hand edge of the panel is untouched: nothing wrapped.
    CHECK_EQ(static_cast<int>(f.at(kW - 1, 206)), static_cast<int>(kNever));
    // And the visible part of the sprite is there.
    CHECK_EQ(static_cast<int>(f.at(5, 206)), static_cast<int>(sp.pal[1]));
}

// --- the incremental renderer against the full reference -----------------

LUMEN_TEST(scene_compositor, scenario_A_one_sprite_over_static_scenery) {
    Scene sc;
    Sprite sp(14, 12, 4);
    Frame f;
    render_full(f, sc);
    const int s = sc.objects.spawn(&sp.img, 14, 12, ObjLayer::kAir, fx(250), fx(300), 7, 6, 11);
    {
        DirtyList d;
        d.add(sc.objects.at(s).cur);
        render_incremental_and_check(f, sc, d, "spawn");
    }
    // Twelve steps across open ground, nowhere near an animated rectangle.
    for (int i = 0; i < 12; ++i) {
        sc.objects.begin_update();
        sc.objects.set_position(s, fx(250 + i * 3), fx(300));
        DirtyList d;
        d.add(sc.objects.at(s).prev);
        d.add(sc.objects.at(s).cur);
        const int regions = render_incremental_and_check(f, sc, d, "step");
        CHECK_EQ(regions, 1);   // prev and cur overlap, so they merge
    }
}

LUMEN_TEST(scene_compositor, scenario_B_one_sprite_crossing_the_animated_flowers) {
    // THE scenario. A butterfly crossing the flowers while the flowers animate
    // is the case that produced a frozen rectangle before this refactor.
    Scene sc;
    Sprite sp(14, 12, 4);
    Frame f;
    render_full(f, sc);
    const int s = sc.objects.spawn(&sp.img, 14, 12, ObjLayer::kAir, fx(130), fx(445), 7, 6, 11);
    {
        DirtyList d;
        d.add(sc.objects.at(s).cur);
        render_incremental_and_check(f, sc, d, "spawn");
    }
    bool overlapped = false;
    bool phase_changed_while_overlapping = false;
    bool departed_from_inside = false;
    for (int i = 0; i < 24; ++i) {
        sc.objects.begin_update();
        sc.objects.set_position(s, fx(130 + i * 3), fx(445));
        // The flowers element advances on its own schedule, every third step.
        const bool env_changed = (i % 3) == 0;
        if (env_changed) {
            sc.env[0].frame = (sc.env[0].frame + 1) % 9;
        }
        DirtyList d;
        d.add(sc.objects.at(s).prev);
        d.add(sc.objects.at(s).cur);
        if (env_changed) {
            d.add(sc.env[0].rect);
        }
        render_incremental_and_check(f, sc, d, "cross flowers");

        const bool in_now = !clip(sc.objects.at(s).cur, sc.env[0].rect).empty();
        const bool was_in = !clip(sc.objects.at(s).prev, sc.env[0].rect).empty();
        overlapped = overlapped || in_now;
        phase_changed_while_overlapping =
            phase_changed_while_overlapping || (in_now && env_changed);
        // The defect's signature: the sprite's PREVIOUS rectangle lay over the
        // animated element and its current one does not, so erasing it means
        // recomposing a region the static background alone cannot restore.
        departed_from_inside = departed_from_inside || (was_in && !in_now);
    }
    CHECK(overlapped);
    CHECK(phase_changed_while_overlapping);
    CHECK(departed_from_inside);
    // And it finished clear of the flowers, having crossed them completely.
    CHECK(clip(sc.objects.at(s).cur, sc.env[0].rect).empty());
    CHECK_NE(sc.env[0].frame, 0);
}

LUMEN_TEST(scene_compositor, scenario_C_one_sprite_crossing_animated_water) {
    Scene sc;
    Sprite sp(14, 12, 4);
    Frame f;
    render_full(f, sc);
    const int s = sc.objects.spawn(&sp.img, 14, 12, ObjLayer::kGround, fx(70), fx(378), 7, 6, 11);
    DirtyList d0;
    d0.add(sc.objects.at(s).cur);
    render_incremental_and_check(f, sc, d0, "spawn");
    for (int i = 0; i < 30; ++i) {
        sc.objects.begin_update();
        sc.objects.set_position(s, fx(70 + i * 4), fx(378));
        sc.env[1].frame = (sc.env[1].frame + 1) % 8;   // the pool, every step
        DirtyList d;
        d.add(sc.objects.at(s).prev);
        d.add(sc.objects.at(s).cur);
        d.add(sc.env[1].rect);
        render_incremental_and_check(f, sc, d, "cross water");
    }
}

LUMEN_TEST(scene_compositor, scenario_D_one_sprite_crossing_two_elements_at_once) {
    // Place two elements adjacent so a single sprite spans both.
    Scene sc;
    sc.env[0] = EnvLayer{&sc.flowers.img, Rect{200, 200, 40, 35}, 1, true};
    sc.env[1] = EnvLayer{&sc.pool_tile.img, Rect{240, 200, 88, 22}, 2, true};
    Sprite sp(14, 12, 4);
    Frame f;
    render_full(f, sc);
    const int s = sc.objects.spawn(&sp.img, 14, 12, ObjLayer::kAir, fx(225), fx(208), 7, 6, 11);
    DirtyList d0;
    d0.add(sc.objects.at(s).cur);
    render_incremental_and_check(f, sc, d0, "spawn");
    bool saw_two = false;
    for (int i = 0; i < 16; ++i) {
        sc.objects.begin_update();
        sc.objects.set_position(s, fx(225 + i * 2), fx(208));
        sc.env[0].frame = (sc.env[0].frame + 1) % 9;
        sc.env[1].frame = (sc.env[1].frame + 1) % 8;
        DirtyList d;
        d.add(sc.objects.at(s).prev);
        d.add(sc.objects.at(s).cur);
        d.add(sc.env[0].rect);
        d.add(sc.env[1].rect);
        render_incremental_and_check(f, sc, d, "two elements");
        if (env_layers_intersecting(sc.objects.at(s).cur, sc.env, 3) == 2) {
            saw_two = true;
        }
    }
    CHECK(saw_two);   // the sprite really did span both at some point
}

LUMEN_TEST(scene_compositor, scenario_E_two_sprites_whose_bounds_overlap) {
    Scene sc;
    Sprite a(14, 12, 4), b(14, 12, 4);
    Frame f;
    render_full(f, sc);
    const int s1 = sc.objects.spawn(&a.img, 14, 12, ObjLayer::kGround, fx(250), fx(300), 7, 6, 11);
    const int s2 = sc.objects.spawn(&b.img, 14, 12, ObjLayer::kAir, fx(290), fx(300), 7, 6, 11);
    DirtyList d0;
    d0.add(sc.objects.at(s1).cur);
    d0.add(sc.objects.at(s2).cur);
    render_incremental_and_check(f, sc, d0, "spawn two");
    bool overlapped = false;
    for (int i = 0; i < 20; ++i) {
        sc.objects.begin_update();
        sc.objects.set_position(s1, fx(250 + i * 2), fx(300));
        sc.objects.set_position(s2, fx(290 - i * 2), fx(300));
        DirtyList d;
        d.add(sc.objects.at(s1).prev);
        d.add(sc.objects.at(s1).cur);
        d.add(sc.objects.at(s2).prev);
        d.add(sc.objects.at(s2).cur);
        render_incremental_and_check(f, sc, d, "two sprites");
        if (!clip(sc.objects.at(s1).cur, sc.objects.at(s2).cur).empty()) {
            overlapped = true;
        }
    }
    CHECK(overlapped);
}

LUMEN_TEST(scene_compositor, scenario_F_sprite_frame_changes_without_moving) {
    Scene sc;
    Sprite sp(14, 12, 4);
    Frame f;
    render_full(f, sc);
    const int s = sc.objects.spawn(&sp.img, 14, 12, ObjLayer::kAir, fx(250), fx(300), 7, 6, 11);
    DirtyList d0;
    d0.add(sc.objects.at(s).cur);
    render_incremental_and_check(f, sc, d0, "spawn");
    for (int i = 1; i <= 8; ++i) {
        sc.objects.begin_update();
        sc.objects.set_frame(s, i % 4);
        // Position unchanged, so prev == cur and ONE rectangle is dirty.
        CHECK(sc.objects.at(s).prev == sc.objects.at(s).cur);
        DirtyList d;
        d.add(sc.objects.at(s).cur);
        const int regions = render_incremental_and_check(f, sc, d, "wing beat");
        CHECK_EQ(regions, 1);
    }
}

LUMEN_TEST(scene_compositor, scenario_G_element_changes_beneath_a_stationary_sprite) {
    Scene sc;
    Sprite sp(14, 12, 4);
    Frame f;
    render_full(f, sc);
    // Parked squarely inside the flowers.
    const int s = sc.objects.spawn(&sp.img, 14, 12, ObjLayer::kAir, fx(160), fx(445), 7, 6, 11);
    DirtyList d0;
    d0.add(sc.objects.at(s).cur);
    render_incremental_and_check(f, sc, d0, "spawn");
    for (int i = 0; i < 9; ++i) {
        sc.objects.begin_update();
        sc.env[0].frame = (sc.env[0].frame + 1) % 9;
        DirtyList d;
        d.add(sc.env[0].rect);   // only the element is dirty
        render_incremental_and_check(f, sc, d, "element under sprite");
    }
    // The sprite is still on top: the element's region was recomposed
    // complete, which means the sprite was redrawn with it.
    CHECK_EQ(static_cast<int>(f.at(160, 445)), static_cast<int>(sp.pal[1 + (0 % 6)]));
}

LUMEN_TEST(scene_compositor, scenario_H_simultaneous_element_and_sprite_changes) {
    Scene sc;
    Sprite sp(14, 12, 4);
    Frame f;
    render_full(f, sc);
    const int s = sc.objects.spawn(&sp.img, 14, 12, ObjLayer::kAir, fx(100), fx(380), 7, 6, 11);
    DirtyList d0;
    d0.add(sc.objects.at(s).cur);
    render_incremental_and_check(f, sc, d0, "spawn");
    // Everything changes every step: both elements, the sprite's position AND
    // its frame. The adversarial case.
    for (int i = 0; i < 20; ++i) {
        sc.objects.begin_update();
        sc.objects.set_position(s, fx(100 + i * 3), fx(380 + (i % 5)));
        sc.objects.set_frame(s, i % 4);
        sc.env[0].frame = (sc.env[0].frame + 1) % 9;
        sc.env[1].frame = (sc.env[1].frame + 1) % 8;
        sc.env[2].frame = (sc.env[2].frame + 1) % 9;
        DirtyList d;
        d.add(sc.objects.at(s).prev);
        d.add(sc.objects.at(s).cur);
        for (int e = 0; e < 3; ++e) {
            d.add(sc.env[e].rect);
        }
        render_incremental_and_check(f, sc, d, "everything at once");
    }
}

LUMEN_TEST(scene_compositor, scenario_I_appearance_and_disappearance_restore_exactly) {
    Scene sc;
    Sprite sp(14, 12, 4);
    Frame f;
    render_full(f, sc);
    Frame before = f;   // the scene with no objects at all

    for (int cycle = 0; cycle < 5; ++cycle) {
        sc.objects.begin_update();
        const int s = sc.objects.spawn(&sp.img, 14, 12, ObjLayer::kAir,
                                       fx(160), fx(445), 7, 6, 11);
        CHECK_LE(0, s);
        DirtyList d;
        d.add(sc.objects.at(s).cur);
        render_incremental_and_check(f, sc, d, "appear");

        for (int i = 0; i < 4; ++i) {
            sc.objects.begin_update();
            sc.objects.set_position(s, fx(160 + i * 4), fx(445));
            DirtyList m;
            m.add(sc.objects.at(s).prev);
            m.add(sc.objects.at(s).cur);
            render_incremental_and_check(f, sc, m, "fly");
        }

        sc.objects.begin_update();
        sc.objects.despawn(s);
        DirtyList g;
        CHECK_EQ(sc.objects.despawned_count(), 1);
        for (int i = 0; i < sc.objects.despawned_count(); ++i) {
            g.add(sc.objects.despawned_bounds(i));
        }
        render_incremental_and_check(f, sc, g, "disappear");
    }
    // After five appear/fly/disappear cycles the framebuffer must be exactly
    // what it was before any object existed. No trail, no residue.
    CHECK(f == before);
}

LUMEN_TEST(scene_compositor, scenario_J_partially_off_screen_movement) {
    Scene sc;
    Sprite sp(14, 12, 4);
    Frame f;
    render_full(f, sc);
    Frame before = f;
    // Enter from off the left edge, cross, and leave off the right.
    const int s = sc.objects.spawn(&sp.img, 14, 12, ObjLayer::kAir, fx(-20), fx(300), 7, 6, 11);
    DirtyList d0;
    d0.add(sc.objects.at(s).cur);
    render_incremental_and_check(f, sc, d0, "spawn off-screen");
    for (int x = -20; x <= kW + 20; x += 7) {
        sc.objects.begin_update();
        sc.objects.set_position(s, fx(x), fx(300));
        DirtyList d;
        d.add(sc.objects.at(s).prev);
        d.add(sc.objects.at(s).cur);
        render_incremental_and_check(f, sc, d, "edge crossing");
    }
    sc.objects.begin_update();
    sc.objects.despawn(s);
    DirtyList g;
    for (int i = 0; i < sc.objects.despawned_count(); ++i) {
        g.add(sc.objects.despawned_bounds(i));
    }
    render_incremental_and_check(f, sc, g, "despawn off-screen");
    CHECK(f == before);
}

LUMEN_TEST(scene_compositor, scenario_K_repeated_pause_resume_and_reset) {
    Scene sc;
    Sprite sp(14, 12, 4);
    Frame f;
    render_full(f, sc);
    Frame before = f;
    const int s = sc.objects.spawn(&sp.img, 14, 12, ObjLayer::kAir, fx(160), fx(445), 7, 6, 11);
    DirtyList d0;
    d0.add(sc.objects.at(s).cur);
    render_incremental_and_check(f, sc, d0, "spawn");

    for (int round = 0; round < 6; ++round) {
        // "Pause": several updates where nothing moves at all. No rectangle is
        // dirty and the frame must not change.
        for (int i = 0; i < 3; ++i) {
            sc.objects.begin_update();
            DirtyList none;
            render_incremental_and_check(f, sc, none, "paused");
            CHECK_EQ(none.count(), 0);
        }
        // "Resume": move again.
        sc.objects.begin_update();
        sc.objects.set_position(s, fx(160 + round * 2), fx(445));
        DirtyList d;
        d.add(sc.objects.at(s).prev);
        d.add(sc.objects.at(s).cur);
        render_incremental_and_check(f, sc, d, "resumed");
        // "Reset": hide, restore, show again.
        sc.objects.begin_update();
        sc.objects.set_visible(s, false);
        DirtyList h;
        h.add(sc.objects.at(s).cur);
        render_incremental_and_check(f, sc, h, "hidden");
        sc.objects.begin_update();
        sc.objects.set_visible(s, true);
        DirtyList v;
        v.add(sc.objects.at(s).cur);
        render_incremental_and_check(f, sc, v, "shown");
    }
    sc.objects.begin_update();
    sc.objects.despawn(s);
    DirtyList g;
    for (int i = 0; i < sc.objects.despawned_count(); ++i) {
        g.add(sc.objects.despawned_bounds(i));
    }
    render_incremental_and_check(f, sc, g, "final despawn");
    CHECK(f == before);
}

LUMEN_TEST(scene_compositor, scenario_L_ten_characters_and_two_butterflies) {
    // An engineering stress test, NOT a production performance claim. It
    // establishes that the bookkeeping holds at the projected object count, and
    // measures how many regions survive merging.
    Scene sc;
    Sprite ch(32, 48, 8), bf(14, 12, 4);
    Frame f;
    render_full(f, sc);

    int chars[10];
    for (int i = 0; i < 10; ++i) {
        chars[i] = sc.objects.spawn(&ch.img, 32, 48, ObjLayer::kCharacter,
                                    fx(40 + i * 40), fx(260 + (i % 4) * 30), 16, 46, 47);
        CHECK_LE(0, chars[i]);
    }
    int flies[2];
    for (int i = 0; i < 2; ++i) {
        flies[i] = sc.objects.spawn(&bf.img, 14, 12, ObjLayer::kAir,
                                    fx(150 + i * 120), fx(440), 7, 6, 11);
        CHECK_LE(0, flies[i]);
    }
    CHECK_EQ(sc.objects.count(), 12);

    DirtyList d0;
    for (int i = 0; i < 10; ++i) {
        d0.add(sc.objects.at(chars[i]).cur);
    }
    for (int i = 0; i < 2; ++i) {
        d0.add(sc.objects.at(flies[i]).cur);
    }
    render_incremental_and_check(f, sc, d0, "spawn twelve");

    int max_before_merge = 0, max_after_merge = 0, max_dirty_px = 0;
    for (int step = 0; step < 24; ++step) {
        sc.objects.begin_update();
        for (int i = 0; i < 10; ++i) {
            const int dir = (i % 2) ? 1 : -1;
            sc.objects.set_position(chars[i], fx(40 + i * 40 + dir * (step % 12)),
                                    fx(260 + (i % 4) * 30));
            sc.objects.set_frame(chars[i], (step + i) % 8);
        }
        for (int i = 0; i < 2; ++i) {
            sc.objects.set_position(flies[i], fx(150 + i * 120 + step * 2),
                                    fx(440 - (step % 7)));
            sc.objects.set_frame(flies[i], step % 4);
        }
        // Three environmental elements change every step too.
        for (int e = 0; e < 3; ++e) {
            sc.env[e].frame = (sc.env[e].frame + 1) % 8;
        }

        DirtyList d;
        int before = 0;
        for (int i = 0; i < 12; ++i) {
            const int slot = i < 10 ? chars[i] : flies[i - 10];
            d.add(sc.objects.at(slot).prev);
            d.add(sc.objects.at(slot).cur);
            before += 2;
        }
        for (int e = 0; e < 3; ++e) {
            d.add(sc.env[e].rect);
            ++before;
        }
        if (before > max_before_merge) {
            max_before_merge = before;
        }
        if (d.count() > max_after_merge) {
            max_after_merge = d.count();
        }
        const int px = d.total_area();
        if (px > max_dirty_px) {
            max_dirty_px = px;
        }
        CHECK_FALSE(d.overflowed());
        render_incremental_and_check(f, sc, d, "stress");
    }
    std::printf("          scenario L: %d rectangles before merging, %d after, "
                "worst %d dirty px (%.2f%% of the panel)\n",
                max_before_merge, max_after_merge, max_dirty_px,
                100.0 * max_dirty_px / (kW * kH));
    // 12 objects x 2 + 3 elements = 27 before merging, which is what the
    // capacity analysis predicted for this workload.
    CHECK_EQ(max_before_merge, 27);
    CHECK_LE(max_after_merge, kMaxDirtyRegions);
}

LUMEN_TEST(scene_compositor, the_environment_alone_is_unchanged_by_all_of_this) {
    // The fourteen-element environment with no moving objects must compose
    // exactly as it did before: background plus each element at its current
    // frame, and nothing else.
    Scene sc;
    SceneState st = sc.state();
    st.objects = nullptr;          // no pool at all
    Frame with_null;
    compose_region(with_null.s, Rect{0, 0, kW, kH}, st);

    Frame with_empty;              // an empty pool
    render_full(with_empty, sc);
    CHECK(with_null == with_empty);
    CHECK_EQ(sc.objects.count(), 0);

    // And every element shows its own frame.
    sc.env[0].frame = 3;
    sc.env[1].frame = 5;
    sc.env[2].frame = 7;
    Frame f;
    render_full(f, sc);
    CHECK_EQ(static_cast<int>(f.at(150, 440)), static_cast<int>(EnvAtlas::expected(3, 6, 8)));
    CHECK_EQ(static_cast<int>(f.at(90, 375)), static_cast<int>(EnvAtlas::expected(5, 7, 7)));
    CHECK_EQ(static_cast<int>(f.at(130, 30)), static_cast<int>(EnvAtlas::expected(7, 4, 4)));
    // Disabling everything returns the pure background.
    for (int e = 0; e < 3; ++e) {
        sc.env[e].enabled = false;
    }
    Frame plain;
    render_full(plain, sc);
    for (int y = 0; y < kH; y += 7) {
        for (int x = 0; x < kW; x += 7) {
            CHECK_EQ(static_cast<int>(plain.at(x, y)), static_cast<int>(Bg::expected(x, y)));
        }
    }
}

LUMEN_TEST(scene_compositor, a_parked_sprite_contributes_no_dirty_rectangle) {
    // "Do not introduce unnecessary continuous redraws." A parked object's prev
    // equals its cur, so a renderer that added prev unconditionally - which it
    // must do whenever the object DID move, because prev is the erase mechanism
    // - would redraw its rectangle on every single update forever.
    Scene sc;
    Sprite sp(14, 12, 4);
    const int s = sc.objects.spawn(&sp.img, 14, 12, ObjLayer::kAir, fx(250), fx(300), 7, 6, 11);

    // A fresh spawn DOES need drawing.
    CHECK(sc.objects.needs_redraw(s));
    CHECK_EQ(sc.objects.redraw_count(), 1);

    for (int i = 0; i < 20; ++i) {
        sc.objects.begin_update();
        // Nothing is touched at all.
        CHECK_FALSE(sc.objects.needs_redraw(s));
        CHECK_EQ(sc.objects.redraw_count(), 0);
    }

    // Re-setting the SAME position is also not a change.
    sc.objects.begin_update();
    sc.objects.set_position(s, fx(250), fx(300));
    CHECK_FALSE(sc.objects.needs_redraw(s));
    // Nor is the same frame.
    sc.objects.set_frame(s, 0);
    CHECK_FALSE(sc.objects.needs_redraw(s));
    // Nor is the same visibility.
    sc.objects.set_visible(s, true);
    CHECK_FALSE(sc.objects.needs_redraw(s));

    // SUB-PIXEL MOTION THAT CROSSES NO BOUNDARY IS NOT A CHANGE either: the
    // pixels would be identical, so redrawing them is pure cost.
    sc.objects.begin_update();
    sc.objects.set_position(s, fx(250) + 60, fx(300) + 60);  // +60/256 each
    CHECK_FALSE(sc.objects.needs_redraw(s));
    CHECK_EQ(sc.objects.at(s).px(), 250);

    // Crossing one IS.
    sc.objects.begin_update();
    sc.objects.set_position(s, fx(251), fx(300));
    CHECK(sc.objects.needs_redraw(s));

    // And each of the three other changes marks it.
    sc.objects.begin_update();
    sc.objects.set_frame(s, 2);
    CHECK(sc.objects.needs_redraw(s));
    sc.objects.begin_update();
    sc.objects.set_visible(s, false);
    CHECK(sc.objects.needs_redraw(s));
}

LUMEN_TEST(scene_compositor, hiding_a_sprite_erases_it_and_showing_it_restores_it) {
    // A hidden object is NOT in draw_order(), which is exactly why the dirty
    // collection must iterate every active slot: the object whose rectangle
    // most needs recomposing is the one that just stopped being drawn.
    Scene sc;
    Sprite sp(14, 12, 4);
    Frame f;
    render_full(f, sc);
    Frame bare = f;

    const int s = sc.objects.spawn(&sp.img, 14, 12, ObjLayer::kAir, fx(160), fx(445), 7, 6, 11);
    DirtyList d0;
    d0.add(sc.objects.at(s).cur);
    render_incremental_and_check(f, sc, d0, "spawn");
    CHECK_FALSE(f == bare);

    int order[kMaxMovingObjects];
    CHECK_EQ(sc.objects.draw_order(order, kMaxMovingObjects), 1);

    sc.objects.begin_update();
    sc.objects.set_visible(s, false);
    // Gone from the draw order, still an active slot, and still needing its
    // rectangle recomposed.
    CHECK_EQ(sc.objects.draw_order(order, kMaxMovingObjects), 0);
    CHECK(sc.objects.slot_active(s));
    CHECK(sc.objects.needs_redraw(s));
    DirtyList h;
    h.add(sc.objects.at(s).prev);
    render_incremental_and_check(f, sc, h, "hidden");
    CHECK(f == bare);   // erased exactly

    sc.objects.begin_update();
    sc.objects.set_visible(s, true);
    DirtyList v;
    v.add(sc.objects.at(s).cur);
    render_incremental_and_check(f, sc, v, "shown");
    CHECK_FALSE(f == bare);
}

LUMEN_TEST(scene_compositor, the_combined_workload_fits_the_raised_region_limit) {
    // E06-B.1 §7, risk R38. The arithmetic that chose 64, asserted rather than
    // written down: fourteen elements all changing in one update plus every
    // object in a full pool contributing two rectangles.
    CHECK_EQ(kMaxDirtyRegions, 64);
    CHECK_EQ(kMaxMovingObjects, 16);
    const int worst = 14 + 2 * kMaxMovingObjects;
    CHECK_EQ(worst, 46);
    CHECK_LE(worst, kMaxDirtyRegions);
    // And the old limit did not fit it, which is why this changed.
    CHECK(worst > 40);

    // A full pool really does produce 2n rectangles, and they really do fit.
    Scene sc;
    Sprite sp(14, 12, 4);
    int slots[kMaxMovingObjects];
    for (int i = 0; i < kMaxMovingObjects; ++i) {
        // Spread far enough apart that prev and cur do not merge with a
        // neighbour's, so the count is the worst case rather than a lucky one.
        slots[i] = sc.objects.spawn(&sp.img, 14, 12, ObjLayer::kAir,
                                    fx(20 + (i % 8) * 56), fx(40 + (i / 8) * 200),
                                    7, 6, 11);
        CHECK_LE(0, slots[i]);
    }
    CHECK_EQ(sc.objects.spawn(&sp.img, 14, 12, ObjLayer::kAir, fx(5), fx(5), 7, 6, 11), -1);
    CHECK_EQ(sc.objects.count(), kMaxMovingObjects);

    Frame f;
    render_full(f, sc);
    sc.objects.begin_update();
    for (int i = 0; i < kMaxMovingObjects; ++i) {
        // Move each by more than a tile width, so prev and cur are disjoint.
        sc.objects.set_position(slots[i], fx(20 + (i % 8) * 56 + 20),
                                fx(40 + (i / 8) * 200));
    }
    DirtyList d;
    int contributed = 0;
    for (int e = 0; e < 3; ++e) {
        sc.env[e].frame = (sc.env[e].frame + 1) % 8;
        d.add(sc.env[e].rect);
        ++contributed;
    }
    for (int i = 0; i < kMaxMovingObjects; ++i) {
        d.add(sc.objects.at(slots[i]).prev);
        d.add(sc.objects.at(slots[i]).cur);
        contributed += 2;
    }
    CHECK_EQ(contributed, 35);
    CHECK_FALSE(d.overflowed());
    CHECK(d.disjoint());
    render_incremental_and_check(f, sc, d, "full pool");
}

LUMEN_TEST(scene_compositor, an_overflowing_list_is_detectable_and_still_correct) {
    // Overflow must degrade, not corrupt. Deliberately contribute far more
    // rectangles than the list can hold: add() widens an existing region rather
    // than dropping one, so the update gets BIGGER and the pixels stay right -
    // and overflowed() says so, which is what stops an inflated measurement
    // being read as a real one.
    Scene sc;
    Sprite sp(14, 12, 4);
    Frame f;
    render_full(f, sc);

    DirtyList d;
    int contributed = 0;
    // A grid of small, mutually disjoint rectangles: far more than 64.
    for (int gy = 0; gy < 12; ++gy) {
        for (int gx = 0; gx < 12; ++gx) {
            d.add(Rect{4 + gx * 38, 4 + gy * 38, 14, 12});
            ++contributed;
        }
    }
    CHECK_EQ(contributed, 144);
    CHECK(d.overflowed());
    CHECK_EQ(d.count(), kMaxDirtyRegions);
    CHECK(d.disjoint());
    // The widened regions still cover every rectangle that was contributed.
    for (int gy = 0; gy < 12; ++gy) {
        for (int gx = 0; gx < 12; ++gx) {
            const Rect want{4 + gx * 38, 4 + gy * 38, 14, 12};
            bool covered = false;
            for (int i = 0; i < d.count() && !covered; ++i) {
                const Rect& r = d.at(i);
                covered = want.x >= r.x && want.y >= r.y && want.right() <= r.right() &&
                          want.bottom() <= r.bottom();
            }
            CHECK(covered);
        }
    }
    // And composing the overflowed list still produces the reference image.
    (void)sp;
    render_incremental_and_check(f, sc, d, "overflowed");
}

LUMEN_TEST(scene_compositor, the_OLD_background_only_restore_is_caught_by_this_harness) {
    // A negative control. Every test above would be worthless if the comparison
    // could not detect the defect it exists to prevent, so here the old
    // behaviour is reproduced deliberately - erase the sprite's previous
    // rectangle with THE STATIC BACKGROUND ONLY - and the comparison must fail.
    //
    // This is also the measurement of how long the defect would persist: the
    // stale rectangle survives until that element's phase next changes, which
    // for the flowers is one 220 ms step and for the retired canopy was 6 s.
    Scene sc;
    Sprite sp(14, 12, 4);
    Frame f;
    render_full(f, sc);
    const int s = sc.objects.spawn(&sp.img, 14, 12, ObjLayer::kAir, fx(160), fx(445), 7, 6, 11);
    DirtyList d0;
    d0.add(sc.objects.at(s).cur);
    render_incremental_and_check(f, sc, d0, "spawn");

    // Advance the element's phase and commit its OWN rectangle correctly, so
    // that the only thing left wrong below is the sprite's vacated region. The
    // element is now showing frame 4 everywhere.
    sc.env[0].frame = 4;
    {
        DirtyList d;
        d.add(sc.env[0].rect);
        render_incremental_and_check(f, sc, d, "phase change");
    }

    // Now move the sprite out of the element's rectangle.
    sc.objects.begin_update();
    sc.objects.set_position(s, fx(260), fx(445));
    const Rect vacated = sc.objects.at(s).prev;
    CHECK_FALSE(clip(vacated, sc.env[0].rect).empty());

    // The WRONG restore: background only, no element, no sprites.
    {
        const Rect saved_clip = f.s.set_clip(vacated);
        draw_asset_region(f.s, sc.bg.img, vacated);
        f.s.set_clip(saved_clip);
    }
    compose_region(f.s, sc.objects.at(s).cur, sc.state());

    Frame ref;
    render_full(ref, sc);
    int stale = 0;
    for (int y = 0; y < kH; ++y) {
        for (int x = 0; x < kW; ++x) {
            if (f.at(x, y) != ref.at(x, y)) {
                ++stale;
            }
        }
    }
    // Every pixel of the vacated rectangle that lies inside the element is
    // wrong, and only those.
    const Rect bad = clip(vacated, sc.env[0].rect);
    CHECK_EQ(stale, bad.w * bad.h);
    CHECK(stale > 0);

    // And the correct restore fixes exactly those pixels.
    compose_region(f.s, vacated, sc.state());
    CHECK(f == ref);
}

LUMEN_TEST(scene_compositor, an_adversarial_random_walk_never_leaves_a_stale_pixel) {
    // Deterministic pseudo-random motion, frame changes, spawns and despawns,
    // all interleaved, with the incremental result checked against a full
    // render every step. This is the test that would catch a bookkeeping rule
    // the hand-written scenarios happen not to exercise.
    Scene sc;
    Sprite sp(14, 12, 4), ch(32, 48, 8);
    Frame f;
    render_full(f, sc);
    Frame before = f;

    std::uint32_t rng = 0x5EED1234u;
    auto next = [&rng]() {
        rng ^= rng << 13;
        rng ^= rng >> 17;
        rng ^= rng << 5;
        return rng;
    };
    int slots[6];
    for (int i = 0; i < 6; ++i) {
        slots[i] = -1;
    }
    for (int step = 0; step < 180; ++step) {
        sc.objects.begin_update();
        DirtyList d;
        // Environmental elements change on their own irregular schedule.
        for (int e = 0; e < 3; ++e) {
            if ((next() & 3u) == 0u) {
                sc.env[e].frame = static_cast<int>(next() % 8u);
                d.add(sc.env[e].rect);
            }
        }
        for (int i = 0; i < 6; ++i) {
            if (slots[i] < 0) {
                if ((next() & 7u) == 0u) {
                    const bool big = (next() & 1u) != 0u;
                    slots[i] = big
                        ? sc.objects.spawn(&ch.img, 32, 48, ObjLayer::kCharacter,
                                           fx(static_cast<int>(next() % 460u)),
                                           fx(static_cast<int>(next() % 440u)), 16, 46, 47)
                        : sc.objects.spawn(&sp.img, 14, 12, ObjLayer::kAir,
                                           fx(static_cast<int>(next() % 470u)),
                                           fx(static_cast<int>(next() % 460u)), 7, 6, 11);
                    if (slots[i] >= 0) {
                        d.add(sc.objects.at(slots[i]).cur);
                    }
                }
                continue;
            }
            if ((next() & 15u) == 0u) {
                sc.objects.despawn(slots[i]);
                slots[i] = -1;
                continue;
            }
            const MovingObject& o = sc.objects.at(slots[i]);
            const int nx = o.px() + static_cast<int>(next() % 9u) - 4;
            const int ny = o.py() + static_cast<int>(next() % 9u) - 4;
            sc.objects.set_position(slots[i], fx(nx), fx(ny));
            sc.objects.set_frame(slots[i], static_cast<int>(next() % 4u));
            d.add(sc.objects.at(slots[i]).prev);
            d.add(sc.objects.at(slots[i]).cur);
        }
        for (int i = 0; i < sc.objects.despawned_count(); ++i) {
            d.add(sc.objects.despawned_bounds(i));
        }
        CHECK_FALSE(d.overflowed());
        render_incremental_and_check(f, sc, d, "random walk");
    }
    // Clear everything and confirm the framebuffer returns to its start state.
    sc.objects.begin_update();
    DirtyList g;
    for (int i = 0; i < 6; ++i) {
        if (slots[i] >= 0) {
            sc.objects.despawn(slots[i]);
        }
    }
    for (int i = 0; i < sc.objects.despawned_count(); ++i) {
        g.add(sc.objects.despawned_bounds(i));
    }
    for (int e = 0; e < 3; ++e) {
        sc.env[e].frame = 0;
        g.add(sc.env[e].rect);
    }
    render_incremental_and_check(f, sc, g, "teardown");
    CHECK(f == before);
}


// --- the CH02 Traveler: a directions-across sheet through the compositor ---

LUMEN_TEST(scene_compositor, a_directions_across_sheet_selects_the_right_COLUMN) {
    // THE defect this needed fixing for. The compositor drew
    // `Rect{0, frame * frame_h, ...}` - column 0, always - so every character
    // would have rendered facing DOWN whatever direction it walked.
    Scene sc;
    Sheet sh(32, 48, 4, 9);
    const int s = sc.objects.spawn(&sh.img, 32, 48, ObjLayer::kCharacter,
                                   fx(240), fx(300), 16, 46, 46);
    CHECK_LE(0, s);

    for (int col = 0; col < 4; ++col) {
        for (int row = 0; row < 9; ++row) {
            sc.objects.begin_update();
            sc.objects.set_cell(s, col, row);
            Frame f;
            compose_region(f.s, sc.objects.at(s).cur, sc.state());
            // The body centre must be this cell's colour, not column 0's.
            const Rect b = sc.objects.at(s).cur;
            CHECK_EQ(static_cast<int>(f.at(b.x + 16, b.y + 24)),
                     static_cast<int>(sh.colour(col, row)));
        }
    }
    // And the four facings really do differ, so the check is not vacuous.
    CHECK_NE(static_cast<int>(sh.colour(0, 0)), static_cast<int>(sh.colour(1, 0)));
    CHECK_NE(static_cast<int>(sh.colour(2, 0)), static_cast<int>(sh.colour(3, 0)));
}

LUMEN_TEST(scene_compositor, all_36_character_cells_render_and_are_distinguishable) {
    Scene sc;
    Sheet sh(32, 48, 4, 9);
    const int s = sc.objects.spawn(&sh.img, 32, 48, ObjLayer::kCharacter,
                                   fx(240), fx(300), 16, 46, 46);
    Rgb565 seen[36];
    int n = 0;
    for (int col = 0; col < 4; ++col) {
        for (int row = 0; row < 9; ++row) {
            sc.objects.begin_update();
            sc.objects.set_cell(s, col, row);
            Frame f;
            compose_region(f.s, sc.objects.at(s).cur, sc.state());
            const Rect b = sc.objects.at(s).cur;
            const Rgb565 c = f.at(b.x + 16, b.y + 24);
            for (int k = 0; k < n; ++k) {
                CHECK_NE(static_cast<int>(seen[k]), static_cast<int>(c));
            }
            seen[n++] = c;
            // The tile corner stays background: the sprite is transparent
            // there, so a trail would be visible rather than covered.
            CHECK_EQ(static_cast<int>(f.at(b.x, b.y)),
                     static_cast<int>(Bg::expected(b.x, b.y)));
        }
    }
    CHECK_EQ(n, 36);
}

LUMEN_TEST(scene_compositor, setting_the_same_cell_twice_marks_nothing_dirty) {
    Scene sc;
    Sheet sh(32, 48, 4, 9);
    const int s = sc.objects.spawn(&sh.img, 32, 48, ObjLayer::kCharacter,
                                   fx(240), fx(300), 16, 46, 46);
    sc.objects.begin_update();
    sc.objects.set_cell(s, 2, 5);
    CHECK(sc.objects.needs_redraw(s));
    sc.objects.begin_update();
    sc.objects.set_cell(s, 2, 5);        // identical
    CHECK_FALSE(sc.objects.needs_redraw(s));
    // An idle character holding one pose must cost nothing at all.
    for (int i = 0; i < 30; ++i) {
        sc.objects.begin_update();
        sc.objects.set_cell(s, 2, 5);
        CHECK_EQ(sc.objects.redraw_count(), 0);
    }
    // Changing only the column is a change.
    sc.objects.begin_update();
    sc.objects.set_cell(s, 1, 5);
    CHECK(sc.objects.needs_redraw(s));
    // Changing only the row is a change.
    sc.objects.begin_update();
    sc.objects.set_cell(s, 1, 6);
    CHECK(sc.objects.needs_redraw(s));
}

LUMEN_TEST(scene_compositor, a_walking_character_crossing_animated_elements_leaves_nothing) {
    // ROUTE B's shape: the anchor walks along the ground while the 32x48 sprite
    // rectangle overlaps two animated elements. Checked against a full
    // reference render after every step.
    Scene sc;
    Sheet sh(32, 48, 4, 9);
    Frame f;
    render_full(f, sc);
    Frame before = f;

    CharacterWalk w;
    WalkConfig cfg;
    cfg.cycle_ms = 1200;
    cfg.stride_px[0] = 14;
    cfg.stride_px[1] = 40;
    cfg.stride_px[2] = 40;
    cfg.stride_px[3] = 12;
    w.configure(cfg);
    // The flowers sit at [144,432,40,35] and the pool at [83,368,88,22] in the
    // real scene; the Scene fixture uses the same rectangles.
    w.reset(fx(129), fx(434), Facing::kRight);

    const int s = sc.objects.spawn(&sh.img, 32, 48, ObjLayer::kCharacter,
                                   w.pool_x(), w.pool_y(), 16, 46, 46);
    CHECK_LE(0, s);
    {
        DirtyList d;
        d.add(sc.objects.at(s).cur);
        render_incremental_and_check(f, sc, d, "spawn");
    }

    bool overlapped_flowers = false;
    bool overlapped_pool = false;
    w.set_speed_along(Facing::kRight, w.reference_speed(Facing::kRight));
    for (int step = 0; step < 70; ++step) {
        sc.objects.begin_update();
        w.advance(33333);
        sc.objects.set_position(s, w.pool_x(), w.pool_y());
        sc.objects.set_cell(s, static_cast<int>(w.facing()), w.row());

        // The elements advance on their own clocks, irregularly.
        DirtyList d;
        for (int e = 0; e < 3; ++e) {
            if ((step + e) % 4 == 0) {
                sc.env[e].frame = (sc.env[e].frame + 1) % 8;
                d.add(sc.env[e].rect);
            }
        }
        if (sc.objects.needs_redraw(s)) {
            d.add(sc.objects.at(s).prev);
            d.add(sc.objects.at(s).cur);
        }
        render_incremental_and_check(f, sc, d, "traveler over elements");

        const Rect cur = sc.objects.at(s).cur;
        if (!clip(cur, sc.env[0].rect).empty()) {
            overlapped_flowers = true;
        }
        if (!clip(cur, sc.env[1].rect).empty()) {
            overlapped_pool = true;
        }
    }
    // The test is not vacuous: the sprite really did cover both elements.
    CHECK(overlapped_flowers);
    CHECK(overlapped_pool);
    // And the anchor itself never entered either rectangle's row range in the
    // way the sprite did - the sprite rectangle is NOT the ground footprint.
    CHECK(w.py() == 434);

    // EXACT RESTORATION on removal.
    sc.objects.begin_update();
    sc.objects.despawn(s);
    DirtyList g;
    for (int i = 0; i < sc.objects.despawned_count(); ++i) {
        g.add(sc.objects.despawned_bounds(i));
    }
    for (int e = 0; e < 3; ++e) {
        sc.env[e].frame = 0;
        g.add(sc.env[e].rect);
    }
    render_incremental_and_check(f, sc, g, "traveler removed");
    CHECK(f == before);
}

LUMEN_TEST(scene_compositor, an_idle_character_over_an_animated_element_survives_its_redraws) {
    // The character does not move or change pose at all; the element animates
    // underneath. The character must stay drawn and on top, which it does only
    // because the element's region is composed complete, sprites included.
    Scene sc;
    Sheet sh(32, 48, 4, 9);
    Frame f;
    render_full(f, sc);
    const int s = sc.objects.spawn(&sh.img, 32, 48, ObjLayer::kCharacter,
                                   fx(160), fx(455), 16, 46, 46);
    sc.objects.set_cell(s, 0, 0);
    DirtyList d0;
    d0.add(sc.objects.at(s).cur);
    render_incremental_and_check(f, sc, d0, "spawn idle");
    CHECK_FALSE(clip(sc.objects.at(s).cur, sc.env[0].rect).empty());

    for (int i = 0; i < 9; ++i) {
        sc.objects.begin_update();
        sc.env[0].frame = (sc.env[0].frame + 1) % 9;
        DirtyList d;
        d.add(sc.env[0].rect);          // only the element is dirty
        CHECK_EQ(sc.objects.redraw_count(), 0);
        render_incremental_and_check(f, sc, d, "element under an idle character");
    }
    // Still there, still the idle cell.
    const Rect b = sc.objects.at(s).cur;
    CHECK_EQ(static_cast<int>(f.at(b.x + 16, b.y + 24)),
             static_cast<int>(sh.colour(0, 0)));
}

LUMEN_TEST(scene_compositor, a_character_turning_through_all_four_facings_leaves_no_residue) {
    Scene sc;
    Sheet sh(32, 48, 4, 9);
    Frame f;
    render_full(f, sc);
    Frame before = f;

    CharacterWalk w;
    WalkConfig cfg;
    cfg.stride_px[0] = 14;
    cfg.stride_px[1] = 40;
    cfg.stride_px[2] = 40;
    cfg.stride_px[3] = 12;
    w.configure(cfg);
    w.reset(fx(270), fx(281), Facing::kDown);

    const int s = sc.objects.spawn(&sh.img, 32, 48, ObjLayer::kCharacter,
                                   w.pool_x(), w.pool_y(), 16, 46, 46);
    DirtyList d0;
    d0.add(sc.objects.at(s).cur);
    render_incremental_and_check(f, sc, d0, "spawn");

    const Facing order[4] = {Facing::kDown, Facing::kRight, Facing::kLeft, Facing::kUp};
    bool seen[4] = {false, false, false, false};
    for (int seg = 0; seg < 4; ++seg) {
        w.set_speed_along(order[seg], w.reference_speed(order[seg]));
        for (int i = 0; i < 20; ++i) {
            sc.objects.begin_update();
            w.advance(33333);
            sc.objects.set_position(s, w.pool_x(), w.pool_y());
            sc.objects.set_cell(s, static_cast<int>(w.facing()), w.row());
            DirtyList d;
            if (sc.objects.needs_redraw(s)) {
                d.add(sc.objects.at(s).prev);
                d.add(sc.objects.at(s).cur);
            }
            render_incremental_and_check(f, sc, d, "turning");
        }
        seen[static_cast<int>(w.facing())] = true;
        // Stop and settle to idle.
        w.set_velocity(0, 0);
        for (int i = 0; i < 10; ++i) {
            sc.objects.begin_update();
            w.advance(33333);
            sc.objects.set_position(s, w.pool_x(), w.pool_y());
            sc.objects.set_cell(s, static_cast<int>(w.facing()), w.row());
            DirtyList d;
            if (sc.objects.needs_redraw(s)) {
                d.add(sc.objects.at(s).prev);
                d.add(sc.objects.at(s).cur);
            }
            render_incremental_and_check(f, sc, d, "idling");
        }
        CHECK_EQ(w.row(), kIdleRow);
    }
    for (int i = 0; i < 4; ++i) {
        CHECK(seen[i]);
    }

    sc.objects.begin_update();
    sc.objects.despawn(s);
    DirtyList g;
    for (int i = 0; i < sc.objects.despawned_count(); ++i) {
        g.add(sc.objects.despawned_bounds(i));
    }
    render_incremental_and_check(f, sc, g, "removed");
    CHECK(f == before);
}

LUMEN_TEST(scene_compositor, the_character_workload_fits_the_region_budget) {
    // Fourteen elements plus one character is 16 rectangles before merging -
    // the pilot's real worst case, well inside the 64-slot list. Recorded so
    // the figure in the handoff is asserted rather than asserted-in-prose.
    CHECK_EQ(14 + 2 * 1, 16);
    CHECK_LE(16, kMaxDirtyRegions);
    // And the full projected population still binds on the POOL, not the list.
    CHECK(14 + 2 * 10 <= kMaxDirtyRegions);
    CHECK_EQ(kMaxMovingObjects, 16);
}

// --- CH02-P2: scaled destination bounds through the shared compositor ----

LUMEN_TEST(scene_compositor, a_scale_change_alone_is_restored_exactly) {
    // "Correct restoration when a sprite changes size" - with the anchor
    // stationary, so the only thing moving is the size.
    Scene sc;
    Sheet sh(32, 48, 4, 9);
    Frame f;
    render_full(f, sc);
    Frame before = f;

    const int s = sc.objects.spawn(&sh.img, 32, 48, ObjLayer::kCharacter,
                                   fx(240), fx(300), 16, 46, 46);
    sc.objects.set_cell(s, 0, 0);
    DirtyList d0;
    d0.add(sc.objects.at(s).cur);
    render_incremental_and_check(f, sc, d0, "spawn");

    // Grow one pixel at a time, then shrink back. Every step is checked
    // against a full reference render.
    for (int h = 48; h <= 54; ++h) {
        sc.objects.begin_update();
        sc.objects.set_dest_size(s, perspective_width_for(h), h);
        DirtyList d;
        d.add(sc.objects.at(s).prev);
        d.add(sc.objects.at(s).cur);
        render_incremental_and_check(f, sc, d, "growing");
    }
    for (int h = 54; h >= 42; --h) {
        sc.objects.begin_update();
        sc.objects.set_dest_size(s, perspective_width_for(h), h);
        DirtyList d;
        d.add(sc.objects.at(s).prev);
        d.add(sc.objects.at(s).cur);
        render_incremental_and_check(f, sc, d, "shrinking");
    }

    // The anchor never moved.
    CHECK_EQ(sc.objects.at(s).px(), 240);
    CHECK_EQ(sc.objects.at(s).py(), 300);

    sc.objects.begin_update();
    sc.objects.despawn(s);
    DirtyList g;
    for (int i = 0; i < sc.objects.despawned_count(); ++i) {
        g.add(sc.objects.despawned_bounds(i));
    }
    render_incremental_and_check(f, sc, g, "removed");
    CHECK(f == before);
}

LUMEN_TEST(scene_compositor, moving_and_resizing_in_the_same_update_restores_exactly) {
    // The adversarial case §10 names: position and size change together, so
    // the previous bounds differ from the current ones in BOTH origin and
    // extent. Over animated elements, so the restore has to be composed from
    // their current frames too.
    Scene sc;
    Sheet sh(32, 48, 4, 9);
    Frame f;
    render_full(f, sc);
    Frame before = f;

    const int s = sc.objects.spawn(&sh.img, 32, 48, ObjLayer::kCharacter,
                                   fx(120), fx(434), 16, 46, 46);
    sc.objects.set_dest_size(s, perspective_width_for(42), 42);
    DirtyList d0;
    d0.add(sc.objects.at(s).cur);
    render_incremental_and_check(f, sc, d0, "spawn small");

    bool grew = false;
    bool over_element = false;
    for (int step = 0; step < 60; ++step) {
        sc.objects.begin_update();
        // Walk right AND grow, one height per five steps.
        const int h = 42 + step / 5;
        sc.objects.set_position(s, fx(120 + step * 2), fx(434));
        sc.objects.set_dest_size(s, perspective_width_for(h), h);
        sc.objects.set_cell(s, 2, 1 + (step % 8));
        if (h > 42) {
            grew = true;
        }
        DirtyList d;
        for (int e = 0; e < 3; ++e) {
            if ((step + e) % 3 == 0) {
                sc.env[e].frame = (sc.env[e].frame + 1) % 8;
                d.add(sc.env[e].rect);
            }
        }
        d.add(sc.objects.at(s).prev);
        d.add(sc.objects.at(s).cur);
        render_incremental_and_check(f, sc, d, "moving and resizing");
        if (!clip(sc.objects.at(s).cur, sc.env[0].rect).empty()) {
            over_element = true;
        }
    }
    CHECK(grew);
    CHECK(over_element);

    sc.objects.begin_update();
    sc.objects.despawn(s);
    DirtyList g;
    for (int i = 0; i < sc.objects.despawned_count(); ++i) {
        g.add(sc.objects.despawned_bounds(i));
    }
    for (int e = 0; e < 3; ++e) {
        sc.env[e].frame = 0;
        g.add(sc.env[e].rect);
    }
    render_incremental_and_check(f, sc, g, "removed");
    CHECK(f == before);
}

LUMEN_TEST(scene_compositor, two_characters_at_different_scales_compose_correctly) {
    // "Correct overlapping character composition" with perspective: the nearer
    // one is larger AND must be drawn in front, by DEPTH - not by size.
    Scene sc;
    Sheet sh(32, 48, 4, 9);
    Frame f;
    render_full(f, sc);
    Frame before = f;

    // Far: higher on screen, smaller. Near: lower, larger.
    const int far_c = sc.objects.spawn(&sh.img, 32, 48, ObjLayer::kCharacter,
                                       fx(250), fx(300), 16, 46, 46);
    const int near_c = sc.objects.spawn(&sh.img, 32, 48, ObjLayer::kCharacter,
                                        fx(250), fx(320), 16, 46, 46);
    sc.objects.set_dest_size(far_c, perspective_width_for(42), 42);
    sc.objects.set_dest_size(near_c, perspective_width_for(54), 54);
    sc.objects.set_cell(far_c, 0, 0);
    sc.objects.set_cell(near_c, 1, 0);

    DirtyList d0;
    d0.add(sc.objects.at(far_c).cur);
    d0.add(sc.objects.at(near_c).cur);
    render_incremental_and_check(f, sc, d0, "two scales");

    // Depth decides: the nearer anchor sorts later and draws on top.
    int order[kMaxMovingObjects];
    const int n = sc.objects.draw_order(order, kMaxMovingObjects);
    CHECK_EQ(n, 2);
    CHECK_EQ(order[0], far_c);
    CHECK_EQ(order[1], near_c);

    // And SIZE alone must not reorder them: make the far one the larger and
    // the order must be unchanged, because its anchor is still further away.
    sc.objects.begin_update();
    sc.objects.set_dest_size(far_c, perspective_width_for(54), 54);
    sc.objects.set_dest_size(near_c, perspective_width_for(42), 42);
    const int m = sc.objects.draw_order(order, kMaxMovingObjects);
    CHECK_EQ(m, 2);
    CHECK_EQ(order[0], far_c);
    CHECK_EQ(order[1], near_c);
    DirtyList d;
    d.add(sc.objects.at(far_c).prev);
    d.add(sc.objects.at(far_c).cur);
    d.add(sc.objects.at(near_c).prev);
    d.add(sc.objects.at(near_c).cur);
    render_incremental_and_check(f, sc, d, "swapped sizes");

    sc.objects.begin_update();
    sc.objects.despawn(far_c);
    sc.objects.despawn(near_c);
    DirtyList g;
    for (int i = 0; i < sc.objects.despawned_count(); ++i) {
        g.add(sc.objects.despawned_bounds(i));
    }
    render_incremental_and_check(f, sc, g, "both removed");
    CHECK(f == before);
}

LUMEN_TEST(scene_compositor, a_scaled_sprite_clipped_at_the_panel_edge_is_exact) {
    Scene sc;
    Sheet sh(32, 48, 4, 9);
    Frame f;
    render_full(f, sc);
    Frame before = f;

    const int s = sc.objects.spawn(&sh.img, 32, 48, ObjLayer::kCharacter,
                                   fx(-10), fx(300), 16, 46, 46);
    sc.objects.set_dest_size(s, perspective_width_for(54), 54);
    DirtyList d0;
    d0.add(sc.objects.at(s).cur);
    render_incremental_and_check(f, sc, d0, "spawn off-edge");
    for (int x = -10; x <= 490; x += 7) {
        sc.objects.begin_update();
        sc.objects.set_position(s, fx(x), fx(300));
        DirtyList d;
        d.add(sc.objects.at(s).prev);
        d.add(sc.objects.at(s).cur);
        render_incremental_and_check(f, sc, d, "scaled edge crossing");
    }
    sc.objects.begin_update();
    sc.objects.despawn(s);
    DirtyList g;
    for (int i = 0; i < sc.objects.despawned_count(); ++i) {
        g.add(sc.objects.despawned_bounds(i));
    }
    render_incremental_and_check(f, sc, g, "removed");
    CHECK(f == before);
}

LUMEN_TEST(scene_compositor, the_perspective_sweep_is_reference_exact_end_to_end) {
    // The pilot's demonstration route, in miniature: walk from the far end of
    // the walkable span to the near end, taking the perspective height from
    // the engine at every step, with the environment animating throughout.
    Scene sc;
    Sheet sh(32, 48, 4, 9);
    Frame f;
    render_full(f, sc);
    Frame before = f;

    Perspective persp;
    PerspectiveConfig pc;
    pc.enabled = true;
    persp.configure(pc);

    CharacterWalk w;
    WalkConfig wc;
    wc.stride_px[0] = 14;
    wc.stride_px[1] = 40;
    wc.stride_px[2] = 40;
    wc.stride_px[3] = 12;
    w.configure(wc);
    w.reset(fx(240), fx(kWalkableFarY), Facing::kDown);

    const int s = sc.objects.spawn(&sh.img, 32, 48, ObjLayer::kCharacter,
                                   w.pool_x(), w.pool_y(), 16, 46, 46);
    DirtyList d0;
    d0.add(sc.objects.at(s).cur);
    render_incremental_and_check(f, sc, d0, "spawn");

    int smallest = 999;
    int largest = 0;
    w.set_speed_along(Facing::kDown, w.reference_speed(Facing::kDown) * 4);
    for (int step = 0; step < 240; ++step) {
        sc.objects.begin_update();
        const int h = persp.displayed_height(w.py());
        w.set_perspective_scale((h * kObjOne) / kCharSrcHeight);
        w.advance(33333);
        sc.objects.set_position(s, w.pool_x(), w.pool_y());
        sc.objects.set_cell(s, static_cast<int>(w.facing()), w.row());
        sc.objects.set_dest_size(s, perspective_width_for(h), h);
        if (h < smallest) {
            smallest = h;
        }
        if (h > largest) {
            largest = h;
        }
        DirtyList d;
        for (int e = 0; e < 3; ++e) {
            if ((step + e) % 5 == 0) {
                sc.env[e].frame = (sc.env[e].frame + 1) % 8;
                d.add(sc.env[e].rect);
            }
        }
        if (sc.objects.needs_redraw(s)) {
            d.add(sc.objects.at(s).prev);
            d.add(sc.objects.at(s).cur);
        }
        render_incremental_and_check(f, sc, d, "perspective sweep");
    }
    // The sweep really did change size, across most of the range.
    CHECK_EQ(smallest, 42);
    CHECK(largest >= 50);

    sc.objects.begin_update();
    sc.objects.despawn(s);
    DirtyList g;
    for (int i = 0; i < sc.objects.despawned_count(); ++i) {
        g.add(sc.objects.despawned_bounds(i));
    }
    for (int e = 0; e < 3; ++e) {
        sc.env[e].frame = 0;
        g.add(sc.env[e].rect);
    }
    render_incremental_and_check(f, sc, g, "removed");
    CHECK(f == before);
}

LUMEN_TEST(scene_compositor, the_scaled_workload_stays_inside_the_budgets) {
    // Larger destination rectangles cost more dirty pixels. The figures, so
    // the handoff quotes measurements rather than guesses.
    const int unscaled = 32 * 48;
    const int largest = perspective_width_for(54) * 54;
    const int smallest = perspective_width_for(42) * 42;
    CHECK_EQ(unscaled, 1536);
    CHECK_EQ(largest, 36 * 54);
    CHECK_EQ(largest, 1944);
    CHECK_EQ(smallest, 28 * 42);
    CHECK_EQ(smallest, 1176);
    // Worst case is +26.6% of one sprite's area, and two rectangles per object.
    CHECK(largest * 100 / unscaled == 126);
    // Even at the largest size, ten characters are 38,880 px - 16.9% of the
    // panel before merging, and the region count is unchanged by scaling.
    CHECK_EQ(largest * 2 * 10, 38880);
    CHECK(largest * 2 * 10 < 480 * 480);
    CHECK_LE(14 + 2 * 10, kMaxDirtyRegions);
}
