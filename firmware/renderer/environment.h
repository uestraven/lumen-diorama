// SPDX-License-Identifier: MIT
// Project LUMEN - the Candidate B environmental animations.
//
// NINE ELEMENTS, NINE CLOCKS, NINE DISJOINT RECTANGLES
//
//   E01    waterwheel        [78,188,82,81]  16 fr  150 ms  2,400 ms loop
//   E02-A  tailrace          [86,269,61,51]   8 fr  120 ms    960 ms loop
//   E02-B  downstream wake  [104,320,85,16]  10 fr  160 ms  1,600 ms loop
//   E03-A1 approach current  [45,302,41,28]   8 fr  200 ms  1,600 ms loop
//   E03-A2 middle current    [64,338,114,28]  8 fr  200 ms  1,600 ms loop
//   E03-A3 lower outflow    [348,437,131,42]  8 fr  200 ms  1,600 ms loop
//   E03-B  bridge channel   [291,380,100,55]  8 fr  300 ms  2,400 ms loop
//   E03-C  pool reflections  [83,368,88,22]   8 fr  600 ms  4,800 ms loop
//   E04    chimney smoke     [318,15,42,49]   8 fr  200 ms  1,600 ms loop
//   E05-A  willow fronds     [405,83,43,73]   9 fr  200 ms  5,000 ms cycle
//   E05-C  flowers          [144,432,40,35]   9 fr  220 ms  6,160 ms cycle
//   E06-A1 main foliage      [126,26,92,48]   9 fr  200 ms  6,000 ms cycle  +500
//   E06-A2 outer foliage      [218,0,60,32]  10 fr  200 ms  6,000 ms cycle    +0
//   E06-A3 lower foliage      [86,74,54,58]  10 fr  200 ms  6,000 ms cycle +1000
//
// THE E05-B CANOPY IS RETIRED. Its 195-pixel moving footprint was the one
// element the owner found too subtle, and E06-A Variation C replaces it with
// three regions moving 2,363 pixels between them. A1's rectangle CONTAINS the
// retired [159,35,40,33], so the two could never be simultaneously active -
// and the retired atlas is not linked into this firmware at all. Source
// assets and the historical release are preserved.
//
// THE PASSING BREEZE is one gust travelling outward from the trunk. The three
// regions share one 6,000 ms cycle and differ only by phase offset; a LARGER
// offset puts an element further along its cycle, so A3 leads A1 by 500 ms and
// A1 leads A2 by 500 ms. Nothing can accidentally break that, because the
// phase is derived from absolute elapsed time and no start instant is stored.
//
// The visible DEPARTURE spacing is 700 ms then 300 ms rather than 500 and 500,
// because A1's authored sequence carries one more leading rest step than the
// other two. The order is the approved one; the spacing is the artwork's.
//
// E05 is the first vegetation, and the first to need anything new since E01.
// Three things make it different from everything above it:
//
//   IT RESTS. Water and smoke never stop. Vegetation responds to a gust and
//   then returns to stillness, so its cycle is a gust followed by a HOLD -
//   2,200 ms for the willow, 3,100 for the canopy, 3,300 for the flowers.
//
//   ITS FRAMES REPEAT. 14, 14 and 13 authored frames contain only 9, 6 and 9
//   DISTINCT images; the rest are the resting pose recurring inside the gust.
//   The atlas stores one copy of each, and a sequence maps logical phase to
//   runtime frame. The importer derives that mapping from the pixels, so it
//   cannot disagree with the artwork. 63,710 B saved, 39.5% of the raw size.
//
//   ITS RESTING FRAME IS THE BACKGROUND. The importer proves frame 0 and the
//   final logical phase are byte-identical to the approved background over the
//   WHOLE rectangle, mask included. So the scene at rest is the approved
//   artwork pixel for pixel, a sway can leave no residue, and restoration is
//   exact by construction rather than by care.
//
// Together those mean A RESTING ELEMENT COSTS NOTHING: no dirty region, no
// staging compose, no framebuffer write. Expressed instead as repeated atlas
// frames with phase-index comparison - the obvious implementation - the same
// artwork would redraw 2.50x, 2.80x and 4.01x as often while looking identical.
// And the canopy's 3,100 ms hold is 14.09 phases of 220 ms: a uniform-period
// atlas cannot express it at all without rounding an approved timing.
//
// E04 is the first element that is not water, and the first with no geometric
// interaction with anything: every water rectangle is at y >= 188 and the smoke
// is at y < 64.
//
// E04's tiles were COMPOSITED OFFLINE. The art agent delivered
// background-matched binary-alpha PNGs; tools/ and the build pipeline composite
// them against the authoritative background - background pixel where alpha is
// 0, smoke pixel where it is 255 - and store the result as opaque RGB565.
// There is no runtime alpha blending, no particle engine and no sprite
// positioning. The equivalence was proven per-pixel at integration:
// 0 mismatches over all eight frames.
//
// All THIRTY-SIX rectangle pairs are disjoint - asserted at compile time, not
// assumed - so no two elements can ever contend for a pixel and each commits
// its own region independently.
//
// DISJOINTNESS RESOLVES PIXEL OWNERSHIP AND NOTHING ELSE. It does not bound
// per-update cost: eight elements can still change phase in the same update and
// together touch 28,391 pixels, 12.32% of the panel. Whether that is affordable
// is a MEASUREMENT, not an inference from the geometry - see env_stats() and
// docs/milestones/M1A_E03_PHYSICAL_VALIDATION.md.
//
// WHY THE CLOCKS MUST STAY SEPARATE
//
// Each element derives its phase from elapsed time with its own period, so the
// combined pattern repeats only at the least common multiple of the three
// loops - 4,800 ms. Driving them from one counter, or from the application
// update count, would collapse that to a single visible beat and make the
// water pulse in time with the wheel. Moving water in a mill race does not do
// that.
//
// The phase is derived rather than accumulated (lumen/anim_phase.h), so the
// rates are the clock's and not the render loop's, and a region is marked dirty
// ONLY on the updates where that element's frame actually changed.
//
// WHY THE TILES ARE OPAQUE RGB565
//
// Each tile carries the scene behind it as well as the moving water, so a
// region is overwritten completely every phase and there is no restore step to
// get wrong. That makes the tiles' stationary pixels approved background
// pixels, which must stay byte-identical to the background - and the background
// is raw RGB565, so any quantisation would change them. tools/asset_import.py
// proves the property at build time against a per-element permitted-change
// mask: E01 0 violations over 16 frames, E02A 0 over 8, E02B 0 over 10.
//
// DISABLING RESTORES THE BACKGROUND. For E01-E04 frame 0 is an animation phase,
// not the still scene, so stopping without restoring would leave a frozen phase
// on the panel. For E05 frame 0 IS the still scene - proven at build time - so
// restoration and drawing the resting frame coincide; the code does not need to
// know which case it is in. With everything disabled the framebuffer must be
// identical to static Candidate B, which `fbhash` can prove.
#ifndef LUMEN_FW_ENVIRONMENT_H
#define LUMEN_FW_ENVIRONMENT_H

#include <cstdint>

#include "lumen/anim_phase.h"
#include "lumen/geometry.h"
#include "lumen/moving_object.h"
#include "lumen/scene_compositor.h"

#include "firmware/renderer/staging.h"

namespace lumen {
namespace fb {

enum class EnvElement : int {
    kE01Wheel = 0,
    kE02Tailrace,
    kE02Wake,
    kE03Approach,
    kE03Middle,
    kE03Outflow,
    kE03Bridge,
    kE03Pool,
    kE04Smoke,
    kE05Willow,
    kE05Flowers,
    kE06ACanopyMain,
    kE06ACanopyTip,
    kE06ACanopyLower,
};

constexpr int kEnvElementCount = 14;

// The E05 vegetation that survived the owner's review: willow and flowers, both
// approved at their delivered intensity. The E05 canopy is RETIRED - E06-A
// replaces it, and A1's rectangle contains the old one, so they could never be
// simultaneously active.
constexpr int kE05Count = 2;
constexpr EnvElement kE05Elements[kE05Count] = {
    EnvElement::kE05Willow, EnvElement::kE05Flowers};

// The E06-A passing breeze: three regions, ONE cycle, ordered offsets. The gust
// travels A3 -> A1 -> A2, outward from the trunk, 500 ms apart.
constexpr int kE06ACount = 3;
constexpr EnvElement kE06AElements[kE06ACount] = {
    EnvElement::kE06ACanopyLower,   // A3, leads
    EnvElement::kE06ACanopyMain,    // A1, +500 ms
    EnvElement::kE06ACanopyTip};    // A2, +500 ms again

// True for an element whose cycle has an authored resting state, so "no redraw"
// is the correct behaviour rather than a symptom.
bool env_rests(EnvElement e);

// The three directional currents, which the alternative timing below retimes
// together. Grouped because they are one artistic gesture in three rectangles.
constexpr int kE03CurrentCount = 3;
constexpr EnvElement kE03Currents[kE03CurrentCount] = {
    EnvElement::kE03Approach, EnvElement::kE03Middle, EnvElement::kE03Outflow};

// E01's three approved rotation speeds. Each is the same sixteen frames at a
// different phase duration; one revolution is eight loops, because the wheel
// has eightfold rotational symmetry.
//
//   slow      250 ms   4,000 ms loop   32.0 s/rev   1.875  RPM
//   moderate  150 ms   2,400 ms loop   19.2 s/rev   3.125  RPM  <- approved
//   fast      100 ms   1,600 ms loop   12.8 s/rev   4.6875 RPM
enum class WheelSpeed : int { kSlow = 0, kModerate, kFast };

constexpr std::uint32_t kWheelSlowMs = 250;
constexpr std::uint32_t kWheelModerateMs = 150;
constexpr std::uint32_t kWheelFastMs = 100;

const char* wheel_speed_name(WheelSpeed s);
std::uint32_t wheel_speed_period_ms(WheelSpeed s);

// Milli-RPM for a phase duration, so a report can state the mechanical
// rotation rate without floating point. 150 ms -> 3,125.
std::uint32_t wheel_milli_rpm(std::uint32_t period_ms);

const char* env_element_name(EnvElement e);
const char* env_element_id(EnvElement e);  // "e01", "e02a", "e02b"

bool env_available(EnvElement e);
Rect env_rect(EnvElement e);
std::uint16_t env_frames(EnvElement e);
std::uint32_t env_flash_bytes(EnvElement e);
std::uint32_t env_approved_period_ms(EnvElement e);
std::uint32_t env_period_ms(EnvElement e);
std::uint32_t env_loop_ms(EnvElement e);

// Per-element state.
void env_enable(EnvElement e);
void env_disable(EnvElement e);   // restores the approved background over its rect
bool env_enabled(EnvElement e);
int env_frame(EnvElement e);
std::uint32_t env_phase_changes(EnvElement e);
std::uint32_t env_phase_skips(EnvElement e);
bool env_paused(EnvElement e);

// E05 separates five quantities that are one thing for E01-E04. See
// engine/include/lumen/anim_phase.h for why; these report them apart.
int env_logical_phase(EnvElement e);         // step of the authored cycle
std::uint16_t env_source_frames(EnvElement e);   // frames as authored
std::uint16_t env_sequence_steps(EnvElement e);  // logical phases, 0 = identity
std::uint32_t env_rest_hold_ms(EnvElement e);
std::uint32_t env_phase_offset_ms(EnvElement e);
// Logical phase transitions that resolved to the frame already displayed, so no
// dirty region was marked. The sequence mechanism's return, counted.
std::uint32_t env_avoided_redraws(EnvElement e);
// Bytes the deduplicated atlas does NOT occupy, against storing every source
// frame.
std::uint32_t env_dedup_saved_bytes(EnvElement e);

void env_pause(EnvElement e);
void env_resume(EnvElement e);
void env_hold(EnvElement e, int frame);   // fixed phase, for deterministic comparison

// All three at once.
void env_enable_all();
void env_disable_all();           // restores static Candidate B over every rect
void env_pause_all();
void env_resume_all();

// Group controls. `kGroupE01`, `kGroupE02`, `kGroupE03` select by milestone, so
// the existing E01 and E02 commands keep working and E03 can be switched
// independently of them.
enum class EnvGroup : int { kE01 = 0, kE02, kE03, kE04, kE05, kE06A, kAll };
void env_group_enable(EnvGroup g);
void env_group_disable(EnvGroup g);
bool env_in_group(EnvElement e, EnvGroup g);
const char* env_group_name(EnvGroup g);

// Restore every approved default timing, and E01's approved moderate speed.
void env_restore_defaults();

// SMOKE ACTIVATION, kept separate from smoke PLAYBACK.
//
// The owner has approved an architectural direction for M4: chimney smoke
// should appear only at certain times of day, driven by household and mill
// activity, seasonal heating and possibly weather. NONE OF THAT IS IMPLEMENTED
// HERE, and nothing in the current smoke path depends on the RTC being valid.
//
// What exists now is the seam. `env_smoke_set_active()` is the single point a
// future activation policy will call, and the diagnostic commands call it too -
// so M4 replaces a caller rather than reaching into the renderer. Today the
// diagnostic environment displays CONTINUOUS smoke whenever the element is
// enabled, which is the approved M1-A behaviour.
//
// A future policy will also want gradual plume formation and dissipation rather
// than an abrupt switch. That is a ramp over the activation seam, not a change
// to playback: the frames are a loop either way.
void env_smoke_set_active(bool on);
bool env_smoke_active();

// The directional-current timing experiment.
//
// Default is the DELIVERED AND APPROVED 200 ms, giving a 1,600 ms loop and a
// combined pattern of 4,800 ms. The alternative retimes only the three
// currents to 280 ms: their loop becomes 2,240 ms, which introduces a factor of
// 7 that no other loop has, and the combined pattern stretches to 33,600 ms.
//
// THE ALTERNATIVE IS AN EXPERIMENT, NOT AN APPROVED REPLACEMENT. The default is
// what the owner approved and what `env defaults` returns to.
enum class CurrentTiming : int { kApproved200 = 0, kExperimental280 };

constexpr std::uint32_t kCurrentApprovedMs = 200;
constexpr std::uint32_t kCurrentExperimentalMs = 280;

void env_set_current_timing(CurrentTiming t);
CurrentTiming env_current_timing();
const char* env_current_timing_name(CurrentTiming t);

// The combined phase pattern's period: the least common multiple of every
// element's loop. 4,800 ms at the approved timings, 33,600 ms with the
// experiment. Computed rather than written down, so it cannot drift from the
// timings it describes.
std::uint32_t env_combined_period_ms();

void env_set_wheel_speed(WheelSpeed s);
WheelSpeed env_wheel_speed();

// Combined instrumentation, since the last reset.
// COUNTER SEMANTICS AND RESET BEHAVIOUR
//
// Every counter here is cumulative since the last `env reset`, which zeroes the
// whole struct and nothing else - it does not touch the elements' clocks, their
// phases, their enabled state or their offsets. So resetting the statistics
// cannot disturb the coordinated breeze.
//
// `updates` counts env_tick() calls, which in environment mode are UNPACED
// loop iterations - visual_tick() returns before the frame pacer. It is not an
// application frame rate and must not be reported as one (risk R25).
//
// FORCED against NATURAL: a forced draw was caused by a command (enable,
// resume, hold, force_redraw); a natural one by the clock crossing a phase
// boundary. `env on` forces all fourteen elements to draw in one update and so
// produces exactly the dirty-area figure a natural all-element alignment would.
// They are counted apart because the twelve-element worst-case observation
// could not be attributed without it.
struct EnvStats {
    std::uint32_t updates = 0;          // env_tick() calls - UNPACED, not FPS
    std::uint32_t avoided = 0;          // phase moved, displayed frame did not
    std::uint32_t updates_drawn = 0;    // calls where at least one element drew
    std::uint32_t multi_change = 0;     // calls where two or more drew
    std::uint32_t all_change = 0;       // calls where every element drew
    std::uint32_t max_simultaneous = 0; // most elements drawn in one call
    // Forced against natural - see the note above.
    std::uint32_t forced_draws = 0;         // element draws caused by a command
    std::uint32_t natural_draws = 0;        // element draws caused by the clock
    std::uint32_t forced_updates = 0;       // calls containing any forced draw
    std::uint32_t natural_all_change = 0;   // calls where every element changed NATURALLY
    std::uint32_t max_natural_simultaneous = 0;
    std::uint32_t max_forced_dirty_px = 0;
    std::uint32_t max_natural_dirty_px = 0;  // THE figure the analysis wants
    std::uint32_t last_dirty_px = 0;
    std::uint32_t max_dirty_px = 0;
    std::uint32_t last_regions = 0;
    std::uint32_t last_bands = 0;
    std::uint32_t last_compose_us = 0;
    std::uint32_t last_commit_us = 0;
    std::uint32_t last_total_us = 0;
    std::uint32_t max_compose_us = 0;
    std::uint32_t max_commit_us = 0;
    std::uint32_t max_total_us = 0;
    // R46: three framebuffer-write durations, because the sum cannot be
    // compared against one blanking interval. See CommitStats in staging.h.
    std::uint32_t max_band_commit_us = 0;    // worst SINGLE band write
    std::uint32_t max_region_commit_us = 0;  // worst SINGLE region, all its bands
    std::uint32_t beam_waits = 0;
    std::uint32_t beam_wait_us = 0;          // cumulative total
    std::uint32_t max_beam_wait_us = 0;      // worst SINGLE band wait
    std::uint32_t max_update_beam_wait_us = 0;  // worst per-UPDATE total

    // E06-B.1 §5, §7: the shared dirty list.
    //
    // `*_before_merge` counts rectangles CONTRIBUTED - one per changed element,
    // two per moved object, one per despawn - and `last_regions` counts what was
    // actually committed after merging. With no moving objects the two are
    // equal, because the fourteen element rectangles are disjoint; that equality
    // is what makes this implementation comparable to the accepted baseline.
    std::uint32_t last_regions_before_merge = 0;
    std::uint32_t max_regions_before_merge = 0;
    std::uint32_t max_merged_regions = 0;
    std::uint32_t last_obj_regions = 0;   // rectangles contributed by objects
    std::uint32_t max_obj_regions = 0;
    // Area of the MERGED regions - what was written. `last_dirty_px` is the sum
    // of the changed elements' own rectangles, which ignores both merging and
    // moving objects. The two differ as soon as anything overlaps.
    std::uint32_t last_merged_px = 0;
    std::uint32_t max_merged_px = 0;
    // Updates in which the list ran out of slots and WIDENED a region. Not a
    // failure - the update is bigger, never incorrect - but it must be visible,
    // because a silently enlarged update inflates every other measurement here.
    std::uint32_t dirty_overflows = 0;
    // Updates after which two committed regions overlapped. add() maintains
    // disjointness, so this must stay zero; it is checked rather than assumed
    // because an overlap means a pixel was written twice in one update, which
    // is the M0-F blink defect.
    std::uint32_t dirty_not_disjoint = 0;
};

const EnvStats& env_stats();
void env_reset_stats();

// Advance every enabled element from the clock and commit the regions whose
// frame changed. Returns the number of elements drawn this call, which is 0 on
// most updates: the shortest phase is 120 ms against a 33 ms update.
int env_tick(std::uint64_t now_ms);

// THE COORDINATED BREEZE, and why nothing can accidentally destroy it.
//
// The three E06-A regions share one 6,000 ms cycle and differ only by
// `phase_offset_ms`: A3 1,000, A1 500, A2 0. Their phase is DERIVED from
// absolute elapsed time - `(elapsed + offset) % cycle` - so there is no
// per-element start instant to get out of step. A LARGER offset puts an element
// FURTHER ALONG its cycle, so it LEADS: A3 leads A1 by 500 ms and A1 leads A2
// by 500 ms, which is the gust travelling outward from the trunk.
//
// Enabling, disabling, pausing, resuming, holding a frame and resetting the
// statistics all leave that arithmetic untouched, because none of them stores a
// start time. `env defaults` reconfigures from the generated header, which is
// where the approved offsets live. The relationship is therefore structural
// rather than maintained, and tests assert it after each of those operations.
std::uint32_t env_breeze_offset_ms(EnvElement e);  // 0 for non-E06A elements
bool env_breeze_coordinated();  // all three present, one cycle, offsets intact

// Compose and commit one element at its current frame, unconditionally.
void env_redraw(EnvElement e);

// --- THE SHARED MOVING-OBJECT PATH - E06-B.1 §4-5 ------------------------
//
// Environmental elements and independently moving objects are rendered by ONE
// composer contributing to ONE dirty list, and this is where the two meet.
//
// Why they cannot be separate: the fourteen elements commit independently only
// because all 66 of their rectangle pairs are disjoint, so no pixel ever has two
// owners in one update. A butterfly over the waterwheel breaks that - the
// region has two owners and must be composed COMPLETE and written ONCE, or the
// M0-F blink defect returns. And a sprite's vacated rectangle must be restored
// to the CURRENT environmental frame, which the static background cannot
// supply.
//
// `env_attach_objects()` registers the pool the next env_tick() will read.
// Passing nullptr detaches it and the environment behaves exactly as it did
// before any of this existed. The pool is owned by the caller; nothing here
// allocates.
void env_attach_objects(const MovingObjectPool* pool);
const MovingObjectPool* env_attached_objects();

// The shared scene state, with every layer synchronised to its element's
// current frame. Exposed so a host-side or diagnostic caller can compose the
// identical scene through compose_region().
const SceneState& env_scene_state();

// Compose and commit ONE arbitrary region, complete, from the shared state.
// This is the primitive that makes erasing a moving sprite correct: the region
// need not belong to any element, and whatever does intersect it - background,
// elements at their current frames, sprites - is composed in order.
void env_commit_region(const Rect& region);

// How many environmental elements intersect `region`. The figure that decides
// whether a region is cheap or expensive.
int env_layers_over(const Rect& region);

}  // namespace fb
}  // namespace lumen

#endif  // LUMEN_FW_ENVIRONMENT_H
