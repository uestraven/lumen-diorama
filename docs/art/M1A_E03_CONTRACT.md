# M1-A E03 — Calm River Motion: Technical Contract

**Narrowed by owner decision, 2026-12-03. Superseded on delivery, 2026-12-03.**
Candidate B only.

> **THIS CONTRACT'S PROVISIONAL GEOMETRY AND SCOPE ARE SUPERSEDED.** The owner
> has approved five E03 elements, all forty frames artistically locked, and
> **promoted pool reflections from an optional experiment to production**. The
> delivered rectangles replace the provisional engineering estimates below.
>
> | | Delivered and approved |
> |---|---|
> | **E03-A1** approach current | `[45,302,41,28]`, 8 frames, 200 ms |
> | **E03-A2** middle current | `[64,338,114,28]`, 8 frames, 200 ms |
> | **E03-A3** lower outflow | `[348,437,131,42]`, 8 frames, 200 ms |
> | **E03-B** bridge channel | `[291,380,100,55]`, 8 frames, 300 ms |
> | **E03-C** pool reflections | `[83,368,88,22]`, 8 frames, 600 ms — **PRODUCTION, not experimental** |
>
> **E03-A3 is a third current this contract did not anticipate**, and the
> delivered pool is in the lower-left millpond rather than the downstream pool
> this document guessed at. Both are the art agent's reading of the painting and
> both are approved.
>
> **The optional/locked separation of §8 no longer applies to the pool.** It is
> enabled by the normal `env on` command and retains independent diagnostic
> control, as §6 of the owner's brief requires. The delivered identifier is
> already `e03_c_pool`, so the provisional `e03_pool_test` name was never used
> and no asset had to be renamed.
>
> Implementation, verification and the physical procedure:
> **`docs/milestones/M1A_E03_PHYSICAL_VALIDATION.md`**.
>
> **The calm-water checks of §7 were executed against the delivery and all five
> elements passed on all three metrics.** No threshold needed adjusting and no
> discrepancy was found. The measured amplitudes are in §2 of the validation
> document.
>
> What stands below: the character of E03 (§1), the locked-artwork rules (§2),
> and the calm-water check design (§7). What is superseded: the provisional
> rectangles (§3), the proposed timings (§5), the resource estimates (§6) and
> the optional-pool separation (§8).

> **No E03 preparation existed before this document.** E03 has been recorded as
> "not started" throughout, so this is the first E03 contract rather than a
> revision of an earlier one — written directly to the narrowed scope.

**Specification and analysis only. E03 is not implemented. No artwork is
generated and none is substituted.**

---

## 1. Scope, as narrowed

| | Element | Status |
|---|---|---|
| **E03-A** | **Directional currents** | **APPROVED — locked scope** |
| **E03-B** | **Bridge channel movement** | **APPROVED — locked scope** |
| **E03-C** | **Pool reflections** | **OPTIONAL — a reviewable test, not a locked component** |
| ~~E03-D~~ | ~~Eddies~~ | **NOT REQUIRED. Must not appear in the commissioned artwork** |

### The character of E03, stated before any geometry

**E03 is calm river motion, not turbulence.** E02 already owns the turbulence:
the tailrace foam at the wheel's foot is the only violent water in Willowbrook,
and it is approved and locked. E03 is the river *away* from the wheel — water
that drifts, carries and reflects.

| Required | Forbidden |
|---|---|
| Directional current that **reads clearly** — the eye should know which way the river flows | **Whole-river flashing** — any frame where a large share of the region changes brightness together |
| **Subtlety**: visible when looked at, not demanding when glanced at | **Random sparkle** — uncorrelated bright pixels |
| Motion consistent with the approved artwork's style | **Excessive brightness variation** between frames |
| **The peaceful atmosphere of Willowbrook**, preserved | **Animating stationary scenery** — rock, bank, reed, stone |
| Bridge channel movement, continuous with the reach above and below it | Eddies |

> **"Reads clearly but remains subtle" is the hard part**, and it is an art
> problem rather than an engineering one. The engineering contribution is to
> make the forbidden list *measurable* — §7 specifies validator checks for
> flashing, sparkle and brightness variation, so those three become build
> failures rather than matters of opinion.

---

## 2. What is locked and must not change

| | |
|---|---|
| The approved Candidate B background | **Authoritative, unmodified** |
| **All sixteen E01 waterwheel frames** | **LOCKED byte-identically** |
| **All eight E02-A tailrace frames** | **LOCKED byte-identically** |
| **All ten E02-B wake frames** | **LOCKED byte-identically** |
| Their rectangles | E01 `[78,188,82,81]`, E02-A `[86,269,61,51]`, E02-B `[104,320,85,16]` |

Every E02 delivery was verified byte-identical against our committed copies, and
that check will be repeated for E03. **Nothing in E03 may touch a pixel of
either.**

---

## 3. Measured regions, and a disjointness problem worth recording

Measured from `assets/m1a_review/assets/candidate_b/background.png`, excluding
the three locked rectangles.

> **Method and its limits.** Water-like pixels by colour heuristic
> (`b > r+12 and b >= g-10 and b > 60`), grouped into 4-connected components.
> **Diagnostic only** — it matches bluish moss, blue-grey stone and the sky, and
> the annotation in §4 shows it tinting tree foliage inside E03-A1. **The art
> agent supplies the authoritative masks.**

### The proposal, with disjointness verified

| Region | Rectangle | Area | Water px | Fill |
|---|---|---|---|---|
| **E03-A1** upper reach | `[20, 150, 58, 185]` | 10,730 | 4,456 | **41.5%** |
| **E03-A2** middle reach | `[140, 336, 110, 56]` | 6,160 | 1,899 | **30.8%** |
| **E03-B** bridge channel | `[289, 384, 95, 40]` | 3,800 | 1,637 | **43.1%** |
| **Locked E03 scope** | | **20,690** | **7,992** | |
| **E03-C** pool reflections *(optional)* | `[300, 424, 180, 56]` | 10,080 | 5,604 | **55.6%** |
| **With the option** | | **30,770** | **13,596** | |

**All four are disjoint from E01, E02-A, E02-B and from each other** — checked
for every pair.

### My first proposal was wrong, and the annotation is what caught it

Worth recording because it is the reason §4's diagrams exist rather than a table
alone:

| First attempt | Problem |
|---|---|
| `E03-A1 [20,160,62,118]` | Extended to x=81, **overlapping E01's rectangle** at x 78–81 |
| A wider upper reach `[20,150,84,185]` | Overlapped **both** E01 and E02-A |
| `E03-A2 [148,300,92,62]` | Overlapped **E02-B** across 656 pixels (x 148–188, y 320–335) |
| `E03-C [240,381,240,99]` | Overlapped E03-A2 **and** E03-B |

> **The river does not decompose into axis-aligned rectangles that clear the
> locked regions without deliberate effort.** Three animations already occupy
> the most interesting water, and the reaches that remain thread between them.
> E03-A1 stops at x=77 precisely because E01 begins at 78, which costs a little
> water below the wheel — and that water is beside E02's tailrace, which is
> already moving.

**Consequence for the art agent: declare rectangles and expect them to be
checked.** §7 specifies a disjointness validator so an overlap is a build
failure rather than a rendering surprise.

### The looseness that remains

`E03-A1` at **41.5%** fill is the loosest of the four, and the annotation shows
why: the rectangle's left edge and top-left corner contain **the big tree's
trunk and foliage**, not water. **Splitting it into two tighter rectangles
following the stream's diagonal would reduce both compose cost and flicker
risk.** That is the art agent's call, and it is the single most useful
refinement available.

By contrast `E03-C`, the optional pool, is **55.6%** — the tightest region in
the whole project so far.

---

## 4. Annotated diagrams

In `assets/e03_prep/`. **Diagnostic annotations, not artwork.** No approved
pixel is modified.

| File | What it shows |
|---|---|
| `annotated_e03_regions_480.png` | The full approved background: **locked** E01/E02 rectangles outlined and tinted **red**; **approved E03** regions outlined and tinted **cyan**; the **optional** pool outlined in **dashed magenta** and tinted magenta; other water tinted blue |
| `annotated_upper_river_3x.png` | The upper river corridor `[0,140]`–`[260,400]` at 3×, where the E03-A1/E03-A2 boundaries against E01 and E02 are legible |

```
  colour key
    RED outline + tint      LOCKED: E01, E02-A, E02-B. Do not touch
    CYAN outline + tint     APPROVED E03: currents and bridge channel
    DASHED MAGENTA          OPTIONAL: pool reflections, for review only
    blue tint               other water-like pixels, not in any region
```

---

## 5. Timing — and a free win from one number

### Proposed

| Region | Frames | Phase | Loop |
|---|---|---|---|
| **E03-A1** upper reach | 4 | **280 ms** | 1,120 ms |
| **E03-A2** middle reach | 4 | **280 ms** | 1,120 ms |
| **E03-B** bridge channel | 4 | **240 ms** | 960 ms |
| **E03-C** pool *(optional)* | 4 | **400 ms** | 1,600 ms |

**Four frames and long periods, deliberately.** Calm drift needs few poses held
for a long time; more frames at a shorter period is how water starts to look
agitated. The pool is slowest of all, because a reflection moves least.

### The 280 ms choice stretches the combined pattern seven-fold

| | Loops | Combined pattern |
|---|---|---|
| E01 + E02 today | 2,400 / 960 / 1,600 ms | **4,800 ms — 4.8 s** |
| **+ E03 at 280 and 240 ms** | + 1,120 / 960 ms | **33,600 ms — 33.6 s** |

`280 = 8 × 35` introduces a factor of **7** that none of the existing loops has,
so the least common multiple grows from 4.8 s to **33.6 s**. The whole scene's
motion stops repeating on a rhythm the eye can learn.

> **This is free.** It costs nothing to pick 280 rather than 300 ms, and it is
> the single cheapest thing available against visible repetition — which matters
> more for a desk ornament watched for a year than any amount of extra frames
> would.

**Do not synchronise the elements**, and do not set an E03 period that divides
2,400, 960 or 1,600.

---

## 6. Resource estimates — both scopes

Opaque RGB565 tiles, as E01 and E02 use: 2 bytes per pixel, no background read.

### Scope 1 — currents and bridge only *(the locked scope)*

| Element | Px | Frames | Phase | Flash | Expected px/update |
|---|---|---|---|---|---|
| E01 waterwheel | 6,642 | 16 | 150 ms | 212,544 | 1,476 |
| E02-A tailrace | 3,111 | 8 | 120 ms | 49,776 | 864 |
| E02-B wake | 1,360 | 10 | 160 ms | 27,200 | 283 |
| **E03-A1** | 10,730 | 4 | 280 ms | **85,840** | 1,277 |
| **E03-A2** | 6,160 | 4 | 280 ms | **49,280** | 733 |
| **E03-B** | 3,800 | 4 | 240 ms | **30,400** | 528 |
| **Total** | | | | **455,040** | **5,162** |

| | |
|---|---|
| **E03 flash alone** | **165,520 B — 0.99%** of 16 MB |
| Flash total | **1,569,380 B — 9.35%** |
| Expected dirty area | **5,162 px — 2.24%** of the panel |
| **Worst case, all six change together** | **31,803 px — 13.80%** |
| Flash read | expected **0.31 MB/s**, worst **1.91 MB/s** |
| Dirty regions | **6**, against `kMaxDirtyRegions` 40 |
| **SRAM for assets** | **0** |

### Scope 2 — plus the optional pool reflections

| | Scope 1 | **Scope 2** | Delta |
|---|---|---|---|
| E03 flash | 165,520 B | **246,160 B** | +80,640 |
| Flash total | 1,569,380 B — 9.35% | **1,650,020 B — 9.83%** | +0.48% |
| Expected dirty | 5,162 px — 2.24% | **6,002 px — 2.61%** | +0.37% |
| **Worst-case dirty** | 31,803 px — 13.80% | **41,883 px — 18.18%** | **+4.38%** |
| Flash read, worst | 1.91 MB/s | **2.51 MB/s** | +0.60 |
| Dirty regions | 6 | **7** | +1 |
| SRAM for assets | 0 | **0** | — |

**Indexed 8bpp instead of RGB565 would halve every E03 flash figure**, at the
cost of the pixel-identity guarantee that opaque tiles rest on. **Not
recommended** — the stationary pixels inside each tile are approved background
pixels, and the background holds far more than 256 colours.

### The one figure that argues for keeping the pool optional

**The pool is 10,080 px — 4.4% of the panel in a single region**, and it raises
the worst case from 13.80% to **18.18%**. Every other number is comfortable; this
one is the reason the owner's instinct to make it reviewable rather than locked
is the right call.

**If the pool is adopted, splitting it in two** would halve its contribution to
the worst case at no cost in flash, because two regions with different periods
are unlikely to change on the same update.

---

## 7. Validator work the forbidden list requires

The owner's three prohibitions — no whole-river flashing, no random sparkle, no
excessive brightness variation — are currently matters of opinion. They can be
made **measurable**, and they should be, because "the river flashes" is
expensive to discover on the panel and cheap to reject at build time.

**Specified, not implemented.**

| # | Check | Rejects |
|---|---|---|
| 1 | **Disjointness**: every declared animation rectangle against every other, including the locked three | The overlap bug §3 records, as a build failure |
| 2 | **Permitted-change mask**, per element, as for E01/E02: every pixel outside the mask byte-identical to the background in every frame | Animating stationary scenery |
| 3 | **Mean luminance per frame.** Report the spread across frames; flag above a threshold | **Excessive brightness variation** and whole-region flashing |
| 4 | **Changed fraction between consecutive frames.** Report, per frame pair, the share of the moving mask that differs | **Whole-river flashing** — a high fraction means the region changes as one body |
| 5 | **Mean absolute luminance delta of changed pixels**, per consecutive frame pair | **Random sparkle** — a few pixels changing by a lot, rather than many changing slightly |
| 6 | **Loop seam**: last-to-first frame delta against the typical consecutive delta | A visible jump at the loop boundary |

Checks 3–5 are the interesting ones, and they distinguish the three failure
modes from each other:

```
  calm drift        many pixels change, each by a LITTLE      <- wanted
  sparkle           few pixels change, each by a LOT
  whole-river flash most pixels change, all in the SAME direction
```

> **Thresholds must be calibrated against the approved E02 tailrace**, which is
> the busiest water the owner has approved. Anything calmer than E02-A is calm
> enough; anything livelier is, by definition, not calm river motion. That gives
> the thresholds an empirical basis rather than an invented one.

---

## 8. Locked versus optional — the separation

**Deliverable 4 of the owner's brief, kept structural rather than described.**

| | **LOCKED E03 CONTENT** | **OPTIONAL TEST CONTENT** |
|---|---|---|
| Elements | E03-A1, E03-A2 directional currents; E03-B bridge channel | E03-C pool reflections |
| Commissioned | **Yes** | **Only as a reviewable test** |
| Owner approval | **Given** | **Not given.** Presented for review |
| Asset names | `e03_current_upper`, `e03_current_middle`, `e03_bridge` | `e03_pool_test` |
| Manifest | Candidate B's main manifest | **A separate entry set, clearly marked optional** |
| Delivery | Required | **Separable** — the locked scope must build and run without it |
| Firmware | A permanent element | **Behind its own `e03c` command**, off by default |
| If rejected | — | **Dropping it must require no change to the locked three** |

**The firmware consequence, so it is designed in rather than retrofitted:**
E03-C is a fourth entry the renderer may or may not find. The element table must
tolerate its absence — which is already how `env_available()` works, and is the
reason that function exists.

**Eddies get no name, no rectangle and no manifest entry.** They are not
deferred; they are **not required**, and a delivery containing them would be
rejected on that ground alone.

---

## 9. Status

| | |
|---|---|
| E03 scope | **Narrowed by owner decision.** Currents + bridge locked; pool optional; eddies not required |
| This contract | **Specification only.** E03 is **not implemented** |
| E03 artwork | **NOT YET DELIVERED.** Prompt: `docs/art/M1A_E03_ART_PROMPT.md` |
| Locked E01/E02 artwork | **Byte-identical, untouched** |
| Candidate B only | Candidates A and C have no environmental animation and none is commissioned |
| Candidate B | **Preliminary** artistic preference, **not** the final selection |
| E01/E02 physical validation | **Pending** — `M1A_E02_PHYSICAL_VALIDATION.md` |
| Chimney smoke, vegetation, wildlife, further character animation, M1-B | **NOT STARTED** |

**Preserved unchanged:** single native 480 × 480 RGB565 framebuffer; the
11,520-byte staging band and staged complete-region composition; beam-aware
commits; 15 MHz pixel clock; the **16 KiB SRAM reserve**; flash-resident
frame-critical assets; no frame-critical microSD access; no continuous
full-screen redraw; all accepted M0 functionality.

**M1-A stops at this art-agent handoff.**
