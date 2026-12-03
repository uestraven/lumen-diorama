# M1-A E04 — Chimney Smoke: Artistic and Technical Contract

**Candidate B only. Technical preparation authorised 2026-12-03.**

**Specification and analysis only. E04 is not implemented, no artwork is
generated, and nothing is substituted.** Implementation waits on artistic
approval.

> **The objective: subtle atmospheric motion that reinforces the impression of
> an inhabited mill.** Eight animations already make the water move. E04 is the
> first thing in Willowbrook that says somebody *lives* there.

---

## 1. What the approved background actually contains

Measured from `assets/m1a_review/assets/candidate_b/background.png`.
**No chimney is invented and no building is changed.**

| | Finding |
|---|---|
| **Chimney exists** | Yes. A stone stack rising from the cottage roof, right of centre |
| **Stack** | Roughly `x 294–330`, from the roofline up |
| **Cap / crown** | **`[295, 48, 32, 12]`** — a projecting slab, widest at `x 295–326`, top edge at **y = 48** |
| **Opening** | **The chimney is CAPPED.** Not an open flue: there are **vent slots beneath the cap**, around **`[299, 56, 25, 12]`** — visible as dark openings with stone mullions between them |
| **Existing smoke** | **NONE.** 4 pale pixels in `x 280–350, y 0–60`, all cloud edges |
| **Clear sky above the cap** | **48 rows**, `y 0–47`, unobstructed across `x 290–335` |
| **Clouds nearby** | At `y ≈ 42, 48, 60, 66` in `x 280–400`. **Stationary scenery** |
| **Tree foliage** | Top-left, reaching **x ≤ 275** and only in rows `0–36`. Clear of `x ≥ 280` |

### The capped chimney changes where smoke can come from

> **There is no flue mouth to emit from.** Smoke leaves through the side vents
> beneath the cap and rises *around* it. Artwork that shows smoke appearing
> above a solid cap with no visible source will read as wrong, and this is the
> single most important fact in this document.

Two consequences:

| | |
|---|---|
| The **vents must be inside the animated region** if smoke is to be seen leaving them | §3 |
| The **cap must occlude** smoke passing behind it | §4 — and it does so for free, see below |

---

## 2. Annotated diagrams

In `assets/e04_prep/`. **Diagnostic annotations, not artwork.** No approved
pixel is modified.

| File | What it shows |
|---|---|
| `annotated_e04_regions_480.png` | The full approved background: the proposed smoke region outlined **green**, the chimney cap **yellow**, the vent band **orange**, the eight locked animation rectangles **red** |
| `annotated_chimney_5x.png` | `[262,0]`–`[356,100]` at 5×, where the cap, the vent slots and the region boundary are all legible |

**What the enlarged view shows that the numbers do not:** the vent slots are
genuinely visible as dark openings with stone between them, and the proposed
region's lower edge lands right at their top — which is why §3 recommends
extending it.

---

## 3. The region

### Candidates, measured

| Rectangle | Area | Sky | Includes cap? | Includes vents? | Disjoint from all eight? |
|---|---|---|---|---|---|
| `[280,0,64,48]` | 3,072 | **100.0%** | no | no | **yes** |
| `[280,0,64,56]` | 3,584 | 93.8% | **yes** (8 rows) | no | **yes** |
| **`[280,0,64,68]`** | **4,352** | **87.3%** | **yes** | **yes** | **yes** |
| `[280,0,64,72]` | 4,608 | 83.7% | yes | yes | **yes** |

**Recommended: `[280, 0, 64, 68]`.** It is the smallest rectangle that contains
the clear sky, the cap **and** the vents — so smoke can be seen leaving the
vents, passing behind the cap, and rising into 48 rows of open sky.

`x = 280` is chosen deliberately: the tree foliage reaches `x ≤ 275`, so the
region clears it by four pixels and no tree occlusion is needed.

**All candidates are disjoint from all eight existing elements**, which is
unsurprising — every water element is at `y ≥ 188` and the smoke is at `y < 72`.
**E04 is the first element with no geometric interaction with any other.**

### Lateral drift is bounded by the rectangle

Smoke drifts sideways, and the rectangle is the limit. 64 pixels of width
against a 32-pixel cap gives **16 pixels of drift either side**. If the art
needs more, say so — widening costs flash and dirty area in proportion and
nothing else, because there is nothing to collide with.

---

## 4. Animation representation — the four approaches compared

| Approach | New renderer work | Flash | Dissipation | Verdict |
|---|---|---|---|---|
| **A — complete opaque RGB565 tiles** | **None** | 4,352 px × 2 B × frames | **Painted by the artist against a known static sky** | **RECOMMENDED** |
| B — masked transparent overlays | None (indexed path exists) | Half of A | Painted, but the mask makes a soft edge hard | Workable, worse |
| C — authored sprites with independent movement | **Sprite positioning, per-puff state, a dirty rect per puff** | Smallest | Needs alpha to fade | Most flexible, most new code |
| D — variable-opacity assets with localised RGB565 compositing | **Alpha blending in the engine** | Between | True fades over any background | **Not needed here.** §5 |

### Why opaque tiles win, and it is not a close call

**The background behind the smoke is known and static.** 87.3% of the
recommended rectangle is clear sky; the rest is the cap, the vents and a little
stonework, none of which moves. So **the artist can paint the dissipation
directly** — every intermediate opacity, every soft edge, every wisp fading into
blue — and the tile carries the result.

| | |
|---|---|
| **Dissipation does NOT require alpha-blending support** | The fade is *pre-composited* at authoring time against a background that will never change |
| What alpha blending would buy | Smoke whose position is independent of the background, or smoke over *animated* background. **Neither applies**: the sky and clouds are static and the region touches no other element |
| Cost of the recommendation | **Zero new renderer features.** The same path E01, E02 and E03 already use |

> This is the same argument that settled E01's waterwheel: when the background
> behind an animation is fixed, an opaque tile is both simpler and more capable
> than a blended overlay, because the artist controls every pixel of the result
> rather than handing a formula an alpha value.

### The one thing opaque tiles cannot do

**They cannot vary.** A tile atlas is a fixed loop: frame *n* always looks the
same and always follows frame *n−1*. The owner asks for smoke that is
**"intermittent or naturally varied"**, and a 16-frame loop at 220 ms repeats
every 3.5 seconds — which the eye will learn.

**Independently animated puffs (approach C) would give genuine variation**, and
the honest answer is that they would look better. They would also need
per-puff position state, a dirty rectangle per puff, alpha for the fade, and a
composition order where puffs overlap — four new mechanisms, in a renderer that
currently has none of them and is physically accepted as it stands.

**Three ways to get variation without any of that**, in increasing order of
effort:

| | |
|---|---|
| **1. A longer atlas.** 24 frames at 220 ms is a 5.3-second loop; 32 frames is 7.0 s | Flash only. **Flash is 10.07% used** |
| **2. A period that does not divide 2,400 ms.** §6 | Free. And it stretches the *whole scene's* combined pattern, §6 |
| **3. Deliberate asymmetry in the loop.** Puffs of unequal size and spacing within one cycle, so the repeat is harder to hear even once found | Art, not engineering |

**Recommendation: approach A with a long, deliberately irregular atlas.** If the
owner looks at it and finds the loop obvious, approach C is the escalation — and
it is better to discover that from a cheap build than to pay for four
mechanisms in advance.

---

## 5. Artistic direction

| Required | Avoid |
|---|---|
| **Gentle** | Thick industrial smoke |
| **Relatively small** — the cap is 32 px wide; the smoke should read as a domestic hearth | Large distracting clouds |
| **Slowly rising** | Excessive brightness |
| **Subtly wind-influenced** — a consistent lean, not a gust | Hard disappearance |
| **Organic in shape** — no repeating geometry | Obvious repetitive loops |
| **Gradually dissipating** | |
| **Intermittent or naturally varied** | |

**The environment must remain peaceful.** Eight water animations already run;
E04 adds a ninth. The test is whether the scene feels *inhabited* rather than
*busier*.

### The calm checks apply, with a different calibration

The E03 calm-water checks (luminance spread, changed fraction between
consecutive frames, amplitude of change) transfer directly. **But E02-A's
tailrace is the wrong calibration for smoke.**

| | |
|---|---|
| Water | Many pixels change by a little, continuously |
| **Smoke** | A **small, moving region** of change against a large static sky — so the *changed fraction* will be **low** and that is correct |
| Suggested calibration | **E03-C pool reflections**, the calmest approved element: luminance spread 0.3, max changed fraction 76.8%, max amplitude 6.0 |

**Smoke should be calmer than the pool on amplitude and spread**, and may have a
*lower* changed fraction than any water element. A check that flagged that as a
failure would be measuring the wrong thing — so the thresholds must be
**per-element-class, not global**, and that is an importer change (§8).

---

## 6. Timing, and a second free win

### Why the period matters more than it looks

The E03 handover found that **every approved phase duration divides 2,400 ms**,
so all eight elements redraw together about every 2.4 seconds. The owner looked
for the resulting artefact and did not see it — but there is no reason to make
it worse, and E04 can make it better at no cost.

| Period × frames | Loop | Divides 2,400? | **Combined pattern, all nine elements** |
|---|---|---|---|
| 200 ms × 16 | 3,200 ms | **yes** | 9.6 s |
| 240 ms × 16 | 3,840 ms | **yes** | 19.2 s |
| 300 ms × 16 | 4,800 ms | **yes** | **4.8 s — no improvement at all** |
| 180 ms × 16 | 2,880 ms | no | 14.4 s |
| **220 ms × 16** | **3,520 ms** | **no** | **52.8 s** |
| 350 ms × 12 | 4,200 ms | no | 33.6 s |
| **260 ms × 12** | **3,120 ms** | **no** | **62.4 s** |

**Recommended: 220 ms.** It gives a 3.5-second loop — slow enough for gentle
rising — and stretches the whole scene's combined pattern from **4.8 s to
52.8 s**, an elevenfold improvement, because 220 introduces a factor of 11 that
no other loop has.

> **A smoke puff rising at 220 ms a frame also reads correctly**, which is the
> point. 300 ms would be slower and more dissipated, and it would leave the
> combined pattern exactly where it is. **Avoid any period dividing 2,400 ms**:
> 150, 200, 240, 300, 400, 600, 800 and 1,200 are all out.

---

## 7. Resource analysis

**Baseline: the integrated eight-element E03 environment, as accepted.** All E04
figures are **calculated, not measured.**

### Flash

| | Bytes | Share of 16 MB |
|---|---|---|
| Firmware + background + eight animations today | **1,688,684** | **10.07%** |
| E04 at `[280,0,64,68]` = 4,352 px, **16 frames** | +139,264 | +0.83% |
| E04, **20 frames** | +174,080 | +1.04% |
| E04, **24 frames** | +208,896 | +1.25% |
| **Total with 24 frames** | **1,897,580** | **11.31%** |

**Flash is not a constraint.** A 32-frame atlas would be 278,528 B and still
leave flash under 12%. **Buy loop length with flash** — it is the cheapest thing
in this project.

### SRAM

| | Bytes |
|---|---|
| **Resident SRAM for E04 artwork** | **0** — read from flash in place |
| Renderer state for a ninth element | ≈ **20** (one `PhaseTracker` plus a flag) |
| Staging band | **11,520, unchanged** |
| Remaining uncommitted SRAM | ≈ 19,500 after E04's own state |
| 16 KiB reserve | **PRESERVED** |

### Dirty area and composition

| | Px | Share of panel |
|---|---|---|
| **Expected E04 contribution** at 220 ms, 30 FPS | **659** | **0.29%** |
| Expected total, nine elements | ≈ 5,821 | ≈ 2.53% |
| Worst case: E04 alone | 4,352 | 1.89% |
| **Worst case: all nine in one update** | **32,743** | **14.21%** |
| Baseline worst case, eight elements | 28,391 | 12.32% |

**E04 adds 1.89 points to the worst case.** And because 220 ms does not divide
2,400 ms, **all-nine alignment is far rarer than all-eight was** — the element
most likely to be absent from a simultaneous redraw is the one that does not
share the common factor.

### Staging traffic and composition cost

| | |
|---|---|
| Staging band | **Unchanged.** E04's region is 64 px wide and 68 tall — six bands on the 12-row grid |
| SRAM traffic per phase change | 4,352 px × 6 B = **26,112 B** (2 B written to the band, 2 B read, 2 B written to the framebuffer) |
| Expected additional SRAM traffic | 659 px × 6 B × 30/s = **0.12 MB/s** on top of the existing load |
| Flash read per phase change | 4,352 px × 2 B = **8,704 B**; no background read, since the tile replaces it |
| Expected additional flash read | **0.04 MB/s** |

### Dirty-region capacity and overlap

| | |
|---|---|
| Regions with E04 | **9**, against `kMaxDirtyRegions` **40** |
| **Overlap cost** | **ZERO.** E04 is disjoint from all eight — every water element is at `y ≥ 188` and the smoke at `y < 72`. It is the first element with no geometric interaction at all |

---

## 8. Required importer and renderer changes

### None required for the recommended approach

| | |
|---|---|
| Opaque RGB565 overlay | **Implemented** (E01 onward) |
| Per-element elapsed-time clock, variable frame count | **Implemented** |
| Permitted-change mask validation | **Implemented** |
| Pairwise disjointness assertion | **Implemented** — a `constexpr` loop, so a ninth element is covered automatically |
| Per-element enable, disable, pause, fixed phase, restoration | **Implemented** |

**Adding E04 is a manifest entry, an enum value and a table row.** That is the
return on having generalised the renderer to eight elements rather than three.

### Two small changes worth making

| # | Change | Why |
|---|---|---|
| 1 | **Per-element-class calm thresholds** in the importer | §5. Smoke legitimately has a lower changed fraction than any water element; a global threshold calibrated on water would flag correct artwork |
| 2 | A `class` or `kind` hint in the manifest entry (`water`, `smoke`, `mechanism`) | So change 1 has something to dispatch on, and so the report says which calibration it applied |

**Not required, and explicitly not recommended:** alpha blending (§4), sprite
positioning, per-puff state, mask-restricted drawing, or any new composition
layer.

---

## 9. Manifest example

```json
{
  "name": "e04_chimney_smoke",
  "kind": "animation_overlay",
  "class": "smoke",
  "file": "e04_smoke/e04_chimney_smoke.png",
  "frame_width": 64,
  "frame_height": 68,
  "frames": 16,
  "origin": [280, 0],
  "opaque": true,
  "format": "rgb565",
  "period_ms": 220,
  "permitted_change_mask": "e04_smoke/e04_chimney_smoke_mask.png",
  "background": "m1a_review/assets/candidate_b/background.png",
  "logical_scale": 1
}
```

```json
"regions": {
  "animated": [ … , {"name": "e04_chimney_smoke", "rect": [280, 0, 64, 68]} ]
}
```

`class` is the one field the importer does not accept yet — §8, change 2. Note
that **unknown keys are rejected**, not ignored, so a manifest carrying `class`
will fail the build until that change lands. That is the intended behaviour.

**Atlas: 64 × 1,088** for 16 frames of 64 × 68, one column, frames stacked
downward.

---

## 10. Physical acceptance criteria

### Automated, before any build is handed over

| | |
|---|---|
| Atlas dimensions exactly `frame_width × (frame_height × frames)` | |
| All frames unique after RGB565 conversion | |
| **Zero pixels outside the permitted-change mask differ from the background**, every frame | The cap, the vents and the stonework must be byte-identical |
| Rectangle disjoint from all eight existing elements | By `constexpr` assertion |
| Calm checks against the **E03-C pool** calibration | §5 |
| Loop seam: last → first frame delta against the typical consecutive delta | |
| Host tests, sanitizers, memory reserve | As for every build |

### Physical, the owner's judgement

| | |
|---|---|
| **Does the mill look inhabited?** | **The primary question.** Not "is there smoke" |
| Does the smoke appear to leave the **vents**, not materialise above the cap? | §1 |
| Does the **cap correctly occlude** smoke passing behind it? | |
| Is it **gentle, small, slowly rising**? | |
| Does it **dissipate gradually**, with no hard disappearance? | |
| Is the wind lean **subtle and consistent**? | |
| **Is the loop obvious?** | The known weakness of approach A. If yes, approach C is the escalation |
| Does the scene remain **peaceful** — inhabited rather than busier? | |
| No stationary scenery change: cap, vents, stonework, clouds, tree | |
| No flicker, shimmer, tearing or stutter | |
| Background restores exactly on `e04 off` — `fbhash` against static Candidate B | |
| 30-minute soak | |

---

## 11. Status and scope

| | |
|---|---|
| E04 technical preparation | **Authorised and complete — this document** |
| E04 artwork | **NOT COMMISSIONED.** Handoff: `docs/art/M1A_E04_ART_PROMPT.md` |
| E04 implementation | **NOT STARTED.** Waits on artistic approval |
| New renderer features | **None required, none introduced** |
| The eight approved water animations and all 74 frames | **Untouched, byte-identical** |
| E05 vegetation, wildlife, further character animation, M1-B | **NOT STARTED** |
| All three artistic candidates | **PRESERVED** |
| Candidate B | **Preliminary** preference, **not** the final selection |

**Preserved unchanged:** single native 480 × 480 RGB565 framebuffer; the
11,520-byte staging band and staged complete-region composition; beam-aware
commits; 15 MHz pixel clock; the **16 KiB SRAM reserve**; flash-resident
frame-critical assets; no frame-critical microSD access; no continuous
full-screen redraw; the provisional **30 FPS** application target; all accepted
M0 functionality.

**M1-A stops at the E04 art-agent handoff.**
