# Vegetation Movement — Physical Validation

**For the owner.** Twelve environmental animations on Candidate B: the complete
water system, chimney smoke, and three vegetation elements that **rest**.

Allow about **90 minutes**, plus a 30-minute soak you can leave running.

> **This build is a test of a mechanism as well as of artwork.** You approved the
> vegetation "for integration" and said it is "on the subtler side". Nothing has
> been retuned — **the artwork is exactly as delivered** — so §5 asks you to
> judge the amplitude separately from whether the integration is sound.

---

## 1. The artifact

| | |
|---|---|
| **Filename** | **`lumen-m0.uf2`** |
| **Size** | **3,657,216 bytes** |
| **SHA-256** | **`4df7d3f9159d109a7891ac2fce1760a8c86b5af905553c9bdc69615327758d85`** |
| **Build commit** | **`7faa972`** |
| Release tag | `v0.2.5-m1a-e05` — **pre-release, physical validation pending** |
| Toolchain | arm-none-eabi-gcc 14.2.1, Pico SDK 2.3.1, rp2350-arm-s, 150 MHz, not overclocked |

| | Bytes | Share |
|---|---|---|
| **Flash used** | **1,819,532** | **10.85%** of 16 MB |
| Animation payload, twelve elements | **696,440** | 4.15% |
| of which E05 vegetation | 97,544 | 0.58% |
| **Static SRAM** | **488,816** | 93.24% |
| **Free (heap + margin)** | **35,472** | |
| Reserve required | 16,384 | **PRESERVED** |
| **SRAM for animation assets** | **0** | read from flash in place |
| Sequence tables | **0 B SRAM** | `constexpr`, in flash |

**Static SRAM grew by 424 B**, measured from the linked image: three more
`PhaseTracker`s, one more statistics counter and the new report strings.

---

## 2. Automated results — reproduced, not taken on report

| Check | Result |
|---|---|
| Package checksums | **219 / 219 verified** |
| Approved background vs our committed copy | **byte-identical** |
| **All eight previous water atlases** vs our committed copies | **8 / 8 byte-identical** |
| E04 smoke atlas | composited by us from the same source; unchanged |
| **All 82 previously approved frames** | **preserved byte-identically** |
| Atlas-to-frame equivalence | **41 / 41**, zero pixel mismatches |
| Willow atlas | 43 × 1022 = **14 frames** of 43 × 73 |
| Canopy atlas | 40 × 462 = **14 frames** of 40 × 33 |
| Flowers atlas | 40 × 455 = **13 frames** of 40 × 35 |
| **Stationary-pixel violations, all 41 frames** | **0** |
| **Resting frame 0 == approved background, whole rectangle** | **3 / 3** |
| **Final logical phase == approved background** | **3 / 3** |
| Permitted-change masks | 1,559 / 328 / 596 px |
| **Moving footprints** | **875 / 195 / 404 px** |
| **All 66 rectangle pairs disjoint** | **confirmed**, asserted at compile time |
| Twelve-element totals | **123 source frames → 106 runtime frames, 696,440 B, 36,308 px worst, 15.76%** |
| **Combined phase pattern** | **951,720,000 ms — 11.0 days** |
| Host tests | **453 passing, 22,713,845 assertions**, clean under ASan/UBSan/LSan |
| Importer self-test | **98 checks pass** |
| Firmware | **0 warnings** under `-Werror` |
| Memory budget | reserve **preserved** |

### Deduplication, reported as three separate numbers

The brief asks for source frames, runtime frames, sequence length and storage
saving to be reported apart — they are different things and conflating them
would hide either the art's length or the flash cost.

| | Source frames | Distinct runtime frames | Sequence length | Raw | Stored | Saved |
|---|---|---|---|---|---|---|
| **E05-A willow** | 14 | **9** | 14 | 87,892 B | 56,502 B | 31,390 B |
| **E05-B canopy** | 14 | **6** | 14 | 36,960 B | 15,840 B | 21,120 B |
| **E05-C flowers** | 13 | **9** | 13 | 36,400 B | 25,200 B | 11,200 B |
| **Total** | **41** | **24** | | **161,252 B** | **97,542 B** | **63,710 B (39.5%)** |

**The mapping is derived from the pixels, not declared.** The importer compares
frames in RGB565 — the runtime representation — and keeps the first occurrence
of each, so the sequence cannot disagree with the artwork and two builds of the
same delivery produce the same table:

```
  willow   [0,0,0,1,2,3,4,5,6,7,0,8,0,0]
  canopy   [0,0,0,1,2,3,4,2,5,0,0,0,0,0]     <- frame 2 genuinely recurs
  flowers  [0,0,1,2,3,4,5,6,7,0,8,0,0]
```

> **A detail worth knowing:** the willow's resting pose appears at six of its
> fourteen logical phases, not just at the ends. The gust settles, stirs once
> more at phase 11, and settles again. That is why deduplication saves 36% on an
> element whose artwork looks continuous.

### Two figures that differ by two bytes, and why

| | |
|---|---|
| E05 payload as the brief states it | **97,542 B** |
| E05 payload in the blob | **97,544 B** |

The blob pads each asset to a 4-byte boundary. The willow's frame is
3,139 px = 6,278 B and nine of them is 56,502 B, which is 2 mod 4 — so two zero
bytes follow it. **The difference is alignment padding, not a discrepancy in the
artwork.** The same two bytes make the twelve-element payload 696,440 B against
the brief's 696,438 B.

### Smoke- and water-free calibration

**Vegetation thresholds are its own.** Water and smoke never rest, so their
changed-fraction calibrations do not apply:

| | Moving footprint | Share of its own rectangle |
|---|---|---|
| E03-C pool — calmest water | 1,018 px | 52.6% |
| E04 smoke | 525 px | 25.5% |
| **E05-A willow** | **875 px** | **27.9%** |
| **E05-B canopy** | **195 px** | **14.8%** |
| **E05-C flowers** | **404 px** | **28.9%** |
| **All three, against the whole panel** | **1,474 px** | **0.64%** |

**No discrepancy was found and no threshold was waived.** At rest the changed
fraction is **zero**, which is correct and is what the rest mechanism exists to
make true.

**Everything from §4 onward is PENDING your observation.**

---

## 3. What is new in the renderer, and what it cost

### Five quantities that used to be one

For E01–E04 the logical phase, the phase duration, the runtime frame, the
resting hold and the displayed frame all collapsed into a single number, because
water and smoke never rest and every frame is distinct. Vegetation separates
them, and the separation is the milestone's engineering content.

| | |
|---|---|
| **The dirty test now compares the DISPLAYED FRAME** | A logical phase transition that resolves to the frame already shown marks nothing and writes nothing |
| **`rest_hold_ms` carries your holds exactly** | The canopy's 3,100 ms at a 220 ms phase is **14.09 phases**. A uniform-period atlas cannot express it without rounding an approved timing, so the hold is a duration, not a frame count |
| **The sequence is derived, not declared** | From the pixels, in RGB565 |
| **`phase_offset_ms`** | 0 / 440 / 880 ms, as delivered, so the canopy and the flowers — which share a 220 ms phase — do not move on the same beat |

### What the mechanism saves, measured

| Element | Redraws per cycle | A uniform-period atlas would need | |
|---|---|---|---|
| **E05-A willow** | **10** per 5,000 ms | 25.00 phases | **2.50×** |
| **E05-B canopy** | **7** per 6,180 ms | 28.09 phases | **4.01×** — *and inexpressible* |
| **E05-C flowers** | **10** per 6,160 ms | 28.00 phases | **2.80×** |

**At rest the figure is zero.** Not "low" — zero. The procedure checks it in
§4.6.

### A latent defect the new tests found

The first `advance()` after an element was configured, resumed or held charged
the clock's distance as **skipped phases**. So enabling an element mid-cycle
inflated the one telemetry figure the acceptance gate requires to be zero — it
would have read as the renderer falling behind.

| | |
|---|---|
| Fixed | The first advance synchronises without counting skips |
| Also changed | **Skips now count displayed poses, not logical phases.** Three phases that all show the resting frame are one pose nobody missed, not three dropped ones |
| Affects E01–E04 | **Only their skip counting, and only for the better.** Timing and appearance are untouched |

### Timing: the combined pattern, and the 2.4-second question

| | |
|---|---|
| **Combined phase pattern** | **951,720,000 ms — 11.0 days**, up from 4,800 ms |
| Why | The three cycles are 5,000, 6,180 and 6,160 ms. None divides 4,800, and 6,180 contributes a factor of 103 |
| **The 2.4-second alignment still happens** | The nine accepted elements are unchanged, so they still cross a phase boundary together every 2.40 s — **1,500 times an hour** |
| **But the vegetation rarely joins** | Simulated at 30 FPS over one hour: **all twelve align once.** Of the 1,500 nine-element alignments, **53% have no vegetation joining at all**, 43% have one, 3% have two and **0.07% have three** |
| Worst case | **36,308 px, 15.76%** — reachable, and rare |

> **This is a prediction, and §4.7 asks you to test it.** E05 adds 2.54 points to
> a worst case you have twice looked for and not seen, and it makes the maximum
> *rarer* rather than more frequent. A stutter you could set a watch by would be
> the surprise here.

### What was NOT introduced

| | |
|---|---|
| Runtime vegetation deformation, row shear, procedural geometry | **None** |
| Alpha blending, particle engine, dynamic sprites | **None** |
| Additional framebuffers, palette quantisation, resident artwork SRAM | **None** |
| A generalised environmental rendering scheduler | **NOT introduced.** No measured evidence of need |
| Any change to E01–E04 artwork or timing | **None** |

---

## 4. The procedure

**Incremental, as the brief asks: baseline first, then one element at a time.**

### 4.0 — Reference image and the accepted baseline

```
cand b
fbhash
```

| Record | Your result |
|---|---|
| **Reference CRC-32 (static Candidate B)** | |

Then confirm the accepted nine-element baseline is unchanged:

```
env on
env e05 off
```

Watch **two minutes**. This is exactly what you accepted on 2026-12-04, with the
vegetation switched off.

| Question | Your answer |
|---|---|
| **Is the water system unchanged?** | |
| Is the chimney smoke unchanged? | |
| Anything different from the build you accepted? | |

### 4.1 — Willow fronds alone

```
env off
e05a on
```

Watch **three minutes**. The cycle is **5,000 ms**: a 2,800 ms gust then
2,200 ms of rest.

| Question | Your answer |
|---|---|
| **Visible at native resolution without looking for it?** | |
| Does the sway look natural? | |
| **Is the amplitude adequate, or too subtle?** | |
| Does it return to rest naturally, or snap? | |
| Any leaf stretching or unnatural wobble? | |
| **Do the trunk and the branch junction stay completely still?** | |
| Is the rest interval too long, right, or too short? | |

### 4.2 — Canopy foliage alone

```
e05a off
e05b on
```

Watch **three minutes**. Cycle **6,180 ms**: 3,080 ms gust, **3,100 ms rest**.
This is the smallest moving footprint in the whole scene — **195 px**.

| Question | Your answer |
|---|---|
| **Is it visible at all at native size?** | |
| Too subtle to register, or correctly delicate? | |
| Does the branch above it stay still? | |

### 4.3 — Flowers alone

```
e05b off
e05c on
```

Watch **three minutes**. Cycle **6,160 ms**: 2,860 ms gust, 3,300 ms rest.

| Question | Your answer |
|---|---|
| **Visible at native resolution?** | |
| Do the stems read as flexing rather than sliding? | |
| Does the surrounding grass stay still? | |

### 4.4 — All three vegetation elements

```
env e05 on
```

Watch **five minutes**, then from across the room.

| Question | Your answer |
|---|---|
| **Does the scene feel touched by air?** | |
| Do the three look **independent**, or synchronised? | |
| Is a single breeze crossing the scene legible, or do they just move separately? | |
| **Is the overall intensity right, or still too subtle?** | |

> The canopy and the flowers share a 220 ms phase and are offset by 440 and
> 880 ms specifically so they do not move on the same beat. **This is the check
> that tells us whether that was enough.**

### 4.5 — Fixed frames: stepping the poses

```
e05a pause 0
e05a pause 1 ... e05a pause 8
e05a resume
```

Repeat for `e05b pause 0..5` and `e05c pause 0..8`. **These are RUNTIME frame
indices** — 9, 6 and 9 of them, not 14, 14 and 13: the duplicates are not stored.

| Question | Your answer |
|---|---|
| **Does `pause 0` look exactly like the still scene?** | |
| Does any single pose look wrong or distorted? | |
| Is the stationary foliage identical in every pose? | |

> `pause 0` is the strongest check in this document that costs you nothing: the
> resting frame is **proven** byte-identical to the approved background, so if it
> looks different from `cand b` something is wrong at a level the build should
> have caught.

### 4.6 — Rest costs nothing: the measurement

```
env off
env e05 on
env reset
```

Let it run **three minutes**, then:

```
env status
```

| Metric | Expected | Your result |
|---|---|---|
| `e05a` changes | ≈ **360** (10 per 5.0 s) | |
| `e05a` **avoided redraws** | ≈ **144** (4 per cycle) | |
| `e05b` changes | ≈ **204** (7 per 6.18 s) | |
| `e05b` **avoided redraws** | ≈ **204** (7 per cycle) | |
| `e05c` changes | ≈ **292** (10 per 6.16 s) | |
| `e05c` **avoided redraws** | ≈ **88** (3 per cycle) | |
| **`avoided redraws (rest)`**, combined | ≈ **436** | |
| **Skipped phases, every element** | **0** | |

Then watch a single element through a rest interval:

```
e05b status
```
…wait a few seconds, then again. During the hold, `changes` must **not** move
while the logical phase does.

| Record | Your result |
|---|---|
| `e05b` logical phase, first reading | |
| `e05b` displayed frame, first reading | |
| `e05b` changes, first reading | |
| Logical phase, second reading | |
| **Changes, second reading — same number?** | |

### 4.7 — All twelve together

```
env on
```

Watch **five minutes**, then from across the room, then at a glance from the
doorway.

| Question | Your answer |
|---|---|
| **Does the scene feel alive, inhabited AND touched by air?** | |
| Is it peaceful, or busier than the nine-element build? | |
| Does the vegetation compete with the water for attention? | |
| Is there anywhere for the eye to rest? | |
| **Would you be happy glancing at this for a year?** | |
| **Any recurring stutter around every 2.4 seconds?** | |
| Any stutter on a longer rhythm — 5, 6 or 12 seconds? | |

### 4.8 — Stationary scenery preservation

With everything running, look specifically at:

| | Seen? Where? |
|---|---|
| **The willow trunk** and its branch junctions | |
| **The great tree's branch** above the canopy element | |
| **The grass** around the flowers | |
| The conifers and hillside behind the willow | |
| **A visible rectangle edge** around `[405,83,43,73]` | |
| **A visible rectangle edge** around `[159,35,40,33]` | |
| **A visible rectangle edge** around `[144,432,40,35]` | |
| Any colour mismatch between a vegetation tile and its surroundings | |
| All nine previously accepted elements, unchanged | |

> The build proves at import time that every pixel outside the permitted-change
> mask is byte-identical to the approved background, across all **123** frames.
> **The trunk, the branches and the grass are in that protected set.**

### 4.9 — Flicker, shimmering, tearing

| | Seen? |
|---|---|
| Flicker in stationary scenery | |
| Shimmering | |
| Tearing | |
| Whole-screen flicker | |
| Anything that appears only when vegetation is resting | |

### 4.10 — Combined performance telemetry

**This is the block that closes the outstanding-validation register. Please
capture it whole.**

```
env on
env defaults
env reset
```
let it run **three minutes**, then:
```
env status
```

| Metric | Expected | Your result |
|---|---|---|
| `env updates` / `with a redraw` | | |
| `two or more changed` | | |
| **`every element changed`** | **rare — perhaps 0 in three minutes** | |
| **`most in one update`** | up to **12** | |
| **`avoided redraws (rest)`** | **non-zero** | |
| **`dirty px, worst`** | **≤ 36,308** | |
| `worst share of panel` | **≤ 15.75%** | |
| `regions, last` | 1–12 | |
| `compose, worst` | | |
| **`fb write, worst`** | **inside 986 µs** | |
| **`worst write fits in blanking`** | **yes** | |
| `total update, worst` | | |
| `beam waits` / `beam wait, worst` | | |
| **`dma errors`** | **0** | |
| **`stall recoveries`** | **0** | |
| `combined pattern` | **951720000 ms** | |

Per element:

| | changes | **skipped** | avoided |
|---|---|---|---|
| E01 … E04 | | **0** each | 0 each |
| **E05-A / B / C** | | **0** each | **non-zero** |

```
e05a status
e05b status
e05c status
visual status
memory
```

| Metric | Expected | Your result |
|---|---|---|
| **`application rate`** | **capture the whole line** | |
| `heap used` | **0 bytes** | |
| **`heap base` / `heap limit`** | addresses — for R26 | |
| **core0 stack high water** | under 8,192 | |
| Remaining SRAM reserve | **≥ 16,384 B** | |

> **These are the figures the last five sessions did not supply.**
> `M1A_OUTSTANDING_VALIDATION.md` lists every one. A single `env status`,
> `visual status` and `memory` block closes the whole register.

### 4.11 — 30-minute soak

```
env defaults
env on
env reset
log normal
```

Leave it **at least 30 minutes**, then:

```
env status
visual status
memory
status
```

| Check | Expected | Your result |
|---|---|---|
| All twelve still animating | yes | |
| **`dma errors`** / **`stall recoveries`** | **0** / **0** | |
| **Skipped phases, every element** | **0** | |
| `heap used` | **0 bytes** | |
| Stack high water unchanged from §4.10 | | |
| **E05-A changes, 30 min** | ≈ **3,600** | |
| **E05-B changes** | ≈ **2,039** | |
| **E05-C changes** | ≈ **2,922** | |
| E01 12,000 · E02-A 15,000 · E02-B 11,250 · E04 9,000 | | |
| E03-A1/A2/A3 9,000 each · E03-B 6,000 · E03-C 3,000 | | |
| **Vegetation still resting properly after 30 minutes** | | |
| Any artefact appearing only after a long run | | |

### 4.12 — Exact background restoration

```
env on
e05a pause 4
env off
fbhash
```

| Record | Your result |
|---|---|
| Reference from §4.0 | |
| After `env off` | |
| **Identical?** | |

Each vegetation element alone, which is the independent-disable check:

```
env off
e05a on
e05a off
fbhash
e05b on
e05b off
fbhash
e05c on
e05c off
fbhash
```

| Record | Your result |
|---|---|
| After the willow | |
| After the canopy | |
| After the flowers | |
| **All three identical to the §4.0 reference?** | |

> **For vegetation this check is stronger than it was for water.** The resting
> frame is proven byte-identical to the approved background, so drawing frame 0
> and restoring the background are the same image. If any of these hashes
> differs, the proof and the panel disagree and that is a defect, not a nuance.

Then after the soak, once more:

| Record | Your result |
|---|---|
| Reference / post-soak / **identical?** | |

---

## 5. Your verdict — two separate questions

**The brief is explicit that a technically stable animation is not automatically
an artistic acceptance of its intensity. So please answer both halves.**

### 5a. Is the integration sound?

| Question | Your answer |
|---|---|
| Does the vegetation rest convincingly and return naturally? | |
| Do the three elements look independent? | |
| Any stationary scenery change anywhere? | |
| Any stutter, flicker, shimmer or tearing? | |
| **Do all background restorations match?** | |
| Soak passed? | |
| **Integration approved?** | |

### 5b. Is the movement intensity right?

| Question | Your answer |
|---|---|
| **Is the willow's sway adequate at native size?** | |
| **Is the canopy visible at all?** (195 px — the smallest in the scene) | |
| Are the flowers adequate? | |
| Is the rest-to-motion ratio right, or should gusts be more frequent? | |
| **Do you want stronger authored sway?** | |
| **Do you want additional kinds of life** — falling leaves, wildlife, coordinated breezes? | |

> You said this iteration is "on the subtler side and we can add more life".
> That is recorded as an **open artistic refinement direction**, not as a defect
> and not as approved scope — `docs/art/M1A_ENVIRONMENTAL_VITALITY.md`. Nothing
> in this build pre-empts it, and the artwork was not retuned.

---

## 6. Known limitations

| | |
|---|---|
| **No physical validation has been performed.** Every visual claim is unverified | |
| **The movement is subtle by the owner's own assessment**, and this build does not change it. Max tip displacement as delivered: **2.65 / 1.95 / 2.05 px** | Risk R43, and §5b |
| **The canopy moves 195 px — 0.085% of the panel.** Whether that registers at native size is unknown | §4.2 |
| **Vegetation does not respond to anything.** It plays an authored cycle unconditionally, exactly as smoke does. No wind state, no weather, no RTC dependency | `docs/architecture/M4_WIND_STATE.md` |
| The three gusts are **deterministic and identical every cycle**. Over 11.0 days the *combination* never repeats, but each element's own gust does — every 5.0, 6.18 and 6.16 s | |
| **Only three vegetation elements were commissioned.** The E05 contract specified four candidate rectangles; the delivery chose three different, smaller ones — §2 of `M1A_E05_INTEGRATION.md` | Reconciled, not silently accepted |
| **The great tree's main canopy, the blossom tree and the riverbank bank are NOT animated** | Out of scope |
| All twelve can align every ~11 days in principle; measured once per hour in simulation | §3. Please re-check at twelve |
| **No per-update rendering scheduler** | No measured evidence of need |
| **Combined environmental + ten-character performance unmeasured** | A separate future gate; no characters in this build |
| `kMaxDirtyRegions` is 40; **12** environmental regions exist | Capacity unexercised |
| Runtime deformation, procedural geometry, alpha blending, particle engine, extra framebuffers, palette quantisation, resident artwork SRAM | **None introduced**, per the brief |
| Wildlife, weather, further character animation, candidates A/C, M1-B | **Not started** |
| The permitted-change and resting-frame proofs are **build-time** properties | §4.5 and §4.8 compare them against the panel |
| Risk R19 stands | The M0-F shimmer mechanism was never instrumentally established |

---

## 7. Every command

```
cand b                     the still approved background - the reference image
fbhash                     CRC-32 of the framebuffer

env on | off               all TWELVE elements on, or off with the background restored
env e02 on | off           both E02 elements
env e03 on | off           all five E03 elements
env e05 on | off           all three E05 vegetation elements
env veg on | off           alias for env e05
env pause | resume         every element
env status                 the combined performance report
env defaults               restore every approved timing and speed
env reset                  zero the combined statistics
env currents 200 | 280     approved default | slower experiment (E03 currents)

e01  on|off|pause [0..15]|resume|status|slow|moderate|fast
e02a on|off|pause [0..7]|resume|status
e02b on|off|pause [0..9]|resume|status
e03a1|e03a2|e03a3 on|off|pause [0..7]|resume|status
e03b | e03c       on|off|pause [0..7]|resume|status
e04  on|off|pause [0..7]|resume|status        chimney smoke
e05a on|off|pause [0..8]|resume|status        willow fronds
e05b on|off|pause [0..5]|resume|status        canopy foliage
e05c on|off|pause [0..8]|resume|status        flowers

willow  ...                alias for e05a
canopy  ...                alias for e05b
flowers ...                alias for e05c
smoke   ...                alias for e04
wheel   ...                alias for e01

visual status              update timing, regions, bands, DMA errors
memory                     heap base, heap limit, free, used, stack high water
status                     what is showing, clock, path
log quiet|normal|verbose   serial verbosity
visual off                 back to the M0 diagnostic cycle
```

**`pause` indices are RUNTIME frames**, so the willow has 9 (`0..8`), the canopy
6 (`0..5`) and the flowers 9 (`0..8`) — not the 14, 14 and 13 the artwork was
authored as. `pause 0` is the resting pose in all three.

Every vegetation `status` reports the logical phase and the displayed frame
**separately**, plus the gust/hold split, the dedup saving and the avoided
redraws.

---

## 8. What to send back

1. **This file**, with the tables filled in
2. **Both halves of your verdict** from §5 — integration *and* intensity
3. **Every `fbhash` value**, especially §4.0 against §4.12
4. The `env status`, `e05a/b/c status`, `visual status` and `memory` blocks —
   **whole**. These close the entire outstanding-validation register
5. The **heap base and limit** addresses, for R26
6. The **avoided-redraw counts** from §4.6 — they are the only direct evidence
   that resting costs nothing on real hardware
7. The PuTTY log
8. **A video if you can.** Subtle vegetation is the least photographable thing
   in this project so far
9. The soak result from §4.11
10. **Specifically: is there any recurring stutter now that twelve elements run,
    and is the canopy visible at native size at all?**
