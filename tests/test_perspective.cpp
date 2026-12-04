// SPDX-License-Identifier: MIT
// CH02-P2 character perspective. The properties §14 asks for, each asserted.
#include <cstdint>
#include <vector>

#include "lumen/asset_image.h"
#include "lumen/moving_object.h"
#include "lumen/perspective.h"
#include "lumen_test.h"

using namespace lumen;

namespace {

PerspectiveConfig provisional() {
    PerspectiveConfig c;
    c.enabled = true;
    c.far_y = kWalkableFarY;      // 193
    c.near_y = kWalkableNearY;    // 436
    c.min_height = 42;            // 87.5% of 48
    c.max_height = 54;            // 112.5%
    c.unity_y = kMeasuredUnityY;  // 243, the cottage door's threshold
    c.hysteresis_rows = 2;
    return c;
}

// A 4x9 character sheet whose every cell is a solid, cell-specific colour,
// with a 1-px transparent border so clipping and transparency are visible.
struct Sheet {
    std::vector<std::uint8_t> idx;
    std::vector<Rgb565> pal;
    AssetImage img;
    Sheet() {
        idx.assign(static_cast<std::size_t>(128) * 432, 0);
        pal.resize(64);
        pal[0] = 0x0000;
        for (std::size_t i = 1; i < pal.size(); ++i) {
            pal[i] = static_cast<Rgb565>(0x2000 | (i * 977u & 0x1FFF));
        }
        for (int c = 0; c < 4; ++c) {
            for (int r = 0; r < 9; ++r) {
                const std::uint8_t v = static_cast<std::uint8_t>(1 + (c * 9 + r));
                for (int y = 0; y < 48; ++y) {
                    for (int x = 0; x < 32; ++x) {
                        const bool body = x >= 1 && x < 31 && y >= 1 && y < 47;
                        idx[static_cast<std::size_t>(r * 48 + y) * 128 + c * 32 + x] =
                            body ? v : 0;
                    }
                }
            }
        }
        img.data = idx.data();
        img.width = 128;
        img.height = 432;
        img.format = AssetFormat::kIndexed8;
        img.palette = pal.data();
        img.palette_size = static_cast<int>(pal.size());
        img.transparent_index = 0;
        img.scale = 1;
    }
    Rgb565 colour(int col, int row) const { return pal[1 + (col * 9 + row)]; }
};

struct Frame {
    std::vector<Rgb565> px;
    Surface s;
    explicit Frame(Rgb565 fill = 0x0001)
        : px(static_cast<std::size_t>(480) * 480, fill) {
        s.pixels = px.data();
        s.w = 480;
        s.h = 480;
        s.stride = 480;
    }
    Rgb565 at(int x, int y) const {
        return px[static_cast<std::size_t>(y) * 480 + static_cast<std::size_t>(x)];
    }
};

constexpr std::int32_t fx(int p) { return p * kObjOne; }

}  // namespace

LUMEN_TEST(perspective, the_measured_anchor_gives_the_authored_size) {
    // THE one measured calibration point: the cottage door's threshold at
    // y = 243. A character standing there is drawn at exactly 32x48.
    Perspective p;
    p.configure(provisional());
    CHECK_EQ(p.ideal_height(kMeasuredUnityY), kCharSrcHeight);
    CHECK_EQ(p.ideal_height(243), 48);
    CHECK_EQ(p.percent_of_authored(48), 100);
    CHECK_EQ(perspective_width_for(48), 32);
}

LUMEN_TEST(perspective, a_single_line_would_have_MISSED_the_measured_anchor) {
    // Why the curve is two segments. y=243 is 50 rows below far_y=193 and 193
    // above near_y=436, so a single line from 42 to 54 would give:
    //     42 + (54-42) * 50 / 243  =  42 + 2.47  =  44
    // at the one depth the project actually measured. The hinge exists so the
    // measurement is honoured rather than approximated.
    const int single_line = 42 + ((54 - 42) * (243 - 193) + 243 / 2) / (436 - 193);
    CHECK_EQ(single_line, 44);
    Perspective p;
    p.configure(provisional());
    CHECK_EQ(p.ideal_height(243), 48);
    CHECK_NE(p.ideal_height(243), single_line);
}

LUMEN_TEST(perspective, the_scale_range_and_its_limits_are_honoured) {
    Perspective p;
    p.configure(provisional());
    // The extremes.
    CHECK_EQ(p.ideal_height(kWalkableFarY), 42);
    CHECK_EQ(p.ideal_height(kWalkableNearY), 54);
    CHECK_EQ(p.percent_of_authored(42), 88);   // 87.5 rounds to 88
    CHECK_EQ(p.percent_of_authored(54), 113);  // 112.5 rounds to 113
    // The owner's stated displayed dimensions.
    CHECK_EQ(perspective_width_for(42), 28);
    CHECK_EQ(perspective_width_for(54), 36);
    // CLAMPED outside the span, never extrapolated: a character somehow at
    // y=0 or y=479 must not be drawn at an absurd size.
    CHECK_EQ(p.ideal_height(0), 42);
    CHECK_EQ(p.ideal_height(-500), 42);
    CHECK_EQ(p.ideal_height(479), 54);
    CHECK_EQ(p.ideal_height(100000), 54);
    // Monotonic: deeper is never larger.
    int prev = 0;
    for (int y = kWalkableFarY; y <= kWalkableNearY; ++y) {
        const int h = p.ideal_height(y);
        CHECK(h >= prev);
        CHECK(h >= 42 && h <= 54);
        prev = h;
    }
}

LUMEN_TEST(perspective, adjustable_limits_and_reference_points_take_effect) {
    Perspective p;
    PerspectiveConfig c = provisional();
    c.min_height = 36;
    c.max_height = 60;
    c.unity_y = 300;
    p.configure(c);
    CHECK_EQ(p.ideal_height(c.far_y), 36);
    CHECK_EQ(p.ideal_height(c.near_y), 60);
    CHECK_EQ(p.ideal_height(300), 48);     // the new unity depth
    CHECK_EQ(p.height_steps(), 25);

    // A rejected configuration leaves the previous one intact.
    PerspectiveConfig bad = c;
    bad.near_y = bad.far_y - 1;            // inverted
    p.configure(bad);
    CHECK_EQ(p.ideal_height(300), 48);
    CHECK_EQ(p.config().near_y, c.near_y);
}

LUMEN_TEST(perspective, one_pixel_increments_beat_five_tiers_and_the_figures_say_why) {
    Perspective p;
    p.configure(provisional());
    // 13 distinct heights across 243 rows of walkable depth.
    CHECK_EQ(p.height_steps(), 13);
    CHECK_EQ(p.rows_per_step(), (436 - 193) / 12);
    CHECK_EQ(p.rows_per_step(), 20);
    // Five discrete tiers over the same span would change size every 60 rows
    // and jump 3 px at a time - which is what "conspicuous size jumps" means.
    const int five_tier_rows = (436 - 193) / 4;
    CHECK_EQ(five_tier_rows, 60);
    CHECK(p.rows_per_step() < five_tier_rows);
    // And no step is larger than one pixel.
    for (int y = kWalkableFarY; y < kWalkableNearY; ++y) {
        const int d = p.ideal_height(y + 1) - p.ideal_height(y);
        CHECK(d == 0 || d == 1);
    }
}

LUMEN_TEST(perspective, hysteresis_stops_oscillation_on_a_boundary) {
    Perspective p;
    p.configure(provisional());
    // Find a row where the ideal height changes.
    int boundary = -1;
    for (int y = kWalkableFarY; y < kWalkableNearY; ++y) {
        if (p.ideal_height(y + 1) != p.ideal_height(y)) {
            boundary = y + 1;
            break;
        }
    }
    CHECK(boundary > 0);

    // Settle just below the boundary.
    p.reset();
    const int below = p.displayed_height(boundary - 1);
    CHECK_EQ(below, p.ideal_height(boundary - 1));

    // Jitter back and forth ACROSS the boundary by one row. The displayed
    // height must not change: that is the oscillation the brief forbids.
    for (int i = 0; i < 20; ++i) {
        CHECK_EQ(p.displayed_height(boundary), below);
        CHECK_EQ(p.displayed_height(boundary - 1), below);
    }
    CHECK(p.changes_suppressed() > 0u);
    CHECK_EQ(p.height_changes(), 0u);

    // Move decisively past it and the size does change.
    const int after = p.displayed_height(boundary + 4);
    CHECK_NE(after, below);
    CHECK_EQ(p.height_changes(), 1u);
}

LUMEN_TEST(perspective, hysteresis_does_not_lag_behind_a_walking_character) {
    // The brief forbids significant temporal lag. Walking the whole span one
    // row at a time, the displayed height must track the ideal within one
    // pixel the whole way, and must arrive exactly at both ends.
    Perspective p;
    p.configure(provisional());
    p.reset();
    int worst = 0;
    for (int y = kWalkableFarY; y <= kWalkableNearY; ++y) {
        const int shown = p.displayed_height(y);
        const int ideal = p.ideal_height(y);
        const int lag = shown > ideal ? shown - ideal : ideal - shown;
        if (lag > worst) {
            worst = lag;
        }
    }
    CHECK_LE(worst, 1);
    CHECK_EQ(p.displayed_height(kWalkableNearY), 54);
    // And back again.
    for (int y = kWalkableNearY; y >= kWalkableFarY; --y) {
        p.displayed_height(y);
    }
    CHECK_EQ(p.displayed_height(kWalkableFarY), 42);
}

LUMEN_TEST(perspective, disabled_means_the_authored_size_exactly) {
    Perspective p;
    PerspectiveConfig c = provisional();
    c.enabled = false;
    p.configure(c);
    for (int y = 0; y < 480; y += 7) {
        CHECK_EQ(p.ideal_height(y), kCharSrcHeight);
        CHECK_EQ(p.displayed_height(y), kCharSrcHeight);
    }
    CHECK_EQ(p.height_changes(), 0u);
    // Enabling it mid-run adopts the correct height at once rather than
    // crawling towards it from 48.
    p.set_enabled(true);
    CHECK_EQ(p.displayed_height(kWalkableFarY), 42);
}

// --- anchor preservation ------------------------------------------------

LUMEN_TEST(perspective, the_anchor_does_not_move_when_the_scale_changes) {
    // THE requirement of §6: no vertical jumping, no floating, no sinking, no
    // horizontal drift, no movement caused by scaling alone.
    MovingObjectPool pool;
    Sheet sh;
    const int s = pool.spawn(&sh.img, 32, 48, ObjLayer::kCharacter,
                             fx(240), fx(300), 16, 46, 46);
    CHECK_LE(0, s);

    for (int h = 42; h <= 54; ++h) {
        const int w = perspective_width_for(h);
        pool.begin_update();
        pool.set_dest_size(s, w, h);
        const Rect b = pool.at(s).cur;
        // The ground-contact pixel is the object's position, every time.
        const int anchor_screen_x = b.x + perspective_anchor_x_for(w, 16);
        const int anchor_screen_y = b.y + perspective_anchor_y_for(h, 46);
        CHECK_EQ(anchor_screen_x, 240);
        CHECK_EQ(anchor_screen_y, 300);
        CHECK_EQ(b.w, w);
        CHECK_EQ(b.h, h);
    }
}

LUMEN_TEST(perspective, scaling_alone_never_moves_the_character) {
    // Cycle through every height twice without touching the position. The
    // anchor must be bit-identical every time, and the bounds must depend only
    // on the height - not on the order the heights were visited.
    MovingObjectPool pool;
    Sheet sh;
    const int s = pool.spawn(&sh.img, 32, 48, ObjLayer::kCharacter,
                             fx(137), fx(411), 16, 46, 46);
    Rect first[13];
    for (int h = 42; h <= 54; ++h) {
        pool.begin_update();
        pool.set_dest_size(s, perspective_width_for(h), h);
        first[h - 42] = pool.at(s).cur;
    }
    // Walk back down and compare.
    for (int h = 54; h >= 42; --h) {
        pool.begin_update();
        pool.set_dest_size(s, perspective_width_for(h), h);
        CHECK(pool.at(s).cur == first[h - 42]);
    }
    CHECK_EQ(pool.at(s).px(), 137);
    CHECK_EQ(pool.at(s).py(), 411);
}

LUMEN_TEST(perspective, restoring_the_authored_size_restores_the_unscaled_bounds) {
    MovingObjectPool pool;
    Sheet sh;
    const int s = pool.spawn(&sh.img, 32, 48, ObjLayer::kCharacter,
                             fx(240), fx(300), 16, 46, 46);
    const Rect unscaled = pool.at(s).cur;
    CHECK(unscaled == (Rect{224, 254, 32, 48}));

    pool.begin_update();
    pool.set_dest_size(s, 36, 54);
    CHECK_FALSE(pool.at(s).cur == unscaled);

    // 0,0 means "the authored size", and must land exactly back.
    pool.begin_update();
    pool.set_dest_size(s, 0, 0);
    CHECK(pool.at(s).cur == unscaled);
    // So must setting the authored size explicitly.
    pool.begin_update();
    pool.set_dest_size(s, 32, 48);
    CHECK(pool.at(s).cur == unscaled);
}

LUMEN_TEST(perspective, an_unchanged_displayed_size_marks_nothing_dirty) {
    // "Unchanged displayed scale and pose must not trigger unnecessary
    // redraws." A character standing still at one depth must cost nothing even
    // with perspective enabled.
    MovingObjectPool pool;
    Sheet sh;
    const int s = pool.spawn(&sh.img, 32, 48, ObjLayer::kCharacter,
                             fx(240), fx(300), 16, 46, 46);
    pool.begin_update();
    pool.set_dest_size(s, 34, 51);
    CHECK(pool.needs_redraw(s));

    for (int i = 0; i < 30; ++i) {
        pool.begin_update();
        pool.set_dest_size(s, 34, 51);     // identical
        CHECK_FALSE(pool.needs_redraw(s));
        CHECK_EQ(pool.redraw_count(), 0);
    }
    // A scale change ALONE must mark it dirty, even with no movement.
    pool.begin_update();
    pool.set_dest_size(s, 34, 52);
    CHECK(pool.needs_redraw(s));
    CHECK_FALSE(pool.at(s).prev == pool.at(s).cur);
}

// --- source-to-destination sampling -------------------------------------

LUMEN_TEST(perspective, equal_sizes_sample_exactly_like_the_unscaled_blit) {
    // The scaled path must be a strict generalisation: at 1:1 it has to produce
    // the identical pixels, or every existing test is testing a second code
    // path by accident.
    Sheet sh;
    Frame a, b;
    const Rect src{64, 96, 32, 48};          // column 2, row 2
    draw_asset_frame(a.s, sh.img, src, 100, 150);
    draw_asset_frame_scaled(b.s, sh.img, src, Rect{100, 150, 32, 48});
    for (int y = 0; y < 480; ++y) {
        for (int x = 0; x < 480; ++x) {
            CHECK_EQ(static_cast<int>(a.at(x, y)), static_cast<int>(b.at(x, y)));
        }
    }
}

LUMEN_TEST(perspective, scaled_output_contains_only_source_colours) {
    // NEAREST NEIGHBOUR, no blending: every drawn pixel must be a colour the
    // artist chose. A bilinear filter would invent intermediate values, and
    // blending the magenta key would fringe the character's edge.
    Sheet sh;
    for (int h : {42, 45, 48, 51, 54}) {
        const int w = perspective_width_for(h);
        Frame f;
        draw_asset_frame_scaled(f.s, sh.img, Rect{32, 48, 32, 48},
                                Rect{200, 200, w, h});
        const Rgb565 want = sh.colour(1, 1);
        int body = 0;
        for (int y = 200; y < 200 + h; ++y) {
            for (int x = 200; x < 200 + w; ++x) {
                const Rgb565 c = f.at(x, y);
                // Either untouched background, or the cell's one colour.
                CHECK(c == 0x0001 || c == want);
                if (c == want) {
                    ++body;
                }
            }
        }
        CHECK(body > 0);
        // The key is never drawn: the 1-px transparent border means the corner
        // must still hold the background.
        CHECK_EQ(static_cast<int>(f.at(200, 200)), 0x0001);
    }
}

LUMEN_TEST(perspective, binary_transparency_survives_every_scale) {
    Sheet sh;
    for (int h = 42; h <= 54; ++h) {
        const int w = perspective_width_for(h);
        Frame f;
        draw_asset_frame_scaled(f.s, sh.img, Rect{0, 0, 32, 48},
                                Rect{100, 100, w, h});
        // The transparent border maps to at least the outermost destination
        // row and column, so the frame's corners stay background.
        CHECK_EQ(static_cast<int>(f.at(100, 100)), 0x0001);
        CHECK_EQ(static_cast<int>(f.at(100 + w - 1, 100)), 0x0001);
        CHECK_EQ(static_cast<int>(f.at(100, 100 + h - 1)), 0x0001);
        // Nothing outside the destination rectangle is touched.
        CHECK_EQ(static_cast<int>(f.at(99, 100)), 0x0001);
        CHECK_EQ(static_cast<int>(f.at(100 + w, 100)), 0x0001);
    }
}

LUMEN_TEST(perspective, a_scaled_sprite_clips_at_the_surface_and_at_a_band) {
    Sheet sh;
    // Off the left and top edges.
    {
        Frame f;
        const Rect touched = draw_asset_frame_scaled(
            f.s, sh.img, Rect{0, 0, 32, 48}, Rect{-10, -12, 36, 54});
        CHECK_EQ(touched.x, 0);
        CHECK_EQ(touched.y, 0);
        // Nothing wrapped to the far edge.
        CHECK_EQ(static_cast<int>(f.at(479, 0)), 0x0001);
        CHECK_EQ(static_cast<int>(f.at(0, 479)), 0x0001);
    }
    // A STAGING BAND: a 12-row clip must draw its slice and nothing else, and
    // the slice must equal the corresponding rows of the full draw.
    {
        Frame full;
        draw_asset_frame_scaled(full.s, sh.img, Rect{0, 0, 32, 48},
                                Rect{200, 200, 36, 54});
        for (int band = 192; band < 264; band += 12) {
            Frame part;
            const Rect saved = part.s.set_clip(Rect{0, band, 480, 12});
            draw_asset_frame_scaled(part.s, sh.img, Rect{0, 0, 32, 48},
                                    Rect{200, 200, 36, 54});
            part.s.set_clip(saved);
            for (int y = 0; y < 480; ++y) {
                for (int x = 0; x < 480; ++x) {
                    const bool inside = y >= band && y < band + 12;
                    const int want = inside ? static_cast<int>(full.at(x, y)) : 0x0001;
                    CHECK_EQ(static_cast<int>(part.at(x, y)), want);
                }
            }
        }
    }
}

LUMEN_TEST(perspective, a_partially_off_atlas_source_is_refused_not_guessed) {
    // The unscaled path draws the overlap of a clipped source. The scaled path
    // cannot: which part of the destination would the missing source occupy?
    // So it refuses, rather than inventing an answer.
    Sheet sh;
    Frame f;
    const Rect touched = draw_asset_frame_scaled(
        f.s, sh.img, Rect{120, 400, 32, 48}, Rect{100, 100, 36, 54});
    CHECK(touched.empty());
    CHECK_EQ(static_cast<int>(f.at(100, 100)), 0x0001);
}

LUMEN_TEST(perspective, the_perspective_engine_costs_no_static_memory) {
    // Per character, and nothing global: the config is 7 ints and a bool, the
    // state is an int, a bool and two counters. Asserted so a future field
    // cannot quietly make this a memory decision.
    CHECK(sizeof(PerspectiveConfig) <= 32u);
    CHECK(sizeof(Perspective) <= 64u);
    // And the scaled draw allocates nothing: it samples into the caller's
    // surface. There is no buffer to size, which is the whole argument for
    // Approach A over pre-scaled variants.
    CHECK_EQ(sizeof(MovingObject) % 4u, 0u);
}
