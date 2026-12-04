// SPDX-License-Identifier: MIT
#include "firmware/diagnostics/scene_objects.h"

#include "pico/time.h"

#include "firmware/diagnostics/diag_sprites.h"
#include "firmware/renderer/environment.h"

namespace lumen {
namespace diag {
namespace {

// The scene geometry the scenarios are aimed at. Taken from the approved
// rectangles rather than restated as literals in the motion code, so a scenario
// cannot drift away from the element it is meant to cross.
Rect rect_of(fb::EnvElement e) { return fb::env_rect(e); }

MovingObjectPool g_pool;
ObjScenario g_scenario = ObjScenario::kNone;
ObjStats g_stats;
int g_fps = 30;  // the production baseline
std::uint32_t g_step = 0;
std::uint64_t g_start_us = 0;
std::uint64_t g_next_due_us = 0;
bool g_init = false;

// Slots this scenario owns. -1 means "not currently spawned", which scenario I
// relies on: an object that has been despawned leaves a hole, not a shuffle.
constexpr int kMaxScenarioSlots = 12;
int g_slot[kMaxScenarioSlots];
int g_slot_count = 0;

// Baselines, so the figures reported are for THIS scenario rather than
// cumulative since boot. `env reset` zeroes the environment's own counters and
// is deliberately not called here: a scenario must not disturb the measurement
// the environment is accumulating.
std::uint32_t g_skip_base = 0;
std::uint32_t g_overflow_base = 0;

std::uint32_t total_skipped_poses() {
    std::uint32_t n = 0;
    for (int i = 0; i < fb::kEnvElementCount; ++i) {
        n += fb::env_phase_skips(static_cast<fb::EnvElement>(i));
    }
    return n;
}

constexpr std::int32_t fx(int px) { return px * kObjOne; }

// Sub-pixel motion: a quarter of a pixel per step, so a sprite crosses a pixel
// boundary every fourth step and the bounds change on some steps and not on
// others. An integer-only sweep would never exercise that, and it is where a
// previous-bounds bug hides.
constexpr std::int32_t fx_q(int px, int quarters) {
    return px * kObjOne + quarters * (kObjOne / 4);
}

int spawn_small(int x, int y, ObjLayer layer) {
    const int s = g_pool.spawn(&diag_small_sprite(), kDiagSmallW, kDiagSmallH, layer,
                               fx(x), fx(y), kDiagSmallPivotX, kDiagSmallPivotY,
                               kDiagSmallDepthRow);
    if (s < 0) {
        ++g_stats.refused_spawns;
    } else {
        ++g_stats.spawns;
    }
    return s;
}

int spawn_large(int x, int y) {
    const int s = g_pool.spawn(&diag_large_sprite(), kDiagLargeW, kDiagLargeH,
                               ObjLayer::kCharacter, fx(x), fx(y), kDiagLargePivotX,
                               kDiagLargePivotY, kDiagLargeDepthRow);
    if (s < 0) {
        ++g_stats.refused_spawns;
    } else {
        ++g_stats.spawns;
    }
    return s;
}

void despawn_slot(int i) {
    if (i >= 0 && i < kMaxScenarioSlots && g_slot[i] >= 0) {
        g_pool.despawn(g_slot[i]);
        g_slot[i] = -1;
        ++g_stats.despawns;
    }
}

void clear_slots() {
    for (int i = 0; i < kMaxScenarioSlots; ++i) {
        g_slot[i] = -1;
    }
    g_slot_count = 0;
}

// A triangle wave in [0, span], so every sweep returns to where it started and
// a scenario left running indefinitely does not walk off the panel.
int sweep(std::uint32_t step, int span, int stride) {
    if (span <= 0 || stride <= 0) {
        return 0;
    }
    const int period = 2 * span / stride;
    if (period <= 0) {
        return 0;
    }
    const int p = static_cast<int>(step % static_cast<std::uint32_t>(period));
    const int half = period / 2;
    return (p <= half ? p : period - p) * stride;
}

// --- The scenarios ------------------------------------------------------

void seed(ObjScenario s) {
    clear_slots();
    switch (s) {
        case ObjScenario::kNone:
            break;
        case ObjScenario::kA:
            // Open ground, clear of every element rectangle: the control case.
            g_slot[0] = spawn_small(230, 250, ObjLayer::kAir);
            g_slot_count = 1;
            break;
        case ObjScenario::kB: {
            // The flowers. The single most natural place for a butterfly, and
            // one of the 26.7% of positions that overlap an animated rectangle.
            const Rect r = rect_of(fb::EnvElement::kE05Flowers);
            g_slot[0] = spawn_small(r.x - 20, r.y + r.h / 2, ObjLayer::kAir);
            g_slot_count = 1;
            break;
        }
        case ObjScenario::kC: {
            const Rect r = rect_of(fb::EnvElement::kE03Pool);
            g_slot[0] = spawn_small(r.x - 20, r.y + r.h / 2, ObjLayer::kGround);
            g_slot_count = 1;
            break;
        }
        case ObjScenario::kD: {
            // The middle current and the pool are vertically adjacent, so a
            // 12-row sprite placed across the seam spans both.
            const Rect a = rect_of(fb::EnvElement::kE03Middle);
            g_slot[0] = spawn_small(a.x + 20, a.bottom() + kDiagSmallPivotY - 1,
                                    ObjLayer::kGround);
            g_slot_count = 1;
            break;
        }
        case ObjScenario::kE:
            // Two sprites converging, on DIFFERENT layers, so draw order is
            // decided by the layer byte and not by which happens to be higher.
            g_slot[0] = spawn_small(250, 250, ObjLayer::kGround);
            g_slot[1] = spawn_small(330, 250, ObjLayer::kAir);
            g_slot_count = 2;
            break;
        case ObjScenario::kF:
        case ObjScenario::kG:
        case ObjScenario::kI:
        case ObjScenario::kK: {
            const Rect r = rect_of(fb::EnvElement::kE05Flowers);
            g_slot[0] = spawn_small(r.x + r.w / 2, r.y + r.h / 2, ObjLayer::kAir);
            g_slot_count = 1;
            break;
        }
        case ObjScenario::kH: {
            const Rect r = rect_of(fb::EnvElement::kE03Middle);
            g_slot[0] = spawn_small(r.x, r.y + r.h / 2, ObjLayer::kGround);
            g_slot_count = 1;
            break;
        }
        case ObjScenario::kJ:
            // Starts off the LEFT edge, so the first composition is already a
            // clipped one.
            g_slot[0] = spawn_small(-20, 250, ObjLayer::kAir);
            g_slot_count = 1;
            break;
        case ObjScenario::kL:
            // Ten inhabitant-scale plus two butterfly-scale: the projected
            // workload. AN ENGINEERING STRESS TEST, NOT A PERFORMANCE CLAIM.
            for (int i = 0; i < 10; ++i) {
                g_slot[i] = spawn_large(40 + i * 40, 250 + (i % 4) * 30);
            }
            g_slot[10] = spawn_small(150, 440, ObjLayer::kAir);
            g_slot[11] = spawn_small(270, 440, ObjLayer::kAir);
            g_slot_count = 12;
            break;
    }
    if (g_pool.count() > static_cast<int>(g_stats.max_objects)) {
        g_stats.max_objects = static_cast<std::uint32_t>(g_pool.count());
    }
}

// Advance the scenario by one step. The pool's begin_update() has already run,
// so every object's `prev` holds where it was.
void advance(ObjScenario s, std::uint32_t step) {
    switch (s) {
        case ObjScenario::kNone:
            break;
        case ObjScenario::kA:
            // A quarter-pixel per step across open ground.
            g_pool.set_position(g_slot[0], fx_q(230, static_cast<int>(step % 960u)),
                                fx(250));
            break;
        case ObjScenario::kB: {
            const Rect r = rect_of(fb::EnvElement::kE05Flowers);
            g_pool.set_position(g_slot[0], fx(r.x - 20 + sweep(step, r.w + 40, 1)),
                                fx(r.y + r.h / 2));
            g_pool.set_frame(g_slot[0], static_cast<int>((step / 3u) % kDiagSmallFrames));
            break;
        }
        case ObjScenario::kC: {
            const Rect r = rect_of(fb::EnvElement::kE03Pool);
            g_pool.set_position(g_slot[0], fx(r.x - 20 + sweep(step, r.w + 40, 2)),
                                fx(r.y + r.h / 2));
            g_pool.set_frame(g_slot[0], static_cast<int>((step / 2u) % kDiagSmallFrames));
            break;
        }
        case ObjScenario::kD: {
            const Rect a = rect_of(fb::EnvElement::kE03Middle);
            g_pool.set_position(g_slot[0], fx(a.x + sweep(step, a.w, 1)),
                                fx(a.bottom() + kDiagSmallPivotY - 1));
            break;
        }
        case ObjScenario::kE: {
            const int d = sweep(step, 44, 1);
            g_pool.set_position(g_slot[0], fx(250 + d), fx(250));
            g_pool.set_position(g_slot[1], fx(330 - d), fx(250));
            break;
        }
        case ObjScenario::kF:
            // NOTHING MOVES. Only the frame changes, so prev == cur and exactly
            // one region is dirty - the case where a renderer that marked two
            // rectangles unconditionally would do twice the work.
            g_pool.set_frame(g_slot[0], static_cast<int>(step % kDiagSmallFrames));
            break;
        case ObjScenario::kG:
            // The sprite does not change AT ALL. Everything that happens is the
            // element animating underneath it, and the sprite must stay on top -
            // which it does only because the element's region is composed
            // complete, sprites included.
            break;
        case ObjScenario::kH: {
            // Everything at once: the adversarial case.
            const Rect r = rect_of(fb::EnvElement::kE03Middle);
            g_pool.set_position(g_slot[0], fx(r.x + sweep(step, r.w, 3)),
                                fx(r.y + r.h / 2 + static_cast<int>(step % 5u)));
            g_pool.set_frame(g_slot[0], static_cast<int>(step % kDiagSmallFrames));
            break;
        }
        case ObjScenario::kI: {
            // Appear, fly for 24 steps, disappear, stay gone for 12. The gone
            // interval is what makes the restoration checkable: the rectangle
            // must hold the environment and nothing else.
            const std::uint32_t p = step % 36u;
            const Rect r = rect_of(fb::EnvElement::kE05Flowers);
            if (p == 0 && g_slot[0] < 0) {
                g_slot[0] = spawn_small(r.x + r.w / 2, r.y + r.h / 2, ObjLayer::kAir);
            } else if (p == 24 && g_slot[0] >= 0) {
                despawn_slot(0);
            } else if (p < 24 && g_slot[0] >= 0) {
                g_pool.set_position(g_slot[0], fx(r.x + r.w / 2 + static_cast<int>(p)),
                                    fx(r.y + r.h / 2));
                g_pool.set_frame(g_slot[0], static_cast<int>(p % kDiagSmallFrames));
            }
            break;
        }
        case ObjScenario::kJ:
            // -20 to 500 and back: both edges, every step clipped at the ends.
            g_pool.set_position(g_slot[0], fx(-20 + sweep(step, 520, 4)), fx(250));
            break;
        case ObjScenario::kK: {
            // 16 steps moving, 8 held still, 8 invisible, then shown again.
            const std::uint32_t p = step % 32u;
            const Rect r = rect_of(fb::EnvElement::kE05Flowers);
            if (p < 16) {
                g_pool.set_visible(g_slot[0], true);
                g_pool.set_position(g_slot[0], fx(r.x + r.w / 2 + static_cast<int>(p)),
                                    fx(r.y + r.h / 2));
            } else if (p < 24) {
                // PAUSED: no call at all, so prev == cur and nothing is dirty.
            } else if (p == 24) {
                g_pool.set_visible(g_slot[0], false);
            } else if (p == 31) {
                g_pool.set_visible(g_slot[0], true);
            }
            break;
        }
        case ObjScenario::kL: {
            for (int i = 0; i < 10; ++i) {
                const int dir = (i % 2) ? 1 : -1;
                const int d = dir * sweep(step + static_cast<std::uint32_t>(i * 3), 24, 2);
                g_pool.set_position(g_slot[i], fx(40 + i * 40 + d),
                                    fx(250 + (i % 4) * 30));
                g_pool.set_frame(g_slot[i],
                                 static_cast<int>((step + static_cast<std::uint32_t>(i)) %
                                                  kDiagLargeFrames));
            }
            for (int i = 10; i < 12; ++i) {
                g_pool.set_position(g_slot[i], fx(150 + (i - 10) * 120 + sweep(step, 90, 3)),
                                    fx(440 - static_cast<int>(step % 7u)));
                g_pool.set_frame(g_slot[i], static_cast<int>(step % kDiagSmallFrames));
            }
            break;
        }
    }
}

void ensure_init() {
    if (g_init) {
        return;
    }
    clear_slots();
    g_init = true;
}

void restart_timing(std::uint64_t now_us) {
    g_start_us = now_us;
    g_next_due_us = now_us;
    g_step = 0;
}

}  // namespace

const char* obj_scenario_id(ObjScenario s) {
    switch (s) {
        case ObjScenario::kNone: return "-";
        case ObjScenario::kA: return "A";
        case ObjScenario::kB: return "B";
        case ObjScenario::kC: return "C";
        case ObjScenario::kD: return "D";
        case ObjScenario::kE: return "E";
        case ObjScenario::kF: return "F";
        case ObjScenario::kG: return "G";
        case ObjScenario::kH: return "H";
        case ObjScenario::kI: return "I";
        case ObjScenario::kJ: return "J";
        case ObjScenario::kK: return "K";
        case ObjScenario::kL: return "L";
    }
    return "?";
}

const char* obj_scenario_name(ObjScenario s) {
    switch (s) {
        case ObjScenario::kNone: return "no objects";
        case ObjScenario::kA: return "one sprite over static scenery";
        case ObjScenario::kB: return "one sprite crossing the animated flowers";
        case ObjScenario::kC: return "one sprite crossing animated water";
        case ObjScenario::kD: return "one sprite spanning two animated elements";
        case ObjScenario::kE: return "two sprites with overlapping bounds";
        case ObjScenario::kF: return "frame change with no movement";
        case ObjScenario::kG: return "element changing beneath a stationary sprite";
        case ObjScenario::kH: return "element, position and frame all changing";
        case ObjScenario::kI: return "appearance and disappearance";
        case ObjScenario::kJ: return "partially off-screen movement";
        case ObjScenario::kK: return "repeated pause, resume and reset";
        case ObjScenario::kL: return "ten inhabitant-scale + two butterfly-scale (STRESS)";
    }
    return "unknown";
}

const char* obj_scenario_purpose(ObjScenario s) {
    switch (s) {
        case ObjScenario::kNone:
            return "the fourteen-element environment exactly as accepted";
        case ObjScenario::kA:
            return "the control: no animated rectangle is touched, so a trail here "
                   "is a previous-bounds defect and nothing else";
        case ObjScenario::kB:
            return "THE defect's scenario: the vacated rectangle must hold the "
                   "flowers' CURRENT frame, not the static background";
        case ObjScenario::kC:
            return "the same, against water that changes every 600 ms";
        case ObjScenario::kD:
            return "two elements in one region - the composer must draw both";
        case ObjScenario::kE:
            return "draw order by layer, and transitive merging of overlapping "
                   "rectangles into one region written once";
        case ObjScenario::kF:
            return "prev == cur, so exactly ONE region must be dirty";
        case ObjScenario::kG:
            return "the sprite must survive a region it did not cause to be dirty";
        case ObjScenario::kH:
            return "everything changing together - the adversarial transition";
        case ObjScenario::kI:
            return "exact restoration: after the despawn the rectangle must hold "
                   "the environment and nothing else";
        case ObjScenario::kJ:
            return "clipping at both edges, with no wrap and no write outside the "
                   "panel";
        case ObjScenario::kK:
            return "a paused object must cost nothing, and resuming must not leave "
                   "a residue";
        case ObjScenario::kL:
            return "the projected object count. An ENGINEERING STRESS TEST, not a "
                   "production performance claim";
    }
    return "";
}

ObjScenario obj_scenario_from_letter(char c) {
    if (c >= 'a' && c <= 'z') {
        c = static_cast<char>(c - 'a' + 'A');
    }
    if (c < 'A' || c > 'L') {
        return ObjScenario::kNone;
    }
    return static_cast<ObjScenario>(static_cast<int>(ObjScenario::kA) + (c - 'A'));
}

void obj_select(ObjScenario s) {
    ensure_init();

    // Everything currently in the pool goes, and the rectangles it vacated are
    // committed - so switching scenarios cannot leave a sprite behind.
    g_pool.begin_update();
    for (int i = 0; i < kMaxScenarioSlots; ++i) {
        if (g_slot[i] >= 0) {
            g_pool.despawn(g_slot[i]);
            g_slot[i] = -1;
        }
    }
    for (int i = 0; i < g_pool.despawned_count(); ++i) {
        fb::env_commit_region(g_pool.despawned_bounds(i));
    }
    g_pool.clear();

    g_scenario = s;
    g_stats = ObjStats{};
    g_stats.requested_fps = static_cast<std::uint32_t>(g_fps);
    g_skip_base = total_skipped_poses();
    g_overflow_base = fb::env_stats().dirty_overflows;
    restart_timing(time_us_64());

    // The pool is attached unconditionally, including for kNone: a detached
    // pool and an empty one must produce the identical scene, and the only way
    // to know that is to run both through the same path.
    fb::env_attach_objects(&g_pool);
    seed(s);

    // Lay the scenario's objects down once, so the panel is correct before the
    // first paced step rather than after it.
    for (int i = 0; i < kMaxScenarioSlots; ++i) {
        if (g_slot[i] >= 0) {
            fb::env_commit_region(g_pool.at(g_slot[i]).cur);
        }
    }
}

ObjScenario obj_current() { return g_scenario; }

void obj_reset() {
    const ObjScenario s = g_scenario;
    obj_select(s);
}

const MovingObjectPool& obj_pool() { return g_pool; }

void obj_set_fps(int fps) {
    g_fps = (fps < 0) ? 0 : fps;
    g_stats.requested_fps = static_cast<std::uint32_t>(g_fps);
    g_next_due_us = time_us_64();
}

int obj_fps() { return g_fps; }

int obj_step(std::uint64_t now_us) {
    ensure_init();
    if (g_scenario == ObjScenario::kNone) {
        return -1;
    }

    // PACING, ENFORCED. Monotonic deadlines rather than sleeps, so one slow
    // update does not shift every later deadline - and a step that is not due
    // does not run, which is precisely what the environment mode does not do.
    if (g_fps > 0) {
        if (now_us < g_next_due_us) {
            return -1;
        }
        const std::uint64_t period = 1000000ull / static_cast<std::uint32_t>(g_fps);
        // How late this step is. Being late by a whole period means the previous
        // update overran, which is a missed deadline and is counted rather than
        // absorbed by advancing the schedule.
        const std::uint64_t late = now_us - g_next_due_us;
        if (late >= period) {
            ++g_stats.missed_deadlines;
            if (late > g_stats.worst_overrun_us) {
                g_stats.worst_overrun_us = static_cast<std::uint32_t>(late);
            }
            g_next_due_us = now_us + period;
        } else {
            g_next_due_us += period;
        }
    }

    const std::uint32_t t0 = time_us_32();

    // 1. Every object's previous bounds become fixed. Must happen before
    //    anything moves, and exactly once per update.
    g_pool.begin_update();
    // 2. The scenario moves things.
    advance(g_scenario, g_step);
    // 3. One shared update: elements advance from the clock, every changed
    //    element rectangle and every object rectangle goes into ONE dirty list,
    //    and each merged region is composed complete and written once.
    fb::env_tick(now_us / 1000ull);

    const std::uint32_t dt = time_us_32() - t0;
    ++g_step;
    ++g_stats.steps;
    g_stats.elapsed_us = now_us - g_start_us;
    g_stats.last_update_us = dt;
    g_stats.update_us_sum += dt;
    if (dt > g_stats.max_update_us) {
        g_stats.max_update_us = dt;
    }

    const fb::EnvStats& es = fb::env_stats();
    g_stats.last_regions = es.last_regions;
    g_stats.last_dirty_px = es.last_merged_px;
    if (es.last_regions > g_stats.max_regions) {
        g_stats.max_regions = es.last_regions;
    }
    if (es.last_regions_before_merge > g_stats.max_regions_before_merge) {
        g_stats.max_regions_before_merge = es.last_regions_before_merge;
    }
    if (es.last_merged_px > g_stats.max_dirty_px) {
        g_stats.max_dirty_px = es.last_merged_px;
    }
    g_stats.overflows = (es.dirty_overflows >= g_overflow_base)
                            ? es.dirty_overflows - g_overflow_base
                            : 0;
    if (es.last_regions > 0) {
        ++g_stats.steps_committed;
    }
    if (g_pool.count() > static_cast<int>(g_stats.max_objects)) {
        g_stats.max_objects = static_cast<std::uint32_t>(g_pool.count());
    }
    const std::uint32_t skips = total_skipped_poses();
    g_stats.skipped_poses = (skips >= g_skip_base) ? skips - g_skip_base : 0;

    // Rates in centi-Hz, so no floating point and no lost precision at 30 FPS.
    if (g_stats.elapsed_us > 0) {
        g_stats.achieved_centi_fps = static_cast<std::uint32_t>(
            (static_cast<std::uint64_t>(g_stats.steps) * 100000000ull) / g_stats.elapsed_us);
        g_stats.committed_centi_fps = static_cast<std::uint32_t>(
            (static_cast<std::uint64_t>(g_stats.steps_committed) * 100000000ull) /
            g_stats.elapsed_us);
    }

    return static_cast<int>(es.last_regions);
}

const ObjStats& obj_stats() { return g_stats; }

int obj_elements_under(int slot) {
    if (!g_pool.slot_active(slot)) {
        return 0;
    }
    return fb::env_layers_over(g_pool.at(slot).cur);
}

}  // namespace diag
}  // namespace lumen
