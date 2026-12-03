# M1-A E02 — Water Animation: Technical Contract and Art Handoff

**Technical preparation for Candidate B water animation**, built on the original
approved background and the **locked** E01 waterwheel assets.

**Specification and analysis only. No artwork is generated and none is
substituted.** E03, further character production and M1-B are not started.

> **The headline finding, before anything else: this background has no
> waterfall.** It has a stream, a millrace, and one patch of turbulent foam at
> the wheel's foot. §2 measures all of it. That changes what E02 should be, and
> it is better to know now than after artwork is commissioned.

---

## 1. What is locked, and what that implies

| | |
|---|---|
| The approved Candidate B background | **Authoritative, unmodified** |
| **All sixteen E01 waterwheel frames** | **LOCKED, byte-identical.** Nothing in this contract alters a wheel pixel |
| E01's permitted-change mask | 82 × 81, 4,101 permitted px |
| E01's placement | `[78, 188, 82, 81]` |
| E01's storage | Raw RGB565, **opaque** complete tiles |

**The wheel tile being opaque is the constraint everything in §4 follows from.**
Every pixel of `[78,188,82,81]` is written by the wheel frame, so a water
overlay drawn *before* it is erased and one drawn *after* it appears in front of
the wheel. That is the whole of the problem the owner is pointing at, and §4
resolves it without touching a single wheel pixel.

---

## 2. Every water feature in the scene, measured

Measured from `assets/m1a_review/assets/candidate_b/background.png`.

> **Method, and its limits.** Water-like pixels were found with a colour
> heuristic (`b > r+12 and b >= g-10 and b > 60`) and foam with a brightness
> test, then grouped into 4-connected components. **The heuristic is diagnostic
> only.** It matches bluish moss and blue-grey stone, and the annotated overlay
> in §3 shows it tinting foliage at the wheel's top-left. **The art agent
> supplies the authoritative masks; nothing here is an approved boundary.**

### Blue water

| Component | Rectangle | Water px | Bbox fill | What it is |
|---|---|---|---|---|
| 1 | `[20, 159, 196, 243]` | 12,965 | 27.2% | **The millrace and upper stream**, flowing down-left of the mill to the wheel |
| 2 | `[289, 385, 191, 95]` | 7,148 | 39.4% | **The downstream pool**, below the stone bridge |
| 3 | `[399, 120, 56, 37]` | 698 | 33.7% | Distant water, upper right |
| 4 | `[333, 151, 37, 32]` | 573 | 48.4% | Distant water |
| — | `[45, 46, 435, 122]` | 14,034 | 26.4% | **SKY AND DISTANT HILLS, not water.** The heuristic matches it; it is excluded |

### Foam and white water

| Component | Rectangle | Foam px | What it is |
|---|---|---|---|
| **A** | **`[94, 260, 58, 50]`** | **697** | **The tailrace at the wheel's foot.** The only genuinely cascade-like feature in the scene |
| B | `[21, 231, 20, 18]` | 111 | A small eddy at the left bank |
| C | `[156, 354, 18, 12]` | 67 | A small eddy downstream |
| — | `[75, 46, 223, 64]` and others above y≈110 | 2,819 | **Tree blossom, not water.** Excluded |

### So there is no waterfall

**"E02 waterfall animation" does not describe this artwork.** What the scene
actually contains:

| | |
|---|---|
| A **flowing stream** past the mill and under the bridge | Drift and ripple, not falling water |
| One **turbulent foam patch** at the wheel's discharge | `[94,260,58,50]` — the closest thing to a cascade |
| Small **eddies** around rocks | Two, both under 120 px |
| Water passing **under a stone bridge** | A foreground-occlusion case, §6 |

**Recommended rename: E02 becomes the *millrace and tailrace* animation**, with
the tailrace foam as its centrepiece, because that is what is on the panel. The
owner's asset-ID list is a plan, not a description of this background.

---

## 3. Annotated diagrams, from the actual approved artwork

Generated into `assets/e02_prep/`. **Diagnostic annotations, not artwork.**

| File | What it shows |
|---|---|
| `annotated_regions_480.png` | The full approved background, with the wheel rectangle outlined in red, the hub marked, the wheel's moving footprint tinted red, **in-tile water-like pixels tinted green**, and all other water-like pixels tinted blue |
| `annotated_wheel_tile_4x.png` | The wheel tile and six pixels of margin, at 4× nearest neighbour, same colour key — the view in which the mask boundary is actually legible |
| `wheel_tile_map.txt` | A character map of all 6,642 tile pixels: `#` wheel moving footprint, `~` water-like outside the mask, `+` water-like inside it, `.` other stationary background |

```
  colour key, both PNGs
    red outline     the E01 rectangle [78,188,82,81]
    yellow          the hub, (105,230)
    red tint        inside the permitted-change mask - the wheel moves here
    GREEN tint      water-like, INSIDE the tile, OUTSIDE the mask
                      -> stationary in all sixteen frames; the candidates for
                         independent animation BEHIND the wheel
    magenta         water-like AND inside the mask - only 17 px in the whole tile
    blue tint       water-like elsewhere in the scene
```

**What the enlarged tile shows that the numbers do not:** the wheel nearly fills
its rectangle, the **foreground stone wall occupies the bottom-left and is
correctly outside the mask**, and several green pixels at the top-left are
**moss on the masonry rather than water** — which is the heuristic's limitation
made visible, and the reason the art agent's mask is authoritative.

---

## 4. Water and the wheel — the three cases

**Owner's instruction: do not assume that water overlapping the wheel's
rectangular tile must be drawn over the wheel. Distinguish water flowing behind
the wheel from water flowing in front of it.** The measurement makes the
distinction concrete.

### The measurement

| | |
|---|---|
| Water-like pixels **inside** the wheel tile | **385** |
| …**inside** the permitted-change mask (the wheel itself moves there) | **17** |
| …**outside** the mask — **stationary in all sixteen frames** | **368** |
| Of those 368: **above** the hub (y < 230) | **124** — the headrace, entering at the tile's top-left |
| Of those 368: **below** the hub | **314** — the tailrace, widening from row 256 to rows 260–268 |

```
  tile rows, water-like pixels outside the mask

  y=188  ##########            10 px   headrace entering at the top-left
  y=190  ##########            10 px     (narrow, vertical - behind the wheel)
  y=195  #########              9 px
  y=199  ##                     2 px   race narrows / passes behind the rim
  y=211  #                      1 px
  y=230  ###                    3 px   hub level
  y=248  #####                  5 px
  y=256  #########              9 px   tailrace begins to widen
  y=260  #############################       29 px
  y=262  ##############################      30 px  <- discharge, in FRONT
  y=265  ###################                 19 px
  y=268  #########################           25 px  tile bottom edge
         + continues BELOW the tile into foam component A [94,260,58,50]
```

### Case A — water BEHIND the wheel

The headrace at the tile's top-left: water arriving at the wheel, visible past
and behind the rim. **124 px inside the tile, all outside the mask.**

**It cannot be animated by an overlay drawn before an opaque tile** — the tile
would erase it. And the frames are locked, so it cannot be baked in.

**Resolution: draw the wheel tile restricted to its permitted-change mask.**

> **This is provably equivalent to drawing the whole tile, and that is what
> makes it safe.** The importer already proves that for every pixel outside the
> mask, every one of the sixteen frames is **byte-identical to the background**.
> So:
>
> - whole tile → pixel = `frame[p]`, and for `p` outside the mask `frame[p] == bg[p]`
> - mask-restricted over background → pixel = `bg[p]` for `p` outside the mask
>
> **Identical, pixel for pixel.** Restricting the draw changes nothing today and
> frees 368 pixels for an independent layer tomorrow. **All sixteen frames stay
> byte-identical** — they are simply not consulted where they agree with the
> background anyway.

| Cost | |
|---|---|
| New artwork | **None.** The permitted-change mask already exists |
| Flash | 82 × 81 bits = **831 B** if the mask is packed, or reuse the existing 1-bit occlusion-mask format |
| Renderer | One new path: `draw_asset_frame()` with a coverage mask |
| Equivalence | **Assertable as a host test** — mask-restricted draw over background must be bit-identical to the full draw |

### Case B — water IN FRONT of the wheel

The tailrace discharge: **314 px in the tile's lower rows, continuing below it**
into foam component A `[94,260,58,50]`.

**This needs nothing new.** A masked overlay drawn *after* the wheel tile
appears in front of the wheel, which is correct — discharge spray does pass in
front of the lower rim. Composition order alone handles it.

### Case C — water with no wheel interaction

The millrace above, the downstream pool, the eddies. Independent regions,
ordinary masked overlays, no interaction at all.

### Summary

| Case | Water | Inside the tile? | Draw order | Needs |
|---|---|---|---|---|
| **A** behind | headrace, 124 px | yes, outside the mask | **before** the tile, with the tile **mask-restricted** | a coverage mask + one renderer path |
| **B** in front | tailrace foam, 314 px in-tile + component A | partly | **after** the tile | nothing new |
| **C** independent | millrace, pool, eddies | no | anywhere | nothing new |

**Independent layers are preferred and are technically available for all three
cases.** Case A is the only one that needs new machinery, and it needs 831 bytes
and one function rather than new artwork.

---

## 5. Composition order

```
   approved background                           (flash, RGB565)
     │
     ├── C  independent water: millrace, pool, eddies     masked, indexed
     ├── A  water BEHIND the wheel: headrace              masked, indexed
     ├── E01 wheel tile, RESTRICTED TO ITS MASK           opaque RGB565
     ├── B  water IN FRONT: tailrace foam                 masked, indexed
     └── foreground occlusion: the stone bridge, the mill wall
                │
                └──► one finished band copied into the framebuffer
```

**Order must be declared, not incidental.** The existing equivalence tests
assert that a region composed incrementally is bit-identical to the same region
composed in full, which holds only if order is a pure function of state.
Manifest declaration order within a layer supplies the tie-break.

**The stone wall at the wheel's bottom-left is already handled** and must stay
that way: it is inside the tile, outside the mask, and byte-identical in all
sixteen frames — so it occludes the wheel correctly for free, and E01's physical
acceptance covers it.

---

## 6. Localized regions, timing and representation

### Proposed regions

| Asset | Kind | Rect | Px | Frames | Period | Format | Opaque |
|---|---|---|---|---|---|---|---|
| `e02_headrace` | `water` | **art agent** — within `[78,188,~24,~45]` | ≈ 1,100 | 4 | 180 ms | indexed | **no** |
| `e02_tailrace` | `water` | **art agent** — around `[94,256,66,56]` | ≈ 3,700 | **6** | 120 ms | indexed | **no** |
| `e02_millrace` | `water` | **art agent** — tighten from `[20,159,196,243]` | ≤ 6,000 | 4 | 240 ms | indexed | **no** |
| `e02_pool` | `water` | **art agent** — tighten from `[289,385,191,95]` | ≤ 7,000 | 4 | 300 ms | indexed | **no** |

**All proposals.** Frame counts and periods are deliberately unequal, and the
tailrace gets the most frames and the shortest period because turbulent
discharge is the fastest-moving water in the scene.

### Why indexed, and masked

| | |
|---|---|
| **Masked** (`opaque: false`) | Stationary scenery comes from the background and a phase change cannot touch it. The measured bbox fills are **27–39%**, so a rectangular opaque region would redraw two to three times more stationary scenery than water |
| **Indexed** | A water mask paints only moving pixels, so there is no approved background inside it to preserve byte-identically. A few dozen water colours fit a palette comfortably. **RGB565 is for opaque tiles containing approved background pixels — the wheel's case, not water's** |

### Independent timing

Each asset carries its own `period_ms`, and the phase is derived from elapsed
time rather than counted in updates — the mechanism E01 already uses and which
is asserted drift-free over a simulated week.

---

## 7. Combined wheel and water rendering cost

**Calculated, not measured.** E01's own figures are measured on hardware; the
water figures are estimates against art-agent rectangles that do not exist yet.

| | Dirty px per change | Period | Expected px/update at 30 FPS |
|---|---|---|---|
| E01 wheel (**measured**) | 6,642 | 150 ms | 1,476 |
| `e02_tailrace` | ≈ 3,700 | 120 ms | ≈ 1,028 |
| `e02_headrace` | ≈ 1,100 | 180 ms | ≈ 204 |
| `e02_millrace` | ≈ 6,000 | 240 ms | ≈ 833 |
| `e02_pool` | ≈ 7,000 | 300 ms | ≈ 778 |
| **Expected total** | | | **≈ 4,319 px — 1.9% of the panel** |
| **Worst case, all five in one update** | **24,442** | | **10.6% of the panel** |

### Dirty-region overlap

**The wheel and the tailrace overlap**, since the tailrace begins inside the
tile's bottom rows:

| | |
|---|---|
| Wheel `[78,188,82,81]` ∪ tailrace `[94,256,66,56]` | `[78,188,82,124]` = **10,168 px** |
| The two drawn separately | 6,642 + 3,696 = 10,338 px |
| So the merge is **cheaper**, not dearer | The rects are nearly stacked, so the union adds little |

That is the opposite of the general warning in the environment contract, and
worth stating: **overlap is expensive when rectangles are wide and shallow, and
nearly free when they stack vertically.** The wheel and tailrace stack.

**Dirty-rectangle count:** five water regions plus the wheel is **6**, against
`kMaxDirtyRegions` **40**. No pressure. The combined ten-character case remains
the one that justified 40, and remains untested.

### Stationary pixel preservation

| Layer | How it is proven |
|---|---|
| E01 wheel tile | **Already proven** — 0 pixels outside the mask differ from the background across all 16 frames |
| Mask-restricted wheel draw | **Provably identical** to the full draw, §4 case A. Assertable as a host test |
| Water overlays | The same `permitted_change_mask` validation, applied to each: non-key pixels must lie inside the mask |

---

## 8. Required changes

| # | Change | Where |
|---|---|---|
| 1 | **Coverage-mask draw**: `draw_asset_frame()` variant that consults a 1-bit mask and skips pixels outside it | `engine/src/asset_image.cpp` |
| 2 | A host test asserting **mask-restricted draw == full draw** over the background | `tests/test_asset_image.cpp` |
| 3 | Manifest: a `coverage_mask` field on an opaque overlay | `tools/asset_import.py` |
| 4 | Multi-element composition order, declared | `firmware/renderer/` |
| 5 | A second and subsequent animated element in the renderer — E01's module is deliberately single-element | `firmware/renderer/waterwheel.cpp` generalises |
| 6 | `permitted_change_mask` validation extended to masked (`opaque: false`) overlays | `tools/asset_import.py` |

**Not required:** any change to the framebuffer, the staging band, the pixel
clock, the commit path, `kMaxDirtyRegions`, or any E01 asset.

**Not now:** the per-update rendering budget. Six regions at 1.9% expected and
10.6% worst case need no scheduler, and speculative complexity was explicitly
not wanted. **Bounded deferral and starvation prevention remain required when
more elements arrive.**

---

## 9. Art agent handoff

### What to deliver, per water element

```
  Layout         ONE COLUMN, phases stacked downward. Width = frame_width exactly
  Masked         opaque:false - paint ONLY moving water. Everything else
                 magenta #FF00FF or alpha 0. HARD EDGES, no anti-aliasing
  Tight          the measured bbox fills are 27-39%. A rectangle that is two
                 thirds stationary scenery wastes compose time AND invites
                 flicker. Split into several tighter ones
  Mask           a permitted_change_mask per element, frame-sized, white where
                 pixels may change
  Loop           last phase -> first with no visible jump
  Colours        <= 32 including the key. The importer will NOT quantise
  Origin         [x, y] on the approved background
  period_ms      your proposal; unequal across elements is wanted
```

### The four questions that decide E02's shape

| # | |
|---|---|
| **1** | **Which water is BEHIND the wheel and which is IN FRONT?** The measurement says 124 px of headrace above the hub and 314 px of tailrace below it, but *behind* versus *in front* is a reading of the painting, not of the pixels. **You decide, and the answer changes the composition order** |
| **2** | **Is the headrace worth animating at all?** It is ≈124 px, partly hidden by the rim, and case A is the only one needing new machinery. If the answer is no, E02 needs **no renderer change beyond composition order** |
| **3** | **Authoritative masks.** The green tint in `annotated_wheel_tile_4x.png` includes moss on the masonry. Only you can say where water ends |
| **4** | **Is "waterfall" the right name?** §2 found no waterfall. The tailrace foam at `[94,260,58,50]` is the cascade-like feature; everything else is a flowing stream |

### What not to do

| | |
|---|---|
| Modify any E01 waterwheel frame | **All sixteen are locked byte-identically** |
| Modify the approved background | Authoritative |
| Deliver opaque water tiles | Water is masked; opaque is for approved background pixels |
| Assume water over the tile draws over the wheel | §4. Three cases, three orders |
| Produce E03 — river, smoke or vegetation | **Not commissioned** |
| Produce candidate A or C water | **Not commissioned** |

---

## 10. Status

| | |
|---|---|
| E01 artwork and firmware | **Accepted** — `docs/milestones/M1A_E01_ACCEPTANCE.md` |
| E01 frames | **LOCKED byte-identically** |
| E02 technical preparation | **This document** |
| E02 artwork | **NOT COMMISSIONED.** Awaiting the four answers in §9 |
| E02 implementation | **NOT STARTED** |
| E03, character production, M1-B | **NOT STARTED** |
| All three artistic candidates | **ACTIVE** |
| Final artistic selection | **NOT MADE** |

**Preserved unchanged:** single native 480 × 480 RGB565 framebuffer; the
11,520-byte staging band and staged complete-region composition; beam-aware
commits; 15 MHz pixel clock; the **16 KiB SRAM reserve**; flash-resident
frame-critical assets; no frame-critical microSD access; no continuous
full-screen redraw; all accepted M0 functionality.
