# CH02-P2 Character Perspective — Physical Validation

**For the owner.** You said the fixed character size was inconsistent with
Willowbrook's perspective. This build makes the Traveler slightly larger when it
is closer and slightly smaller when it is further away, and lets you switch the
effect on and off on the same route.

Allow about **60 minutes**, plus a 30-minute soak you can leave running.

> **Four things before you start.**
>
> **Perspective is OFF by default.** The build boots behaving exactly like the
> one you are running now. `trav persp on` turns it on, and that single command
> is the whole comparison.
>
> **One number in the calibration is measured; the slope is not.** The cottage
> door is 54 px tall, which for a ~1.9 m door is 28.4 px/m — and the character's
> own scale, derived two milestones ago from a 48 px sprite at 1.7 m, is 28.2
> px/m. They agree within 1%, so **a character standing at your cottage door is
> drawn at exactly its authored size**. How fast the size should change with
> depth could **not** be measured: three attempts failed, and the ±12.5% range
> is yours, provisional, and adjustable from the console.
>
> **Three outstanding validations are now stacked**, and this is the newest, not
> the most important. §9 lists them. If you have one session, the E06-B.1
> shared-renderer validation is still the one that unblocks the other two.
>
> **This is not Traveler acceptance.** Your feedback was "mostly satisfactory"
> with one objection; nothing here records the pilot as accepted.

---

## 1. The artifact

| | |
|---|---|
| **Filename** | **`lumen-m0.uf2`** |
| **Size** | **4,221,440 bytes** |
| **SHA-256** | **`79cd8f7669ef31142b7ec68ab64e1f59479612ff8ce44d33174ac133c2b38afd`** |
| **Build commit** | **`c617d09b1ed7c3d9f0f9a5108e3ddf0361e16a9b`** |
| Branch | `ch02-traveler-pilot` |
| Release tag | `v0.2.9-m1a-ch02-perspective` — **pre-release, physical validation pending** |
| Toolchain | arm-none-eabi-gcc 14.2.1, Pico SDK 2.3.1, rp2350-arm-s, 150 MHz, **not overclocked** |

| | Bytes | Share |
|---|---|---|
| **Static SRAM** | **493,724** | 94.18% |
| **Free (heap + margin)** | **30,564** | |
| Reserve required | 16,384 | **PRESERVED**, 14,180 B spare |
| Flash, all assets | **1,377,232** | **8.21%** — **unchanged** |
| **New artwork** | **NONE** | the approved 36 frames are the only character asset |

Static SRAM grew **348 B** against the CH02 pilot: the perspective
configuration and state, and the destination-size fields.

**Nothing about the approved artwork or the environment changed.** Same 36
frames, same 128 × 432 atlas, same 32 × 48 native size, same fourteen
environmental animations, same background, same timings, same flash bytes.

---

## 2. Before you start

1. Hold **BOOT**, connect USB-C, release. Copy `lumen-m0.uf2` onto `RP2350`.
2. Serial console at **115200 8N1**.
3. **Turn on capture-to-file.** Five checks ask you to paste a block.

New commands:

```
trav C                        the DEPTH SWEEP: far to near and back
trav S                        four standing depths, for direct comparison
trav persp on | off           character depth perspective
trav persp status             scale, range, depth points, hysteresis
trav persp fixed <h>          hold one size; 0 = follow the depth mapping
trav persp range <lo> <hi>    destination heights in px; default 42 54
trav persp depth <f> <n> <u>  far, near and UNITY ground rows; default 193 436 243
trav persp hyst <rows>        ground rows before the size changes; default 2
trav persp defaults           off, 42..54, unity 243
```

Everything you already know — `trav A`, `trav B`, `trav fps`, `trav cycle`,
`trav stride`, `trav reset`, `trav report`, and the whole `scene A`..`scene L`
suite — is unchanged.

---

## 3. What was built

A mapping from the character's **foot position** to the height, in whole pixels,
at which its sprite is drawn. No camera, no 3D, no projection — the background is
still a fixed painting and the only thing that changes is how many pixels tall
one sprite is.

| Depth | Height | Width | % |
|---|---|---|---|
| far limit, y 193 | 42 | 28 | 88% |
| **your cottage door, y 243** | **48** | **32** | **100%** |
| middle, y 348 | 51 | 34 | 106% |
| near limit, y 436+ | 54 | 36 | 113% |

**Thirteen sizes, one pixel apart, about 20 rows of ground between each** —
rather than five tiers 3 px and 60 rows apart, which is what would have popped.

The source artwork is sampled to size as it is drawn, so there is **one** copy
of the atlas in flash. Pre-generating scaled variants was the alternative: it
would cost **43% of flash** for ten inhabitants against **3.3%** this way.

---

## 4. The checks

### 4.1 The environment and the old behaviour are unchanged

```
trav off
env on
```

Watch **two minutes**.

- [ ] Water, smoke, willow, flowers and the breeze look exactly as they did.
- [ ] No flicker in stationary scenery.

```
trav A
trav persp off
```

Watch **one minute**.

- [ ] The Traveler looks and walks **exactly** as in the build you are running.

**If either differs, stop and say so.** Everything below assumes these passed.

### 4.2 The capture still missing from the project

After five minutes of §4.1:

```
env brief
memory
```

- [ ] Both pasted. `env brief` ends with `END`.

### 4.3 Does the depth read? — the main question

```
trav C
trav persp off
```

Watch a full sweep — the character walks from the far path down to the
foreground and back, about 90 seconds each way.

- [ ] With perspective **off**, does the fixed size look wrong at the extremes?
      (This is the problem you reported. Confirm you can see it.)

Now, without changing anything else:

```
trav persp on
```

- [ ] Does the character now read as **nearer** in the foreground and **further
      away** up by the cottage?
- [ ] Is the change in size **appropriate** — not too strong, not too subtle?
- [ ] Does it look natural, or does it look like the sprite is being resized?

### 4.4 Popping and shimmer — the quality risks

Still on `trav C` with perspective on, watch the character closely through a
whole sweep.

- [ ] **No noticeable popping** between sizes. (13 sizes, ~20 rows apart.)
- [ ] **No distracting pixel shimmer** as the size changes.
- [ ] No flicker between two sizes when the character turns or pauses.

Then make it bad on purpose, so you know what you are looking for:

```
trav persp range 32 72
```

- [ ] Popping and shimmer should now be obvious. If they are **not**, say so —
      that would mean the panel hides more than expected, which is useful.

```
trav persp hyst 0
```

- [ ] With hysteresis off, does the size flicker when the character loiters?

```
trav persp defaults
trav persp on
trav C
```

### 4.5 Anchor behaviour — watch the feet

Still on `trav C` with perspective on.

- [ ] The character's **feet stay on the ground** at every size.
- [ ] It does not **bob vertically** as the size changes.
- [ ] It does not **drift sideways** as the size changes.
- [ ] It does not **float** above or **sink** into the ground.
- [ ] It does not jump position when the size changes.

Then hold it still at a boundary and watch:

```
trav S
```

Four standing positions, 2.5 s each: far, your cottage door, middle, near.

- [ ] At the **door** position the character looks its normal size. (That is the
      measured calibration point — it should look exactly as it does today.)
- [ ] The four sizes read as four distances.
- [ ] Nothing twitches while it stands still.

### 4.6 Side-by-side on the same route

The comparison the brief asks for, two ways.

**Switchable:**

```
trav C
trav persp on
   ... watch a sweep ...
trav persp off
   ... watch the same sweep ...
```

- [ ] Which is better? Say plainly.

**Fixed-size comparison** — hold each extreme and walk the identical route:

```
trav persp fixed 42      → watch
trav persp fixed 48      → watch
trav persp fixed 54      → watch
trav persp fixed 0       → back to the depth mapping
```

- [ ] Does the perspective version sit between the extremes convincingly?

### 4.7 Cadence and foot sliding

With perspective on, on `trav C`:

- [ ] The walking cadence looks the **same** at every distance. It should: the
      character covers fewer screen pixels per second when further away and
      takes the same number of steps.
- [ ] Foot sliding is **no worse** than you saw before. (It should be slightly
      better when distant, because the slide scales with the sprite.)
- [ ] No pedalling on the spot, no skating.

### 4.8 The compositor still restores correctly

```
trav B
trav persp on
```

The sprite passes over the animated flower bed and pool **at a non-unity size**.
Watch **two minutes**.

- [ ] The flowers and pool keep animating under and around it.
- [ ] **As the character moves away, what it uncovers is still moving** — not
      frozen.
- [ ] **No trails**, no rectangles, no smears — at any size.

```
trav C
trav persp on
```

- [ ] Same, as the size changes while it walks.

### 4.9 Paced performance

```
trav C
trav persp on
trav fps 30
trav reset
```

Run **three minutes**, then:

```
trav report
```

Paste the whole block, through `END`.

- [ ] Pasted.

| Line | What to look at |
|---|---|
| `persp on fixed 0 disp WxH pct N` | the size being drawn right now |
| `pcal range 42-54 … unity 243 …` | the calibration in force |
| `pscale chg N supp N seen 42-54` | size changes, and how many hysteresis suppressed |
| `paced yes req 30 ach N.NN` | **`ach` should be close to 30** |
| `miss N` | **should be 0** |
| `upd … worst … budget 33333us` | the worst update against the budget |
| `px … worst N of 230400` | larger sprites mean more dirty pixels |
| `reg … ovf 0 ndj 0` | **both must be 0** |

Then compare, in the same session:

```
trav persp off → trav reset → 60 s → trav report
trav persp on  → trav reset → 60 s → trav report
```

- [ ] Both pasted. **This is the measurement the project does not have**: what
      the larger destination rectangles actually cost in composition time and
      worst update.
- [ ] `ach` ≥ 10 FPS mandatory, ≥ 20 desired, ≈ 30 target — with perspective on.

### 4.10 The 30-minute soak

```
trav C
trav persp on
trav fps 30
trav reset
```

Leave **30 minutes**, then:

```
trav report
env brief
memory
status
```

- [ ] Four blocks pasted.
- [ ] No reset — `up` kept counting.
- [ ] `dmaerr 0`, `stall 0`, `ovf 0`, `ndj 0`.
- [ ] The character is still sweeping correctly, at sensible sizes.
- [ ] `mem … resv N` — the 16 KiB reserve still intact.

---

## 5. If something goes wrong

| What you see | Probable cause | Send |
|---|---|---|
| The character bobs as it resizes | anchor rounding | `trav persp status` and where on the route |
| It drifts sideways when resizing | the same | the same |
| Its feet leave the ground | the anchor | `trav S`, and which position |
| Obvious popping between sizes | quantisation or hysteresis | try `trav persp hyst 4`, then say which looked better |
| Flicker between two sizes when idle | hysteresis too small | `trav persp hyst 0` vs `4`, and `trav report` |
| Shimmer on the sprite's edges | nearest-neighbour sampling at that size | which sizes, from `trav persp fixed <h>` |
| Legs pedal or skate | the scale applied twice, or not at all | `trav report` — compare `ach` and the gait lines |
| A frozen patch behind it | the animated restore at non-unity scale | `trav B`, `trav persp on`, `trav report` |
| Trails at some sizes only | the scaled bounds | which sizes, and `trav persp fixed <h>` |
| `ach` below 20, or `miss` non-zero | the larger rectangles cost more than expected | the whole `trav report`, both on and off |
| Size looks wrong at the cottage door | the measured calibration | `trav S`, and a photo if you can |

**Do not judge pixel correctness by eye alone.** 562 host tests compare the
incremental renderer against a complete repaint after every step, including a
240-step perspective sweep. What they cannot tell us is whether it *looks* right
on this panel, which is the whole of §4.3 to §4.7.

---

## 6. What to report

**PASSED / FAILED / UNCONFIRMED** per check, plus what you saw. In order of
value:

1. **§4.3** — does the depth read, and is the range appropriate?
2. **§4.5** — anchor behaviour. Any bobbing or drift is a defect, not a taste.
3. **§4.4** — popping and shimmer.
4. **§4.9** — the two `trav report` blocks, on and off. The cost measurement.
5. **§4.6** — which you prefer, and why.
6. §4.2, §4.8, §4.10.

**If the range is wrong**, say which way and I will recalibrate — `trav persp
range` lets you find it yourself first.

---

## 7. Known limitations

| | |
|---|---|
| **Nothing has run on hardware** | nor has the shared renderer beneath it |
| **The gradient is not measured** | one calibration point exists. §2 of the architecture report records the three attempts that failed |
| **Composition cost at larger sizes is not measured** | §4.9 is where it gets measured. Not assumed linear |
| The perspective is **global** | per-location calibration is possible via `trav persp depth`, but nothing location-specific was built |
| Foreground occlusion | **still unimplemented.** The Traveler draws in front of everything |
| One character | two at different scales are host-tested, never run |
| Foot sliding under perspective | should improve with distance; **unverified** |
| A far-to-near route cannot avoid the bridge's animated rectangle | the bridge is the only crossing |

---

## 8. What is deliberately absent

No 3D engine, no perspective camera. No additional inhabitants. No birds or
butterflies. No weather or seasons. No NPC simulation. No change to the approved
character artwork or the approved environment. No final Candidate B selection.
No M1-B.

---

## 9. The three outstanding validations, recorded separately

As §15 requires, these are tracked apart and none supersedes another:

| | Status |
|---|---|
| **E06-B.1 shared moving-object renderer** | **OPEN.** `M1A_E06B1_PHYSICAL_VALIDATION.md`. Never run on hardware, and everything below is built on it |
| **CH02 Traveler pilot** | **OPEN.** `M1A_CH02_PHYSICAL_VALIDATION.md`. The owner reports the initial impression as *mostly satisfactory* with the fixed-size objection this build answers — **not acceptance** |
| **CH02-P2 perspective** | **OPEN.** This document |

Also outstanding: the fourteen-element quantitative capture (partial only), the
E06-C bird archive delivery, and foreground occlusion.

---

## 10. Reproducing the build

```bash
scripts/verify_deps.sh
scripts/run_tests.sh --asan
scripts/build_firmware.sh
scripts/check_memory.py
scripts/package_release.sh
scripts/verify_reproducible.sh
```

Diagram and calibration regeneration, read-only on the artwork:

```bash
python3 -I tools/ch02_survey.py
python3 -I tools/ch02_diagrams.py
python3 -I tools/ch02_perspective_diagrams.py
```

---

## 11. The packaged artifact

| | |
|---|---|
| `lumen-m0.uf2` size | **4,221,440 bytes** |
| `lumen-m0.uf2` SHA-256 | **`79cd8f7669ef31142b7ec68ab64e1f59479612ff8ce44d33174ac133c2b38afd`** |
| Build commit | **`c617d09b1ed7c3d9f0f9a5108e3ddf0361e16a9b`** |
| Branch | `ch02-traveler-pilot` |
| Preserved | `/home/paulcoh/workplace/lumen/art-archives/lumen-m0-v0.2.9-m1a-ch02-perspective.uf2` |

**The build commit is one earlier than the commit containing this table**, by
construction: the firmware embeds its own source commit, so a checksum manifest
cannot carry the hash of the commit that carries it. Verify the file you flash
against the checksum here, not against a fresh build at `HEAD`. `CLAUDE.md` §9.

The two earlier pre-releases are preserved alongside it, so all three open
handoffs have a flashable file:

| Handoff | Image |
|---|---|
| E06-B.1 shared renderer | `lumen-m0-v0.2.7-m1a-e06b1.uf2` — **see §12** |
| CH02 Traveler pilot | `lumen-m0-v0.2.8-m1a-ch02.uf2` |
| **CH02-P2 perspective** | **`lumen-m0-v0.2.9-m1a-ch02-perspective.uf2`** |

## 12. The E06-B.1 image

`dist/` holds only the current build, and the E06-B.1 artifact was overwritten
by this branch's packaging runs. Its inputs are all on `main`, so it is
reproducible:

```bash
git checkout main && scripts/package_release.sh
```

The published checksum for it is
`169d6065bfdb7b99e81465a501e7371164efb669bc5e93e75550ad24ef6a6760` —
`docs/milestones/M1A_E06B1_PHYSICAL_VALIDATION.md` §12. It has **not** been
rebuilt and preserved; say the word and I will.

---

**Records:** `docs/art/M1A_CH02_PERSPECTIVE.md` (architecture, calibration,
method comparison), `docs/art/M1A_CH02_PILOT.md`,
`docs/art/M1A_CH02_ARTWORK_PROVENANCE.md`,
`assets/ch02_prep/annotated_depth_calibration_480.png`.
