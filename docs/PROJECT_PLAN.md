# Project Plan

Milestone sequence for LUMEN, from empty repository to finished ornament.
Each milestone has an explicit exit condition; none begins until the previous
one's exit condition is met and the owner agrees.

---

## M0 — Hardware validation and repository initialization

**Status: IN PROGRESS. Gate A PASS, Gate B PENDING.**

Establish a reproducible development environment, investigate the real hardware,
build diagnostic firmware, and prepare for physical validation.

| Sub-milestone | Status |
|---|---|
| M0-A Repository and toolchain | Complete |
| M0-B Hardware architecture investigation | Complete |
| M0-C Diagnostic firmware | Complete |
| M0-D Automated testing and build verification | Complete |
| M0-E Physical validation package | Complete |
| M0-F microSD filesystem support | Deferred, does not block M0 |

**Exit: Gate B** — all mandatory physical tests pass, ≥10 FPS achieved, memory
measurements support the architecture, rendering architecture formally approved,
owner approves progression.

Detail: `docs/milestones/M0.md`.

---

## M1 — Rendering engine and first scene

Turn the diagnostic renderer into a real one.

- Dirty-rectangle tracking, so per-frame cost is proportional to what moved.
- An optimised indexed blitter: 32-bit paired writes, hoisted row pointers,
  run-length skipping of transparent spans.
- A real asset pipeline: PNG → 8-bit indexed + palette → flash-resident tables,
  via a tool in `tools/`.
- Multi-layer tilemaps (ground, structures, overlay) with per-layer parallax off.
- Sprite depth sorting, so a villager can walk behind a building.
- A desktop preview in `simulator/`, linking `lumen_engine` against SDL. The
  two-tier source rule makes this nearly free and it will pay for itself
  immediately in art iteration speed.
- Beam-following rendering, **if and only if** P07 showed tearing worth fixing.

**Exit:** one hand-authored Willowbrook scene renders on hardware at ≥20 FPS
with no tearing the owner objects to, and the simulator shows the same scene
pixel-identically.

**Depends on:** M0 Gate B. The measured frame rate from P08 determines how much
blitter optimisation is needed, and whether core 1 must be brought in.

---

## M2 — Village construction and environment art

Build Willowbrook.

- Original SNES-inspired pixel art at 240×240 logical: terrain, water, paths,
  cottages, the mill, the well, the market, trees, fences, flowers.
- A coherent palette discipline — a constrained shared palette is what makes
  pixel art read as a single world rather than a collection of sprites.
- Decorative animation: water, smoke, banners, washing on lines.
- Spatial layout that reads clearly at 53 mm across. This is an art constraint
  masquerading as a technical one: detail that is invisible at that size is
  wasted flash and wasted drawing time.

**Exit:** a complete, static Willowbrook that is pleasant to look at for several
minutes, within the flash and per-frame budgets.

---

## M3 — Inhabitant simulation

Ten autonomous villagers.

- Occupations: baker, smith, farmer, fisher, weaver, miller, innkeeper, herbalist,
  shepherd, child.
- Daily routines driven by the world clock — work, meals, errands, rest.
- Pathfinding on the 15×15 tile grid (A* with a small open list, budgeted in
  `MEMORY_BUDGET.md` §8).
- Needs and states that modulate behaviour without needing a UI to read them.
- Interaction between villagers: conversations, trade, shared tasks.
- Deterministic and seeded, so a reported oddity can be reproduced exactly on a
  host.

**Exit:** ten villagers follow believable daily routines for a simulated week
without deadlocking, stranding themselves, or leaving the map. Verified in the
simulator at accelerated time, then on hardware in real time.

---

## M4 — Time, weather, seasons, events

Make the world turn.

- Real-world-synchronised day and night, from the RTC, with the UTC→local and
  DST logic above the RTC driver (so the RTC always holds UTC).
- Lighting transitions through palette manipulation — already proven in D06.
- Weather: clear, cloud, rain, snow, fog, with seasonal probability.
- Four seasons, affecting palette, foliage, villager clothing and behaviour.
- Travellers, wildlife, celebrations, and rare events worth catching.
- Graceful behaviour when the clock is lost: the firmware already distinguishes
  `OSCILLATOR_STOPPED` from `VALID`, so M4 falls back to a default rather than
  believing a stale time.

**Exit:** the village is visibly different at 07:00 and 21:00, in January and in
July, and in rain and in sun. Rare events occur at rates that make them feel
rare rather than absent.

---

## M5 — Persistence and long-run stability

Make it a product rather than a demo.

- World state persisted to a flash sector — **not** the microSD card, which is
  not assumed to exist. Wear-levelled, with a write budget that survives years.
- Atomic save, so a power cut mid-write cannot corrupt the world.
- Recovery from a corrupt or absent save: start a fresh village, do not hang.
- A multi-day soak test. P17's 30 minutes is a first filter, not evidence of
  weeks (risk R10).
- Watchdog, and a crash path that recovers to a running village rather than a
  message the owner has to read.

**Exit:** survives a week of continuous operation with world state intact across
repeated power cycles, zero resets, and no measurable memory growth.

---

## M6 — Enclosure

- **Blocked until the board is physically measured.** Waveshare publish
  dimensions only as an image; no DXF or STEP exists, and mounting holes are not
  published at all (risk R7). Guessing produces a case that does not fit.
- 3D-printable, printable without supports where possible.
- Houses the board, manages the USB-C cable, and presents the panel at a
  sensible viewing angle for a desk.
- Ventilation if P17 shows the board runs warm.
- A satisfying object in its own right: an ornament, not a prototype in a box.

**Exit:** a printed enclosure the owner is happy to have on a desk.

---

## Ordering and dependencies

```
M0 ──→ M1 ──→ M2 ──┐
         │          ├──→ M4 ──→ M5
         └──→ M3 ──┘
M0 ──→ M6 (blocked on physical measurement)
```

M2 and M3 can overlap: art and simulation touch different files. M4 needs both.
M6 depends only on measuring the board and can begin any time after that.

---

## What is not planned, and why

| Not planned | Reason |
|---|---|
| Wi-Fi or Bluetooth | Not on this board, and "completely offline" is a product requirement rather than a limitation |
| Touch interaction | The target is the non-touch board, and LUMEN is watched, not played |
| Sound | There is a buzzer, but a desk ornament that makes noise is an ornament that gets unplugged |
| Multiple villages or scene switching | Scope. One village, done well |
| A configuration UI | "No required user interaction" means none. Anything configurable is a decision we failed to make |
| IMU-driven interaction | Tempting — the board could notice being picked up — but it is a feature looking for a requirement. Revisit after M5 |
