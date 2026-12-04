# Foreground Occlusion — Engineering Contract

| | |
|---|---|
| Status | **CONTRACT ONLY. No production occlusion asset exists and none was fabricated** |
| Needed for | characters and wildlife passing **behind** scenery |
| Not needed for | the CH02 Traveler pilot, whose two routes avoid occluders by design |
| Prerequisite | the owner must commission the artwork; this document specifies it |

---

## 1. What exists today

| Layer | State |
|---|---|
| **Importer** | **Implemented.** `tools/asset_import.py` accepts `kind: "occlusion_mask"` |
| **Format** | **1 bit per pixel**, packed little-endian within each byte, index `y * width + x`. A **set** bit means *foreground occludes a character here*. Emitted with `format: "bitmask"`. 480 × 480 = **28,800 B** |
| **Validation** | the source PNG must be 480 × 480 and every pixel black, white or fully transparent. A coloured pixel is rejected |
| **Renderer** | **NOTHING.** No renderer has ever read a mask |
| **`SceneState::occlusion`** | a named hook that is **always null** |
| **`compose_region()` step 4** | a **comment** |
| **Candidate B** | **supplies no mask** |

**Consequence, stated plainly: every moving object draws in front of all
scenery.** A character walking behind a tree trunk is drawn over it. This is why
the pilot's routes avoid occluders rather than relying on correct layering.

`ObjLayer::kWaterBelow` is likewise declared and unused: drawing *beneath* an
opaque water tile needs a mask-restricted draw that does not exist either.

---

## 2. What Candidate B needs occluded

Surveyed against the approved background. These are the structures a walking
character could plausibly pass behind, with the rectangles that bound them.

| Occluder | Approximate extent | Why it matters |
|---|---|---|
| **Bridge parapets** | the walls either side of the deck, around `[291, 380, 100, 55]` | the brief names it first. A character crossing the bridge should be hidden from the knees down by the near parapet. **Without a mask the Traveler walks on top of the parapet** |
| **Fences** | garden and field boundaries in the mid and lower scene | a character behind a fence should show through the gaps, which needs per-pixel occlusion, not a rectangle |
| **Tree trunks** | the great tree at the left edge, and the willow near `[405, 83, 43, 73]` | the most visually obvious failure: a character should disappear behind a trunk and reappear |
| **Foreground vegetation** | the flower bed `[144, 432, 40, 35]` and lower-edge planting | a character standing behind a flower bed should have its feet hidden. **Route B deliberately walks past this one with the sprite overlapping it**, which is how the absence will be visible on the panel |
| **Building corners and eaves** | cottage and mill frontages | a character rounding a corner |
| **The mill wheel housing** | around `[78, 188, 82, 81]` | the wheel is an animated opaque tile; a character behind its housing is a second ordering problem |

**These extents are indicative.** The mask is per-pixel, and a rectangle is not
the deliverable — the point of a mask is that a fence occludes in stripes.

---

## 3. What the artwork must be

| | |
|---|---|
| **One** 480 × 480 PNG | covering the whole panel, aligned to the background exactly |
| **Black or white only** | white = foreground occludes here; black = it does not. Fully transparent is permitted and read as black |
| **No anti-aliasing** | a grey pixel is rejected by the importer. The mask is a decision, not a blend |
| **Authored against the approved background** | the background is **locked**; the mask describes it and must not imply a change to it |
| Delivered as | `occlusion.png` plus a manifest entry `{"name": ..., "kind": "occlusion_mask", "file": ...}` |
| Cost | **28,800 B of flash, 0 B of SRAM** — flash-resident, read in place like every other asset |

### What the mask must get right

**Only genuinely foreground geometry.** A mask that is too generous makes
characters vanish behind things they should walk in front of, which is worse
than the current behaviour: today the error is consistent and explicable, and an
over-generous mask produces characters that flicker out of existence.

**The near parapet, not both.** A bridge has two parapets and a character on the
deck is behind the near one and in front of the far one. Only the near one is in
the mask.

**Trunks to their full drawn height.** A trunk masked only to head height lets a
character's head appear through the tree.

---

## 4. What the renderer will need

Not implemented, and specified here so the artwork is not commissioned against a
guess.

### The composition step

`compose_region()` gains step 4, after the sprites:

```
4. for each pixel of the region where the occlusion mask is set,
   re-draw the BACKGROUND pixel (and any environmental element
   covering it at its current frame) over whatever the sprites left
```

That ordering is deliberate: the mask does not stop a sprite being drawn, it
**restores the scenery on top of it**. Restoring from the background alone would
reintroduce the E06-B.1 defect — a masked pixel inside an animated rectangle
must come from that element's **current frame**, not from the static background.

### Cost

| | |
|---|---|
| Per region | one extra pass over the region, reading 1 bit per pixel |
| Worst case | the region is entirely masked, so the background and elements are drawn twice |
| Where it is paid | inside the staging band, before the commit — so it costs **compose** time, not framebuffer exposure |
| What it does not need | a second framebuffer, a blend buffer, or any new SRAM |

**Unmeasured.** No figure is offered, because no implementation exists.

### An optimisation that must not be assumed

A tempting shortcut is to skip the occlusion pass when the mask has no set bits
in the region. That is correct and cheap, and it means the cost is zero
everywhere except near the handful of occluders — but it depends on a per-region
summary of the mask that does not exist yet either.

---

## 5. What the pilot does instead

**Avoids the problem, and says so.**

| | |
|---|---|
| Route A | four directions, and its sprite overlaps **no** animated rectangle and no listed occluder |
| Route B | the sprite overlaps the flower bed and the pool deliberately — so the **absence** of occlusion is visible there, and the owner is told to expect it |
| Claimed | correct composition over animated backgrounds, and nothing about layering |
| **Not claimed** | that a character can walk anywhere in the scene |

---

## 6. Sequence

| | | Gate |
|---|---|---|
| **1** | Complete the **E06-B.1** shared-renderer physical validation | owner session |
| **2** | Complete the **CH02 Traveler** physical pilot | owner session |
| **3** | Owner commissions the occlusion mask against §3 | owner |
| **4** | Implement `compose_region()` step 4 with host reference-comparison tests | host |
| **5** | Physical validation: a character walking behind the bridge parapet and a trunk | owner session |
| **6** | A collision mechanism, so routes can be chosen rather than hand-verified | — |
| **7** | Only then may unrestricted scene navigation be claimed | — |

Steps 1 and 2 are hard gates. Building occlusion on an unvalidated renderer
would mean three unproven layers at once.

---

## 7. What this contract does not do

| | |
|---|---|
| Fabricate a mask | **none was produced.** The §2 extents are a survey, not artwork |
| Implement the renderer path | no code was written |
| Prescribe exact mask geometry | per-pixel authorship is the art agent's |
| Claim a performance figure | nothing has been measured |
| Authorise the commission | the owner's |

**Related:** `docs/art/M1A_CH02_PILOT.md` §8,
`docs/milestones/M1A_E06B1_INTEGRATION.md` §8,
`docs/art/M1A_ASSET_SPEC.md` §7.
