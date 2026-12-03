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
| M0-F visual stability and brightness (4 physical rounds) | **Complete.** Two defects found on glass, traced, corrected and owner-validated |
| **M0 closure** | **COMPLETE 2026-12-03. Gate B PASSED.** `M0_FINAL_REPORT.md` |

**Exit: Gate B** — all mandatory physical tests pass, ≥10 FPS achieved, memory
measurements support the architecture, rendering architecture formally approved,
owner approves progression.

Detail: `docs/milestones/M0.md`.

---

## M1 — Rendering engine and first scene

**READY TO BEGIN. Not started.** Entry criteria met: Gate B passed, architecture
approved and locked, limitations recorded. Proposed phases:

| Phase | Scope |
|---|---|
| **M1-A** | Artistic resolution and composition study |
| **M1-B** | Production asset architecture, **plus Task S: microSD storage feasibility** (`M1B_STORAGE_FEASIBILITY.md`) |
| **M1-C** | Production rendering engine |
| **M1-D** | Artistic proof of concept and physical validation |

**Agent separation**, from the owner's decision:

| Agent | Responsible for |
|---|---|
| **Coding agent** | Engineering, asset integration, rendering, validation, performance |
| **Art agent** | Artistic exploration and graphical asset creation |

**All production art requires the owner's approval.** The existing diagnostic
artwork is not a candidate - it exists to make instability visible, not to be
looked at.

Before M1-C commits to a design: measure ten-character performance (the 30 FPS
result is the diagnostic workload, not the production simulation), and fix the
heartbeat logging label (R24 — **done in M1-A**).

### M1-B also carries the storage question

A **32 GB microSD card is installed** (owner, 2026-12-03), which makes a hybrid
storage architecture worth investigating: SRAM for the working set, onboard
flash for firmware and a **complete fallback Willowbrook**, and the card for
expanded environmental artwork — seasonal, time-of-day and weather variants,
additional environments, expanded animation.

**The card is storage, not working memory.** Unlike XIP flash it is not
memory-mapped, so an SD-resident asset must be copied into SRAM before it can be
composed, while a flash-resident asset costs zero SRAM. The card therefore adds
unlimited *capacity* and **zero** working memory.

Architecture and analysis: `docs/architecture/STORAGE_ARCHITECTURE.md`.
Test plan: `docs/milestones/M1B_STORAGE_FEASIBILITY.md`. Its gate is **task
S9** — whether sustained SD reads disturb the live panel, which cannot be
counted in software (risk R28) and is settled by the owner's eyes.

**Evidence level 0a is PASS**: the card was physically installed during the M1-A
static comparison and the ten-character benchmark, both stable, so a fitted
**un-initialised** card does not disturb the scanout and no re-test is needed.
Initialisation, filesystem access, read performance and **concurrent SD/scanout
operation remain pending** — the last is the gate.

**Approved by the owner on 2026-12-03, with four additions** — active-background
restoration as an explicit M1-B acceptance requirement, a sixteen-background
environmental plan as a planning target, weather as independently animated
effects rather than a background per condition, and a four-level SD evidence
ladder separating presence from capability.

**The one that changes the architecture:** dirty regions are composed complete,
so every frame in which anything moves needs clean background pixels underneath
it. **The active environment must therefore always be flash-resident** — and all
sixteen planned variants fit in flash anyway (43.9% at candidate B's resolution),
which makes the card headroom rather than a prerequisite. Risk R32.

**Documentation and planning only during M1-A.** Physical microSD testing begins
in M1-B. The device must remain functional with no card, and the installed card
is never formatted or written without explicit owner authorisation.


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
- Graceful behaviour when the clock is lost, per
  `docs/architecture/POWER_AND_TIME.md`: decide at startup whether the RTC holds
  trustworthy time; if it does, run synchronised; if it does not, run **fallback
  daytime operation with no real-world synchronisation** and adopt a valid time
  the moment one is supplied, without a restart.
- **A flash-persisted timestamp is never presented as the current time** after an
  unknown power interruption. It is a lower bound and may be used as one - a
  monotonic floor, event ordering, elapsed-time minima - and for nothing that
  answers "what time is it now?".
- Time is stored internally in **UTC**; offset and DST are applied above the RTC
  driver. The time-zone configuration and owner preferences persist; the current
  time does not.
- **No menu, no overlay, no prompt.** An unset clock produces a working diorama
  in daytime, not a configuration screen.

**Exit:** the village is visibly different at 07:00 and 21:00, in January and in
July, and in rain and in sun. Rare events occur at rates that make them feel
rare rather than absent. An unset clock yields a pleasant daytime village rather
than anything the owner has to deal with.

---

## M5 — Persistence and long-run stability

Make it a product rather than a demo.

- World state persisted to a flash sector — **not** the microSD card, even
  though one is now installed. The device must work without a card, so the
  authoritative save cannot live on one. Wear-levelled, with a write budget that
  survives years. The card may hold larger optional history, logs or snapshots.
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

## M7 — Battery operation and production configuration

**Evaluation first.** The owner has decided that LUMEN should ultimately support
rechargeable battery operation *or* continuous USB power with a date/time
configuration mechanism. M7 is where that is assessed, and its first output is a
decision about whether to proceed at all. Full decision record:
`docs/architecture/POWER_AND_TIME.md`.

- **Verify before selecting any hardware**: connector pinout and polarity, the
  CS8501 charger's programmed current, power-path behaviour at plug-in, battery
  voltage monitoring (**discrepancy D4 is still unresolved** - the vendor BSP
  says GPIO41, the schematic says `IMU_INT1`), chemistry, capacity, physical
  size, thermal behaviour inside a closed enclosure, and the protection and
  charge-termination arrangements.
- **Constraint 6 must be resolved first.** It forbids modifying the charging
  circuitry. Reading specifications, measuring, and connecting a cell to the
  connector the board already provides are all compatible with it; modifying the
  circuit is not, and would need the owner to relax it explicitly.
- Evaluate a **desktop configuration utility** - a host-side tool that finds the
  board over USB CDC and sets the clock, so the owner never meets a terminal.
- Evaluate **physical enclosure controls**. Needs no computer; costs enclosure
  design and a way to express a date without a screen.
- **No touch.** The target is the non-touch board.
- USB serial configuration is retained for development regardless of what
  production uses.

Battery operation would incidentally keep the RTC alive, since the 3V3 rail
stays up when USB is unplugged - turning "power loss" from *every time the
ornament is moved* into *the battery went flat*. It does not remove the need for
the software rules in M4, which is why those do not wait for M7.

**Exit:** a decision, with evidence, on whether LUMEN ships on battery or on USB
with a configuration mechanism - and if on battery, a cell selected against
verified specifications.

---

## Ordering and dependencies

```
M0 ──→ M1 ──→ M2 ──┐
         │          ├──→ M4 ──→ M5
         └──→ M3 ──┘
M0 ──→ M6 (blocked on physical measurement) ──→ M7
```

M2 and M3 can overlap: art and simulation touch different files. M4 needs both.
M6 depends only on measuring the board and can begin any time after that. M7
follows M6, because an enclosure that has to house a cell is a different
enclosure, and the production configuration mechanism may be a control on that
enclosure.

---

## What is not planned, and why

| Not planned | Reason |
|---|---|
| Wi-Fi or Bluetooth | Not on this board, and "completely offline" is a product requirement rather than a limitation |
| Touch interaction | The target is the non-touch board, and LUMEN is watched, not played |
| Sound | There is a buzzer, but a desk ornament that makes noise is an ornament that gets unplugged |
| Multiple villages or scene switching | Scope. One village, done well |
| A configuration UI **in normal operation** | Revised. The diorama still never draws a menu, overlay or prompt - decision 16 in `POWER_AND_TIME.md`. But the earlier reasoning here ("anything configurable is a decision we failed to make") was wrong about one thing: real-world time is not a decision the firmware *can* make, it is information only the outside world has. Supplying it is not configuration in that sense. The mechanism lives beside the diorama - serial now, a desktop utility or an enclosure control later - and is available rather than presented. |
| IMU-driven interaction | Tempting — the board could notice being picked up — but it is a feature looking for a requirement. Revisit after M5 |
