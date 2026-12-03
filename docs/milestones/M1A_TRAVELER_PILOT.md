# M1-A Traveler Pilot — physical integration plan

**A focused physical pilot: the complete Candidate B Traveler atlas walking on
Candidate B's existing approved background.** The first time any LUMEN character
animation reaches the panel.

> **Planned, not started. Implementation does not begin until the owner approves
> the complete directional artwork.** The right-facing direction is approved;
> toward, left and away are delivered and **pending**.

| | |
|---|---|
| Scope | **One character, one candidate.** Not a candidate comparison |
| Artwork | Candidate B Traveler, 128 × 432 atlas + the approved Candidate B background |
| Preserves | All three artistic candidates, the existing M1-A comparison plan |
| Does **not** | Begin M1-B, select a final candidate, or touch candidates A and C |

---

## 1. Delivered package — independently reported validation

**Reported by the art agent's own validation, not by this project's tooling.**
Recorded as supplied; none of it has been reproduced here.

| Check | Reported |
|---|---|
| File checksums | **647 / 647** verified |
| Atlas-to-source-frame equivalence | **36 / 36** |
| Distinct native frames | **36** at 32 × 48 RGBA |
| Production atlas | **128 × 432** |
| Transparency | **Binary** |
| Colours | **31 including transparency** |
| RGB565 transparency-key collisions | **Zero** |
| The nine approved right-facing frames | **Byte-identical** to the approved pilot |
| Environmental preview reconstruction | **40 / 40** lossless |

### What this is and is not

| | |
|---|---|
| **Is** | Independently reported **preliminary** validation. Thorough, specific, and consistent with the contract |
| **Is not** | **Project importer results.** `tools/asset_import.py` has not been run against this package, and the files are not in this repository |
| So | **No figure above is a project measurement.** They are recorded as the supplier's claims, exactly as the background submission's figures were before `compare` reproduced them |

Three of them line up neatly with the contract and are worth noting:

- **31 colours including transparency** is inside the 32-colour budget with one
  spare, so the importer will not need `palette_limit` raised.
- **Zero RGB565 key collisions** means no artwork colour converts to `0xF81F`,
  so nothing opaque will be mistaken for transparent. That is the specific
  failure the magenta key risks, and it has been checked for.
- **Binary transparency** is exactly what the renderer needs — it skips key
  pixels and cannot blend.

**The reproduction step remains owed:** run the project importer, and cross-check
its RGB565 conversion against the supplied frames, as was done for the three
backgrounds (230,400/230,400 pixels identical). Until then the package is
*reported* valid, not *verified* valid.

---

## 2. Before implementation — three blockers

| # | Blocker | Why |
|---|---|---|
| **1** | **Owner approval of toward, left and away** | Explicit instruction. Right-facing is approved; the other three are pending |
| **2** | **The three specified code changes** | `draw_asset_frame()`, a transparent index on `AssetImage`, and the importer's timing/phase/anchor/duplicate validation. **None is written** — `M1A_CHARACTER_CONTRACT.md` §7 |
| **3** | **A manifest the importer accepts** | §3 below. The phase fields are **silently ignored** today, which is worse than rejected |

---

## 3. Manifest requirements and anchor validation — what is actually true today

**The owner asks for the actual manifest requirements and supported anchor
validation to be confirmed before import acceptance.** Here they are, separated
into what works now and what is only specified.

### Accepted today

```json
{
  "name": "ch02_traveler_walk",
  "kind": "sprite_sheet",
  "file": "ch02_traveler_walk.png",
  "frame_width": 32,
  "frame_height": 48,
  "frames": 9,
  "directions": 4,
  "direction_order": ["down", "left", "right", "up"],
  "foot_anchor": [16, 46],
  "logical_scale": 1
}
```

| Field | Validation that exists |
|---|---|
| `frame_width`, `frame_height`, `frames`, `directions` | **Error** unless width = `fw × dirs` and height = `fh × frames`. So a 128 × 432 atlas with 32/48/9/4 validates |
| `direction_order` | **Error** unless it matches `["down","left","right","up"]` exactly |
| `foot_anchor` | **Error** if outside the frame. **Frame-0-only warning** if `anchor_y < lowest_opaque_row` |
| Palette | **Error** above 32 colours including the key. Entry 0 is always the key |
| Transparency | **Warning** for near-key pixels — probable anti-aliasing |
| PNG | **Error** on unsupported colour type, bit depth or interlacing |

### Specified but NOT implemented — do not rely on these

| | |
|---|---|
| `walk_frame_ms`, `walk_cycle_px`, `walk_phase_px` | **Not read.** And since the importer does **not reject unknown keys**, a manifest containing them is accepted and the values are **silently dropped** |
| All-frames anchor validation | Only frame 0 is checked |
| The sinking **error** (`lowest_row > anchor_y` in any frame) | Not implemented |
| The idle-frame float **warning** (`lowest_row ≠ anchor_y` in row 0) | Not implemented |
| Duplicate-pose reporting | Not implemented |

> **The silent-drop behaviour is the one to fix first.** A phase table that is
> accepted and ignored produces a build that looks correct, runs, and animates
> with uniform phasing while the manifest says otherwise. An unknown-key
> **error** would be better than silence, and that is worth adding regardless of
> whether the phase fields themselves land.

### The delivered anchor against today's check

| | |
|---|---|
| Declared anchor | `[16, 46]` |
| Lowest opaque row across 36 frames | **42 to 46** |
| Frames coinciding with row 46 | **14 of 36** |
| **Today's frame-0 warning** | **Does not fire** — 46 is not above 46 |
| **Under the corrected rule** | No frame draws below the anchor, so **no error**. The only open question is whether the four **idle** rows have their lowest row at exactly 46 |

**A varying lowest opaque row is correct anatomy, not a defect**, and no approved
pixels are to be changed to satisfy the older rule.
`M1A_CHARACTER_CONTRACT.md` §4 carries the reconciliation and the five distinct
positions — placement anchor, anatomical contact, raster bounding box,
depth-sorting position and shadow placement.

---

## 4. Validation checks

### A — All four directions

| | Pass |
|---|---|
| Each direction's 8-frame cycle reads as a walk | Owner's judgement |
| The correct column is shown for the direction of travel | No left/right or toward/away transposition |
| Toward and away are distinguishable at a glance | Face versus back |
| Projected stride *looks* shorter in depth than across | 16 px against 40 px per cycle |

### B — Direction changes and hysteresis

| | Pass |
|---|---|
| A turn does not reset the walk phase | **No leg snap.** `M1A_MOTION_STUDY_04.md` §4b |
| A diagonal route does not flicker between facings | Hysteresis holds the current facing on a tie |
| A character walking diagonally **away** faces away, not sideways | The facing test must compare **ground** deltas, not screen deltas — the depth-compression bug |

### C — Idle transitions

| | Pass |
|---|---|
| Walk → idle shows **row 0**, not a frozen walk pose | The specified renderer rule |
| Idle → walk begins from a plausible pose | No jump |
| A standing Traveler holds **absolutely still** | Row 0 is the most-seen frame in the set |
| `fbhash` is stable while the Traveler stands and nothing else moves | Proves nothing is being redrawn |

### D — Speed and projected velocity

| | |
|---|---|
| Sideways movement across **25–33 px/s** | 75–100 steps/min |
| **30 px/s** specifically | Exactly 1.000 displayed px per update at 30 FPS — no sub-pixel accumulation |
| Depth movement at the projected rate | ≈ 10–13.3 screen px/s |
| Cadence identical in all four directions | Which is the whole point of ground-space phase |
| Depth movement is smooth, not stalled | Sub-pixel accumulation at 0.33 px/update |
| **Is 0.40 the right projection factor?** | **The open artistic question.** Not adopted as a production constant |

### E — Ground contact and skating

| | |
|---|---|
| **A standing Traveler does not float or sink** | The subtle one — up to 4 displayed px. Stand it beside the bridge deck or the path edge and look deliberately |
| Feet appear planted during stance | Residual slip is bounded at ~5 displayed px per pose and **is not eliminated** |
| Residual slip is not objectionable at the chosen speed | **Only the panel can answer this** |
| Depth order never flips mid-stride | Depth sorting reads the anchor, never the bounding box |
| No vertical jitter frame to frame | The anchor is fixed in all 36 frames |

### F — Contact shadow, optional

| | |
|---|---|
| Rendered with `(c >> 1) & 0x7BEF` versus no shadow | A/B on one command |
| Does the shadow improve grounding? | Owner's judgement |
| Shadow stays **at the anchor** as the feet lift | Not glued to the foot |
| **No trail or residue behind a moving character** | The shadow footprint must be inside the mover's dirty rect |

### G — Rendering stability and resources

| | Pass |
|---|---|
| Frame timing | mean and worst update, framebuffer write mean and worst |
| Worst exposed framebuffer write | **inside 986 µs** — the baseline is 668 µs |
| Application rate at 30 FPS | **Capture the whole block.** It was truncated last time (risk R25) |
| **DMA errors** | **0** |
| **Stall recoveries** | **0** |
| Heap used | **0 bytes** |
| **SRAM reserve** | **≥ 16,384 B preserved.** `scripts/check_memory.py` fails the build otherwise |
| Core-0 stack high-water | well under 8,192 |
| No shimmer, flicker or tearing | The background is far more detailed than anything in M0-F |

---

## 5. Expected cost

| | |
|---|---|
| Flash, one Traveler atlas | **55,360 B** |
| Flash total with it | ≈ 1,157,756 B — **6.90%** of 16 MB |
| **SRAM** | **0** — read from flash in place |
| Dirty region, one character with shadow | 34 × 52 = 1,768 px, **0.8%** of the panel |

A single character is a far lighter workload than the ten-character benchmark,
so **this pilot cannot establish ten-character performance.** It establishes
whether character animation is *correct*. Performance stays with `visual bench`.

---

## 6. What this pilot will not establish

| | |
|---|---|
| Ten-character performance | One character. `visual bench` is the floor |
| The artistic candidate | **Candidate B only.** A and C have no character animation |
| That the projection factor is right | It is **one** value, evaluated once, on one background |
| Freedom from foot skating | Slip is **bounded, not eliminated.** This asks whether the residual is acceptable |
| Anything about CH01 Miller or CH03 Gardener | Not produced |
| Long-run stability | Risk R10. A pilot, not a soak |

---

## 7. Scope

| | |
|---|---|
| Candidate B right-facing Traveler | **APPROVED** |
| Toward, left, away | **DELIVERED, approval PENDING** |
| Implementation | **Does not begin until the owner approves the complete directional artwork** |
| All three artistic candidates | **Preserved and active** |
| The existing M1-A comparison plan | **Preserved** |
| Final candidate selection | **NOT MADE** |
| M1-B | **NOT BEGUN** |
