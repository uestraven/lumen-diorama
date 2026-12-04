# LUMEN `v0.2.9-m1a-ch02-perspective` — Character Depth Perspective

**Pre-release. Physical validation pending. Branch `ch02-traveler-pilot`.**

| | |
|---|---|
| `lumen-m0.uf2` | **4,221,440 bytes** |
| SHA-256 | **`79cd8f7669ef31142b7ec68ab64e1f59479612ff8ce44d33174ac133c2b38afd`** |
| Build commit | **`c617d09b1ed7c3d9f0f9a5108e3ddf0361e16a9b`** |

Procedure: `docs/milestones/M1A_CH02_PERSPECTIVE_VALIDATION.md`
Record: `docs/art/M1A_CH02_PERSPECTIVE.md`

> **Perspective ships OFF.** The build boots behaving exactly like
> `v0.2.8-m1a-ch02`; `trav persp on` is the whole comparison.
>
> **Three handoffs are open and none supersedes another**: E06-B.1 shared
> renderer, CH02 Traveler pilot, and this. The owner's feedback was *mostly
> satisfactory* with one objection — **not** Traveler acceptance.

## What this answers

The fixed character size was inconsistent with Willowbrook's perspective. The
Traveler is now drawn slightly larger when nearer and smaller when further.

## The calibration

**The cottage door.** 28 × 54 px, threshold at y = 243. A ~1.9 m door gives
**28.4 px/m**; the character's own scale — 48 px at 1.7 m, derived two
milestones ago — is **28.2 px/m**. **They agree within 1%**, so a character at
the door is drawn at its authored 32 × 48.

**The anchor is measured; the gradient is not.** Three attempts at a second
reference failed and are recorded. The background's perspective is weak, which
is why ±12.5% is right.

## New

- `Perspective` (`engine/`) — 13 destination heights, 42..54 px, one pixel
  apart, ~20 ground rows per step, hinged on the measured anchor.
- `draw_asset_frame_scaled()` — nearest-neighbour runtime sampling. **No new
  artwork**: one copy of the approved atlas.
- `MovingObject::dest_w/dest_h`, scaled around the approved [16, 46] pivot.
- The scale applied **once**, to both screen speed and stride, so the cadence
  is invariant.
- **Route C** — a search-derived depth sweep: 16 waypoints, 392 anchors,
  261 rows, 11 of 13 heights, zero hard exclusions.
- **Route S** — four verified standing depths for direct comparison.
- `trav persp on|off|status|range|depth|hyst|fixed|defaults`.

## Measurements

| | |
|---|---|
| Static SRAM | **493,724 B**, +348 |
| Free (heap + margin) | **30,564 B**; 16 KiB reserve preserved, 14,180 B spare |
| Flash | **unchanged at 1,377,232 B** |
| Dirty area per sprite | 1,176 / 1,536 / **1,944** px (−23% / authored / +27%) |
| Host tests | **562 passed, 24,354,288 assertions**, ASan + UBSan clean |
| Composition time at larger sizes | **NOT measured** — §4.9 of the handoff measures it |

## Approach comparison

| | Runtime sampling | Pre-scaled variants |
|---|---|---|
| Flash, 1 character | **55,296 B** | 723,168 B (13 increments) |
| **Flash, 10 inhabitants** | **3.3%** | **43.1%** |

Chosen by the ten-inhabitant projection.

## Not in this build

No 3D engine or perspective camera. No change to the approved 36 frames or the
environment. No additional inhabitants. No birds or butterflies. No NPC
simulation. **Foreground occlusion still unimplemented.** No final Candidate B
selection. No M1-B.
