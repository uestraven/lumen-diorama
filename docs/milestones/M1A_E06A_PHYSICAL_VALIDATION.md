# Passing Breeze — Physical Validation

**For the owner.** Fourteen environmental animations on Candidate B: the
complete water system, chimney smoke, willow, flowers, and **a gust that travels
along the great tree's branch**.

Allow about **90 minutes**, plus a 30-minute soak you can leave running.

> **This build answers one question you asked and leaves another open.** The
> canopy's moving footprint is now **2,363 px against 195** — twelve times what
> you found too subtle. Whether that reads correctly at native size is §4.1.
>
> **`env brief` is new and is the point of §4.9.** It prints every acceptance
> metric in about 25 lines with a terminating `END` marker, so a capture that
> got truncated before will not this time — and you will be able to *tell* if it
> does.

---

## 1. The artifact

| | |
|---|---|
| **Filename** | **`lumen-m0.uf2`** |
| **Size** | **3,993,600 bytes** |
| **SHA-256** | **`5dc7622f7c8cbb6607b0f43f07a635387f76a3fac7a026563dad7e7036153a73`** |
| **Build commit** | **`2b9212a497f90e831446c6a826b9a4edb32c51af`** |
| Release tag | `v0.2.6-m1a-e06a` — **pre-release, physical validation pending** |
| Toolchain | arm-none-eabi-gcc 14.2.1, Pico SDK 2.3.1, rp2350-arm-s, 150 MHz, not overclocked |

| | Bytes | Share |
|---|---|---|
| **Flash used** | **1,987,644** | **11.85%** of 16 MB |
| Animation payload, fourteen elements | **861,128** | 5.13% |
| of which E06-A canopy | 180,528 | 1.08% |
| **Static SRAM** | **489,080** | 93.29% |
| **Free (heap + margin)** | **35,208** | |
| Reserve required | 16,384 | **PRESERVED** |
| **SRAM for animation assets** | **0** | read from flash in place |

**Static SRAM grew 264 B**, measured from the linked image: two more
`PhaseTracker`s net of the retired one, the new statistics fields, and the
`env brief` strings.

### Actual generated blob sizes

| Element | Runtime frames | Blob bytes |
|---|---|---|
| background | 1 | 460,800 |
| e01_waterwheel | 16 | 212,544 |
| e02_tailrace | 8 | 49,776 |
| e02_wake | 10 | 27,200 |
| e03_a_approach | 8 | 18,368 |
| e03_a_middle | 8 | 51,072 |
| e03_a_outflow | 8 | 88,032 |
| e03_b_bridge | 8 | 88,000 |
| e03_c_pool | 8 | 30,976 |
| e04_smoke | 8 | 32,928 |
| e05_willow | 9 | **56,504** |
| e05_flowers | 9 | 25,200 |
| **e06a_canopy_main** | **9** | **79,488** |
| **e06a_canopy_tip** | **10** | **38,400** |
| **e06a_canopy_lower** | **10** | **62,640** |
| **Animation total** | **129** | **861,128** |

**Alignment padding: 2 bytes, all of it on `e05_willow`** — 9 frames of
3,139 px is 56,502 B, which is 2 mod 4. The unpadded payload is **861,126 B**,
exactly the projected figure. Plus an 8-byte blob header, giving 1,321,936 B of
asset blob in total.

---

## 2. Automated results — reproduced, not taken on report

| Check | Result |
|---|---|
| Delivery checksums | **391 / 391 verified** |
| Background and **all twelve live atlases** vs our copies | **byte-identical** |
| Atlas-to-frame equivalence | **48 / 48**, zero pixel mismatches |
| **Frame 0 == approved background crop**, whole rectangle | **3 / 3 exact** |
| **Final source frame == approved background crop** | **3 / 3 exact** |
| **Stationary-pixel violations outside the masks** | **0** over all 48 frames |
| Unique RGB565 frames | **9 / 10 / 10** |
| Derived sequences match the delivery | **3 / 3** |
| Moving footprints | **1,088 / 748 / 527 px** |
| Permitted masks | **2,530 / 1,299 / 1,073 px** |
| **All 91 active rectangle pairs disjoint** | **confirmed**, asserted at compile time |
| **Retired canopy absent from the entry table** | **asserted at compile time** |
| **The breeze shares one cycle; offsets 500 ms apart** | **asserted at compile time** |
| Fourteen-element totals | **157 source → 129 runtime frames, 861,128 B, 44,456 px worst, 19.30%** |
| Combined phase pattern | **9,240,000 ms — 2.57 hours** (§3) |
| Host tests | **468 passing, 22,720,219 assertions**, clean under ASan/UBSan/LSan |
| Importer self-test | **98 checks pass** |
| Firmware | **0 warnings** under `-Werror` |
| Memory budget | reserve **preserved** |

### Visibility, measured against your own verdicts

| | Moving footprint | Your verdict |
|---|---|---|
| E05-B canopy, **retired** | **195 px** | **too subtle** |
| E05-C flowers | 404 px | **appropriate** |
| E05-A willow | 875 px | **appropriate** |
| **E06-A A3 lower** | **527 px** | — |
| **E06-A A2 tip** | **748 px** | — |
| **E06-A A1 main** | **1,088 px** | — |
| **E06-A total** | **2,363 px** | **12× the retired element** |

**Every region clears the 404 px that passed.** A3 at 527 is below the 600 px
design target and is also the region whose backdrop is hazy hill rather than
open sky — flagged in the contract before the artwork existed, and the reason it
was ranked last of the three.

### The silhouette does not grow

| | Max left extension | Max right extension | Summed leaf-run width |
|---|---|---|---|
| A1 | 0 px | **4 px** | **+1.1%** |
| A2 | 0 px | **3 px** | **+1.9%** |
| A3 | **8 px** | 2 px | **+2.0%** |

Measured per frame against the resting frame's own foliage extent: **a leaf
leaning, not a canopy growing.**

**Everything from §4 onward is PENDING your observation.**

---

## 3. What changed, and what deliberately did not

| | |
|---|---|
| **The E05-B canopy is gone from the firmware**, not merely disabled | A1's rectangle **contains** the retired `[159,35,40,33]`, so the two could never both be active. A compile-time assert fails the build if anything sits there. Source assets and all four delivered manifests are preserved |
| **No standalone Variation A or B mode** | As directed. A1 and A2 are approved **components** of C |
| **Willow, flowers, water, smoke** | **Byte-identical.** 109 approved source frames untouched |
| **Delivered timing preserved exactly** | 200 ms phase, 3,200 ms gust, 2,800 ms hold, 6,000 ms cycle, offsets 500 / 0 / 1,000 |

### The combined pattern falls from 11.02 days to 2.57 hours

**Deliberately, and it is not a regression.** The retired canopy's 6,180 ms
cycle factored as `2² × 3 × 5 × 103`, and that **103 was unique in the scene** —
it alone stretched the other eleven elements' own 9,240,000 ms period by 103×.
The new 6,000 ms cycles **divide** 9,240,000, so they add nothing.

> It was flagged as fragile in the contract before the artwork was commissioned,
> and you directed that **timing must not be changed to optimise the
> mathematical repetition period.** 2.57 hours is already far beyond anything an
> observer could learn.

### The passing breeze: order confirmed, spacing reported honestly

| | Offset | Role |
|---|---|---|
| **A3 lower** | 1,000 ms | **leads** |
| **A1 main** | 500 ms | 500 ms after A3 |
| **A2 tip** | 0 ms | 500 ms after A1 |

The offset is added **before** the modulo, so a **larger** offset puts an
element further along its cycle and makes it **lead**. Order confirmed: **A3 →
A1 → A2, outward from the trunk.**

> **But the visible *departure* spacing is 700 ms then 300 ms, not 500 and 500.**
> A1's authored sequence carries three leading rest steps where A2's and A3's
> carry two, so A1 starts moving one 200 ms step later than its offset alone
> implies. **The order is as approved; the spacing is the artwork's.** §4.2 asks
> whether it reads as one gust regardless.

---

## 4. The procedure

### 4.0 — Reference image

```
cand b
fbhash
```

| Record | Your result |
|---|---|
| **Reference CRC-32 (static Candidate B)** | |

### 4.1 — The canopy alone: is it visible now?

```
env off
env breeze on
```

Watch **three minutes**. Cycle **6,000 ms**: a 3,200 ms gust then 2,800 ms rest.

| Question | Your answer |
|---|---|
| **Is the canopy movement clearly visible at native resolution, without looking for it?** | |
| Side by side with your memory of the old one, is it better? | |
| **Is the movement intensity appropriate** — or now too much? | |
| Any unnatural stretching, wobbling or texture shimmer? | |
| Does it return naturally to rest? | |
| Is the 2,800 ms rest too long, right, or too short? | |

### 4.2 — Does the gust travel?

Keep watching. **A3 lower** (left, trunk side) should move first, then **A1
main** (centre), then **A2 tip** (upper right, over the roof ridge).

| Question | Your answer |
|---|---|
| **Does the movement progress along the branch**, or do the three look independent? | |
| Does it read as **one gust crossing the tree**? | |
| Is the progression direction right — outward from the trunk? | |
| Does the 700 / 300 ms spacing read evenly, or lopsided? | |

### 4.3 — Each region alone

```
env breeze off
a3 on
```
…watch one minute, then:
```
a3 off
a1 on
```
…then `a1 off` and `a2 on`.

| Region | Visible alone? | Natural? | Notes |
|---|---|---|---|
| **A3 lower** (527 px, hill backdrop) | | | |
| **A1 main** (1,088 px) | | | |
| **A2 tip** (748 px, over the roof) | | | |

### 4.4 — Fixed-frame inspection

```
a1 pause 0
a1 pause 1 ... a1 pause 8
a1 resume
```
Then `a2 pause 0..9` and `a3 pause 0..9`. **These are RUNTIME frame indices** —
9, 10 and 10, not the 16 each was authored as.

| Question | Your answer |
|---|---|
| **Does `pause 0` look exactly like the still scene?** | |
| Any single pose wrong or distorted? | |
| **Is the trunk identical in every pose?** | |
| **Are the major branches identical in every pose?** | |

> `pause 0` is the cheapest strong check here: the resting frame is **proven**
> byte-identical to the approved background, so a visible difference from
> `cand b` means the build-time proof and the panel disagree.

### 4.5 — Structural preservation

With the breeze running, look specifically at:

| | Seen? Where? |
|---|---|
| **The trunk** (`x 0–60`, full height) | |
| **The major branches** sweeping to `x ≈ 250` | |
| The branch along A1's top edge — 67 protected bark pixels | |
| **The cottage roof tiles** below A2 | |
| The hillside and conifers behind A3 | |
| **A visible rectangle edge** around `[126,26,92,48]` | |
| **…around `[218,0,60,32]`** | |
| **…around `[86,74,54,58]`** | |
| Any colour mismatch between a canopy tile and its surroundings | |
| **Does the tree's outline still look the same shape?** | |

### 4.6 — The other thirteen, unchanged

```
env on
```

Watch **five minutes**, then from across the room, then at a glance from the
doorway.

| Question | Your answer |
|---|---|
| **Willow — unchanged and still appropriate?** | |
| **Flowers — unchanged and still appropriate?** | |
| All eight water animations unchanged? | |
| Chimney smoke unchanged? | |
| **Do all fourteen run together without anything looking wrong?** | |
| **Is the scene still peaceful?** | |
| Is there somewhere for the eye to rest? | |
| **Would you be happy glancing at this for a year?** | |

### 4.7 — Flicker, tearing, stutter

| | Seen? |
|---|---|
| Flicker in stationary scenery | |
| Shimmering or texture crawl | |
| Tearing | |
| **A recurring stutter on any rhythm** — 2.4 s, 6 s, or otherwise | |
| Whole-screen flicker | |
| Anything that appears only while the canopy rests | |

> The nine accepted elements still align about every **2.40 s**. The three
> canopy regions share a 6,000 ms cycle, so they change together — which is new,
> and the one thing this build could plausibly have made perceptible.

### 4.8 — Rest costs nothing

```
env off
env breeze on
env reset
```
Let it run **three minutes**, then `env brief`.

| Metric | Expected | Your result |
|---|---|---|
| `a1` changes | ≈ **300** — **10 per 6 s cycle** | |
| `a1` avoided | ≈ **180** — **6 per cycle** | |
| `a2` / `a3` changes | ≈ **330** each — **11 per cycle** | |
| `a2` / `a3` avoided | ≈ **150** each — **5 per cycle** | |

> A1 has one fewer change than A2 and A3 because its sequence carries three
> leading rest steps rather than two — the same difference that makes the
> departure spacing 700 / 300 ms.
| **`sk` (skipped poses), all three** | **0** | |

### 4.9 — Compact telemetry — **the one to capture**

```
env on
env defaults
env reset
```
let it run **three minutes**, then:
```
env brief
```

**About 25 lines, ending in `END`. If you do not see `END`, the capture was
truncated — please say so rather than sending a partial block.**

| Line | What to check | Your result |
|---|---|---|
| `ENVBRIEF el 14/14` | all fourteen enabled | |
| `ticks … drawn … avoided …` | **`drawn` is the workload figure, `ticks` is an unpaced loop count** | |
| `tickrate … panelrate … UNPACED notfps` | panel rate ≈ 57.72 | |
| **`fwd … nat … most … natmost …`** | **forced against natural draws** | |
| **`dirty last … worst … fwd … nat …`** | **`nat` is the figure the analysis wants.** `worst` ≤ 44,456 | |
| `regions … bands … compose worst …` | | |
| **`fbw band … region … sum … blank 986`** | **three durations, not one** | |
| **`bandfits yes SUMISNOTCONTAINMENT`** | the per-band write inside 986 µs | |
| `beam n … tot … band … upd …` | worst single band **and** worst per-update total | |
| `upd worst … dmaerr 0 stall 0 ovf 0` | **all three zero** | |
| `heap base … lim … used 0 free …` | | |
| `static … stack …/8192 resv …` | reserve ≥ 16,384 | |
| **`period 9240000ms breeze ok`** | **`breeze ok`, not `BROKEN`** | |
| Fourteen element lines, two per row | `ch` / `sk` / `av` / frame | |
| **`END`** | **present** | |

Then, for the detail, the long reports are unchanged:

```
env status
visual status
memory
```

### 4.10 — The breeze survives everything

```
env breeze on
a1 pause 4
a1 resume
env breeze off
env breeze on
env defaults
env reset
env brief
```

| Record | Your result |
|---|---|
| **`breeze ok` after all of that?** | |
| Does the gust still travel in the same order? | |
| Does anything look out of step? | |

> The coordination is **structural** — the phase is derived from absolute
> elapsed time plus a fixed offset, and no operation stores a start instant. The
> build asserts it and the host tests check it after each of those operations.
> **This is the check that confirms it on hardware.**

### 4.11 — 30-minute soak

```
env defaults
env on
env reset
log normal
```

Leave it **at least 30 minutes**, then `env brief`, then the long reports.

| Check | Expected | Your result |
|---|---|---|
| All fourteen still animating | yes | |
| **`dmaerr` / `stall` / `ovf`** | **0 / 0 / 0** | |
| **`sk`, every element** | **0** | |
| `heap used` | **0** | |
| Stack unchanged from §4.9 | | |
| **a1 changes, 30 min** | ≈ **3,000** | |
| **a2 / a3 changes** | ≈ **3,300** each | |
| willow ≈ 3,600 · flowers ≈ 2,922 · E04 ≈ 9,000 | | |
| E01 12,000 · E02-A 15,000 · E02-B 11,250 | | |
| E03-A1/A2/A3 9,000 each · E03-B 6,000 · E03-C 3,000 | | |
| **`breeze ok`** | | |
| Any artefact appearing only after a long run | | |

> **This would be the first soak covering the sequence mechanism and the
> resting holds.** The E05 soak was never confirmed.

### 4.12 — Exact background restoration

```
env on
a1 pause 4
env off
fbhash
```

| Record | Your result |
|---|---|
| Reference from §4.0 | |
| After `env off` | |
| **Identical?** | |

Each canopy region alone:

```
env off
a1 on
a1 off
fbhash
a2 on
a2 off
fbhash
a3 on
a3 off
fbhash
```

| Record | Your result |
|---|---|
| After A1 / A2 / A3 | |
| **All identical to the §4.0 reference?** | |

Then after the soak, once more.

---

## 5. Your verdict

| Question | Your answer |
|---|---|
| **1. Canopy movement clearly visible at native resolution?** | |
| **2. Natural progression of the passing breeze?** | |
| **3. Appropriate movement intensity?** | |
| **4. Trunk and structural branches preserved?** | |
| **5. No unnatural stretching, wobbling or texture shimmer?** | |
| **6. Natural return to the resting position?** | |
| **7. Willow and flower behaviour preserved?** | |
| **8. Water and smoke behaviour preserved?** | |
| **9. All fourteen elements running together?** | |
| **10. No flickering, tearing or recurring stutter?** | |
| **11. Complete compact telemetry captured** — did you see `END`? | |
| **12. Thirty-minute soak completed?** | |
| **13. Exact background restoration?** | |
| **Approved?** | |

---

## 6. Known limitations

| | |
|---|---|
| **No physical validation has been performed.** Every visual claim is unverified | |
| **A3 lower moves 527 px**, below the 600 px design target, and its backdrop is hazy hill rather than open sky — so it will read less strongly than A1 or A2 for the same displacement | Flagged in the contract before the artwork existed |
| **The departure spacing is 700 / 300 ms, not 500 / 500** | §3. The order is as approved; the spacing comes from A1's extra leading rest step |
| **The combined pattern fell from 11.02 days to 2.57 hours** | §3. Deliberate, and timing was not changed to optimise it |
| **R25 remains OUTSTANDING.** The tick rate reported is an **unpaced** loop count, not an application FPS. Environment mode returns before the frame pacer | A paced workload has not been measured |
| **Blanking containment is not claimed from the aggregate write duration** | R46. The per-band maximum is the comparable figure; the sum is distributed across separately beam-synchronised commits |
| **The 30-minute soak is still unconfirmed** | Carried forward from E05 |
| **Carried forward from E05, not marked passed:** frame-stepping of every pose, the E01 slow/fast comparison, the E03 200/280 ms comparison, per-element skipped poses for E01–E04, and the simultaneity counters | `M1A_OUTSTANDING_VALIDATION.md` |
| **Variations A and B were not built as standalone modes** | As directed. Metadata and previews preserved in `assets/e06a_canopy/historical/` |
| `kMaxDirtyRegions` is 40; **14** environmental regions exist. The planned moving-object workload needs 58 | Risk R38, reopened — independent of this change |
| **Moving objects would need a shared commit loop that does not exist** | Risk R45 |
| Runtime foliage deformation, alpha blending, extra framebuffers, a generalised scheduler | **None introduced** |
| Butterflies, birds, falling leaves, aquatic life, weather, characters, candidates A and C, M1-B | **Not started** |
| The permitted-change, rest-frame and disjointness proofs are **build-time** properties | §4.4 and §4.5 compare them against the panel |
| Risk R19 stands | The M0-F shimmer mechanism was never instrumentally established |

---

## 7. Every command

```
cand b                     the still approved background - the reference image
fbhash                     CRC-32 of the framebuffer

env on | off               all FOURTEEN elements on, or off with the background restored
env brief                  COMPACT telemetry, ~25 lines, ends in END   <- capture this
env status                 the full readable report (~150 lines)
env defaults               restore every approved timing, speed and offset
env reset                  zero the combined statistics (touches nothing else)
env pause | resume         every element

env breeze on | off        the complete passing breeze, all three regions
env e06a on | off          same
env canopy on | off        same
env e05 | veg on | off     willow and flowers
env e02 on | off           both E02 elements
env e03 on | off           all five E03 elements
env currents 200 | 280     approved default | slower experiment (E03 currents)

a1 on|off|pause [0..8]|resume|status     E06-A main foliage  [126,26,92,48]
a2 on|off|pause [0..9]|resume|status     E06-A outer foliage  [218,0,60,32]
a3 on|off|pause [0..9]|resume|status     E06-A lower foliage  [86,74,54,58]

e01  on|off|pause [0..15]|resume|status|slow|moderate|fast
e02a on|off|pause [0..7]|resume|status
e02b on|off|pause [0..9]|resume|status
e03a1|e03a2|e03a3 on|off|pause [0..7]|resume|status
e03b | e03c       on|off|pause [0..7]|resume|status
e04  on|off|pause [0..7]|resume|status        chimney smoke
e05a | willow     on|off|pause [0..8]|resume|status
e05c | flowers    on|off|pause [0..8]|resume|status
smoke ... | wheel ...      aliases for e04 and e01

visual status              update timing, regions, bands, DMA errors
memory                     heap base, heap limit, free, used, stack high water
status                     what is showing, clock, path
log quiet|normal|verbose   serial verbosity
visual off                 back to the M0 diagnostic cycle
```

| | |
|---|---|
| **`env on` activates the approved Variation C** | All fourteen, breeze included |
| **No standalone Variation A or B configuration exists** | `a1 on` alone is a diagnostic, not a production mode |
| **`pause` indices are RUNTIME frames** | A1 has 9 (`0..8`), A2 and A3 have 10 (`0..9`) — not the 16 each was authored as. `pause 0` is the resting pose |

---

## 8. What to send back

1. **This file**, with the tables filled in
2. Your verdict from §5 — above all, **whether the canopy is visible now**
3. **The `env brief` block, whole — and confirm you saw `END`**
4. **Every `fbhash` value**, especially §4.0 against §4.12
5. The `env status`, `visual status` and `memory` blocks if they survive capture
6. The avoided-redraw and skipped-pose figures from §4.8
7. **`breeze ok` or `breeze BROKEN` after §4.10**
8. The PuTTY log
9. **A video if you can.** A travelling gust is the least photographable thing
   in this project so far
10. The soak result from §4.11
11. **Specifically: does the movement read as one gust crossing the tree, and is
    A3 — the smallest, against the hillside — visible at all?**
