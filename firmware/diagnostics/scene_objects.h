// SPDX-License-Identifier: MIT
// Project LUMEN - deterministic moving-object scenarios, and the one paced mode.
//
// WHAT THIS IS FOR
//
// The shared compositor and the shared dirty list are proven pixel-exact on the
// host (tests/test_scene_compositor.cpp), where an incremental render can be
// compared against a full render of the same state. What the host cannot
// establish is anything about the RP2350, the panel, the beam-synchronised
// commit or the real cost of a region - and visual inspection of a moving
// sprite is a poor instrument for correctness, because a stale pixel that
// corrects itself a fraction of a second later looks like nothing.
//
// So this module supplies two things the hardware test needs:
//
//   DETERMINISM. Every scenario's motion is a pure function of a step counter.
//   The same scenario re-run produces the same positions, the same frames and
//   the same spawn and despawn instants, so two runs are comparable and a
//   defect is reproducible rather than anecdotal.
//
//   PACING THAT IS REAL. The environment mode is NOT frame-paced: its branch in
//   visual_tick() returns before the deadline check, so env_tick() runs free and
//   the 33,333 us budget is a production target rather than a limit that mode
//   enforces (risk R25). This mode enforces it. A step that is not due does not
//   run, a deadline that was missed is counted, and the achieved rate is
//   measured against the requested one - which is the measurement the 30 FPS
//   requirement actually needs.
//
// WHAT IT IS NOT
//
// The sprites are synthetic engineering patterns, not artwork - see
// diag_sprites.h. The motion is not behaviour: nothing here decides where a
// butterfly would go, because autonomous wildlife behaviour is not authorised
// during this task. Scenario L is an ENGINEERING STRESS TEST at the projected
// object count; it is not a production performance claim, and no figure from it
// describes what Willowbrook will do.
#ifndef LUMEN_FW_SCENE_OBJECTS_H
#define LUMEN_FW_SCENE_OBJECTS_H

#include <cstdint>

#include "lumen/geometry.h"
#include "lumen/moving_object.h"

namespace lumen {
namespace diag {

// The twelve scenarios. Each isolates one thing that can go wrong, in the order
// the defects were identified rather than in order of complexity.
enum class ObjScenario : int {
    kNone = 0,
    kA,  // one sprite over STATIC scenery - the control case
    kB,  // one sprite crossing the animated flowers - THE defect's scenario
    kC,  // one sprite crossing animated water
    kD,  // one sprite spanning TWO animated elements at once
    kE,  // two sprites whose bounds overlap - draw order and merging
    kF,  // frame changes with NO movement - prev == cur, one region
    kG,  // the element changes beneath a STATIONARY sprite
    kH,  // element frames, sprite position and sprite frame all change together
    kI,  // appearance and disappearance - exact restoration
    kJ,  // partially off-screen movement - clipping, both edges
    kK,  // repeated pause, resume and reset
    kL,  // ten inhabitant-scale + two butterfly-scale - the STRESS TEST
};

constexpr int kObjScenarioCount = 12;  // A..L

const char* obj_scenario_id(ObjScenario s);     // "A" .. "L", "-" for none
const char* obj_scenario_name(ObjScenario s);
const char* obj_scenario_purpose(ObjScenario s);  // what a failure here means

// Parse "A".."L" or "a".."l". Returns kNone for anything else.
ObjScenario obj_scenario_from_letter(char c);

// Select a scenario: despawn everything, spawn its object set, zero its step
// counter and its statistics. Does NOT touch the environmental elements'
// enabled state, their clocks or their phases - a scenario is about objects.
//
// Selecting kNone despawns everything and commits the vacated rectangles, so
// the panel returns to the environment exactly as it was.
void obj_select(ObjScenario s);
ObjScenario obj_current();

// Re-seed the current scenario and zero its statistics, without changing which
// scenario it is. The comparison primitive: run, measure, reset, run again.
void obj_reset();

// The pool, for inspection by the console. Never mutated by the caller.
const MovingObjectPool& obj_pool();

// One PACED step.
//
// Returns the number of regions committed, or -1 when the step was not due yet -
// which is the whole difference between this and the environment mode. The
// caller does not need to know the period.
int obj_step(std::uint64_t now_us);

// Requested application rate for this mode. 30 is the production baseline and
// the default; 0 means unpaced, which exists only so the paced and unpaced cases
// can be compared on the same workload.
void obj_set_fps(int fps);
int obj_fps();

struct ObjStats {
    // Pacing. `steps` counts steps that RAN; a step that was not due does not
    // count, so steps/elapsed is the achieved application rate and is directly
    // comparable to the requested one. That is the figure the environment mode
    // cannot produce.
    std::uint32_t steps = 0;
    std::uint32_t steps_committed = 0;  // steps that wrote at least one region
    std::uint64_t elapsed_us = 0;
    std::uint32_t requested_fps = 0;
    std::uint32_t achieved_centi_fps = 0;   // steps / elapsed
    std::uint32_t committed_centi_fps = 0;  // steps_committed / elapsed
    // A deadline is MISSED when the step became due while the previous one was
    // still running - the update took longer than the period. Counted rather
    // than smoothed away, because the average rate hides it.
    std::uint32_t missed_deadlines = 0;
    std::uint32_t worst_overrun_us = 0;  // how late the worst one was

    // Per-step cost. `update_us` spans the whole step: scenario advance, phase
    // advance, composition and every commit.
    std::uint32_t last_update_us = 0;
    std::uint32_t max_update_us = 0;
    std::uint64_t update_us_sum = 0;

    // Regions and area, from the SHARED list - what was actually written.
    std::uint32_t last_regions = 0;
    std::uint32_t max_regions = 0;
    std::uint32_t max_regions_before_merge = 0;
    std::uint32_t last_dirty_px = 0;
    std::uint32_t max_dirty_px = 0;
    std::uint32_t overflows = 0;

    // Pool bookkeeping. A REFUSED spawn is the pool being full: it returns -1
    // and the object does not exist. Counted, because an ambient creature that
    // silently never appears is invisible by design and a bug for an inhabitant.
    std::uint32_t spawns = 0;
    std::uint32_t despawns = 0;
    std::uint32_t refused_spawns = 0;
    std::uint32_t max_objects = 0;

    // Environmental poses passed over without being drawn, summed across every
    // element, during this scenario. The stutter an average rate hides.
    std::uint32_t skipped_poses = 0;
};

const ObjStats& obj_stats();

// Scenario-independent facts for the report: how many elements the sprite
// currently overlaps, and the pool's bounds.
int obj_elements_under(int slot);

}  // namespace diag
}  // namespace lumen

#endif  // LUMEN_FW_SCENE_OBJECTS_H
