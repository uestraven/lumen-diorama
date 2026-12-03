# M4 — Smoke Activation Policy

**Approved architectural direction, owner decision 2026-12-03.**

> **Chimney smoke should appear only during certain times of the day, once the
> time simulation is implemented.**

**Nothing in this document is implemented. No time-dependent smoke scheduling
exists, and none is built during M1-A.** This records the direction and the one
piece of structure that was put in place to receive it.

---

## 1. The separation that matters

**Smoke animation *playback* is separate from smoke *activation policy*.**

| | Playback | Activation policy |
|---|---|---|
| What it is | Eight frames, 200 ms each, a 1,600 ms loop | *Whether the chimney is lit at all* |
| Owned by | `firmware/renderer/environment.cpp` | **M4. Does not exist yet** |
| Implemented | **Yes**, and physically validated | **No** |
| Knows about time | **Nothing.** Never will | Everything |

This is not a tidiness point. It is what lets M4 be written without touching a
renderer that is physically accepted: **the policy decides, the renderer
draws, and the only thing between them is one function.**

---

## 2. The seam that exists now

```cpp
// firmware/renderer/environment.h
void env_smoke_set_active(bool on);
bool env_smoke_active();
```

| | |
|---|---|
| Today's only callers | The `e04 on` / `e04 off` diagnostic commands, and `env on` / `env off` |
| M4's job | **Replace the caller**, not the renderer |
| What M4 must not do | Reach into the element table, add a clock, or make the renderer aware of time |

**The current M1-A behaviour is continuous smoke whenever the element is
enabled**, which is what the owner approved, and the diagnostic environment
displays exactly that.

### No dependency on RTC validity — now or ever

> **The current smoke animation does not consult the RTC and must not.**

This follows from a decision already recorded in
`docs/architecture/POWER_AND_TIME.md`: an untrustworthy clock yields *fallback
daytime operation*, never a menu and never a degraded display. Smoke that
stopped because the clock was unset would be a visible symptom of a missing
battery, which is precisely what that decision forbids.

| Clock state | Smoke behaviour |
|---|---|
| Valid | M4's policy decides |
| **Unknown or untrustworthy** | **Fallback: the policy must choose a plausible default, not switch smoke off** |
| During M1-A | **Continuous, unconditionally** |

---

## 3. What the policy should be able to consider

Approved as *inputs*, not as a schedule:

| Input | |
|---|---|
| **Time of day** | Morning, midday and evening activity are **possible examples, not approved fixed schedules** |
| **Household or mill activity** | The simulation will know whether anyone is at the mill. A cold chimney over a working mill is worse than no smoke at all |
| **Seasonal heating requirements** | A hearth lit in January and not in July |
| **Potential future environmental conditions** | Weather, left open deliberately |

**No schedule is approved.** The owner's examples are illustrative, and M4
should arrive with a proposal rather than an assumption.

### The design question M4 inherits

**Which of those four inputs is authoritative when they disagree?** A winter
afternoon with nobody at the mill is a plausible argument for smoke (heating)
and against it (nobody home). That is M4's to resolve, and it is worth stating
now because the answer shapes whether the policy is a schedule, a simulation
query, or both.

---

## 4. Gradual formation and dissipation

**Required: activation and deactivation should support gradual plume formation
and dissipation.** An abrupt switch — full plume one frame, nothing the next —
would be exactly the "hard disappearance" the E04 artistic direction forbids.

**This is a ramp over the activation seam, not a change to playback.** The
frames are a loop either way; what changes is how the plume arrives and leaves.

Three approaches, none designed:

| | | Needs |
|---|---|---|
| **A — authored ramp frames** | A short "lighting" sequence and a "dying" sequence, played once on each transition | New artwork. No renderer change |
| **B — a second, fainter atlas** | Cross-switch between a faint and a full plume | New artwork, and a third smoke element |
| **C — alpha ramp at run time** | Blend the plume in over a few seconds | **Alpha blending**, which the project does not have and which E04 was specifically built to avoid |

**A is the obvious candidate** and the only one needing no new renderer
mechanism — consistent with how every environmental element has been built so
far. **C is the one to resist**, because it would reintroduce a requirement that
E04's offline compositing exists to remove.

> Worth noting for whoever writes M4: the existing smoke frames are
> **background-matched**, and only 525 pixels of a 2,058-pixel tile ever differ
> from the sky. A "faint plume" variant is therefore a small authoring job
> rather than a new technique — the dissipation is already painted, and a
> lighting ramp is more of the same.

---

## 5. What is preserved for M4's use

| | |
|---|---|
| The **57-frame phase bank** | `assets/e04_smoke/SOURCE_e04_smoke_phase_bank_57.png` — 57 frames, of which 8 are integrated |
| The **intermittent variant**, not selected for production | `assets/e04_smoke/not_integrated_intermittent/`, with its 14,400 ms cycle and emission schedule in `timing_and_placement.json` |
| The **binary-alpha source** | `assets/e04_smoke/SOURCE_e04_smoke_continuous_alpha.png` |
| The **soft-alpha masters** | Two 24-frame sequences in the preserved package. **They require blending**, so they are reference material rather than a usable asset |

**The intermittent variant is directly relevant to M4.** Its emission schedule —
plume, gap, plume, longer gap — is a *within-the-hour* variation, whereas M4's
policy is an *across-the-day* one. The two compose: a policy that lights the
chimney at seven in the morning, and an intermittent cycle that makes the plume
breathe while it is lit.

---

## 6. Scope

| | |
|---|---|
| This direction | **APPROVED and RECORDED** |
| Time-of-day smoke scheduling | **NOT implemented, and not during M1-A** |
| RTC dependency in the current smoke path | **None, and none permitted** |
| Current diagnostic behaviour | **Continuous smoke whenever the element is enabled** |
| The activation seam | **Exists**: `env_smoke_set_active()` |
| Seasonal smoke behaviour | **NOT started** |
| M4 — Time, Weather and Seasons | **NOT started.** `docs/PROJECT_PLAN.md` |

**Related decisions:** `docs/architecture/POWER_AND_TIME.md` (UTC internally; an
untrustworthy clock yields fallback daytime operation, never a menu);
`docs/architecture/STORAGE_ARCHITECTURE.md` §9b–9c (seasonal and time-of-day
backgrounds, weather as independently animated effects).
