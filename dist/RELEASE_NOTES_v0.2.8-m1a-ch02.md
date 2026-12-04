# LUMEN `v0.2.8-m1a-ch02` — CH02 Traveler Pilot

**Pre-release. Physical validation pending. Branch `ch02-traveler-pilot`.**

| | |
|---|---|
| `lumen-m0.uf2` | **4,198,400 bytes** |
| SHA-256 | **`cf71554e780c218c0b5cbef37cc45947bdc951b2ece6ffecadc8657febf6961c`** |
| Build commit | **`eba13d1fa8eacaeb98d7d851968eddd83f9216d5`** |

Procedure: `docs/milestones/M1A_CH02_PHYSICAL_VALIDATION.md`
Records: `docs/art/M1A_CH02_ARTWORK_PROVENANCE.md`, `M1A_CH02_PILOT.md`,
`M1A_CH02_OCCLUSION_CONTRACT.md`

> **This does NOT supersede the open E06-B.1 shared-renderer validation.** The
> Traveler is built on that foundation, which has still never run on hardware.
> The synthetic `scene A`..`scene L` diagnostics are retained unchanged.

## What this is

One production Traveler — 36 artistically approved, byte-locked frames —
walking a verified route through the fourteen accepted environmental
animations, drawn by the **same** shared compositor the environment uses.

## New

- **`MovingObject::col`** — the compositor now selects an atlas **column** as
  well as a row. Without it a directions-across sheet rendered every character
  facing down.
- **`CharacterWalk`** (`engine/`) — idle, walking, four facings, 8.8 sub-pixel
  position, ground-distance hysteresis, a **distance-driven** gait, natural
  start and stop with the phase retained, paced independently of the display.
- **Two verified routes.** Route A walks all four directions clear of every
  animated rectangle; Route B puts the sprite over the flowers and the pool —
  the animated-background restore test.
- **`trav`** commands, including stride and cadence calibration that touches no
  artwork, and a capturable `trav report` ending in `END`.

## Measurements

| | |
|---|---|
| Static SRAM | **493,376 B**, +2,032 against E06-B.1 |
| Free (heap + margin) | **30,912 B**; 16 KiB reserve preserved with 14,528 B spare |
| Flash, assets | **1,377,232 B (8.21%)**, **+55,296 exactly** |
| Resident artwork SRAM | **0** |
| Dirty rectangles, 14 elements + 1 character | **16 of 64** |
| Host tests | **534 passed, 22,732,131 assertions**, ASan + UBSan clean |
| Foot slide at the projected stride | **0.625 px/frame.** Not zero |
| Artwork's implied stride | **32–38 px/cycle** against the projected 40 |

## Not in this build

Additional inhabitants. Butterfly or bird production — both paused. Weather or
seasons. NPC simulation, schedules, tasks or interactions. **Foreground
occlusion — the Traveler draws in front of all scenery.** Any change to the
approved environmental artwork or timings. A final Candidate B selection. M1-B.
