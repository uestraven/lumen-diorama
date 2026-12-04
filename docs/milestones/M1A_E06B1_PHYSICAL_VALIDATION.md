# Shared Moving-Object Rendering — Physical Validation

**For the owner.** This build adds nothing to Willowbrook's artwork. It adds the
one piece of machinery that had to exist before anything can move across the
scene — and it adds a way to prove that machinery is correct rather than
plausible.

Allow about **75 minutes**, plus a 30-minute soak you can leave running.

> **The shapes you will see moving are not butterflies.** They are deliberately
> garish test patterns — white-edged, hatched, in cyan and magenta — at the two
> sizes the renderer has to handle. They are engineering instruments, not art,
> and no part of this build is a proposal about what wildlife should look like.
>
> **Two things are worth knowing before you start.**
>
> **One.** This is the first LUMEN mode that genuinely paces itself to a frame
> rate. The environment mode never did: it ran free, and the "FPS" it could have
> reported would have been a loop count. §4.8 produces a real application frame
> rate measured against a requested 30, which is the figure the project has been
> missing since M0.
>
> **Two.** Sprites draw **in front of everything**. Foreground occlusion is not
> implemented — a sprite that should pass behind the tree will pass in front of
> it. That is expected, it is documented, and it is not what you are looking
> for.
>
> **Correction.** An earlier version of this document said the fourteen-element
> capture had never been supplied. **It had, in part** — worst update 18,709 µs,
> runtime static 487,040 B, free heap 37,248 B, heap used 0, stack 2,240 B,
> stall recoveries 0, breeze OK. Archived as
> `M1A_E06A_TELEMETRY.md`. §4.2 still asks for a capture, because what is
> missing from that partial record is specific: **the worst dirty area, the
> forced/natural attribution, the three framebuffer-write durations, the beam
> waits, the DMA error count and the skipped-pose counts.** If you do only one
> capture in this session, do that one.

---

## 1. The artifact

| | |
|---|---|
| **Filename** | **`lumen-m0.uf2`** |
| **Size** | **4,060,160 bytes** |
| **SHA-256** | **`169d6065bfdb7b99e81465a501e7371164efb669bc5e93e75550ad24ef6a6760`** |
| **Build commit** | **`0ec17087fbd4866c361ebd65fdf4a3485c447efa`** |
| Release tag | `v0.2.7-m1a-e06b1` — **pre-release, physical validation pending** |
| Toolchain | arm-none-eabi-gcc 14.2.1, Pico SDK 2.3.1, rp2350-arm-s, 150 MHz, **not overclocked** |

| | Bytes | Share |
|---|---|---|
| **Static SRAM** | **491,344** | 93.72% |
| of which framebuffer | 460,800 | |
| **Free (heap + margin)** | **32,944** | |
| Reserve required | 16,384 | **PRESERVED**, 16,560 B spare |
| **SRAM for artwork** | **0** | flash is memory-mapped and read in place |
| Diagnostic sprite data, in flash | 12,976 | 0.08% of 16 MB |

Static SRAM grew **2,264 B** against E06-A's 489,080. Itemised in
`M1A_E06B1_INTEGRATION.md` §4 from the link map: the 16-slot object pool is
1,484 B of it, the shared scene description 392 B.

**The 14 accepted environmental animations are byte-identical to `v0.2.6`** —
same artwork, same periods, same phase offsets, same sequences, same resting
holds. `v0.2.6-m1a-e06a` and its artifacts remain available and untouched.

---

## 2. Before you start

1. Hold **BOOT**, connect USB-C, release. `RP2350` appears as a drive.
2. Copy `lumen-m0.uf2` onto it. The board reboots on its own.
3. Open the serial console at **115200 8N1**. Any terminal; the port is a USB
   CDC device.
4. **Turn on capture-to-file now.** Four of the checks below ask you to paste a
   block of text, and one of them is the capture this project has been waiting
   for since E06-A.

Type `help` to see the new command group:

```
scene list                  the twelve scenarios and what each proves
scene <A..L>                select one; selects the paced mode too
scene off                   despawn everything, restore the scenery
scene fps <n>               requested rate, ENFORCED; 0 = unpaced
scene reset                 re-seed and zero the statistics
scene status                the readable report
scene report                compact, capturable, END marker
object | object <slot>      the pool, or one object in full
```

---

## 3. What this build is for

Two defects had to be fixed, and only one of them was obvious.

**The first:** the fourteen environmental elements each write their own
rectangle, which is safe only because no two of those rectangles overlap. The
moment something moves across the scene, two things own one patch of pixels —
and two separate writes to one patch means the panel briefly shows a
half-finished state. That is the blinking you saw in M0-F, arriving by a new
route.

**The second, and the one that is easy to miss:** erasing a moving shape means
repainting the patch it left behind. The old code could only repaint *the
unchanging background* there. So a shape crossing the flowers would leave a
rectangle of **frozen flowers** behind it — stuck at whatever pose they held
when the shape passed — until the flowers next moved, up to six seconds later.

Fixing the first does not fix the second. Both are fixed, by one new composer
that can paint **any** patch of the scene correctly: the background, then every
animation that touches that patch *at the pose it is in right now*, then every
moving shape over it.

**On the host, this is proven exactly.** 508 automated tests compare what the
incremental renderer produces against a complete repaint of the same scene,
pixel for pixel, after every single step — including a 180-step random walk of
spawns, despawns, movement and pose changes. A deliberate reproduction of the
old broken behaviour is included and the comparison catches it, so the test is
known to be capable of failing.

**What the host cannot tell us** is anything about this panel, this timing, the
beam-synchronised write, or whether the board stays up. That is this session.

---

## 4. The checks

### 4.1 The environment is unchanged — the control

```
scene off
env on
```

Watch for **two minutes**. This is the fourteen-element environment you accepted
on 2026-12-04, running through the new shared commit path.

- [ ] The water, smoke, willow, flowers and the passing breeze look exactly as
      they did.
- [ ] No flicker anywhere in stationary scenery.
- [ ] The gust still travels outward from the trunk: lower foliage, then main,
      then tip.

**If anything here looks different from the build you accepted, stop and say
so.** Everything below assumes this check passed.

### 4.2 The capture this project is missing — please do this one

Still in the state from 4.1, after it has run **at least five minutes**:

```
env brief
```

Paste the **whole block**, from the `ENVBRIEF` line to the terminating `END`.

- [ ] The block ends with `END` on its own line.
- [ ] Pasted in full.

> **Why this matters more than it looks.** There are two quantitative hardware
> records — a **complete twelve**-element session (`M1A_E05_TELEMETRY.md`) and a
> **partial fourteen**-element one (`M1A_E06A_TELEMETRY.md`) — and neither
> amounts to complete quantitative acceptance of the current scene.
>
> What the partial record already settles: **18,709 µs worst update** (56.1% of
> the 33,333 µs period at 30 FPS, though environment mode does not pace itself),
> **2,240 B stack high-water unchanged from twelve elements**, **0 heap used**,
> **0 stall recoveries**, breeze coordination **OK**, and runtime static
> accounting agreeing with the linker map to exactly the documented 2,040 B.
>
> What it does **not** contain is the list in §2 of that record — most
> importantly the **worst dirty area** and the **forced/natural split** that
> would let a worst case be attributed rather than merely recorded. `env brief`
> prints all of it in one block.
>
> There is one new line in it this time:
> `shared pre N post N obj N px N lim 64 ovf 0 ndj 0`. With nothing moving,
> `pre` and `post` should be equal and `obj` should be `0`.

Also capture, once:

```
memory
```

- [ ] Pasted. The `stack` figure is the one §9 needs.

### 4.3 The control case — a shape over still scenery

```
scene A
```

A small hatched shape drifts left and right across open ground, well clear of
every animated rectangle. Watch for **one minute**.

- [ ] The shape moves smoothly.
- [ ] **No trail.** Nothing is left behind it — no smear, no faint rectangle, no
      edge.
- [ ] The scenery it passes over is unchanged after it has gone.

A trail here would mean the previous position is not being repainted at all,
which is the simplest possible failure.

### 4.4 The defect's own scenario

```
scene B
```

The shape now crosses the **flowers**, which are animating on their own clock.

Watch for **two minutes**, and watch the flowers specifically as the shape
leaves them.

- [ ] The flowers keep moving while the shape is over them.
- [ ] **As the shape moves away, the flowers it uncovers are moving too** — not
      frozen in one pose, not a still rectangle that catches up a second later.
- [ ] No rectangle of any kind is visible around the shape.

> This is the check the whole task exists for. The old code would have left a
> frozen patch of flowers trailing the shape. Look for a patch of stillness, not
> for a wrong colour.

Then:

```
scene C
```

The same thing over the **pool**, whose phase changes every 600 ms — so a frozen
patch would persist longer and be easier to see.

- [ ] Same result: nothing left behind, nothing frozen.

### 4.5 Two animations in one patch, and two shapes in one patch

```
scene D
```

The shape sits across the seam between the middle current and the pool, so it
touches **two** animated rectangles at once.

- [ ] Both animations keep running under and around it.
- [ ] Nothing left behind.

```
scene E
```

Two shapes converge, overlap, and separate. One is on the ground layer, one in
the air layer.

- [ ] While they overlap, the same one is always in front — it does not flicker
      between them or swap.
- [ ] When they separate, neither leaves anything behind.
- [ ] The overlap region does not flash or tear.

### 4.6 Nothing moves, only the pose changes

```
scene F
```

The shape is **stationary**. Only its internal hatch pattern advances.

- [ ] The shape stays exactly still — it does not jitter by a pixel.
- [ ] The hatch advances cleanly.
- [ ] The flowers underneath keep animating normally.

```
scene G
```

Now the shape does not change **at all**. Everything that happens is the flowers
animating underneath it.

- [ ] The shape remains fully drawn and on top, the whole time.
- [ ] It does not blink, flicker or partially disappear as the flowers change
      pose.

> If the shape flickers here, the flowers' own rectangle is being repainted
> without the shape in it — which is the second defect in its other direction.

### 4.7 Appearing, disappearing, edges, pausing

```
scene H
```

Everything changes at once: animations, position and pose. Watch **one minute**.

- [ ] Smooth. No tearing, no trail, no frozen patch.

```
scene I
```

The shape appears, flies for a moment, vanishes, and stays gone for a beat
before reappearing.

- [ ] While it is gone, the flowers look **exactly** as they do with no shape
      present — no ghost, no outline, no rectangle.
- [ ] It reappears cleanly.

```
scene J
```

The shape enters from off the left edge, crosses, and leaves off the right.

- [ ] It is correctly cut off at both edges — half a shape, cleanly.
- [ ] **Nothing appears on the opposite edge.** No wrap-around.
- [ ] Nothing is left at either edge after it has gone.

```
scene K
```

Moving, then held still, then hidden, then shown again, repeating.

- [ ] The held-still phase shows a completely motionless shape.
- [ ] The hidden phase shows the scenery with no trace of it.
- [ ] Each reappearance is clean.

### 4.8 The paced rate — and the FPS figure the project has never had

```
scene A
scene fps 30
scene reset
```

Let it run for **three minutes**, then:

```
scene report
```

Paste the whole block, through `END`.

- [ ] Pasted in full, ending with `END`.

What the figures mean:

| Line | What to look at |
|---|---|
| `paced yes req 30 ach N.NN drawn N.NN` | `ach` is the **achieved application frame rate** — the first genuine one in this project. It should be close to 30. `drawn` is lower, and should be: most steps write nothing because nothing changed |
| `steps N cmt N miss N late Nus` | **`miss` should be 0.** A miss means an update took longer than 33,333 µs |
| `upd last … worst … mean … budget 33333us` | the worst update against the budget, printed side by side |
| `reg … lim 64 ovf 0 ndj 0` | **`ovf` and `ndj` must both be 0** |
| `fbw band … sum … blank 986us` | three durations. `bandfits yes` is the only meaningful comparison; `SUMISNOTCONTAINMENT` is there because the sum is not |

Then compare three workloads in the same session:

```
scene off      → wait 60 s → scene report
scene B        → scene reset → wait 60 s → scene report
scene L        → scene reset → wait 60 s → scene report
```

- [ ] Three blocks pasted.

### 4.9 The stress test — **not** a performance claim

```
scene L
```

Ten inhabitant-sized shapes and two small ones, all moving, over a fully
animating scene.

Watch for **two minutes**.

- [ ] Everything moves. Nothing is invisible that should be visible.
- [ ] No trails.
- [ ] No tearing.
- [ ] When shapes overlap, the one in front is consistent frame to frame.

Then:

```
object
scene report
```

- [ ] Both pasted.
- [ ] `object` lists **12** active slots of 16.
- [ ] `refused 0` in the report.

> **This is an engineering stress test.** It establishes that the machinery holds
> at the object count the project projects. It is **not** a statement about what
> Willowbrook will do, and no number from it should be quoted as one.

### 4.10 The two anchors

```
scene A
object 0
```

- [ ] Pasted.
- [ ] `pivot` and `depth row` are printed on separate lines with different
      meanings — the visual anchor and the depth-sort reference. For this flying
      shape they are **different numbers**, which is the point.

### 4.11 Return to the accepted environment

```
scene off
```

- [ ] Every shape vanishes at once.
- [ ] The scene is indistinguishable from §4.1 — same artwork, same motion, no
      residue anywhere.

This is the check that says the moving-object machinery adds nothing when
nothing is moving.

### 4.12 The 30-minute soak

```
scene L
scene fps 30
scene reset
```

Leave it running **30 minutes**, undisturbed, then:

```
scene report
env brief
memory
status
```

- [ ] Four blocks pasted.
- [ ] No reset occurred — `up` in the reports kept counting.
- [ ] `dmaerr 0`, `stall 0`.
- [ ] `ovf 0`, `ndj 0`.
- [ ] `miss` — note the figure whatever it is.

---

## 5. If something goes wrong

| What you see | What it probably means | What to send |
|---|---|---|
| A frozen rectangle trailing a shape | the restore is not composing the current animation pose | which scenario, and `scene report` |
| A faint rectangle or smear left behind | the previous bounds are not being repainted | which scenario, and `object` |
| A shape blinks as the scenery under it changes | the element's region is being repainted without the sprite | `scene G`, then `scene report` |
| Shapes swap which is in front | the draw order is not stable | `scene E`, then `object` |
| Something appears on the opposite edge | clipping is wrapping | `scene J` |
| `ovf` non-zero | the dirty list is widening regions and every other figure is inflated | the whole `scene report` |
| `ndj` non-zero | two committed regions overlapped — a pixel written twice | the whole `scene report`, and stop |
| A reset or a frozen panel | | `status`, `memory`, and what was running |

**Do not judge pixel correctness by eye alone.** A stale pixel that corrects
itself a fraction of a second later looks like nothing. The host comparison is
what establishes exactness; these checks establish that the exact thing runs on
this panel. If a check feels ambiguous, say it felt ambiguous — that is useful.

---

## 6. What to report

For each check: **PASSED**, **FAILED** or **UNCONFIRMED**, and for anything that
is not a clean pass, what you saw.

Plus the pasted blocks. In order of value to the project:

1. **§4.2 `env brief` and `memory`** — the fourteen-element quantitative
   baseline, still missing.
2. **§4.8 `scene report`** at 30 FPS — the first real application frame rate.
3. **§4.8's three comparison blocks** — `off`, `B`, `L`.
4. §4.12's four soak blocks.
5. §4.9 `object` and §4.10 `object 0`.

---

## 7. What is deliberately absent

| | |
|---|---|
| **Butterflies** | No production wildlife artwork exists. The shapes are test patterns |
| **Behaviour** | Nothing decides where a creature would go. The motion is arithmetic on a step counter |
| **Occlusion** | Not implemented. Sprites draw in front of all scenery, including the tree |
| **Birds, leaves, fish, characters, weather** | Out of scope |
| **A second framebuffer** | Forbidden, and not needed |

---

## 8. Known limitations in this build

| | |
|---|---|
| Sprites render in front of everything | occlusion is unimplemented; the importer can already *carry* a mask, no renderer reads one, and Candidate B supplies none |
| `ObjLayer::kWaterBelow` | declared and unused — drawing beneath an opaque water tile needs a mask-restricted draw that does not exist |
| The 2,624 B stack figure | a projection from 2,240 B plus 384 B. §4.2's `memory` replaces it with a measurement |
| Blanking containment | not claimed, and not claimable from a duration comparison |
| Scenario L | a stress test, not a performance claim |

---

## 9. Outstanding after this session, whatever it finds

| | |
|---|---|
| Foreground occlusion | needs artwork and a renderer path |
| Production wildlife artwork and behaviour | not authorised yet |
| The resolution-strategy selection | the owner's |
| M1-B asset architecture | not started |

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

`package_release.sh` always rebuilds from scratch and refuses to package an
image whose embedded commit differs from `HEAD`, so the published checksum is
one a clean rebuild reproduces.

---

## 11. The packaged artifact

| | |
|---|---|
| `lumen-m0.uf2` size | **4,060,160 bytes** |
| `lumen-m0.uf2` SHA-256 | **`169d6065bfdb7b99e81465a501e7371164efb669bc5e93e75550ad24ef6a6760`** |
| Build commit | **`0ec17087fbd4866c361ebd65fdf4a3485c447efa`** |

**The build commit is one earlier than the commit containing this table**, and
that offset is expected: the firmware embeds its own source commit, so a
checksum manifest cannot contain the hash of the commit that carries it.
Rebuilding at any later commit produces a different — and equally correct —
image. `dist/SHA256SUMS.txt` describes the artifact built from the commit named
above, which is the one in `dist/lumen-m0.uf2`. Verify the file you flash
against the checksum here, not against a fresh build at `HEAD`.

---

**Record of this task:** `docs/milestones/M1A_E06B1_INTEGRATION.md`.
