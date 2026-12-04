# E06-B — Art Agent Prompt: Butterflies

**Candidate B only.** Full technical detail: `docs/art/M1A_E06B_CONTRACT.md`.

**This is an exploration commission. Nothing is approved for production, and the
owner has not authorised E06-B scope.**

---

## Where the project stands

**The fourteen-element fixed environment is artistically accepted on hardware.**
Your passing breeze passed all sixteen checks: all three canopy regions
**clearly visible**, the movement reads as **one breeze**, intensity
**appropriate**, and the owner's overall vitality assessment is **satisfied**.

**So the scenery is finished.** E06-B would be the first *living creature* in
Willowbrook — and the first moving object of any kind.

| | |
|---|---|
| What is asked for | **Two or three distinguishable butterfly designs**, and a proposal for how they behave |
| What is **locked** | **Everything already accepted.** The background, all 157 source frames, every timing, the canopy offsets |
| **The failure mode to fear** | **Not an invisible butterfly. A diorama that fidgets.** The owner is *satisfied* with the current vitality; this must not spend that |

---

## The scale, derived rather than guessed

**A realistic butterfly would be about two pixels, and two pixels cannot read as
alive.**

| | |
|---|---|
| A character sprite | ≈ 32 × 48 px |
| A 48-pixel person at 1.7 m | **≈ 28 px per metre** |
| A real butterfly, 7 cm wingspan | **≈ 2.0 px** |
| The project's measured visibility floor | The E05 canopy moved **195 px** and was rejected as **too subtle** |

### So the scale comes from the flowers

Measured on the approved background, in the riverbank planting:

| | |
|---|---|
| Violet flower head, **median** | **12 × 9 px** |
| Violet flower head, **largest** | **16 × 18 px** |
| Heads inside the animated flowers element | **3**, at 14 × 14 to 15 × 18 px |

| | |
|---|---|
| **Our proposal** | **a 14 × 12 px tile, wingspan 10–12 px inside it** |
| Why | **A butterfly comparable to a flower head** is the scale the scene already uses for small things |
| Stated plainly | **This is a deliberate stylisation, about 6× life size.** The alternative is invisible |
| **Yours to decide** | 12 × 10 and 16 × 14 are both costed. **16 × 14 is the upper bound** — beyond that a butterfly is taller than the largest flower head and competes with it |

> **Avoid oversized insects.** This is the one dimension where the project's
> usual instinct — *bigger reads better* — is wrong.

---

## Where butterflies can go

**See `assets/e06b_prep/`.** `annotated_e06b_zones_480.png` marks five zones in
cyan, the fourteen locked animation rectangles in red, and every violet flower
pixel in magenta.

| Zone | Rect | What it is | Animated rectangles it crosses |
|---|---|---|---|
| **Z1** | `[44,386,150,92]` | **The riverbank flowers** — the densest planting | **the flowers element**, and the pool |
| **Z2** | `[376,206,104,76]` | **The garden and trellis** | **none** |
| **Z3** | `[196,286,96,74]` | **The cottage front path** — open ground, the bench | **none** |
| Z4 | `[340,86,80,96]` | The blossom tree | the willow |
| Z5 | `[386,146,80,60]` | The hillside white flowers | the willow |

| | |
|---|---|
| **Hovering** | 4–10 px above a flower head. Z1 and Z5 have the most |
| **Landing** | **On** a head, or on Z2's fence rail. A landed butterfly costs almost nothing to render, so it is a natural way to spend most of a lifetime |
| **Corridors** | The open ground between Z3 and Z2, and the bank path up from Z1. **73.3% of the panel is clear of every animated rectangle** |
| **Entry and exit** | **The left and right edges at `y 280–420`** cross nothing. The bottom edge crosses the river outflow; the top crosses the canopy |

### One limitation to design around

> **There is no foreground occlusion.** The asset pipeline supports an occlusion
> mask but **no renderer reads one and no candidate supplies one**, so a
> butterfly can only ever pass **in front of** everything — the mill, the fence,
> the tree.

For a creature above flowers in open ground that is fine. **Z2's fence rail is
the first place it would look wrong**, so if you want a butterfly to land there,
say so and it becomes a renderer question rather than an art one.

---

## Behaviour

| Required | Avoid |
|---|---|
| **Enter the environment naturally** | Popping into existence on screen |
| **Smooth, irregular flight paths** | A bouncing sprite; a straight line |
| **Wings animate independently of movement** | Wingbeat tied to travel speed |
| **Approach existing flowers** | Wandering with no destination |
| **Hover briefly** | Hovering as the whole behaviour |
| **Optionally land** | |
| **Depart naturally** | Vanishing mid-screen |
| **Remain absent during quiet periods** | Constant visual activity |

| | |
|---|---|
| **Frequency** | **Not prescribed.** Our instinct is one appearance every minute or two, with genuine absences between. **Yours to propose** |
| Wing frames | 4–6 is enough. The wing cycle runs on its own clock, independent of position — the renderer already supports that |
| **Species** | **Not prescribed.** Two or three designs, distinguishable **at 14 × 12**, which is the real constraint |

> **Distinguishable at 14 × 12 is harder than it sounds.** Silhouette and one or
> two strong colour masses will carry; fine pattern will not.

---

## Format

```
  Storage      INDEXED 8bpp with a transparency key - NOT RGB565
  Layout       one column, frames stacked downward
  Atlas        frame_width x (frame_height x frames)
  Designs      ONE ATLAS PER DESIGN, so each gets its own palette
  Palette      <= 16 entries, index 0 the transparency key
  Facing       directions: 1. Left- and right-facing artwork must be
               authored INDEPENDENTLY - mirroring is declarable in the
               manifest and UNIMPLEMENTED in the renderer
  No alpha blending, no deformation, no procedural geometry
```

### The anchor, and a wrinkle worth knowing

The importer requires a `foot_anchor` and **warns if it is not on the sprite's
lowest drawn row**, because depth sorting uses it. For a flying creature the
useful pivot is the **wing-root centre** — so the two meanings conflict.

**For now: set `foot_anchor` to the lowest drawn row** to keep the build quiet,
and tell us where the pivot should be. Resolving the two properly is an
engineering change, not an art one.

```json
{
  "name": "e06b_butterfly_a",
  "kind": "sprite_sheet",
  "file": "e06b_butterflies/butterfly_a.png",
  "frame_width": 14,
  "frame_height": 12,
  "frames": 6,
  "directions": 1,
  "foot_anchor": [7, 11],
  "palette_limit": 16,
  "logical_scale": 1
}
```

---

## Deliver

| | |
|---|---|
| 1 | **Two or three designs**, one indexed PNG atlas each, `w × (h × frames)`, one column |
| 2 | Your chosen dimensions, with the reasoning against the 12 × 9 median flower head |
| 3 | A manifest entry per design |
| 4 | **Where the pivot should be** in frame coordinates, separately from `foot_anchor` |
| 5 | **A behaviour proposal**: entry, path character, hover duration, landing, departure, and **how often** |
| 6 | **A looping preview per design** at native size and enlarged, **including a full absence** at real time |
| 7 | **One preview of a butterfly over the riverbank flowers**, so the scale against a real flower head is visible |
| 8 | Your view on whether two designs or three is right |

## Four questions

| # | |
|---|---|
| **1** | **What dimensions?** 14 × 12 is our proposal; 16 × 14 is the ceiling. The median flower head is 12 × 9 |
| **2** | **How often should one appear**, and how long should the absences be? |
| **3** | **Two designs or three?** Distinguishable at this size is the constraint |
| **4** | **Do you want one to land on Z2's fence rail?** If so it needs occlusion, which does not exist — better to know now than to author it twice |

---

## Not in E06-B

Birds. Aquatic life. Falling leaves or blossoms. Weather. Characters. Any change
to the accepted scenery — the background, the eight water animations, the smoke,
the willow, the flowers or the passing breeze. **Fixed-scenery artistic
production is concluded**, and further variations need new owner authorisation.

**Candidate B remains the owner's preliminary artistic preference, not the final
resolution-strategy selection.** Candidates A and C are retained.
