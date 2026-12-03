# Complete Water System — Physical Validation

**For the owner.** All eight environmental animations on Candidate B: the
waterwheel, the tailrace, the downstream wake, three directional currents, the
bridge channel and the pool reflections.

Allow about **90 minutes**, plus a 30-minute soak you can leave running.

---

## 1. The artifact

| | |
|---|---|
| **Filename** | **`lumen-m0.uf2`** |
| **Size** | **3,394,560 bytes** |
| **SHA-256** | **`baf6f3dee06dc2e62096b6fda3f4b833eeb0b08397f2ec2d58994e528d479d4d`** |
| **Build commit** | **`a3d52ddaca5fc45606cb0e2b3f469cfcbaa28394`** |
| Suggested tag | `v0.2.3-m1a-e03` — **pre-release, physical validation pending** |
| Toolchain | arm-none-eabi-gcc 14.2.1, Pico SDK 2.3.1, rp2350-arm-s, 150 MHz, not overclocked |

The build commit is the **source** commit; this document is committed afterwards.

| | Bytes | Share |
|---|---|---|
| **Flash used** | **1,688,684** | **10.07%** of 16 MB |
| Animation payload, all eight | **565,968** | 3.37% |
| of which E03 | 276,448 | 1.65% |
| **Static SRAM** | **488,360** | 93.14% |
| **Free (heap + margin)** | **35,928** | |
| Reserve required | 16,384 | **PRESERVED** |
| **SRAM for animation assets** | **0** | read from flash in place |

---

## 2. Automated results — reproduced, not taken on report

| Check | Result |
|---|---|
| Package checksums | **189 / 189 verified** |
| Approved background vs our committed copy | **byte-identical** |
| **E01 atlas** vs our committed copy | **byte-identical** |
| **E02-A and E02-B atlases** vs our committed copies | **byte-identical** |
| All 40 new E03 frames unique after RGB565 conversion | **40 / 40** |
| **Stationary-pixel violations, all 74 frames** | **0** |
| All **28** rectangle pairs disjoint | **confirmed**, and asserted at compile time |
| Total animation payload | **565,968 B** |
| E03 payload | **276,448 B** |
| Total frames | **74** |
| Max unmerged dirty area | **28,391 px = 12.322%** |
| Host tests | **425 passing, 21,934,385 assertions**, clean under ASan/UBSan/LSan |
| Importer self-test | **80 checks pass** |
| Firmware | **0 warnings** under `-Werror` |
| Memory budget | reserve **preserved** |

### Per-element validator output

| Element | Rect | Area | Permitted mask | Moving footprint |
|---|---|---|---|---|
| E01 waterwheel | `[78,188,82,81]` | 6,642 | 4,101 | 3,742 |
| E02-A tailrace | `[86,269,61,51]` | 3,111 | 1,535 | 1,523 |
| E02-B wake | `[104,320,85,16]` | 1,360 | 638 | 634 |
| **E03-A1** approach | `[45,302,41,28]` | 1,148 | 598 | **592** |
| **E03-A2** middle | `[64,338,114,28]` | 3,192 | 1,580 | **1,572** |
| **E03-A3** outflow | `[348,437,131,42]` | 5,502 | 3,220 | **3,206** |
| **E03-B** bridge | `[291,380,100,55]` | 5,500 | 2,101 | **2,057** |
| **E03-C** pool | `[83,368,88,22]` | 1,936 | 1,045 | **1,018** |

### The calm-water checks, calibrated against E02-A

**Executed as specified. All five E03 elements pass on all three metrics.**

| Element | Luminance spread | Max changed fraction | Max amplitude |
|---|---|---|---|
| E01 waterwheel | 1.3 | 41.6% | **41.8** |
| **E02-A tailrace — the calibration** | **1.6** | **94.8%** | **23.2** |
| E02-B wake | 1.8 | 93.1% | 12.0 |
| E03-A1 approach | 0.9 | 87.2% | **7.3** |
| E03-A2 middle | 0.7 | 91.6% | 12.6 |
| E03-A3 outflow | 0.9 | 91.7% | 12.6 |
| E03-B bridge | 0.4 | 85.5% | 7.8 |
| **E03-C pool** | **0.3** | **76.8%** | **6.0** |

**No discrepancy to report, and no threshold needed adjusting.** Every E03
element is calmer than the approved tailrace on luminance spread, changed
fraction and amplitude alike.

> **The amplitude column reads as a gradient from most to least dramatic:**
> wheel 41.8, tailrace 23.2, wake 12.0, currents 12.6 and 7.3, bridge 7.8,
> **pool 6.0**. That ordering is what the brief asked for, and it is evidence
> the art understood "calm, not turbulent" rather than merely complying with a
> threshold.

**Everything from §4 onward is PENDING your observation.**

---

## 3. A measured engineering finding, before you start

**The worst case is not rare. It happens about every 2.4 seconds.**

| | |
|---|---|
| Worst-case unmerged dirty area | **28,391 px — 12.32%** of the panel |
| How often all eight change in the same update | **27 times in 67.2 s** — roughly **every 2.4 s** |

The cause is arithmetic, not chance: **every approved phase duration divides
2,400 ms.**

```
   2400 / 150 = 16     E01
   2400 / 120 = 20     E02-A
   2400 / 160 = 15     E02-B
   2400 / 200 = 12     E03-A1, A2, A3
   2400 / 300 =  8     E03-B
   2400 / 600 =  4     E03-C
```

So every 2,400 ms all eight cross a phase boundary together and the full 12.32%
is redrawn in one update. **This was expected to be a rare alignment and it is
not** — which is exactly why §7 of the brief says disjointness does not
eliminate frame-time contention and the workload must be measured.

**It is not necessarily a problem.** 12.32% is well inside what the architecture
has handled before, and the staged renderer converts an overrun into lateness
rather than instability. But it is a *regular* event rather than a tail case,
so §4.11's telemetry is the measurement that settles it.

**The 280 ms experiment makes it nine times rarer.** 280 does not divide 2,400,
so all-eight alignment falls from 27 occurrences in 67.2 s to **3** — every
~22.4 s instead of every ~2.4 s. That gives the experiment an engineering
justification on top of the artistic one, and §4.9 is where you judge both.

---

## 4. The procedure

### 4.0 — The reference image

```
cand b
fbhash
```

| Record | Your result |
|---|---|
| **Reference CRC-32 (static Candidate B)** | |

**Write this down.** Every restoration check compares against it.

### 4.1 — Original static Candidate B

| Question | Your answer |
|---|---|
| Is the still scene exactly as approved? | |
| Any artefact before anything animates? | |

### 4.2 — Existing E01/E02 behaviour, unchanged

```
env off
env e01 on
env e02 on
```

| Question | Your answer |
|---|---|
| Does the wheel still look as it did? | |
| Do the tailrace and wake still look as they did? | |
| **Anything changed about E01/E02 in this build?** | |

> Their artwork is byte-identical and their timings are untouched. If anything
> looks different, that is a finding.

### 4.3 — Each new E03 element independently

```
env off
e03a1 on
```
…watch two minutes, then in turn:
```
env off
e03a2 on
```
```
env off
e03a3 on
```
```
env off
e03b on
```
```
env off
e03c on
```

| Element | Reads as moving water? | Direction clear? | Too subtle / too strong? | **Any stationary scenery changing?** | **Visible loop boundary?** |
|---|---|---|---|---|---|
| **E03-A1** approach `[45,302,41,28]` | | | | | |
| **E03-A2** middle `[64,338,114,28]` | | | | | |
| **E03-A3** outflow `[348,437,131,42]` | | | | | |
| **E03-B** bridge `[291,380,100,55]` | | | | | |
| **E03-C** pool `[83,368,88,22]` | | | | | |

> **E03-A1 is the smallest at 1,148 px** and **E03-C the subtlest** by every
> measured metric. If either is invisible at desk distance, say so — subtle is
> wanted, invisible is not.

### 4.4 — The complete water system

```
env on
```

Watch **five minutes**, then again from across the room, then from your usual
desk position.

> **The primary artistic question: does the complete water system feel natural
> and peaceful?**
>
> Eight animations is a great deal of motion in one small picture. The failure
> mode to watch for is not any single element but the *sum*: a scene that is
> busy rather than alive, or where the eye is pulled from one moving thing to
> the next with nowhere to rest.

| Question | Your answer |
|---|---|
| **Does the whole water system feel natural?** | |
| **Does it feel peaceful, or busy?** | |
| Does the water read as **one connected river**? | |
| Does the wheel still feel connected to the water driving it? | |
| Is there anywhere for the eye to rest? | |
| Does anything draw attention more than it should? | |
| **Would you be happy glancing at this for a year?** | |
| Is any element unnecessary? | |

### 4.5 — Pool reflections on versus off

```
env on
```
…look…
```
e03c off
```
…look…
```
e03c on
```

Do this a few times.

| Question | Your answer |
|---|---|
| **Is the scene better with the pool reflections, or without?** | |
| Can you tell the difference without being told where to look? | |
| Do they add calm, or add motion? | |

> The pool was promoted from an experiment to production on your approval. This
> is the comparison that confirms the promotion was right — and if it was not,
> `e03c off` is all that is needed.

### 4.6 — Default and slower directional current timing

```
env on
env currents 200
```
…watch three minutes…
```
env currents 280
```
…watch three minutes…
```
env currents 200
```

| | **200 ms — approved default** | **280 ms — experiment** |
|---|---|---|
| Current speed right? | | |
| Still reads as flowing? | | |
| Calmer, or just slower? | | |
| **Any difference in overall rhythm?** | | |
| Your preference | | |

> Two things differ, and they are worth separating. **Artistically** the
> currents drift more slowly. **Technically** the whole scene's combined pattern
> stretches from 4,800 ms to 33,600 ms, and the all-eight redraw becomes nine
> times rarer (§3). You may find the 280 ms version calmer, or you may find it
> sluggish — **the default stands either way unless you say otherwise.**

### 4.7 — Stationary scenery and bridge preservation

With everything running, look **specifically** at:

| | Seen? Where? |
|---|---|
| **The stone bridge** — deck, parapet, arch stones | |
| The mill wall and the wheel's axle | |
| The banks, rocks and reeds beside every current | |
| The foreground stonework below the wheel | |
| **Any visible rectangle edge** around any of the eight regions | |
| Any colour mismatch between a tile and the scene around it | |

> The build proves at import time that every pixel outside each permitted-change
> mask is byte-identical to the approved background, across all 74 frames. **A
> visible rectangle edge or moving stonework would mean the proof and the panel
> disagree.**

**The bridge is the one to look hardest at.** E03-B animates water *under* the
arch, so the arch stones immediately around it are the most demanding
stationary-pixel boundary in the scene.

### 4.8 — Fixed phases

Step each element through all its frames. The most sensitive artefact test there
is: anything that should be still flicks visibly between adjacent frames.

```
env on
e01 pause 0 ... e01 pause 15
e02a pause 0 ... e02a pause 7
e02b pause 0 ... e02b pause 9
e03a1 pause 0 ... e03a1 pause 7
e03a2 pause 0 ... e03a2 pause 7
e03a3 pause 0 ... e03a3 pause 7
e03b pause 0 ... e03b pause 7
e03c pause 0 ... e03c pause 7
```

| Element | All frames right? | Anything beside it twitched? |
|---|---|---|
| E01, 16 frames | | |
| E02-A, 8 | | |
| E02-B, 10 | | |
| E03-A1, 8 | | |
| E03-A2, 8 | | |
| E03-A3, 8 | | |
| E03-B, 8 | | |
| E03-C, 8 | | |

### 4.9 — Loop transitions, shimmer, flicker, tearing, stuttering

```
env on
env defaults
```

Watch each element's loop boundary specifically. Loop lengths: E01 2,400 ms,
E02-A 960, E02-B 1,600, E03-A1/A2/A3 1,600, E03-B 2,400, E03-C 4,800.

| | Seen? Which element? |
|---|---|
| **Visible loop transition** — a jump as a cycle restarts | |
| **Shimmering** — fine crawl on any element | |
| **Flicker** in stationary scenery | |
| **Tearing** — a horizontal split | |
| **Stuttering** — uneven timing, hesitation | |
| **A hitch about every 2.4 seconds** — see §3 | |

> **That last row is the specific thing §3 predicts.** All eight elements
> redraw together every 2,400 ms. If that is perceptible as a periodic hitch,
> it is the most important observation in this session — and `env currents 280`
> is the first thing to try against it.

### 4.10 — Performance telemetry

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
| `env updates` | | |
| `with a redraw` | | |
| `two or more changed` | | |
| **`every element changed`** | ≈ 1 per 2.4 s | |
| **`most in one update`** | **8** | |
| `dirty px, last` | | |
| **`dirty px, worst`** | **28,391** | |
| `worst share of panel` | **12.32%** | |
| `regions, last` | 1–8 | |
| `bands, last` | | |
| `compose, worst` | | |
| **`fb write, worst`** | **inside 986 µs** | |
| **`worst write fits in blanking`** | **yes** | |
| `total update, worst` | | |
| `beam waits` / `beam wait, worst` | | |
| **`dma errors`** | **0** | |
| **`stall recoveries`** | **0** | |
| `combined pattern` | **4800 ms** | |
| `current timing` | 200ms approved | |

Per element, from the same block:

| | changes | **skipped** |
|---|---|---|
| E01 | | **0** |
| E02-A | | **0** |
| E02-B | | **0** |
| E03-A1 | | **0** |
| E03-A2 | | **0** |
| E03-A3 | | **0** |
| E03-B | | **0** |
| E03-C | | **0** |

> **`skipped` is the figure that matters most.** A phase the clock passed
> through without being drawn is a stutter, and the average rate hides it. With
> eight elements and a 12.32% simultaneous redraw, this is where falling behind
> would first show.

```
visual status
memory
```

| Metric | Expected | Your result |
|---|---|---|
| **`application rate`** | **capture the whole line** | |
| `heap used` | **0 bytes** | |
| **`heap base (__end__)`** | an address | |
| **`heap limit (__HeapLimit)`** | an address | |
| `heap region` / `heap free` | | |
| **core0 stack high water** | under 8,192 | |
| Remaining SRAM reserve | **≥ 16,384 B** | |

Then repeat the telemetry with the experiment, for comparison:

```
env currents 280
env reset
```
…three minutes…
```
env status
```

| | **200 ms** | **280 ms** |
|---|---|---|
| `every element changed` | | |
| `dirty px, worst` | | |
| `fb write, worst` | | |
| `total update, worst` | | |
| `combined pattern` | 4800 ms | **33600 ms** |
| Skipped phases, any element | | |

### 4.11 — 30-minute soak

```
env defaults
env on
env reset
log normal
```

**Leave it at least 30 minutes.**

```
env status
visual status
memory
status
```

| Check | Expected | Your result |
|---|---|---|
| All eight still animating | yes | |
| **`dma errors`** | **0** | |
| **`stall recoveries`** | **0** | |
| **Skipped phases, every element** | **0** | |
| `heap used` | **0 bytes** | |
| Stack high water unchanged from §4.10 | | |
| E01 changes, 400/min | 30 min ≈ **12,000** | |
| E02-A changes, 500/min | ≈ **15,000** | |
| E02-B changes, 375/min | ≈ **11,250** | |
| E03-A1/A2/A3 changes, 300/min each | ≈ **9,000** each | |
| E03-B changes, 200/min | ≈ **6,000** | |
| E03-C changes, 100/min | ≈ **3,000** | |
| Any artefact appearing only after a long run | | |
| Panel frame counter at ~57.7 Hz | | |

### 4.12 — Exact background restoration

```
env on
e01 pause 7
e03b pause 3
e03c pause 5
env off
fbhash
```

| Record | Your result |
|---|---|
| Reference CRC-32 from §4.0 | |
| CRC-32 after `env off` | |
| **Identical?** | |

> **If these match, the framebuffer is bit-identical to static Candidate B** —
> proof that all eight elements restored the approved artwork exactly.

Then after the soak:

```
env off
fbhash
```

| Record | Your result |
|---|---|
| Reference from §4.0 | |
| After the soak | |
| **Identical?** | |

And confirm nothing writes once off:

```
env off
fbhash
```
wait 10 s, `fbhash` again.

| Record | Your result |
|---|---|
| First / Second / `UNCHANGED`? | |

---

## 5. Carried-forward E01/E02 checks

**Missing evidence from earlier builds is not retroactively marked passed.**
This firmware reproduces each outstanding check independently.

| Outstanding from | Check | Reproduced by |
|---|---|---|
| E01 §4.1 | sixteen stationary phases | §4.8, E01 row |
| E01 §4.3 | slow / fast comparison | `e01 slow` / `e01 fast` with `env off; e01 on` |
| E01 §4.4 | stationary scenery flicker | §4.7 with only E01 on |
| E01 §4.5 | wobble, tearing, shimmer, stutter | §4.9 |
| E01 §4.6 | axle and stonework stationary | §4.8 alternation |
| E01 §4.8, E02 §4.9 | background restoration hash | §4.12 |
| E01 §4.10, E02 §4.11 | soak | §4.11 |
| E02 §4.1–4.5 | E01/E02 element behaviour | §4.2, §4.3 |

**Results recorded here count for this build only.** The earlier artifacts'
records stay as they are.

---

## 6. Your verdict

| Question | Your answer |
|---|---|
| **Does the complete water system feel natural and peaceful?** | |
| **Do eight simultaneous animations remain stable?** | |
| Keep the pool reflections? | |
| Keep 200 ms currents, or prefer 280 ms? | |
| Any element to revise or remove? | |
| **Any flicker, loop transition, stationary-scenery change, or periodic hitch?** | |
| Approved? | |

---

## 7. Known limitations

| | |
|---|---|
| **No physical validation has been performed.** Every visual claim is unverified | |
| **The worst case recurs every ~2.4 s**, not rarely — §3. Measured in simulation; its *perceptibility* is unknown | |
| The 280 ms current timing is an **experiment**, not an approved replacement | |
| **No per-update rendering budget.** Whether one is needed is what §4.10 and §4.11 decide. If the evidence shows a need, bounded deferral with starvation prevention will be proposed — not added speculatively, and not by reducing approved animation quality |
| **Combined environmental + ten-character performance is unmeasured** and is a separate future gate. No characters are in this build |
| `kMaxDirtyRegions` is 40; at most **8** environmental regions exist | |
| Mask-restricted wheel rendering and additional water composition layers | **Not introduced**, per the brief |
| The small headrace | Not animated |
| **E04 smoke, E05 vegetation, wildlife, eddies, further water, character animation, candidates A/C, M1-B** | **Not started** |
| The **permitted-change proof is a build-time property**, not a panel observation | §4.7 compares them |
| Risk R19 stands: the M0-F shimmer mechanism was never instrumentally established | |

---

## 8. Every command

```
cand b                     the still approved background - the reference image
fbhash                     CRC-32 of the framebuffer

env on | off               all eight elements on, or off with the background restored
env e02 on | off           both E02 elements
env e03 on | off           all five E03 elements
env pause | resume         every element
env status                 the combined performance report
env defaults               restore every approved timing, speed and current timing
env reset                  zero the combined statistics
env currents 200 | 280     approved default | slower experiment
env currents               report the current setting and combined period

e01  on|off|pause [0..15]|resume|status|slow|moderate|fast
e02a on|off|pause [0..7]|resume|status
e02b on|off|pause [0..9]|resume|status
e03a1 on|off|pause [0..7]|resume|status      approach current
e03a2 on|off|pause [0..7]|resume|status      middle current
e03a3 on|off|pause [0..7]|resume|status      lower outflow
e03b  on|off|pause [0..7]|resume|status      bridge channel
e03c  on|off|pause [0..7]|resume|status      pool reflections

wheel ...                  retained alias for e01
env e01|e02a|e02b|e03a1|e03a2|e03a3|e03b|e03c <cmd>    equivalent long form
env approach|middle|outflow|bridge|pool <cmd>          by name

visual status              update timing, regions, bands, DMA errors
memory                     heap base, heap limit, free, used, stack high water
status                     what is showing, clock, path
log quiet|normal|verbose   serial verbosity
visual off                 back to the M0 diagnostic cycle
```

---

## 9. What to send back

1. **This file**, with the tables filled in
2. Your verdict from §6 — above all whether the system feels natural and peaceful
3. **Every `fbhash` value**, especially §4.0 against §4.12
4. The `env status`, `visual status` and `memory` blocks — **whole**, for both
   the 200 ms and 280 ms settings
5. The **heap base and limit** addresses, for R26
6. The PuTTY log
7. **A video if you can.** Eight animations on independent clocks cannot be
   photographed
8. The soak result from §4.11
9. **Specifically: did you perceive a periodic hitch around every 2.4 seconds?**
