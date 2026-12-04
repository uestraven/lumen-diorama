# LUMEN `v0.2.7-m1a-e06b1` — Shared Moving-Object Rendering Foundation

**Pre-release. Physical validation pending.**

| | |
|---|---|
| `lumen-m0.uf2` | **4,060,160 bytes** |
| SHA-256 | **`169d6065bfdb7b99e81465a501e7371164efb669bc5e93e75550ad24ef6a6760`** |
| Build commit | **`0ec17087fbd4866c361ebd65fdf4a3485c447efa`** |

Procedure: `docs/milestones/M1A_E06B1_PHYSICAL_VALIDATION.md`
Record: `docs/milestones/M1A_E06B1_INTEGRATION.md`

---

## What this is

One composition and commit path for **fixed environmental animation** and
**independently moving transparent objects**. No new Willowbrook artwork; the
fourteen accepted environmental animations are byte-identical to `v0.2.6`.

`v0.2.6-m1a-e06a` and its artifacts remain available and untouched. `scene off`
returns this build to exactly that configuration, so the two are comparable in
one session on one board.

## Two defects fixed, and they were two

**The double write.** The fourteen elements commit independently only because
all 66 of their rectangle pairs are disjoint. A moving object puts two owners in
one region; two independent commits write the shared pixels twice, exposing a
half-finished state to a scanout that never stops — the M0-F blink defect by a
new route.

**The static restore.** The old composer took one atlas and one frame index, so
asked to recompose an arbitrary region it drew **the static background only**. A
sprite leaving a position over the animated flowers would have left a rectangle
of frozen, out-of-phase artwork behind it for up to 6 s.

**Fixing the first would not have fixed the second.**

## New

- `compose_region()` — composes **any** region complete: background, then every
  intersecting element **at its current frame**, then every intersecting sprite
  in deterministic draw order. In `engine/`, no SDK header, so the identical
  function composes one staging band on the device and the whole scene on the
  host.
- A bounded 16-slot `MovingObjectPool`. No allocation. A full pool **refuses** a
  spawn. One representation for butterflies, inhabitants and particles.
- `env_tick()` refactored into phase-then-commit over **one** `DirtyList`.
- `kMaxDirtyRegions` **40 → 64**, derived and asserted. Overflow is
  non-corrupting and now **counted**.
- `VisualMode::kMovingObjects` — the project's first **genuinely paced** mode.
- Twelve deterministic scenarios **A–L**, each a pure function of a step
  counter.
- Synthetic diagnostic sprites at 14×12 and 32×48. **Not artwork.**
- `scene` and `object` commands; `scene report` is capturable and ends with
  `END`.

## Measurements

| | |
|---|---|
| Static SRAM | **491,344 B**, +2,264 B against E06-A, measured from the link map |
| Free (heap + margin) | **32,944 B**; 16 KiB reserve preserved with 16,560 B spare |
| Resident artwork SRAM | **0** |
| Diagnostic sprite data, in flash | **12,976 B** |
| Host tests | **508 passed, 22,730,327 assertions**, ASan + UBSan clean |
| Stack after the raise | **2,624 B of 8,192 — a PROJECTION, not a measurement** |

## Not in this build

Production butterfly artwork. Autonomous wildlife behaviour. Birds, leaves,
aquatic life, character artwork, weather. A second framebuffer. A generalised
rendering scheduler. **Foreground occlusion — sprites render in front of all
scenery.** The final resolution-strategy selection. M1-B.

## Risks

| | |
|---|---|
| **R45** | **IMPLEMENTED**, pixel-exact on the host, not validated on hardware |
| **R38** | **FIXED IN CODE.** Capacity still unexercised on hardware; the stack cost is a projection |
| **R25** | **ADDRESSED, NOT CLOSED.** The figure exists and has never been read |
| **R46, R47** | Mechanisms preserved and reused. Blanking containment is **not** claimed |
