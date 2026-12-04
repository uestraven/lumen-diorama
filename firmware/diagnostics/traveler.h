// SPDX-License-Identifier: MIT
// Project LUMEN - the CH02 Traveler deterministic pilot.
//
// ONE PRODUCTION CHARACTER, ON A VERIFIED ROUTE, THROUGH THE SHARED RENDERER.
//
// This is not a villager simulation. There is no schedule, no task, no
// destination chosen at run time and no interaction with anything. A fixed
// table of route segments drives `CharacterWalk`, which drives one slot of the
// shared `MovingObjectPool`, which is composed by the shared `compose_region()`
// alongside the fourteen accepted environmental animations. Every one of those
// pieces already existed; this file is the route and the pacing.
//
// WHY TWO ROUTES
//
// Route A is the art agent's illustrative route, independently assessed here
// (tools/ch02_diagrams.py recomputes the verification). It walks all four
// directions with stops between, and its sprite rectangle **never overlaps an
// animated element** - so it exercises a character over static scenery and
// cannot, by construction, reveal a frozen-water or frozen-foliage patch.
//
// Route B exists because of that. The anchor walks 71 px of garden ground while
// the 32x48 sprite rectangle overlaps `e05_flowers` at every position and
// `e03_c_pool` at 116 of 142 - two elements with slow phases (6,160 ms and
// 4,800 ms), so a stale patch would persist long enough to see. It is the
// animated-background restore test, and it is also the clearest demonstration
// that THE SPRITE RECTANGLE IS NOT THE GROUND FOOTPRINT: the anchor is on the
// path the whole way while the drawn rectangle is over a flower bed and a pool.
//
// Both routes were verified against the approved background: no anchor position
// lies on water, vegetation or dark structure, and no sprite position leaves
// the panel. The positive judgement that the ground is a path rests on the
// artwork and the owner's eye, not on a colour classifier - see
// docs/art/M1A_CH02_PILOT.md for why colour cannot separate a sunlit path from
// a thatched roof.
#ifndef LUMEN_FW_TRAVELER_H
#define LUMEN_FW_TRAVELER_H

#include <cstdint>

#include "lumen/character_walk.h"
#include "lumen/perspective.h"
#include "lumen/moving_object.h"

namespace lumen {
namespace diag {

enum class TravRoute : int {
    kNone = 0,
    kA,       // four directions, clear of every animated rectangle
    kB,       // sprite over the flowers and the pool - the restore test
    kC,       // CH02-P2: the DEPTH SWEEP. 16 verified waypoints spanning
              // y 210..470 - 261 rows, 11 of the 13 perspective heights -
              // with zero hard exclusions under the anchor at any of the
              // three extreme sizes. The perspective demonstration route.
    kShowcase,  // four verified standing positions: far, the cottage door
                // (the MEASURED unity depth), middle and near. Cycles between
                // them so the sizes can be compared directly.
};

const char* trav_route_id(TravRoute r);        // "-", "A", "B"
const char* trav_route_name(TravRoute r);
const char* trav_route_purpose(TravRoute r);
TravRoute trav_route_from_letter(char c);

// Is the production atlas linked into this build?
bool trav_available();

// Select a route: despawn, restore, re-seed, zero the statistics. kNone leaves
// the environment exactly as it was.
void trav_select(TravRoute r);
TravRoute trav_current();

// Re-seed the current route and zero its statistics. The comparison primitive.
void trav_reset();

// One PACED step. Returns the regions committed, or -1 when not due.
int trav_step(std::uint64_t now_us);

void trav_set_fps(int fps);
int trav_fps();

// --- calibration, WITHOUT touching the approved artwork ------------------
//
// The brief supplies initial stride projections and says plainly they are
// artistic projections rather than approved speeds. The artwork's own implied
// stride for left/right is 32-38 px per cycle (centre 35) against the
// projected 40, so the residual foot slide at the projection is 0.625 px per
// frame. These let the owner try other values on the panel; none of them
// changes a pixel of the atlas.
void trav_set_stride(Facing f, int px);
int trav_stride(Facing f);
void trav_set_cycle_ms(std::uint32_t ms);
std::uint32_t trav_cycle_ms();
void trav_set_hysteresis_px(int px);
int trav_hysteresis_px();
void trav_restore_projected();     // back to 1200 ms and 14/40/40/12

// --- CH02-P2 perspective -------------------------------------------------
//
// Enabled is OFF by default, so the shipped behaviour is the CH02 pilot the
// owner is already running and the comparison is a single command.
void trav_perspective_enable(bool on);
bool trav_perspective_on();

// Scale limits, as DESTINATION HEIGHTS in whole pixels. 42..54 is the owner's
// provisional 87.5%..112.5% of the authored 48.
void trav_set_height_range(int min_h, int max_h);
int trav_min_height();
int trav_max_height();

// Depth calibration points. `unity_y` defaults to 243 - the cottage door's
// threshold, the one MEASURED point.
void trav_set_depth_points(int far_y, int near_y, int unity_y);
int trav_far_y();
int trav_near_y();
int trav_unity_y();

void trav_set_scale_hysteresis(int rows);
int trav_scale_hysteresis();

// FIXED-SCALE COMPARISON. A non-zero height overrides the depth mapping, so
// the owner can hold the character at one size and walk the same route.
// Zero returns to the depth mapping.
void trav_set_fixed_height(int h);
int trav_fixed_height();

void trav_perspective_defaults();

const Perspective& trav_perspective();

// The displayed size right now, and the scale as a percentage of authored.
int trav_displayed_width();
int trav_displayed_height();
int trav_displayed_percent();

const CharacterWalk& trav_walk();
const MovingObjectPool& trav_pool();
int trav_slot();

// Which route segment is running, and how far through it.
int trav_segment();
int trav_segment_count();

struct TravStats {
    // Pacing - the same contract scene_objects.h documents: this mode ENFORCES
    // its deadline, unlike the environment mode.
    std::uint32_t steps = 0;
    std::uint32_t steps_committed = 0;
    std::uint64_t elapsed_us = 0;
    std::uint32_t requested_fps = 0;
    std::uint32_t achieved_centi_fps = 0;
    std::uint32_t committed_centi_fps = 0;
    std::uint32_t missed_deadlines = 0;
    std::uint32_t worst_overrun_us = 0;

    std::uint32_t last_update_us = 0;
    std::uint32_t max_update_us = 0;
    std::uint64_t update_us_sum = 0;

    std::uint32_t last_regions = 0;
    std::uint32_t max_regions = 0;
    std::uint32_t max_regions_before_merge = 0;
    std::uint32_t last_dirty_px = 0;
    std::uint32_t max_dirty_px = 0;
    std::uint32_t overflows = 0;

    // Locomotion, from CharacterWalk. `skipped_poses` here is the CHARACTER's
    // gait, counted apart from the environment's.
    std::uint32_t laps = 0;              // completed route circuits
    std::uint32_t facing_changes = 0;
    std::uint32_t facing_suppressed = 0;
    std::uint32_t gait_advances = 0;
    std::uint32_t gait_skipped = 0;
    std::uint32_t env_skipped_poses = 0;
    std::uint32_t idle_periods = 0;
    std::uint32_t distance_px = 0;       // whole pixels walked

    // CH02-P2.
    std::uint32_t scale_changes = 0;         // displayed height changes
    std::uint32_t scale_suppressed = 0;      // suppressed by hysteresis
    std::uint32_t min_height_seen = 0;
    std::uint32_t max_height_seen = 0;
};

const TravStats& trav_stats();

// How many animated elements the sprite currently overlaps - the figure that
// says whether the restore path is being exercised at all.
int trav_elements_under_sprite();

}  // namespace diag
}  // namespace lumen

#endif  // LUMEN_FW_TRAVELER_H
