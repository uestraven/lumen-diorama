# LUMEN — E06-C Ambient Birds: Artistic Commission

**For the art agent. This is your entry point.** The authoritative technical
document is `M1A_E06C_CONTRACT.md`, in the same archive.

**Do not begin until the owner has selected a species direction.** This brief
describes three; one will be chosen.

---

## 1. What Willowbrook is

A persistent pixel-art diorama on a 480 × 480 panel. **It is not a game. It is
a world the owner observes.** Nothing in it should ask for attention.

The fourteen-element environment is **accepted and locked**: a waterwheel, a
mill race and river system, chimney smoke, a willow, flowers, and a breeze that
travels along the great tree's branch. You are adding the first thing that
*crosses* the scene rather than sitting in it.

**Calm is the constraint.** A bird every few minutes is wildlife. A bird every
few seconds is traffic.

---

## 2. The one thing to understand before you draw

**The sky is a wedge in the top-right corner, and a bird cannot cross this
panel.**

Measured from the approved background:

- Open sky is **8.55% of the panel**, and **none of it is below row 149**.
- The great tree's foliage reaches the **top edge** on the left.
- **There is no opening on the left edge at any sprite size.**
- Entry and exit are only: the **top edge between x 276 and x 479**, or the
  **right edge between rows 0 and 55**.

So the familiar idea — *a bird drifts in from one side and out of the other* —
**is not available**. Your bird enters and leaves in the top-right.

Look at `annotated_sky_480.png` before anything else. Green is sky a bird may
occupy. **Red is the trap**: pixels that are sky-*coloured* but are not sky. The
red region is the river — in this artwork the water is **lighter and bluer than
the sky**, so colour alone cannot tell them apart.

The flight corridor you are drawing for is **C1**: 204 px of travel, at a height
of 12 px, between x 276 and x 479, at a nominal top row of y = 24.
`annotated_corridor_c1_3x.png` shows it enlarged 3×.

---

## 3. The three directions

Pick none — the owner picks. Each is assessed in the contract §4.

**BR01 — Swallow.** Slender body, pointed swept wings, agile flight.
Reads well at 16 px of wingspan. Its natural low sweeping flight is *not*
available here, because there is no sky below row 149.

**BR02 — Sparrow.** Small village bird, rounded, lively wingbeat.
**The hardest of the three at this scale** — 12 px of rounded silhouette against
a textured canopy edge, with few pixels for liveliness. Its real strengths are
perching and bustle, and both are deferred.

**BR03 — Dove.** Broader wings, gentle flight, occasional gliding.
**The most readable, and gliding is nearly free in the renderer.** Broad slow
wings suit "calm" better than a swallow's flicker.

---

## 4. Sizes

Derived from this scene, not from the butterfly. The scene is **28 px/m**, from
a 48-px character at 1.7 m.

| | Canvas | Drawn wingspan | Real wingspan at this scale |
|---|---|---|---|
| **BR01 swallow** | **18 × 10** | ~16 px | 9.2 px |
| **BR02 sparrow** | **14 × 10** | ~12 px | 6.2 px |
| **BR03 dove** | **22 × 12** | ~20 px | 14.3 px |
| **Maximum permitted** | **24 × 14** | | |

**Birds are nearly realistic at this scale, and that is new.** The butterfly's
realistic size was 2.0 px and needed a ~6× stylisation to exist at all. A dove
at 14.3 px needs ~1.4×. Keep the stylisation modest and **keep the three species
in proportion to each other** — a sparrow must read as smaller than a dove.

`bird_scale_6x.png` shows all three against a 16 × 18 flower head and a 32 × 48
character, **as plain boxes**. The boxes are deliberate: the silhouette is your
decision and a shape drawn by an engineer would prejudge it.

---

## 5. What to deliver

For **one** species, **one** facing direction, at native size:

| Frames | |
|---|---|
| **4 wingbeat** | wings-up, mid-down, wings-down, mid-up |
| **1 glide** | wings extended and still |
| *optional* | 2 takeoff, 2 landing — author them if convenient; nothing will read them yet |

**Format**

- Indexed 8-bit PNG, palette entry 0 the **magenta transparency key**
  `#FF00FF`.
- Frames stacked **vertically** in one atlas, each exactly the canvas height.
- No anti-aliasing against the key. A pixel that is nearly magenta becomes a
  magenta fringe on the panel.
- No alpha gradients. Transparency is a key, not a channel.

**The pivot**

- The pivot is the **body centre, at the wing root**.
- **It must be at the identical position in every frame.** If it moves between
  frames the bird jitters in place. This is the single most common way sprite
  artwork breaks a renderer.
- Declare it, and also set the manifest's `foot_anchor` to the sprite's
  **lowest drawn row** — that field carries two meanings and the importer warns
  when they conflict. For a flying bird they do conflict, and that is expected.

**Directions**

- Left-facing and right-facing are **authored independently**. Do not rely on
  mirroring: it is declarable in the manifest and **unimplemented in the
  renderer**, so a mirrored sheet validates, builds, and renders wrongly.
- Deliver one direction first.

---

## 6. What must not happen

| | |
|---|---|
| **No rotation or deformation at run time** | None exists. A curving path is fine; rotating artwork is not |
| **No climb or dive poses** | The corridor is 20 rows deep over 204 of travel — about 1 row per 10. At that gradient a climb pose is indistinguishable from level flight |
| **No change to the accepted environment** | The background and all fourteen animations are locked |
| **No shadow** | Contact shadows exist for ground characters; a bird in the sky casts nothing |
| **Nothing below row 149** | There is no sky there |

---

## 7. How it will be judged

**Artistic**

1. It reads as a bird at native size — against sky **and** against the canopy
   edge.
2. The wingbeat reads as flight, not as a flicker.
3. The glide reads as a glide.
4. It does not draw attention away from the scenery.

**Technical, checked before artistic review**

5. The pivot is identical in every frame.
6. Palette entry 0 is the key and no pixel is nearly-key.
7. Every frame is inside the declared canvas, and the canvas is within 24 × 14.
8. Frames are vertically stacked at exact multiples of the canvas height.

**One assumption will be tested on hardware, and it may send this back**

9. A bird of ~90 opaque pixels is only ~15% of the ≥600 moving-pixel figure that
   governs *vegetation sway*. The engineering judgement is that a sprite which
   **travels** 204 px is visible by a different mechanism than foliage that
   sways 2 px in place — but that has **not** been proven on the panel. If the
   bird turns out to be too small to read, the sizes in §4 change and the
   artwork is redone. **Flagged now so it is not a surprise later.**

---

## 8. Butterflies are paused, not cancelled

Butterfly production is **paused** by owner decision while the complete
environment is reassessed. Preserved and untouched: the three approved static
concepts, all delivered motion studies, the engineering references and the
E06-B documentation.

**The butterfly motion studies remain pending artistic approval.** They are
neither approved nor rejected, and nothing in this commission changes that.

---

## 9. What you have in this archive

| | |
|---|---|
| `M1A_E06C_CONTRACT.md` | the authoritative technical contract |
| `background.png` | the approved Candidate B background, 480 × 480, **read-only** |
| `annotated_sky_480.png` | open sky, and the sky-coloured river that is not sky |
| `annotated_corridors_480.png` | the three corridors, with entry and exit openings |
| `annotated_corridor_c1_3x.png` | C1 enlarged 3× — the corridor you are drawing for |
| `annotated_clearance_c1_480.png` | how much altitude slack a bird has on C1 |
| `bird_scale_6x.png` | the three sizes as boxes, with a flower head and a character |
| `COORDINATE_SYSTEM.md` | canvas, origin, rect convention, atlas layout, RGB565 |
| `SPRITE_FORMAT.md` | the delivery format and pivot rules, in full |
| `REFERENCE_*.md` | the environment, the moving-object architecture, the hardware records |
| `survey.json`, `sky_spans.json`, `clearance_c1.json` | every figure, machine-readable |
| `INVENTORY.md`, `SHA256SUMS.txt` | what is here, and proof it arrived intact |

**Ask before assuming.** If something in the artwork or the corridors is
ambiguous, the answer exists — the survey script that produced all of it is
`tools/e06c_survey.py` and it can be re-run on request.
