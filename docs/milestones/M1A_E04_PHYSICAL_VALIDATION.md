# Chimney Smoke — Physical Validation

**For the owner.** Nine environmental animations on Candidate B: the complete
water system, plus continuous smoke from the cottage chimney.

Allow about **an hour**, plus a 30-minute soak you can leave running.

---

## 1. The artifact

| | |
|---|---|
| **Filename** | **`lumen-m0.uf2`** |
| **Size** | **3,466,240 bytes** |
| **SHA-256** | **`17705c1083e5d95eb13e288fdb6b4f91e68da07cf387a4cecfbb77b5a57163f6`** |
| **Build commit** | **`c070c2e98bc37763ea5e0cfcd3db894e4fcf6302`** |
| Release tag | `v0.2.4-m1a-e04` — **pre-release, physical validation pending** |
| Toolchain | arm-none-eabi-gcc 14.2.1, Pico SDK 2.3.1, rp2350-arm-s, 150 MHz, not overclocked |

| | Bytes | Share |
|---|---|---|
| **Flash used** | **1,724,652** | **10.28%** of 16 MB |
| Animation payload, nine elements | **598,896** | 3.57% |
| of which E04 smoke | 32,928 | 0.20% |
| **Static SRAM** | **488,392** | 93.16% |
| **Free (heap + margin)** | **35,896** | |
| Reserve required | 16,384 | **PRESERVED** |
| **SRAM for animation assets** | **0** | read from flash in place |

---

## 2. Automated results — reproduced, not taken on report

| Check | Result |
|---|---|
| Package checksums | **275 / 275 verified** |
| Approved background vs our committed copy | **byte-identical** |
| **All eight previous water atlases** vs our committed copies | **8 / 8 byte-identical** |
| Continuous atlas | **42 × 392** = 8 frames of 42 × 49 |
| Phase bank (57 frames) | 42 × 2793 — **preserved, not integrated** |
| Source alpha | **Binary only** — `{0, 255}`, confirmed |
| Permitted-change mask | **42 × 49**, **536 px** |
| **Stationary-pixel violations, all 8 frames** | **0** |
| Unique frames after RGB565 conversion | **8 / 8** |
| Moving footprint | **525 px** of the 536-px mask |
| Payload | **32,928 B** |
| **All 36 rectangle pairs disjoint** | **confirmed**, asserted at compile time |
| Nine-element totals | **82 frames, 598,896 B, 30,449 px worst, 13.22%** |
| Combined phase pattern | **4,800 ms — unchanged** |
| Host tests | **434 passing, 22,642,149 assertions**, clean under ASan/UBSan/LSan |
| Importer self-test | **80 checks pass** |
| Firmware | **0 warnings** under `-Werror` |
| Memory budget | reserve **preserved** |

### The offline compositing, and its proof

The art agent delivered **background-matched binary-alpha** frames. They were
composited offline against the authoritative background and stored as opaque
RGB565 — **background pixel where alpha is 0, source pixel where it is 255.**
Compositing is a *selection*, not a blend, so it is exact by construction and
was verified as such:

| | |
|---|---|
| Frames composited | 8 |
| Opaque source pixels across all frames | 3,365 |
| **Per-pixel equivalence check** | composite == background where alpha = 0, and == source where alpha = 255 |
| **Mismatches** | **0** |

**So the runtime tiles reproduce the intended composited artwork exactly.** The
original binary-alpha source and the full 57-frame bank are preserved in
`assets/e04_smoke/`.

> **A detail worth knowing:** 3,365 source pixels are opaque, but only **525**
> ever differ from the background after RGB565 conversion. The art agent's
> "background-matched" encoding means the faintest smoke edges convert to the
> *same* RGB565 value as the sky behind them. That is the dissipation being
> genuinely gradual — and it means the smoke occupies about a quarter of its own
> 2,058-pixel rectangle. **It is small, as asked.**

### Smoke-specific calm validation

**Water thresholds were not applied to smoke**, per the brief. Smoke is a small
moving thing on a large static sky, so its changed fraction is legitimately
lower than any water element's — a water-calibrated threshold would flag correct
artwork.

| | Moving footprint | Share of its own rectangle |
|---|---|---|
| E03-C pool — the calmest water element | 1,018 px | 52.6% |
| **E04 smoke** | **525 px** | **25.5%** |

**No discrepancy was found and no threshold was waived.** The smoke is calmer
than the calmest approved water element on the measure that matters for smoke.

**Everything from §4 onward is PENDING your observation.**

---

## 3. What changed, and what deliberately did not

| | |
|---|---|
| **Combined phase pattern** | **Still 4,800 ms.** E04's 1,600 ms loop already divides it |
| Why not 220 ms | The E04 contract recommended 220 ms, which would have stretched the pattern to 52.8 s. **The owner approved 200 ms and directed that approved timings not be changed merely to extend a mathematical repetition period.** Recorded as a test so the figure cannot later be misquoted |
| The 2.4-second alignment | **E04 joins it.** 200 divides 2,400, so all nine elements now redraw together about every 2.4 s — 30,449 px, 13.22% |
| Why that is acceptable | You looked for the artefact in the eight-element build and did not see it. E04 adds **0.90 points** to the worst case |
| A generalised scheduler | **NOT introduced.** No measured evidence of need |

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

### 4.1 — Smoke independently

```
env off
e04 on
```

Watch **three minutes**.

| Question | Your answer |
|---|---|
| **Does the mill look inhabited?** | |
| Is the smoke gentle and small? | |
| Does it rise naturally? | |
| Is the wind lean subtle? | |
| Is it too subtle, or about right? | |

### 4.2 — Emission from the chimney vents

The chimney is **capped**: smoke should leave the **vent slots beneath the cap**
and rise around it, not materialise above a solid cap. The declared emission
point is `[326, 60]` — the right vent exit.

```
e04 pause 0
e04 pause 1 ... e04 pause 7
```

| Question | Your answer |
|---|---|
| **Does smoke visibly leave the vents?** | |
| Does the **cap correctly occlude** smoke passing behind it? | |
| Does the emission point look right, or displaced? | |
| Is the vent geometry unchanged in every frame? | |

### 4.3 — Upward movement and dissipation

```
e04 resume
```

| Question | Your answer |
|---|---|
| Does it rise at a believable rate? | |
| **Does it dissipate gradually, with no hard disappearance?** | |
| Does the plume shape read as organic, not geometric? | |

### 4.4 — Visibility at native display size

Sit at your usual desk distance, then step back.

| Question | Your answer |
|---|---|
| **Is the smoke visible at native size without looking for it?** | |
| At desk distance? | |
| From across the room? | |
| **Too faint to register, or correctly subtle?** | |

> This is the check the measurements cannot make. The smoke changes 525 pixels —
> **0.23% of the panel** — and whether that reads as atmosphere or as nothing is
> entirely a matter of looking at it.

### 4.5 — Seamless loop

The loop is **1,600 ms**: eight frames at 200 ms. Watch for the restart.

| Question | Your answer |
|---|---|
| **Is the loop boundary visible?** | |
| Does the plume jump, or carry through? | |
| After two minutes, is the 1.6-second repeat noticeable? | |

> **This is the known weakness of a tile atlas**, stated plainly: eight frames
> at 200 ms is a fixed 1.6-second loop, and the owner selected continuous
> emission over the intermittent variant. If the repeat is obvious, the
> intermittent artwork exists and is preserved — it simply is not integrated.

### 4.6 — All nine together

```
env on
```

Watch **five minutes**, then from across the room.

| Question | Your answer |
|---|---|
| **Does the scene feel inhabited as well as alive?** | |
| Is it peaceful, or busier than before? | |
| Does the smoke compete with the water for attention? | |
| Is there anywhere for the eye to rest? | |
| **Would you be happy glancing at this for a year?** | |

### 4.7 — Stationary scenery preservation

With everything running, look specifically at:

| | Seen? Where? |
|---|---|
| **Chimney cap** — the projecting slab | |
| **Vent geometry** — the slots and mullions | |
| **Roof** — tiles beneath the chimney | |
| **Stationary clouds** near the smoke | |
| **A visible rectangle edge** around `[318,15,42,49]` | |
| Any colour mismatch between the tile and the sky around it | |
| All eight water elements, unchanged | |

> The build proves at import time that every pixel outside the permitted-change
> mask is byte-identical to the approved background, across all 82 frames. **The
> cap, the vents, the roof and the clouds are in that protected set.**

### 4.8 — Flicker, shimmering, tearing, recurring stutter

| | Seen? |
|---|---|
| Flicker in stationary scenery | |
| Shimmering | |
| Tearing | |
| **A recurring stutter around every 2.4 seconds** | |
| Whole-screen flicker | |

> §3: all nine elements now redraw together about every 2.4 s. You did not see
> this with eight. **Please check again with nine** — it is the one thing E04
> could plausibly have made perceptible.

### 4.9 — Combined performance telemetry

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
| **`every element changed`** | ≈ 1 per 2.4 s | |
| **`most in one update`** | **9** | |
| **`dirty px, worst`** | **30,449** | |
| `worst share of panel` | **13.22%** | |
| `regions, last` | 1–9 | |
| `compose, worst` | | |
| **`fb write, worst`** | **inside 986 µs** | |
| **`worst write fits in blanking`** | **yes** | |
| `total update, worst` | | |
| `beam waits` / `beam wait, worst` | | |
| **`dma errors`** | **0** | |
| **`stall recoveries`** | **0** | |
| `combined pattern` | **4800 ms** | |

Per element, including E04:

| | changes | **skipped** |
|---|---|---|
| E01 … E03-C | | **0** each |
| **E04 smoke** | | **0** |

```
e04 status
visual status
memory
```

| Metric | Expected | Your result |
|---|---|---|
| E04 activation seam | `active` | |
| **`application rate`** | **capture the whole line** | |
| `heap used` | **0 bytes** | |
| **`heap base` / `heap limit`** | addresses — for R26 | |
| **core0 stack high water** | under 8,192 | |
| Remaining SRAM reserve | **≥ 16,384 B** | |

> **These are the figures the last four sessions did not supply.**
> `M1A_OUTSTANDING_VALIDATION.md` lists every one. A single `env status`,
> `visual status` and `memory` block closes the whole register.

### 4.10 — 30-minute soak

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
| All nine still animating | yes | |
| **`dma errors`** / **`stall recoveries`** | **0** / **0** | |
| **Skipped phases, every element** | **0** | |
| `heap used` | **0 bytes** | |
| Stack high water unchanged from §4.9 | | |
| **E04 smoke changes, 300/min** | 30 min ≈ **9,000** | |
| E01 12,000 · E02-A 15,000 · E02-B 11,250 | | |
| E03-A1/A2/A3 9,000 each · E03-B 6,000 · E03-C 3,000 | | |
| Any artefact appearing only after a long run | | |

### 4.11 — Exact background restoration

```
env on
e04 pause 3
env off
fbhash
```

| Record | Your result |
|---|---|
| Reference from §4.0 | |
| After `env off` | |
| **Identical?** | |

And smoke alone:

```
env off
e04 on
e04 off
fbhash
```

| Record | Your result |
|---|---|
| **Identical to the §4.0 reference?** | |

> **This is the check the offline compositing exists to make possible.** The
> tiles are opaque and contain the sky behind the smoke, so `e04 off` redraws
> the approved background over the rectangle and the result must be
> bit-identical. If it is not, the compositing is wrong.

Then after the soak, once more:

| Record | Your result |
|---|---|
| Reference / post-soak / **identical?** | |

---

## 5. Your verdict

| Question | Your answer |
|---|---|
| **Does the mill look inhabited?** | |
| Is the smoke visible enough at native size? | |
| Is the 1.6-second loop acceptable? | |
| Does the nine-element scene stay peaceful? | |
| **Any recurring 2.4-second stutter?** | |
| Any stationary scenery change? | |
| Approved? | |

---

## 6. Known limitations

| | |
|---|---|
| **No physical validation has been performed.** Every visual claim is unverified | |
| **The intermittent smoke variant is NOT integrated.** Its artwork and the full 57-frame bank are preserved in `assets/e04_smoke/` and `not_integrated_intermittent/`, unused | Owner's selection |
| **The 1.6-second loop cannot vary.** A tile atlas is a fixed cycle; continuous emission was selected over intermittent | §4.5 |
| **Time-of-day smoke scheduling is NOT implemented**, and nothing in the smoke path consults the RTC. The activation seam exists — `env_smoke_set_active()` — and M4 will replace a caller, not the renderer | `docs/architecture/M4_SMOKE_ACTIVATION.md` |
| All nine elements now align every ~2.4 s | §3. Not seen at eight; please re-check at nine |
| **No per-update rendering scheduler** | No measured evidence of need |
| **Combined environmental + ten-character performance unmeasured** | A separate future gate; no characters in this build |
| `kMaxDirtyRegions` is 40; **9** environmental regions exist | Capacity unexercised |
| Runtime alpha blending, particle engine, dynamic sprites, extra framebuffers, palette quantisation, resident artwork SRAM | **None introduced**, per the brief |
| E05 vegetation, wildlife, further character animation, candidates A/C, M1-B | **Not started** |
| The permitted-change proof is a **build-time** property | §4.7 compares it against the panel |
| Risk R19 stands | The M0-F shimmer mechanism was never instrumentally established |

---

## 7. Every command

```
cand b                     the still approved background - the reference image
fbhash                     CRC-32 of the framebuffer

env on | off               all NINE elements on, or off with the background restored
env e02 on | off           both E02 elements
env e03 on | off           all five E03 elements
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
smoke ...                  alias for e04
wheel ...                  alias for e01

visual status              update timing, regions, bands, DMA errors
memory                     heap base, heap limit, free, used, stack high water
status                     what is showing, clock, path
log quiet|normal|verbose   serial verbosity
visual off                 back to the M0 diagnostic cycle
```

`env on` includes the approved continuous smoke element. `e04 on` and `e04 off`
route through the **activation seam** that M4's time-of-day policy will use.

---

## 8. What to send back

1. **This file**, with the tables filled in
2. Your verdict from §5 — above all, whether the mill looks inhabited
3. **Every `fbhash` value**, especially §4.0 against §4.11
4. The `env status`, `e04 status`, `visual status` and `memory` blocks —
   **whole**. These close the entire outstanding-validation register
5. The **heap base and limit** addresses, for R26
6. The PuTTY log
7. **A video if you can.** Rising smoke is the least photographable thing yet
8. The soak result from §4.10
9. **Specifically: is there a recurring stutter around every 2.4 seconds now
   that nine elements align?**
