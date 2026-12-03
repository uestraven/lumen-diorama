# M1-A Asset Specification — for the art agent

**This is the handoff. Everything the coding agent needs in order to import,
validate and render artwork is defined here; everything artistic is yours.**

You are being asked for **three intentionally different pieces of work**, not one
image at three sizes. The owner is choosing between rendering approaches by
looking at them on a 4-inch panel, so each candidate has to be authored for its
own approach — a 480×480 background downscaled to 240×240 would tell the owner
nothing except that downscaling looks bad.

Nothing here is a judgement about style. Composition, palette, mood, line
weight, how much the water sparkles — yours. **All production art requires the
owner's approval**, and the owner has not seen any of it yet.

---

## 1. The hardware you are drawing for

| | |
|---|---|
| Panel | 4-inch IPS, **480 × 480**, square |
| Colour | **RGB565** — 5 bits red, 6 green, 5 blue. 65,536 colours |
| Refresh | 57.726 Hz |
| Flash available for assets | ~15.9 MB. **Not a constraint** — see §9 |
| SRAM available for assets | **effectively zero.** Assets are read from flash in place |
| Backlight | fixed during comparison; the owner judges at one brightness |

Two things that will shape your choices more than the resolution does:

**RGB565 quantises.** Red and blue have 32 levels, green 64. A smooth sky
gradient across 480 pixels will band visibly — there are only 32 reds to cross.
Dithering is yours to choose; the pipeline will not add any, and whatever you
author is exactly what appears.

**The panel is small and the pixels are ~0.19 mm.** At 480×480 a one-pixel line
is hard to see from desk distance; at 240×240 logical (2× scaled) it is
comfortable. That difference is most of what the owner is being asked to judge.

---

## 2. The three candidates

Each is a **separate authored piece**. Same composition (§3), different
execution.

### Candidate A — Classic 16-bit

| | |
|---|---|
| Background canvas | **240 × 240** |
| Rendering | exact integer **2× nearest-neighbour** |
| Effect on glass | every authored pixel becomes a crisp 2×2 block |
| Characters | **16 × 24** logical, also scaled 2× |
| Reference feel | SNES-era JRPG: chunky, deliberate, every pixel placed |

Author as if the panel were 240×240. Do not pre-scale anything; the firmware
does the 2× exactly, with no interpolation.

### Candidate B — Native high detail

| | |
|---|---|
| Background canvas | **480 × 480** |
| Rendering | **none** — one authored pixel is one panel pixel |
| Characters | **32 × 48** native (or another native size you prefer) |
| Reference feel | finer detail, subtler shading, more like a painted miniature |

Four times the pixels of Candidate A. This is where RGB565 banding and the small
physical pixel size will be most noticeable, in both directions — more detail,
but detail that may be too fine to read at desk distance.

### Candidate C — Mixed resolution

| | |
|---|---|
| Background canvas | **480 × 480** native |
| Characters | **16 × 24 logical, drawn at 2×** so they read as chunky pixel art |
| Rendering | native background, integer-scaled characters |
| The risk you are managing | characters must not look like a mistake against a finer background |

This is the hardest of the three artistically and the most interesting
technically: if it works it gives detailed scenery with readable characters. The
specific thing the owner will be looking for is whether the two resolutions sit
together as a deliberate style or as an accident.

---

## 3. The common composition

All three must depict **substantially the same scene**, so the owner compares
rendering approaches and not subject matter. Required elements:

| Element | Notes |
|---|---|
| A medieval fantasy cottage | With a **chimney** — smoke animates above it, so leave clear sky there |
| A small stream or river | Animates locally; see §6 |
| A stone footbridge | Over the water |
| Natural vegetation | Trees, grass, shrubs — your call on density |
| A winding footpath | Leading somewhere, not just across |
| Space for three wandering inhabitants | Walkable ground, roughly horizontal, clear of visual clutter |

Keep **broadly equivalent** across the three: camera perspective and height,
object placement, lighting direction and time of day, character proportions
relative to the cottage. "Broadly" is deliberate — pixel-identical placement is
not required and would fight the point of authoring each one properly.

**Perspective:** the existing diagnostic scene is flat top-down-ish. Nothing
requires you to keep that. A slightly raised three-quarter view is typical of the
reference era and probably reads better on a square panel — your call, but keep
it the same across all three.

---

## 4. Canvas, format and colour

### What to deliver

| Property | Requirement |
|---|---|
| File format | **PNG**, 8 bits per channel, **not interlaced** |
| Colour type | RGB, RGBA, or indexed (PNG colour type 2, 6 or 3) |
| Bit depth | **8** — 16-bit PNG is refused |
| Backgrounds | fully **opaque**, exact canvas size, no alpha |
| Sprites and overlays | **RGBA** with hard-edged alpha, or indexed with a transparent entry |

The importer refuses anything outside that subset rather than guessing. A 16-bit
interlaced PNG would otherwise be silently truncated.

### Transparency

**Hard edges only. No anti-aliasing against transparency.**

The renderer composites by skipping transparent pixels — there is no alpha
blending — so a half-transparent pixel becomes either fully drawn or fully
skipped. Anti-aliased sprite edges appear as a hard fringe of whatever colour
the artist's tool blended toward, which is usually magenta.

The transparency key is **magenta `#FF00FF`** (RGB565 `0xF81F`). Either leave
pixels fully transparent (alpha 0) or paint them the key colour. The importer
**warns** when it finds pixels that are nearly the key, because that is almost
always anti-aliasing.

### Palette limits

| Asset kind | Limit |
|---|---|
| Native background (Candidate B, C) | **unlimited** — stored as raw RGB565 |
| Indexed background (Candidate A option) | **256** colours |
| Sprite sheets | **32** colours including the key, by default |
| Tilesets | **32** colours including the key, by default |

The 32-colour sprite limit is a budget decision, not an aesthetic one, and it can
be raised deliberately (`palette_limit` in the manifest) if you need it — say so
rather than quantising to fit. **The importer refuses to quantise**: if a sheet
needs 40 colours it fails and names the first excess colour and its coordinate,
because silently merging an artist's colours is not a tool's decision.

---

## 5. Coordinate system and anchors

### Coordinates

Origin **top-left**, x right, y down. For Candidate A, author in 240×240
*logical* pixels; the firmware multiplies by 2. For B and C backgrounds, author
in 480×480 *physical* pixels.

```
(0,0) ────────────► x
  │
  │      240×240 logical  ──2×──►  480×480 physical
  │      (Candidate A)             (Candidates B, C)
  ▼
  y
```

### Sprite sheets — four directions across, nine rows down

**Superseded 2026-12-03 by the owner's character contract.** Characters are now
**four-directional**: thirty-six frames each.
**`docs/art/M1A_CHARACTER_CONTRACT.md` is the authority**; this is the summary.

```
         <--------------- 4 directions = frame_width x 4 --------------->
         +--------------+--------------+--------------+--------------+
 row 0   |   toward     |    left      |    right     |    away      |  <- IDLE
         |    IDLE      |    IDLE      |    IDLE      |    IDLE      |
         +--------------+--------------+--------------+--------------+
 row 1   |   walk 1     |   walk 1     |   walk 1     |   walk 1     |
         +--------------+--------------+--------------+--------------+
 row 2   |   walk 2     |   walk 2     |   walk 2     |   walk 2     |
         +--------------+--------------+--------------+--------------+
 row 3   |   walk 3     |   walk 3     |   walk 3     |   walk 3     |
         +--------------+--------------+--------------+--------------+
  ...    |   walk 4 .. walk 8, one row each                          |
         +--------------+--------------+--------------+--------------+
 row 8   |   walk 8     |   walk 8     |   walk 8     |   walk 8     |
         +--------------+--------------+--------------+--------------+
         atlas = frame_width x 4  by  frame_height x 9.  No padding, no gaps.
```

| | A and C | B |
|---|---|---|
| Frame, authored | 16 × 24 | 32 × 48 |
| **PNG** | **64 × 216** | **128 × 432** |
| `logical_scale` | 2 | 1 |
| Displayed frame | 32 × 48 | 32 × 48 |

- **Column = direction**, in the fixed order `toward, left, right, away`
  (`down, left, right, up` in the manifest). **Not configurable.**
- **Row 0 is a dedicated idle pose** that must hold indefinitely — feet planted,
  never mid-stride. It is on screen whenever the character is not walking, which
  for a village is most of the time.
- **Rows 1–8 are the approved Motion Study 04 walk cycle**, looping row 8 → row 1.
- `"frames": 9`, `"directions": 4`. The importer checks both products.
- **Motion Study 04 was authored right-facing**, so column 2 is the reference
  column. The other three are the same gait from the other three sides, **not**
  mirror copies. **The owner requires independently authored left-facing and
  right-facing artwork**, and the renderer cannot mirror in any case.
- **Repeated poses within a column are permitted** where 16 × 24 cannot carry a
  subtle intermediate. Say which rows repeat; the importer reports them for
  artistic review rather than as errors. **Do not invent a difference the pixels
  cannot express.**

**Single-direction sheets** — the original vertical-column layout — remain valid
for something that never turns, such as an animated prop. They are **not**
appropriate for a walking inhabitant.

**Horizontal mirroring is declarable but the renderer does not implement it.**
Do not rely on it; see the contract §6.

### Foot anchors — the one thing that will cause a visual bug if it is wrong

Every character sheet needs a **`foot_anchor`**: the pixel, in frame
coordinates, where the character's feet meet the ground.

```
      ┌──────────┐
      │   head   │
      │   body   │
      │  legs    │
      │   ▼      │
      └────●─────┘   ← foot_anchor = [8, 23]  (x, y within the frame)
```

It is used for two things:

1. **Positioning.** The character is placed by its anchor, so sprites of
   different heights stand on the same ground line.
2. **Depth sorting.** Characters are drawn in anchor-y order, so one in front
   occludes one behind. **If the anchor is not on the lowest drawn row, a
   character will sort in front of scenery it should be behind.** The importer
   warns when the anchor sits above the lowest opaque row.

Put the anchor at the **bottom centre of the feet**, and keep it consistent
across frames of the same character — a walk cycle whose anchor moves will make
the character bob relative to the ground.

### Foreground and background separation

Anything a character can walk **behind** — the near side of the bridge parapet,
a tree trunk in front of the path, the cottage's front hedge — must be delivered
as a **separate foreground layer**, not painted into the background.

| Layer | File | Drawn |
|---|---|---|
| Background | opaque, full canvas | first, under everything |
| Characters | sprite sheets | middle, depth-sorted by anchor |
| Foreground | RGBA, full canvas, mostly transparent | last, over characters |

If you would rather not split the image, deliver an **occlusion mask** instead
(§7). Either works; the foreground layer gives finer control and costs more
flash, the mask is cheap and binary.

---

## 6. What animates, and what must stay still

The renderer updates only the rectangles that change. That is why M0's display
is stable, and it constrains where animation can live.

| Animates | Requirement on the artwork |
|---|---|
| **Three wandering characters** | **36 frames each** — 4 directions × (1 idle + 8 walk). Roughly horizontal walkable ground. `M1A_CHARACTER_CONTRACT.md` |
| **Water** | The stream, confined to a rectangle you can describe. Deliver 3–4 phase variants of the water area, or an indexed region whose palette can be cycled |
| **Chimney smoke** | Clear sky above the chimney, in a rectangle roughly 12 × 20 logical pixels. Nothing else in that column |

**Everything else must be able to hold absolutely still.** That is not a
performance constraint — it is what the owner validated in M0 after two rounds
of chasing instability. A background that implies constant motion (shimmering
grass across the whole field, swaying trees everywhere) would need the whole
screen redrawn and would undo it.

Pick animation **regions**, not animated textures. Tell us the rectangles.

### Looking ahead: sixteen variants of one place — a planning target

**Not an authorised art-production task.** No variant artwork is commissioned
here, and nothing in this section affects the three-candidate comparison. It is
recorded now because it changes how the *first* background should be authored,
and that is cheaper to know before than after.

The eventual environmental plan is **four seasons × four principal lighting
conditions — dawn, day, dusk, night — so sixteen principal backgrounds.** They
all fit in onboard flash: 43.9% of it at candidate B's resolution, 5.5% at
candidate A's.

They are **the same place**, and that is an engineering requirement rather than
a stylistic preference, because **one `regions` block serves all sixteen**:

| Must be identical in every variant | What breaks otherwise |
|---|---|
| Scene geometry — cottage, bridge, stream, path | Characters walk routes defined once |
| Perspective and horizon | Depth sorting is wrong for some variants |
| **Water rectangles and chimney origin** | The water overlay lands off its pond in one season only |
| **Walkable routes and widths** | A character clips scenery at one time of day only |
| Occlusion boundaries | Same |

> A pond three pixels to the left in winter produces an artefact that appears in
> **one of sixteen** configurations. That is the hardest class of bug to
> reproduce, and it will be reported as an art problem and investigated as a
> renderer problem. Risk R34.

**Recommended method: author the geometry once, then re-light it.** Lighting,
sky, foliage, snow and water colour change; **nothing moves.** A deliberate
seasonal difference — a tree bare rather than in leaf — must not move the trunk
or the occlusion boundary.

**Practical consequence for the work in hand:** whichever candidate the owner
selects, keep the layered source for its background. Re-lighting a layered
painting is a fraction of the work of re-deriving the same geometry fifteen more
times, and if the source is flattened that option is gone.

### Weather is effects, not variants

**Owner's direction:** prefer independently animated environmental effects over
authoring a complete background per weather condition.

| | Backgrounds | Flash at B's resolution |
|---|---|---|
| 16 principal variants | 16 | 7.4 MB — **fits** |
| × 3 weather conditions as whole backgrounds | **48** | **22.1 MB — exceeds flash** |
| × 3 weather conditions as **effects** | **16** | 7.4 MB plus a few small effect assets |

So **do not plan rain, snow and fog variants of each background.** One animated
effect works over all sixteen, falls, and can respond to wind — which is both
cheaper and better than forty-eight paintings whose rain cannot move.

Translucent effects need alpha blending, which the renderer does **not** have
today: it composites by skipping transparent pixels, with no blend. That work is
scoped in `docs/architecture/STORAGE_ARCHITECTURE.md` §9c and is **not** being
implemented now, so **do not deliver assets that depend on translucency yet**.
Ask first.

---

## 7. Optional: occlusion masks

A 480×480 1-bit mask marking where foreground occludes characters. Cheap —
28,800 bytes — and simpler than a full foreground layer.

| Pixel | Meaning |
|---|---|
| **Black** (or anything dark) | foreground: a character here is drawn **behind** |
| **White** | background: a character here is drawn **over** |
| Fully transparent | treated as white |

Must be exactly 480×480, and black, white or transparent only — the importer
rejects colours, because a mask with a 50% grey in it has an ambiguous meaning.

---

## 8. Naming and the manifest

### File naming

```
assets/
  candidate_a/
    background.png
    foreground.png          (optional)
    occlusion.png           (optional, instead of foreground)
    villager_a.png          sprite sheets
    villager_b.png
    villager_c.png
    water_phase_0.png       (optional, if water is delivered as variants)
  candidate_b/ …
  candidate_c/ …
  manifest.json
```

Asset **names** in the manifest must be lowercase alphanumeric with underscores:
`background`, `villager_a`, `water_phase_0`. Not file paths, not capitals, not
spaces. They become identifiers in generated C++.

### Manifest

One JSON file describing everything. `tools/asset_import.py schema` prints the
authoritative schema; this is it:

```json
{
  "schema": 1,
  "candidate": "B",
  "palette_limit": 32,
  "assets": [
    {
      "name": "background",
      "kind": "background_rgb565",
      "file": "candidate_b/background.png"
    },
    {
      "name": "ch01_miller_walk",
      "kind": "sprite_sheet",
      "file": "candidate_b/ch01_miller_walk.png",
      "frame_width": 32,
      "frame_height": 48,
      "frames": 9,
      "directions": 4,
      "direction_order": ["down", "left", "right", "up"],
      "foot_anchor": [16, 47],
      "walk_frame_ms": 150,
      "walk_cycle_px": 40,
      "walk_phase_px": [5, 5, 5, 5, 5, 5, 5, 5],
      "logical_scale": 1
    },
    {
      "name": "occlusion",
      "kind": "occlusion_mask",
      "file": "candidate_b/occlusion.png"
    }
  ]
}
```

| `kind` | For |
|---|---|
| `background_rgb565` | A native 480×480 opaque background, stored as raw RGB565 |
| `background_indexed` | A 240×240 or 480×480 background stored as indexed 8bpp + palette |
| `sprite_sheet` | Characters and animated overlays |
| `tileset` | A grid of equal tiles, if you prefer to build the scene from tiles |
| `occlusion_mask` | §7 |

`logical_scale` is `1` for native assets and `2` for assets drawn at logical
resolution and scaled by the firmware. Candidate A uses `2` throughout;
Candidate B uses `1`; Candidate C mixes them, which is the point of it.

### Checking your work before handing it over

```bash
tools/asset_import.py inspect  candidate_b/background.png
tools/asset_import.py validate assets/manifest.json
tools/asset_import.py build    assets/manifest.json --out assets/generated
```

`inspect` reports dimensions, how many distinct RGB565 colours a file actually
uses, and what it would cost in flash either way. `validate` checks every
constraint in this document and names the offending coordinate. `build` converts
and prints the flash budget.

Validation errors name the asset and the problem. Advisory notes — the
nearly-magenta warning, the foot-anchor warning — are printed but do not fail.

---

## 9. Budgets

### Flash — not a constraint, and worth saying plainly

| Asset | Size |
|---|---|
| 480×480 background, raw RGB565 | **460,800 B** |
| 480×480 background, indexed 8bpp + 256-colour palette | 231,312 B |
| 240×240 background, indexed 8bpp | 57,600 B |
| 480×480 foreground layer, indexed 8bpp | 230,400 B |
| 480×480 occlusion mask, 1bpp | 28,800 B |
| 32×48 sprite sheet, 4 frames, indexed 8bpp | 6,144 B |
| 16×24 sprite sheet, 4 frames, indexed 8bpp | 1,536 B |

16 MB of flash, ~119 KB used by firmware. **A full Candidate B set — native
background, foreground layer, three 32×48 characters, water phases — is roughly
0.8 MB, about 5% of flash.** You are not short of space. Author for how it
looks.

### SRAM — the real constraint, and you are not spending it

Assets live in flash and are read **in place**. They cost **zero SRAM**. The
framebuffer (460,800 B) and the 11,520-byte staging band are already allocated
and are not yours to spend.

What this means for you: there is no decompression step and no asset cache, so
**avoid anything that would need the whole image in RAM at once**. Practically,
that rules out compressed formats the firmware would have to unpack. Raw and
indexed data can be read a region at a time, which is exactly how the renderer
works.

### What would actually cause a problem

| Choice | Consequence |
|---|---|
| Animation spread across the whole screen | Forces full-frame redraws; undoes M0's stability work |
| Anti-aliased sprite edges | Magenta fringes on the panel |
| More than 32 sprite colours without saying so | Import fails rather than quantising |
| A foot anchor not on the lowest drawn row | Characters sort in front of scenery |
| Smooth full-width gradients | Visible banding — only 32 red levels exist |
| Foreground painted into the background | Characters walk over things they should pass behind |

---

## 10. What the coding agent does with what you deliver

So you know where the boundary is:

| You | The coding agent |
|---|---|
| Author the three candidate sets | Validates, converts, packs into flash |
| Choose composition, palette, style | Writes the renderer for each candidate |
| Describe the animation regions | Implements localized animation inside them |
| Set the foot anchors | Implements positioning and depth sorting |
| Deliver the manifest | Measures performance and memory on hardware |

**Neither of us selects the artistic direction.** Three candidates go in front of
the owner on the physical panel, side by side under identical conditions, and
the owner chooses. `docs/milestones/M1A_COMPARISON_PROCEDURE.md` is how that
comparison is run.

---

## 11. Delivery checklist

- [ ] Three candidate sets, each **intentionally authored** for its approach
- [ ] Same composition across all three, with all seven required elements (§3)
- [ ] All PNGs 8-bit, non-interlaced
- [ ] Backgrounds exactly 240×240 (A) or 480×480 (B, C), fully opaque
- [ ] Sprite frames stacked vertically, one column, no padding
- [ ] `foot_anchor` on the lowest drawn row of every character
- [ ] Hard-edged transparency, no anti-aliasing against the key
- [ ] Foreground layer **or** occlusion mask where characters pass behind things
- [ ] Animation regions described: water rectangle, smoke column
- [ ] `manifest.json` complete
- [ ] `tools/asset_import.py validate assets/manifest.json` passes
- [ ] Notes on anything you want the owner to look at specifically

## 12. Open questions for you

Answer in whatever form suits; these are the places where the specification
deliberately stops and the artistic decision starts.

1. **Camera perspective** — flat, or a raised three-quarter view? Same across all three.
2. **Time of day** — M4 will add day/night via palette manipulation. Author at a neutral midday, or at a specific hour?
3. **Character size for Candidate B** — 32×48 native is the obvious doubling, but a native-resolution character could be any size. What reads best?
4. **Water** — phase variants, or a palette-cycled region? The second is cheaper and more limited.
5. **Candidate C's resolution mix** — which elements stay native and which drop to logical? Only characters, or some props too?
6. **Dithering** — do you want to dither gradients against RGB565 banding, or keep flat areas flat?
