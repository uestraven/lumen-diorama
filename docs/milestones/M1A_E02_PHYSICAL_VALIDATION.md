# E01 + E02 — Physical Validation

**For the owner.** The waterwheel, the tailrace and the downstream wake, all
three turning and flowing together on Candidate B's approved background.

Allow about **an hour**, plus a 30-minute soak you can leave running.

---

## 1. The artifact

| | |
|---|---|
| **Filename** | **`lumen-m0.uf2`** |
| **Size** | **2,824,704 bytes** |
| **SHA-256** | **`726b4d32be9468566870a938799d31b776d20368273712fdedd6abb604190d73`** |
| **Build commit** | **`512cc0fc0dd9195b942be1c4ca74354b5aeecaec`** |
| Suggested tag | `v0.2.2-m1a-e02` — **pre-release, physical validation pending** |
| Toolchain | arm-none-eabi-gcc 14.2.1, Pico SDK 2.3.1, rp2350-arm-s, 150 MHz, not overclocked |

The build commit is the **source** commit; this document is committed afterwards,
so the commit containing it is one later. A checksum manifest cannot contain its
own commit hash.

### Flash and SRAM

| | Bytes | Share |
|---|---|---|
| **Flash used** | **1,403,860** | **8.37%** of 16 MB |
| E01 atlas | 212,544 | 1.27% |
| E02-A tailrace atlas | 49,776 | 0.30% |
| E02-B wake atlas | 27,200 | 0.16% |
| **Combined animation payload** | **289,520** | matches the approved figure |
| **Static SRAM** | **488,220** | 93.12% |
| **Free (heap + margin)** | **36,068** | |
| Safety reserve required | 16,384 | **PRESERVED** |
| **SRAM for animation assets** | **0** | read from flash in place |

---

## 2. Automated results — reproduced, not taken on report

| Check | Result |
|---|---|
| Package checksums | **72 / 72 verified** |
| Supplied background vs our committed copy | **byte-identical** (`3ec4cc3a…09c1`) |
| Supplied E01 atlas vs our committed copy | **byte-identical** (`ed5f8640…a5d9`) |
| E02-A atlas | **61 × 408** = 8 frames of 61 × 51 |
| E02-B atlas | **85 × 160** = 10 frames of 85 × 16 |
| Unique frames after RGB565 conversion | **8 / 8** and **10 / 10** |
| E02-A payload | **49,776 B** |
| E02-B payload | **27,200 B** |
| **Combined payload** | **289,520 B** |
| **Stationary-pixel violations, E01 (16 frames)** | **0** |
| **Stationary-pixel violations, E02-A (8 frames)** | **0** |
| **Stationary-pixel violations, E02-B (10 frames)** | **0** |
| Three rectangles disjoint | **confirmed**, and asserted at compile time |
| Max unmerged dirty area | **11,113 px = 4.823%** of the panel |
| Combined pattern period | **4,800 ms** = LCM(2400, 960, 1600) |
| Host tests | **411 passing, 21,473,208 assertions**, clean under ASan/UBSan/LSan |
| Importer self-test | **80 checks pass** |
| Firmware | **0 warnings** under `-Werror` |
| Memory budget | reserve **preserved** |

### Per-element validator output

| Element | Rect area | Permitted mask | Moving footprint | Never-changing permitted px |
|---|---|---|---|---|
| E01 waterwheel | 6,642 px | 4,101 | **3,742** | 359 |
| E02-A tailrace | 3,111 px | 1,535 | **1,523** | 12 |
| E02-B wake | 1,360 px | 638 | **634** | 4 |

> The E02 masks are **tight**: 1,523 of 1,535 permitted pixels actually move in
> the tailrace, and 634 of 638 in the wake. The art agent declared almost
> exactly what changes.

**Everything from §4 onward is PENDING your observation.** Nothing in this build
is claimed to look right on the panel.

---

## 3. Flash and connect

**WINDOWS:**

```powershell
Get-FileHash .\lumen-m0.uf2 -Algorithm SHA256 | Format-List
```

It must read `726b4d32be9468566870a938799d31b776d20368273712fdedd6abb604190d73`.

1. Unplug. 2. Hold **BOOT**, plug in USB-C, release **BOOT**. 3. Drag the UF2
onto the `RP2350` drive. 4. It reboots.

**PuTTY:** Serial, your `COMn`, 115200. **Set Session → Logging → All session
output to `C:\Users\<you>\lumen-e02.log` BEFORE you start.**

```
env status
```

All three elements should be listed, disabled, with their rectangles, timings
and flash sizes.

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

> **Write this number down.** Every restoration check below compares against
> it, and it is the single most useful figure in this session.

### 4.1 — E01 alone

```
e01 on
```

Watch **two minutes**.

| Question | Your answer |
|---|---|
| Rotation continuous, closing seamlessly? | |
| **Anything other than the wheel moving?** | |
| Still looks as good as in the E01 build? | |

### 4.2 — E02-A tailrace alone

```
env off
e02a on
```

Watch **two minutes**.

| Question | Your answer |
|---|---|
| Does the tailrace read as turbulent water leaving the wheel? | |
| **Visible loop boundary** — a jump every 960 ms? | |
| Speed right at 120 ms a phase? | |
| **Any stationary scenery changing?** Stone, bank, rocks | |

### 4.3 — E02-B downstream wake alone

```
env off
e02b on
```

Watch **two minutes**. This is the subtlest element — 1,360 px, 16 rows tall.

| Question | Your answer |
|---|---|
| Is it visible at all at desk distance? | |
| Does it read as a wake, or as noise? | |
| **Visible loop boundary** — a jump every 1,600 ms? | |
| Too subtle, or about right? | |

### 4.4 — E02 alone, both water elements

```
env off
env e02 on
```

| Question | Your answer |
|---|---|
| Do the tailrace and wake read as one body of moving water? | |
| Does the discontinuity between them show? | |
| Does the still wheel above them look wrong without motion? | |

### 4.5 — All three together — **the primary artistic question**

```
env on
```

Watch **five minutes**, then again from across the room.

> **Do the waterwheel and the flowing water feel like a naturally connected
> system?** That is what this whole milestone is for. A wheel that turns and
> water that flows but which do not look *causally* related is the failure mode
> to watch for — the water should look driven by the wheel, not merely adjacent
> to it.

| Question | Your answer |
|---|---|
| **Do the wheel and water feel connected?** | |
| Does the water look driven by the wheel? | |
| Is the overall motion peaceful, or busy? | |
| Does anything draw the eye more than it should? | |
| Is the combined rhythm pleasant over five minutes? | |
| **Can you see the 4,800 ms combined pattern repeat?** | |
| Would you be happy glancing at this for a year? | |

### 4.6 — Artefact inspection

With all three running, look **specifically at the boundaries** for three
minutes: the mill wall, the axle, the stonework, the banks, the rocks, the edges
of each rectangle.

| | Seen? Where? |
|---|---|
| **Visible loop boundary** on any element | |
| **Flicker** in stationary scenery | |
| **Tearing** — a horizontal split | |
| **Shimmering** — fine crawl | |
| **Stuttering** — uneven timing, hesitation | |
| **A visible rectangle edge** around any element | |
| **Stationary scenery changing** — stone, bank, rocks, wheel axle | |
| Whole-screen flicker | |
| Any colour mismatch between a tile and the scene around it | |

> The build proves at import time that every pixel outside each permitted-change
> mask is byte-identical to the approved background. **A visible rectangle edge
> would mean the proof and the panel disagree**, which is important to know.

### 4.7 — Fixed phases, for stationary inspection

Step each element frame by frame. This is the most sensitive artefact test
there is — anything that should be still flicks visibly between adjacent frames.

```
env on
e01 pause 0
e01 pause 1     ... through to 15
```
```
e02a pause 0    ... through to 7
```
```
e02b pause 0    ... through to 9
```

| Element | All frames look right? | Anything beside it twitched? |
|---|---|---|
| E01, 16 frames | | |
| E02-A, 8 frames | | |
| E02-B, 10 frames | | |

Then half-a-turn alternation, which is more sensitive still:

```
e01 pause 0
e01 pause 8
e01 pause 0
```

| Question | Your answer |
|---|---|
| Does the **axle** stay exactly put? | |
| Does the **foreground stonework** stay exactly put? | |
| Does the stonework still pass **in front of** the wheel? | |

### 4.8 — Speed comparison

```
env on
e01 slow
```
…a minute…
```
e01 fast
```
…a minute…
```
env defaults
```

| | slow 1.875 RPM | **moderate 3.125** | fast 4.6875 RPM |
|---|---|---|---|
| Wheel pace right? | | | |
| **Does the water still look driven by the wheel?** | | | |
| Any stutter? | | | |

> The water's timing does **not** change with the wheel's speed — they are
> independent clocks. At slow and fast the wheel and water are deliberately
> mismatched, which is a useful check of whether the connection you perceive at
> moderate is real or imagined.

### 4.9 — Restoration verification

```
env on
e01 pause 7
e02a pause 3
e02b pause 5
env off
fbhash
```

| Record | Your result |
|---|---|
| Reference CRC-32 from §4.0 | |
| CRC-32 after `env off` | |
| **Identical?** | |

> **If these match, the framebuffer is bit-identical to static Candidate B** —
> proof that all three elements restored the approved artwork exactly. This is
> the check the owner asked to be verified, and it is the strongest evidence
> available that nothing is left behind.

Then per element:

```
env on
e02a off
fbhash
e02a on
e02b off
fbhash
```

| Question | Your answer |
|---|---|
| Does disabling one element leave the others running? | |
| Any seam where a disabled element's rectangle was? | |

Hold it still and confirm nothing writes:

```
env off
fbhash
```
wait **10 seconds**, then `fbhash` again.

| Record | Your result |
|---|---|
| First | |
| Second | |
| `UNCHANGED`? | |

### 4.10 — Performance telemetry

```
env on
env reset
```
let it run **two minutes**, then:
```
env status
```

| Metric | Expected | Your result |
|---|---|---|
| `env updates` | | |
| `with a redraw` | | |
| **`two or more changed`** | ≈ 14% of redraws | |
| **`all three changed`** | ≈ 1.5% of redraws | |
| `dirty px, worst` | **11,113** | |
| `worst share of panel` | **4.82%** | |
| `regions, last` | 1–3 | |
| `bands, last` | | |
| `compose, worst` | | |
| **`fb write, worst`** | **inside 986 µs** | |
| `worst write fits in blanking` | **yes** | |
| `total update, worst` | | |
| `beam waits` | | |
| **`dma errors`** | **0** | |
| **`stall recoveries`** | **0** | |

Per element, from the same block:

| | changes | **skipped** |
|---|---|---|
| E01 | | **should be 0** |
| E02-A | | **should be 0** |
| E02-B | | **should be 0** |

> **`skipped` is the number that matters.** A phase the clock passed through
> without being drawn is a stutter, and it is otherwise invisible: the average
> rate stays right. Any non-zero figure here is a finding.

```
visual status
memory
```

| Metric | Expected | Your result |
|---|---|---|
| `application rate` | **capture the whole line** | |
| `heap used` | **0 bytes** | |
| **`heap base (__end__)`** | an address — **new, for R26** | |
| **`heap limit (__HeapLimit)`** | an address | |
| `heap region` / `heap free` | | |
| **core0 stack high water** | under 8,192 | |

> The heap base and limit are printed for the first time in this build, at the
> owner's direction. Two unexplained discrepancies have been recorded between a
> change in static size and the change in the free figure — 116 bytes in M1-A
> and 8 bytes with E01 — and neither could be attributed because the report gave
> a total with nothing to subtract it from. **Please include these two addresses
> in the log**; they are what makes the next discrepancy explicable.

### 4.11 — 30-minute soak with restoration

```
env on
env defaults
env reset
log normal
```

**Leave it for at least 30 minutes.** Then:

```
env status
visual status
memory
status
```

| Check | Expected | Your result |
|---|---|---|
| All three still animating | yes | |
| **`dma errors`** | **0** | |
| **`stall recoveries`** | **0** | |
| **Skipped phases, all elements** | **0** | |
| `heap used` | **0 bytes** | |
| Stack high water unchanged from §4.10 | | |
| E01 phase changes, 400/min | 30 min ≈ **12,000** | |
| E02-A phase changes, 500/min | 30 min ≈ **15,000** | |
| E02-B phase changes, 375/min | 30 min ≈ **11,250** | |
| Any artefact that appeared only after a long run | | |
| Panel frame counter advancing at ~57.7 Hz | | |

**Then the restoration check again, after the soak:**

```
env off
fbhash
```

| Record | Your result |
|---|---|
| Reference CRC-32 from §4.0 | |
| CRC-32 after the soak | |
| **Identical?** | |

> Restoration after 30 minutes of animation is a stronger result than
> restoration after thirty seconds: it rules out any slow accumulation.

---

## 5. Outstanding E01 checks, now reproducible

The original E01 build's visual inspection record was never supplied, and
**those gaps are not retroactively marked as passed.** This firmware reproduces
every one of them independently, with E02 disabled:

```
env off
e01 on
```

| Original check | Reproduced by | Your result |
|---|---|---|
| E01 §4.1 sixteen stationary phases | §4.7 above, E01 rows | |
| E01 §4.3 slow and fast comparison | §4.8 | |
| E01 §4.4 stationary scenery flicker | §4.6 with E02 off | |
| E01 §4.5 wobble, tearing, shimmer, stutter | §4.6 | |
| E01 §4.6 axle and stonework stationary | §4.7 alternation | |
| E01 §4.7 waterfall and river unchanged | **Superseded** — the water now animates deliberately. With `env off; e01 on`, the water must still be still |
| E01 §4.8 background restoration hash | §4.9 | |
| E01 §4.10 soak | §4.11 | |

**Results recorded here count for this build.** The original E01 artifact's
record stays as it is: evidence supplied, and evidence not supplied.

---

## 6. Your verdict

| Question | Your answer |
|---|---|
| **Do the wheel and the water feel like a naturally connected system?** | |
| Is the environment peaceful and consistent with the approved artwork? | |
| Approved as it stands? | |
| Any element to revise — and which? | |
| Is E02-B worth keeping at 1,360 px? | |
| **Any flicker, loop boundary or stationary-scenery change?** | |
| Ready for E03? | |

---

## 7. Known limitations

| | |
|---|---|
| **No physical validation has been performed.** Every visual claim is unverified | §2 |
| The small **headrace is not animated**, per the owner's direction | |
| **E03 river, chimney smoke, vegetation, wildlife and further character animation are not started** | |
| Candidates **A and C have no environmental animation** | Not commissioned |
| The **mask-restricted wheel renderer is not implemented** — the approved E02 rectangles do not overlap the wheel tile, so it is not needed | Owner's direction |
| **No environmental scheduling budget.** Three disjoint elements at 4.82% worst-case need none, and speculative complexity was not wanted | Bounded deferral and starvation prevention remain required when more elements arrive |
| **Combined ten-character and environmental performance is unmeasured.** No characters are in this build | |
| `kMaxDirtyRegions` is 40 but at most **3** environmental regions exist | The capacity remains unexercised |
| Per-element flash read rate is **not instrumented** | A phase change reads at most the tile plus the background beneath it |
| The **permitted-change proof is a build-time property**, not a panel observation | §4.6 is where they are compared |
| Character animation remains **paused**; the Traveler's three new directions are still **pending approval** | |
| Risk R19 stands: the M0-F shimmer mechanism was never instrumentally established | |

---

## 8. Every command

```
cand b                    the still approved background - the reference image
fbhash                    CRC-32 of the framebuffer

env on | off              all three elements on, or off with the background restored
env e02 on | off          both E02 water elements only
env pause | resume        all elements
env status                the combined performance report
env defaults              restore every approved timing and moderate wheel speed
env reset                 zero the combined statistics

e01 on | off              the waterwheel alone
e01 pause [0..15]         hold the current frame, or a specific one
e01 resume
e01 slow|moderate|fast    1.875 | 3.125 | 4.6875 RPM  (moderate is approved)
e01 status

e02a on | off             the tailrace alone
e02a pause [0..7]
e02a resume
e02a status

e02b on | off             the downstream wake alone
e02b pause [0..9]
e02b resume
e02b status

wheel ...                 retained alias for e01, unchanged from the E01 build

visual status             update timing, regions, bands, DMA errors
memory                    heap base, heap limit, free, used, stack high water
status                    what is showing, clock, path
log quiet|normal|verbose  serial verbosity
visual off                back to the M0 diagnostic cycle
```

---

## 9. What to send back

1. **This file**, with the tables filled in
2. Your verdict from §6 — above all, whether the wheel and water feel connected
3. **Every `fbhash` value**, especially the §4.0 reference against §4.9 and §4.11
4. The `env status`, `visual status` and `memory` blocks — **whole, not excerpted**
5. The **heap base and limit** addresses, for R26
6. The PuTTY log
7. **A short video if you can.** Three elements on independent clocks are not
   something a still photograph can show
8. The soak result from §4.11
