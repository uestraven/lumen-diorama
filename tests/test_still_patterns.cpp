// SPDX-License-Identifier: MIT
// M0-F defect B: the static pattern suite.
//
// These tests cannot say anything about shimmer - that is a physical
// observation and only the owner can make it. What they can establish is that
// the patterns are what the report claims they are, which matters because the
// whole experiment rests on the owner's results being attributed to the right
// stimulus. A "1-pixel vertical stripe" that is actually two pixels wide, or a
// pattern whose printed RGB565 values do not match the pixels, would produce a
// confidently wrong conclusion.
//
// They also pin down determinism: a pattern must draw identically every time,
// or the framebuffer checksum the owner uses to prove the image is being held
// would be meaningless.
#include <set>
#include <vector>

#include "lumen/geometry.h"
#include "lumen/raster.h"
#include "lumen/still_patterns.h"
#include "lumen_test.h"

using namespace lumen;

namespace {

struct Fb {
    std::vector<Rgb565> storage;
    Surface s;
    explicit Fb(Rgb565 init = 0)
        : storage(static_cast<std::size_t>(kPhysicalWidth) * kPhysicalHeight, init) {
        s.pixels = storage.data();
        s.w = kPhysicalWidth;
        s.h = kPhysicalHeight;
        s.stride = kPhysicalWidth;
    }
    Rgb565 at(int x, int y) const {
        return storage[static_cast<std::size_t>(y) * kPhysicalWidth +
                       static_cast<std::size_t>(x)];
    }
};

int index_of(const char* name) {
    const int i = static_pattern_by_name(name);
    CHECK(i >= 0);
    return i;
}

}  // namespace

LUMEN_TEST(patterns_static, the_suite_is_not_empty_and_every_entry_is_described) {
    CHECK(static_pattern_count() >= 20);
    for (int i = 0; i < static_pattern_count(); ++i) {
        CHECK(static_pattern_name(i)[0] != '\0');
        CHECK(static_pattern_purpose(i)[0] != '\0');
        CHECK(shimmer_probe_name(static_pattern_probe(i))[0] != '\0');
    }
}

LUMEN_TEST(patterns_static, names_are_unique_and_resolvable) {
    // The owner records results against these names, so a duplicate would make a
    // result ambiguous.
    std::set<std::string> seen;
    for (int i = 0; i < static_pattern_count(); ++i) {
        const std::string name = static_pattern_name(i);
        CHECK(seen.insert(name).second);
        CHECK_EQ(static_pattern_by_name(name.c_str()), i);
    }
    CHECK_EQ(static_pattern_by_name("no-such-pattern"), -1);
    CHECK_EQ(static_pattern_by_name(""), -1);
    CHECK_EQ(static_pattern_by_name(nullptr), -1);
}

LUMEN_TEST(patterns_static, out_of_range_indices_draw_nothing_and_report_nothing) {
    Fb fb(0x55AA);
    draw_static_pattern(fb.s, -1);
    draw_static_pattern(fb.s, static_pattern_count());
    draw_static_pattern(fb.s, 99999);
    for (Rgb565 v : fb.storage) {
        CHECK_EQ(static_cast<int>(v), 0x55AA);
    }
    CHECK_EQ(static_pattern_name(-1)[0], '\0');
    CHECK_EQ(static_pattern_feature_px(-1), 0);
}

LUMEN_TEST(patterns_static, every_pattern_writes_every_pixel) {
    // A pattern that left pixels untouched would be showing the previous mode's
    // image in those places, which during a shimmer hunt would be actively
    // misleading.
    for (int i = 0; i < static_pattern_count(); ++i) {
        Fb fb(0x55AA);
        draw_static_pattern(fb.s, i);
        int untouched = 0;
        for (Rgb565 v : fb.storage) {
            if (v == 0x55AA) {
                ++untouched;
            }
        }
        // 0x55AA is not a colour any pattern uses, so any remaining instance is
        // an unwritten pixel.
        CHECK_EQ(untouched, 0);
    }
}

LUMEN_TEST(patterns_static, every_pattern_is_deterministic) {
    for (int i = 0; i < static_pattern_count(); ++i) {
        Fb a;
        Fb b;
        draw_static_pattern(a.s, i);
        draw_static_pattern(b.s, i);
        CHECK(a.storage == b.storage);
        // And drawing twice over itself changes nothing.
        draw_static_pattern(a.s, i);
        CHECK(a.storage == b.storage);
    }
}

LUMEN_TEST(patterns_static, solid_patterns_use_exactly_one_colour) {
    for (const char* name : {"black", "white", "red", "green", "blue", "gray25", "gray50",
                             "gray75", "teal"}) {
        const int i = index_of(name);
        Rgb565 a = 0;
        Rgb565 b = 0;
        static_pattern_colors(i, &a, &b);
        CHECK_EQ(static_cast<int>(a), static_cast<int>(b));
        Fb fb;
        draw_static_pattern(fb.s, i);
        for (Rgb565 v : fb.storage) {
            CHECK_EQ(static_cast<int>(v), static_cast<int>(a));
        }
    }
}

LUMEN_TEST(patterns_static, the_documented_rgb565_values_are_the_pixels_drawn) {
    // The report prints these values and the owner may quote them. They must be
    // the values actually on the glass.
    for (int i = 0; i < static_pattern_count(); ++i) {
        if (static_pattern_probe(i) == ShimmerProbe::kRealistic) {
            continue;  // gradient and texture use many colours by design
        }
        Rgb565 a = 0;
        Rgb565 b = 0;
        static_pattern_colors(i, &a, &b);
        Fb fb;
        draw_static_pattern(fb.s, i);
        for (Rgb565 v : fb.storage) {
            CHECK(v == a || v == b);
        }
    }
}

LUMEN_TEST(patterns_static, vstripe1_changes_every_column_and_no_row) {
    // The precise claim the experiment rests on: the data lines toggle on every
    // pixel clock, and are identical from one line to the next.
    const int i = index_of("vstripe1");
    Fb fb;
    draw_static_pattern(fb.s, i);
    for (int y = 0; y < kPhysicalHeight; ++y) {
        for (int x = 1; x < kPhysicalWidth; ++x) {
            CHECK(fb.at(x, y) != fb.at(x - 1, y));
        }
    }
    for (int y = 1; y < kPhysicalHeight; ++y) {
        for (int x = 0; x < kPhysicalWidth; ++x) {
            CHECK_EQ(static_cast<int>(fb.at(x, y)), static_cast<int>(fb.at(x, y - 1)));
        }
    }
}

LUMEN_TEST(patterns_static, hstripe1_changes_every_row_and_no_column) {
    // The other half of the decisive pair: along any row the data lines never
    // change, so a data setup/hold marginality has nothing to get wrong.
    const int i = index_of("hstripe1");
    Fb fb;
    draw_static_pattern(fb.s, i);
    for (int y = 0; y < kPhysicalHeight; ++y) {
        for (int x = 1; x < kPhysicalWidth; ++x) {
            CHECK_EQ(static_cast<int>(fb.at(x, y)), static_cast<int>(fb.at(x - 1, y)));
        }
    }
    for (int y = 1; y < kPhysicalHeight; ++y) {
        CHECK(fb.at(0, y) != fb.at(0, y - 1));
    }
}

LUMEN_TEST(patterns_static, the_decisive_pair_differs_only_in_orientation) {
    // vstripe1 and hstripe1 must use the same colours and the same feature size,
    // or a difference in how they look could be attributed to contrast rather
    // than to orientation.
    const int v = index_of("vstripe1");
    const int h = index_of("hstripe1");
    Rgb565 va = 0;
    Rgb565 vb = 0;
    Rgb565 ha = 0;
    Rgb565 hb = 0;
    static_pattern_colors(v, &va, &vb);
    static_pattern_colors(h, &ha, &hb);
    CHECK_EQ(static_cast<int>(va), static_cast<int>(ha));
    CHECK_EQ(static_cast<int>(vb), static_cast<int>(hb));
    CHECK_EQ(static_pattern_feature_px(v), static_pattern_feature_px(h));

    // And one is the transpose of the other.
    Fb fv;
    Fb fh;
    draw_static_pattern(fv.s, v);
    draw_static_pattern(fh.s, h);
    for (int y = 0; y < kPhysicalHeight; ++y) {
        for (int x = 0; x < kPhysicalWidth; ++x) {
            CHECK_EQ(static_cast<int>(fv.at(x, y)), static_cast<int>(fh.at(y, x)));
        }
    }
}

LUMEN_TEST(patterns_static, stripe_and_checker_feature_sizes_are_what_they_claim) {
    for (const char* name : {"vstripe1", "vstripe2", "vstripe4"}) {
        const int i = index_of(name);
        const int f = static_pattern_feature_px(i);
        Fb fb;
        draw_static_pattern(fb.s, i);
        for (int x = 0; x < kPhysicalWidth; ++x) {
            // Within a run of `f` columns the colour is constant; at each
            // boundary it changes.
            if ((x % f) != 0) {
                CHECK_EQ(static_cast<int>(fb.at(x, 0)), static_cast<int>(fb.at(x - 1, 0)));
            } else if (x > 0) {
                CHECK(fb.at(x, 0) != fb.at(x - 1, 0));
            }
        }
    }
    for (const char* name : {"hstripe1", "hstripe2", "hstripe4"}) {
        const int i = index_of(name);
        const int f = static_pattern_feature_px(i);
        Fb fb;
        draw_static_pattern(fb.s, i);
        for (int y = 0; y < kPhysicalHeight; ++y) {
            if ((y % f) != 0) {
                CHECK_EQ(static_cast<int>(fb.at(0, y)), static_cast<int>(fb.at(0, y - 1)));
            } else if (y > 0) {
                CHECK(fb.at(0, y) != fb.at(0, y - 1));
            }
        }
    }
}

LUMEN_TEST(patterns_static, the_commensurability_probes_have_the_periods_they_claim) {
    // The round-3 experiment rests on these periods being exact: the model
    // predicts that a stripe period dividing 8 pixels behaves differently from
    // one that does not, so a pattern whose period is not what its name says
    // would invert the conclusion.
    struct Case {
        const char* name;
        int feature;
        bool divides_eight;
    };
    const Case cases[] = {
        {"vstripe1", 1, true},   // period 2
        {"vstripe2", 2, true},   // period 4
        {"vstripe3", 3, false},  // period 6
        {"vstripe4", 4, true},   // period 8
        {"vstripe5", 5, false},  // period 10
        {"vstripe6", 6, false},  // period 12
        {"vstripe8", 8, true},   // period 16
        {"vstripe16", 16, true}, // period 32
    };
    for (const Case& c : cases) {
        const int i = index_of(c.name);
        CHECK_EQ(static_pattern_feature_px(i), c.feature);
        const int period = c.feature * 2;
        CHECK_EQ((period % 8 == 0) || (8 % period == 0), c.divides_eight);

        Fb fb;
        draw_static_pattern(fb.s, i);
        // Column x and column x + period must be identical; x and x + feature
        // must differ.
        for (int x = 0; x + period < kPhysicalWidth; x += period) {
            CHECK_EQ(static_cast<int>(fb.at(x, 7)), static_cast<int>(fb.at(x + period, 7)));
            CHECK(fb.at(x, 7) != fb.at(x + c.feature, 7));
        }
        // And every row is identical, so the probe is purely horizontal.
        for (int y = 1; y < 8; ++y) {
            for (int x = 0; x < kPhysicalWidth; ++x) {
                CHECK_EQ(static_cast<int>(fb.at(x, y)), static_cast<int>(fb.at(x, 0)));
            }
        }
    }
}

LUMEN_TEST(patterns_static, every_stripe_probe_tiles_the_panel_with_no_partial_stripe) {
    // 480 = 2^5 x 3 x 5, so every probe period - 2, 4, 6, 8, 10, 12, 16, 32 -
    // divides it exactly and no probe has a truncated stripe at the right edge.
    //
    // Worth pinning, because a partial stripe would be a confound: the owner
    // would see a visibly different last column and might report it as part of
    // the artefact. An earlier version of this test asserted the opposite,
    // having assumed 480 was not divisible by 6, 10 and 12.
    for (const char* name : {"vstripe1", "vstripe2", "vstripe3", "vstripe4", "vstripe5",
                             "vstripe6", "vstripe8", "vstripe16"}) {
        const int f = static_pattern_feature_px(index_of(name));
        CHECK_EQ(kPhysicalWidth % (f * 2), 0);
        Fb fb;
        draw_static_pattern(fb.s, index_of(name));
        // The last stripe is full width: the final column matches the column one
        // full period earlier.
        CHECK_EQ(static_cast<int>(fb.at(kPhysicalWidth - 1, 0)),
                 static_cast<int>(fb.at(kPhysicalWidth - 1 - f * 2, 0)));
    }
}

LUMEN_TEST(patterns_static, checker1_alternates_on_both_axes) {
    const int i = index_of("checker1");
    Fb fb;
    draw_static_pattern(fb.s, i);
    for (int y = 1; y < kPhysicalHeight; ++y) {
        for (int x = 1; x < kPhysicalWidth; ++x) {
            CHECK(fb.at(x, y) != fb.at(x - 1, y));
            CHECK(fb.at(x, y) != fb.at(x, y - 1));
            CHECK_EQ(static_cast<int>(fb.at(x, y)), static_cast<int>(fb.at(x - 1, y - 1)));
        }
    }
}

LUMEN_TEST(patterns_static, the_phase_shifted_chequer_is_the_inverse_of_the_other) {
    const int a = index_of("checker1");
    const int b = index_of("checker1p");
    Fb fa;
    Fb fbuf;
    draw_static_pattern(fa.s, a);
    draw_static_pattern(fbuf.s, b);
    for (int y = 0; y < kPhysicalHeight; ++y) {
        for (int x = 0; x < kPhysicalWidth; ++x) {
            CHECK(fa.at(x, y) != fbuf.at(x, y));
        }
    }
}

LUMEN_TEST(patterns_static, the_line_count_probes_toggle_the_expected_number_of_lines) {
    // The line-count experiment depends on these counts being right: if red and
    // white stripes toggled the same number of data lines, comparing them would
    // say nothing.
    struct Case {
        const char* name;
        int expected_lines;
    };
    const Case cases[] = {
        {"vstripe1", 16},    // black <-> white: every line
        {"vred1", 5},        // five red lines
        {"vgreen1", 6},      // six green lines
        {"vblue1", 5},       // five blue lines
        {"vredgreen1", 11},  // red off and green on
        {"vlow1", 3},        // one step on each channel
    };
    for (const Case& c : cases) {
        const int i = index_of(c.name);
        Rgb565 a = 0;
        Rgb565 b = 0;
        static_pattern_colors(i, &a, &b);
        int lines = 0;
        const std::uint16_t diff = static_cast<std::uint16_t>(a ^ b);
        for (int bit = 0; bit < 16; ++bit) {
            if (((diff >> bit) & 1u) != 0u) {
                ++lines;
            }
        }
        CHECK_EQ(lines, c.expected_lines);
    }
}

LUMEN_TEST(patterns_static, the_low_contrast_probe_really_is_low_contrast) {
    const int i = index_of("vlow1");
    Rgb565 a = 0;
    Rgb565 b = 0;
    static_pattern_colors(i, &a, &b);
    // One step on each channel, and no more.
    CHECK_EQ(static_cast<int>(red5(b)) - static_cast<int>(red5(a)), 1);
    CHECK_EQ(static_cast<int>(green6(b)) - static_cast<int>(green6(a)), 1);
    CHECK_EQ(static_cast<int>(blue5(b)) - static_cast<int>(blue5(a)), 1);
}

LUMEN_TEST(patterns_static, the_gradient_is_monotonic_across_the_panel) {
    const int i = index_of("gradient");
    Fb fb;
    draw_static_pattern(fb.s, i);
    for (int x = 1; x < kPhysicalWidth; ++x) {
        CHECK(red5(fb.at(x, 0)) >= red5(fb.at(x - 1, 0)));
        CHECK(green6(fb.at(x, 0)) >= green6(fb.at(x - 1, 0)));
        CHECK(blue5(fb.at(x, 0)) >= blue5(fb.at(x - 1, 0)));
    }
    // Spans the full range.
    CHECK_EQ(static_cast<int>(red5(fb.at(0, 0))), 0);
    CHECK_EQ(static_cast<int>(red5(fb.at(kPhysicalWidth - 1, 0))), 31);
    CHECK_EQ(static_cast<int>(green6(fb.at(kPhysicalWidth - 1, 0))), 63);
    // Every row is identical, so the gradient probes horizontal behaviour only.
    for (int y = 1; y < kPhysicalHeight; ++y) {
        for (int x = 0; x < kPhysicalWidth; ++x) {
            CHECK_EQ(static_cast<int>(fb.at(x, y)), static_cast<int>(fb.at(x, 0)));
        }
    }
}

LUMEN_TEST(patterns_static, the_texture_has_real_variety) {
    const int i = index_of("texture");
    Fb fb;
    draw_static_pattern(fb.s, i);
    std::set<Rgb565> colours;
    for (Rgb565 v : fb.storage) {
        colours.insert(v);
    }
    // Eight palette entries plus the grid colour.
    CHECK(colours.size() >= 8);
    // And it is detailed: adjacent 2x2 blocks usually differ.
    int changes = 0;
    for (int x = 2; x < kPhysicalWidth; x += 2) {
        if (fb.at(x, 100) != fb.at(x - 2, 100)) {
            ++changes;
        }
    }
    CHECK(changes > kPhysicalWidth / 8);
}

LUMEN_TEST(patterns_static, patterns_honour_the_surface_clip) {
    // Not needed by the firmware, which always draws full-screen, but it means a
    // pattern can be used as a region fill without a surprise.
    Fb fb(0x1234);
    const Rect window{100, 100, 50, 40};
    fb.s.set_clip(window);
    draw_static_pattern(fb.s, index_of("white"));
    for (int y = 0; y < kPhysicalHeight; ++y) {
        for (int x = 0; x < kPhysicalWidth; ++x) {
            const Rgb565 want = contains(window, x, y) ? 0xFFFF : 0x1234;
            CHECK_EQ(static_cast<int>(fb.at(x, y)), static_cast<int>(want));
        }
    }
}
