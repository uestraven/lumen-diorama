# M4 — A Shared Wind State

**Proposed architectural direction, recorded 2026-12-04 from the owner's E05
brief.**

> **A future M4 wind state may influence foliage, smoke and weather together.**

**Nothing in this document is implemented. No wind state exists, no weather
engine is built during E05, and vegetation plays its authored cycle
unconditionally.** This records the direction and the shape the seam should take
when it arrives.

---

## 1. The separation, which is already established

E04 settled this pattern for smoke, and wind is the same shape:

| | Playback | Policy |
|---|---|---|
| What it is | Authored frames on a sequence | *How hard the air is moving* |
| Owned by | `firmware/renderer/environment.cpp` | **M4. Does not exist** |
| Knows about time, weather or season | **Nothing. Never will** | Everything |
| Exists today | **Yes**, for smoke; specified for vegetation | **No** |

**The policy decides, the renderer draws, and the only thing between them is one
function.** That is what lets M4 be written without touching a renderer that is
physically accepted.

| Element class | Seam today |
|---|---|
| Smoke | **`env_smoke_set_active(bool)`** — exists. `docs/architecture/M4_SMOKE_ACTIVATION.md` |
| Vegetation | **`env_wind_set_state(WindState)`** — proposed, §2 |
| Weather | Does not exist. `STORAGE_ARCHITECTURE.md` §9c: weather is independently animated effects, not a background per condition |

---

## 2. The proposed seam

```cpp
// firmware/renderer/environment.h   -- PROPOSED, NOT PRESENT
enum class WindState { kCalm, kBreeze, kGust };
void env_wind_set_state(WindState s);
WindState env_wind_state();
```

| | |
|---|---|
| What a wind state selects | **Which authored sequence a vegetation element plays** — a calmer sequence has longer rest intervals and smaller-amplitude frames |
| What it must **not** do | Scale, shear, offset or otherwise deform authored frames at run time. That is the deformation path E05 explicitly excludes |
| Default during M1-A and M2 | **One sequence, played unconditionally.** Identical to how smoke behaves today |
| M4's job | **Replace the caller**, not the renderer |

### Why selection and not modulation

Amplitude cannot be scaled at run time without either blending or deformation,
and E05's whole architecture exists to avoid both: the frames are opaque tiles
pre-composited against a background that will never change, and the pixel a
frond vacates is *authored*, not computed. **A wind state therefore picks
between authored cycles.** More wind states cost artwork and flash, which are
the two cheapest things in this project, and cost the renderer nothing.

---

## 3. What wind would plausibly couple

| | |
|---|---|
| **Vegetation** | Sway amplitude and rest duration — the primary consumer |
| **Smoke** | The plume's **lean**. The E04 artwork already has a consistent wind lean painted into it; a windier variant would be a second atlas, not a transform |
| **Weather** | Rain and snow drift direction. Not started |
| **Water** | **No.** A millrace is driven by the mill, not the weather. The nine accepted water elements should not acquire a wind dependency |

### The design question M4 inherits

**Is wind an input to the simulation or an output of it?** A weather system that
decides "light rain, south-westerly" produces a wind state; a wind state that
exists on its own has to be driven by something. Both are defensible and the
answer shapes whether `WindState` is set by a weather model, a schedule, or a
slow random walk.

**Worth deciding before the first consumer ships**, because a wind state that
every element reads is far harder to change than one nothing reads yet.

---

## 4. No dependency on RTC validity — now or ever

> **Vegetation and smoke must not consult the RTC, and a wind state must not
> make them do so.**

`docs/architecture/POWER_AND_TIME.md` records that an untrustworthy clock yields
*fallback daytime operation* — never a menu, never a degraded display. Plants
that froze, or smoke that stopped, because the clock was unset would be a
visible symptom of a missing battery, which that decision forbids.

| Clock state | Wind behaviour |
|---|---|
| Valid | M4's policy decides |
| **Unknown or untrustworthy** | **Fallback: a plausible default state, never "no wind"** |
| During M1-A | **One authored cycle, unconditionally** |

---

## 5. Scope

| | |
|---|---|
| This direction | **PROPOSED and RECORDED** |
| A wind state | **NOT implemented** |
| A weather engine | **NOT started, and not during E05** |
| The vegetation sequence mechanism | **Specified in `docs/art/M1A_E05_CONTRACT.md` §6c, not implemented** |
| Smoke activation policy | **Direction recorded** — `M4_SMOKE_ACTIVATION.md` |
| Run-time deformation of authored frames | **EXCLUDED** |
| RTC dependency in the vegetation or smoke path | **None, and none permitted** |
| M4 — Time, Weather and Seasons | **NOT started.** `docs/PROJECT_PLAN.md` |

**Related decisions:** `M4_SMOKE_ACTIVATION.md` (playback separated from
activation policy); `POWER_AND_TIME.md` (UTC internally; an untrustworthy clock
yields fallback daytime operation); `STORAGE_ARCHITECTURE.md` §9b–9c (seasonal
and time-of-day backgrounds, weather as independently animated effects).
