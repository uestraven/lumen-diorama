# E01 Waterwheel — Physical Validation

**For the owner.** The first time Willowbrook moves on its own.

Allow about **45 minutes**, plus a soak you can leave running.

---

## 1. The artifact

| | |
|---|---|
| **Filename** | **`lumen-m0.uf2`** |
| **Size** | **2,657,792 bytes** |
| **SHA-256** | **`a6ff58f6f1374e59a2a86fd71cd4cffb8f352acbd3c54450afb3b7d4bc783133`** |
| **Build commit** | **`3ded31b0f0835ab7c5c90b2fa2ab6985b869c604`** (`3ded31b0f083` read back from the ELF) |
| Toolchain | arm-none-eabi-gcc 14.2.1, Pico SDK 2.3.1 |
| Note | The build commit is the **source** commit. This document is committed afterwards, so the commit containing it is one later — a checksum manifest cannot contain its own commit hash |
| Platform | rp2350-arm-s, 150 MHz, **not overclocked** |

The file is in `dist/`. Full provenance in `dist/BUILD_METADATA.txt`.

### Flash and SRAM

| | Bytes | Share |
|---|---|---|
| **Flash used** | **1,320,584** | **7.87%** of 16 MB |
| of which the E01 atlas | 212,544 | 1.27% |
| **Static SRAM** | **488,080** | 93.09% |
| **Free (heap + margin)** | **36,208** | |
| Safety reserve required | 16,384 | **PRESERVED** |
| **SRAM for E01's artwork** | **0** | read from flash in place |
| E01's own static cost | 28 | the phase tracker and two flags |

**The dirty-region increase from 24 to 40 costs 256 bytes of *stack*, not static
SRAM** — the only `DirtyList` in the firmware is a local in `visual_tick()`.
Core-0 stack high-water was 1,776 B of 8,192 before this change, so expect
roughly 2,032 B. **That is a prediction; §6 measures it.**

---

## 2. What was validated automatically, and what was not

**Automated results — reproduced here, not taken on report:**

| Check | Result |
|---|---|
| Package checksums | **76 / 76 verified** |
| Supplied background vs the committed Candidate B background | **byte-identical** (`3ec4cc3a…09c1`) |
| Atlas dimensions | **82 × 1296**, 16 frames of 82 × 81 |
| Mask dimensions | **82 × 81**, one frame |
| Raw RGB565 payload | **212,544 B** |
| Distinct RGB565 colours across all 16 frames | **2,013** — above the 256 indexed ceiling, so RGB565 is required |
| Permitted-change mask area | **4,101 px** |
| **Pixels outside the mask that differ from the background, all 16 frames** | **0** |
| Actual moving footprint | **3,742 px**, 359 permitted pixels never change |
| Unique frames | **16 of 16** |
| Fully opaque | yes |
| Host tests | **401 passing, 20,310,150 assertions**, clean under ASan/UBSan/LSan |
| Importer self-test | **80 checks pass**, including five negative permitted-change cases |
| Firmware | **0 warnings** under `-Werror` |
| Memory budget | reserve **preserved** |

**Everything in §4 onward is PENDING your observation.** No statement in this
document claims the wheel looks right, turns smoothly, or leaves the scenery
alone on the panel. Those are physical questions and only you can answer them.

---

## 3. Flash and connect

**WINDOWS:**

```powershell
Get-FileHash .\lumen-m0.uf2 -Algorithm SHA256 | Format-List
```

It must read `a6ff58f6f1374e59a2a86fd71cd4cffb8f352acbd3c54450afb3b7d4bc783133`.

1. Unplug the board. 2. Hold **BOOT**, plug in USB-C, release **BOOT**.
3. Drag the UF2 onto the `RP2350` drive. 4. It reboots. That is correct.

**PuTTY:** Serial, your `COMn`, 115200. **Set Session → Logging → All session
output to `C:\Users\<you>\lumen-e01.log` BEFORE you start.** The application
rate was truncated from the last log and had to be recorded as unavailable.

**BOARD:**

```
wheel status
```

Expected, with the wheel not yet running:

```
----------------------------------------------------------------
E01 WATERWHEEL - candidate B
----------------------------------------------------------------
  state           disabled
  frame           0 of 16
  phase changes              0
  speed           moderate (owner-approved)
  phase duration           150 ms
  loop duration          2,400 ms
  revolution            19,200 ms
  rotation        3.125 RPM
----------------------------------------------------------------
  rectangle       [78,188,82,81]  6642 px
  atlas flash            212,544 bytes
  storage         raw RGB565, opaque complete tiles
  SRAM for assets 0 bytes - read from flash in place
----------------------------------------------------------------
```

---

## 4. The procedure

### 4.1 — All sixteen stationary phases

```
wheel on
wheel pause 0
```

Then step through each, looking at **each for several seconds**:

```
wheel pause 1
wheel pause 2
...
wheel pause 15
```

| Frame | Wheel looks right? | Anything beside it moved? | Notes |
|---|---|---|---|
| 0 | | | |
| 1 | | | |
| 2 | | | |
| 3 | | | |
| 4 | | | |
| 5 | | | |
| 6 | | | |
| 7 | | | |
| 8 | | | |
| 9 | | | |
| 10 | | | |
| 11 | | | |
| 12 | | | |
| 13 | | | |
| 14 | | | |
| 15 | | | |

> **Stepping one frame at a time is the most sensitive test in this whole
> procedure.** A single wrong pixel in stationary scenery is invisible while the
> wheel spins and obvious when you hold two adjacent frames and the stonework
> twitches between them.

### 4.2 — Continuous rotation at the approved speed

```
wheel resume
wheel moderate
```

Watch for **two minutes**.

| Question | Your answer |
|---|---|
| Does the rotation look continuous, not stepped? | |
| Does it close seamlessly — no jump as it comes round? | |
| Is 3.125 RPM the right pace? | |
| Does the direction look right? | |
| **Does anything other than the wheel move?** | |

### 4.3 — Slow and fast comparison

```
wheel slow
```
…watch a minute…
```
wheel fast
```
…watch a minute…
```
wheel moderate
```

| | slow 1.875 RPM | **moderate 3.125** | fast 4.6875 RPM |
|---|---|---|---|
| Looks natural? | | | |
| Too slow / too fast? | | | |
| Any stutter at this speed? | | | |
| Your preference | | | |

> Changing speed must **not** make the wheel jump back to frame 0. If it lurches
> at the moment of the change, say so.

### 4.4 — Stationary scenery flicker — **the critical check**

```
wheel moderate
```

Look **specifically at the boundaries** for **three minutes**: where the wheel
meets the mill wall, the axle, the stonework below, the water beside it.

| | Seen? Where? |
|---|---|
| **Shimmer or crawl in the stonework** | |
| A thin line of pixels pulsing at the wheel's edge | |
| The mill wall appearing to move | |
| **A visible rectangle edge** around the wheel's region | |
| Any colour difference between the tile and the scene around it | |

> The build proves at import time that every pixel outside the permitted-change
> mask is byte-identical to the approved background, so a *static* difference
> should be impossible. **A visible rectangle edge here would mean the proof and
> the panel disagree, which is important to know.**

### 4.5 — Wobble, tearing, shimmering, stuttering

| | Seen? |
|---|---|
| **Wobble** — the wheel's centre drifting as it turns | |
| **Tearing** — a horizontal split across the wheel | |
| **Shimmering** — fine crawl on the wheel itself | |
| **Stuttering** — uneven phase timing, hesitation | |
| Any whole-screen flicker | |

### 4.6 — The axle and foreground stonework

```
wheel pause 0
```
then step to a frame half a turn away, e.g.
```
wheel pause 8
```
and switch back and forth a few times.

| Question | Your answer |
|---|---|
| Does the **axle** stay exactly put between the two frames? | |
| Does the **foreground stonework** stay exactly put? | |
| Does the stonework still correctly pass **in front of** the wheel? | |

> Alternating two frames is far more sensitive than watching rotation. Anything
> that should be still and is not will flick visibly.

### 4.7 — The waterfall and river are unchanged

**No waterfall animation exists.** The water beside and below the wheel must be
as still as it is in `cand b`.

```
wheel off
```
look, then
```
wheel on
```
look again.

| Question | Your answer |
|---|---|
| Is the waterfall identical with the wheel on and off? | |
| Is the river identical? | |
| Does any water pixel move at all? | |

### 4.8 — Disable and background restoration

```
wheel on
wheel pause 7
wheel off
fbhash
```
wait **10 seconds**, then `fbhash` again.

| Record | Your result |
|---|---|
| Does the wheel return to its **original painted position**? | |
| Any seam or patch where the wheel's rectangle was? | |
| First CRC-32 | |
| Second CRC-32 | |
| `UNCHANGED`? | |

> `wheel off` restores the approved background over the rectangle. Frame 0 is a
> rotation phase, **not** the still scene, so stopping without restoring would
> leave a frozen phase on the panel. Two identical hashes prove nothing is being
> written once it is off.

Then compare directly against the still candidate:

```
cand b
fbhash
wheel off
fbhash
```

| Record | Your result |
|---|---|
| `cand b` hash | |
| `wheel off` hash | |
| **Identical?** | |

> **If these two hashes match, the restored background is bit-identical to the
> approved artwork** — the strongest possible evidence that E01 leaves nothing
> behind. If they differ, the restore path is writing something it should not.

### 4.9 — Performance telemetry

```
wheel on
wheel moderate
visual status
```

| Metric | Expected | Your result |
|---|---|---|
| `application rate` | **capture the whole line** | |
| mean update | small — most updates write nothing | |
| worst update | | |
| `compose` time | | |
| **`framebuffer write`, worst** | **inside 986 µs** | |
| `regions` | **1** | |
| `bands` | **8** — see below | |
| `pixels` | **6,642** per phase change | |

> **Eight bands, not seven.** The region starts at y=188, which is not on the
> 12-row band grid, so the first band is 4 rows and the last is 5:
> `[188,192) [192,204) … [264,269)`. Seven would be the count for a
> band-aligned region; this one straddles.
| beam waits | | |
| `dma errors` | **0** | |
| `stall recoveries` | **0** | |

```
memory
```

| Metric | Expected | Your result |
|---|---|---|
| `heap used` | **0 bytes** | |
| heap region free | 36,208-ish | |
| **core0 stack high water** | ≈ **2,032 B**, well under 8,192 | |

```
wheel status
```

| Metric | Expected | Your result |
|---|---|---|
| `phase changes` | climbing at ~6.67/s at moderate | |
| `rotation` | 3.125 RPM | |

### 4.10 — Sustained soak

```
wheel on
wheel moderate
log normal
```

**Leave it for at least 30 minutes.** Longer is better; overnight is best.

Then:

```
wheel status
visual status
memory
status
```

| Check | Expected | Your result |
|---|---|---|
| Still turning | yes | |
| **`dma errors`** | **0** | |
| **`stall recoveries`** | **0** | |
| `heap used` | **0 bytes** | |
| Stack high water unchanged from §4.9 | | |
| `phase changes` ≈ minutes × 400 | | |
| Any artefact that appeared only after a long run | | |
| Panel frame counter still advancing at ~57.7 Hz | | |

> `phase changes` is worth arithmetic: at 150 ms a phase, 30 minutes is
> **12,000** changes. A figure well below that means updates were being missed.

---

## 5. Your verdict

| Question | Your answer |
|---|---|
| **Does the waterwheel look right?** | |
| **Does the scene feel alive with nobody in it?** | |
| Is the approved moderate speed the one you want? | |
| **Any flicker in stationary scenery?** | |
| Anything to revise in the artwork? | |
| **Approved for E02 to follow?** | |

**Revisions are expected.** "The wheel is right but too fast", "the rim lighting
is wrong at frame 11", and "it needs to be subtler" are all legitimate outcomes.

---

## 6. Known limitations

| | |
|---|---|
| **No physical validation has been performed.** Every visual claim in this build is unverified | §2 |
| The waterfall and river are **still.** No waterfall animation exists, and none was fabricated | Owner's direction |
| **E02–E05 are not implemented** — no river, smoke or vegetation | Owner's direction |
| Candidates A and C have **no environmental animation** | Not commissioned |
| The per-update rendering budget is **not implemented.** One element needs no scheduler, and speculative complexity for one wheel was explicitly not wanted | Owner's direction §7. Bounded deferral and starvation prevention remain required **when more elements arrive** |
| `kMaxDirtyRegions` is 40 but **only one environmental region exists**, so the capacity is unexercised | The combined-workload case is still untested |
| Combined ten-character **and** environmental performance is **unmeasured** | This pilot is one element and no characters |
| Stack high-water of ≈2,032 B is **predicted, not measured** | §4.9 measures it |
| The **permitted-change proof is a build-time property**, not a panel observation | §4.4 is where the two are compared |
| Flash read rate under this workload is **not instrumented** | A phase change reads 13,284 B of tile plus 13,284 B of background per update at most |
| Character animation remains **paused**, with the Traveler's three new directions still **pending approval** | Owner's direction |
| Risk R19 stands: the M0-F shimmer mechanism was never instrumentally established | |

---

## 7. Every command

```
wheel on                 candidate B background + E01 animating
wheel off                 animation off, ORIGINAL BACKGROUND RESTORED
wheel pause               hold the current frame
wheel pause <0..15>       hold one specific frame
wheel resume              rejoin the clock
wheel slow                1.875 RPM   - 250 ms a phase
wheel moderate            3.125 RPM   - 150 ms, THE APPROVED SPEED
wheel fast                4.6875 RPM  - 100 ms
wheel status              phase, frame, timing, rectangle, flash
cand b                    the still candidate B background, for comparison
fbhash                    CRC-32 of the framebuffer
visual status             update timing, regions, bands, DMA errors
memory                    heap and stack
status                    what is showing, clock, path
log quiet|normal|verbose  serial verbosity
visual off                back to the M0 diagnostic cycle
```

---

## 8. What to send back

1. **This file**, with the tables filled in
2. Your verdict from §5
3. All `fbhash` values, especially the **`cand b` versus `wheel off`** pair
4. The `visual status`, `wheel status` and `memory` blocks — **whole, not excerpted**
5. The PuTTY log
6. **Photographs**, and if you can, a short **video** — a rotating wheel is one
   of the few things a still photograph cannot show
7. The soak result from §4.10
