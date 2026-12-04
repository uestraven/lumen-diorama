# CH02 Traveler Pilot — Physical Validation

**For the owner.** The first inhabitant of Willowbrook walks.

Allow about **70 minutes**, plus a 30-minute soak you can leave running.

> **Read these three things first.**
>
> **One. This build is on a branch, and it does not replace the outstanding
> work.** The shared moving-object renderer underneath it has still never run on
> hardware. If you have time for only one session, do
> `M1A_E06B1_PHYSICAL_VALIDATION.md` instead — the Traveler is built on that
> foundation, and a defect in either would be hard to tell from a defect in the
> other. The synthetic `scene A`..`scene L` diagnostics are all still here.
>
> **Two. The Traveler draws in front of everything.** Foreground occlusion is
> not implemented. Both routes avoid occluders, so you should not see it — but if
> the character ever appears on top of something it should be behind, that is
> expected and documented, not a defect.
>
> **Three. Foot sliding is not zero, and §4.5 is where you judge it.** The
> measured residual at the supplied stride is **0.625 px per frame**. The
> artwork implies a stride of 32–38 px per cycle against the projected 40, so if
> the feet look as though they are skating, `trav stride right 35` and
> `trav stride left 35` is the first thing to try. **It changes no artwork.**

---

## 1. The artifact

| | |
|---|---|
| **Filename** | **`lumen-m0.uf2`** |
| **Size** | **4,198,400 bytes** |
| **SHA-256** | **`cf71554e780c218c0b5cbef37cc45947bdc951b2ece6ffecadc8657febf6961c`** |
| **Build commit** | **`eba13d1fa8eacaeb98d7d851968eddd83f9216d5`** |
| Branch | `ch02-traveler-pilot` |
| Release tag | `v0.2.8-m1a-ch02` — **pre-release, physical validation pending** |
| Toolchain | arm-none-eabi-gcc 14.2.1, Pico SDK 2.3.1, rp2350-arm-s, 150 MHz, **not overclocked** |

| | Bytes | Share |
|---|---|---|
| **Static SRAM** | **493,376** | 94.11% |
| of which framebuffer | 460,800 | |
| **Free (heap + margin)** | **30,912** | |
| Reserve required | 16,384 | **PRESERVED**, 14,528 B spare |
| **SRAM for artwork** | **0** | flash is memory-mapped and read in place |
| Flash, all assets | **1,377,232** | **8.21%** of 16 MB |
| of which the Traveler atlas | **55,296** | 0.33% |

Static SRAM grew **2,032 B** against the E06-B.1 build: the `CharacterWalk`
state, the route tables and the pilot's statistics.

**The fourteen accepted environmental animations are byte-identical** — every
pre-existing asset record matches the previous build in metadata and payload,
and the blob grew by exactly the Traveler's 55,296 bytes.

---

## 2. Before you start

1. Hold **BOOT**, connect USB-C, release. `RP2350` appears as a drive.
2. Copy `lumen-m0.uf2` onto it. The board reboots on its own.
3. Serial console at **115200 8N1**.
4. **Turn on capture-to-file now.** Four checks ask you to paste a block.

```
trav A                      4 directions, clear of animated rectangles
trav B                      sprite over the flowers and pool
trav off                    remove the Traveler, restore the scene
trav fps <n>                requested rate, ENFORCED; 0 = unpaced
trav cycle <ms>             walk cycle, approved reference 1200
trav stride <dir> <px>      per-cycle stride; artwork implies 32-38
trav hyst <px>              ground before the facing turns
trav defaults               back to 1200 ms and 14/40/40/12
trav reset                  re-seed and zero the statistics
trav status | trav report   readable | capturable, END marker
```

`<dir>` is `down`, `left`, `right` or `up`.

---

## 3. What this build adds

One production character, 36 approved frames, walking a verified route through
the scene you already accepted — drawn by the **same** renderer the environment
uses, not a second one.

Three things were needed to get there:

**The compositor could not draw this artwork at all.** It always took column 0
of a sprite sheet, so a character facing left would have rendered facing down.
One field fixed it.

**The walk cycle advances on distance, not time.** The character moves a stride
and the gait moves a frame, so stopping mid-step freezes mid-step instead of
pedalling on the spot, and walking slower makes the legs move slower rather than
skating.

**The strides differ per direction** — 14 down, 40 left and right, 12 up —
so that one 1,200 ms cycle is one gait cycle whichever way the character walks.
Vertical movement is foreshortened, so it covers less ground at the same cadence.

---

## 4. The checks

### 4.1 The environment is unchanged — the control

```
trav off
env on
```

Watch **two minutes**. This is the fourteen-element environment you accepted.

- [ ] Water, smoke, willow, flowers and the passing breeze look exactly as they did.
- [ ] No flicker in stationary scenery.
- [ ] The gust still travels outward from the trunk.

**If anything differs from the build you accepted, stop and say so.**

### 4.2 The capture still missing from the project

After it has run **five minutes**:

```
env brief
memory
```

Paste both in full; `env brief` ends with `END`.

- [ ] Pasted.

> Still the highest-value capture in the project: the fourteen-element
> environment has only a **partial** quantitative record. This build changes
> none of its timings, so the figures remain comparable.

### 4.3 Does the character look right?

```
trav A
trav fps 30
```

Let it walk a full circuit (about 10 s), then **stop and look at it**.

- [ ] It reads as a person at native size.
- [ ] Its **scale** suits the scene — not a giant, not a doll.
- [ ] It is recognisably the same character in all four directions.
- [ ] Facing **down** (towards you) and **up** (away) both read correctly.
- [ ] The colours sit in the scene rather than on top of it.

### 4.4 Walking cadence

Watch **two minutes**.

- [ ] The walk reads as walking, not marching or gliding.
- [ ] Cadence looks the same in all four directions, even though the character
      covers less ground vertically. **That is intended.**
- [ ] No stutter, no hesitation, no sudden jumps in position.

### 4.5 Foot sliding — the judgement call

Watch the **feet** specifically, during the left and right segments.

- [ ] Do the planted feet appear to slide forward along the ground?

Then try the artwork's own implied stride:

```
trav stride left 35
trav stride right 35
```

- [ ] Better, worse, or no different?

And deliberately make it bad, so you know what you are looking for:

```
trav stride left 64
trav stride right 64
```

- [ ] Sliding should now be obvious. If it is **not**, say so — that would mean
      the effect is below the panel's visible threshold, which is itself useful.

```
trav defaults
```

> **What the measurements say.** A planted foot is drawn at a fixed pixel for
> one frame, so it slides by `stride / 8` unless the artist draws it sweeping
> backward — which this artist did, at **4.375 px per frame**. At the projected
> 40 px stride the body advances 5.0 px per frame, leaving **0.625 px of
> residual slide**; a 35 px stride takes it to about zero. **Zero is not
> achievable** with discrete native-resolution frames, and nothing here claims
> it is.

### 4.6 Direction changes and idling

Still on `trav A`:

- [ ] Each turn is clean — the sprite changes facing once, not twice.
- [ ] No flicker between two facings at a corner.
- [ ] The pause at each corner settles into a still idle pose.
- [ ] The idle pose looks natural, not like a dropped frame.
- [ ] Starting again looks like starting, not like a jump.

Try the turn threshold:

```
trav hyst 0
```

- [ ] With hysteresis off, do corners now flicker between facings? (Diagonal
      segments are where it would show.)

```
trav hyst 3
```

### 4.7 The route

- [ ] The character stays on ground that **looks like** ground — path, not
      water, not flower bed, not roof.
- [ ] It never walks into or through a building, fence or tree.
- [ ] It never leaves the panel.

> **This is the check only you can make.** The route was verified against water,
> vegetation and dark structure automatically, but **colour cannot tell a sunlit
> path from a thatched roof** in this artwork — measured, not assumed. So the
> positive judgement that this is walkable ground is yours.

### 4.8 THE COMPOSITOR CHECK — the character over animated scenery

```
trav B
```

The character now walks a garden strip while its **sprite rectangle** passes
over the animated flower bed and the pool reflections. Watch **three minutes**,
and watch the flowers and the pool as the character moves off them.

- [ ] The flowers keep animating while the character is over them.
- [ ] **As the character moves away, the flowers it uncovers are still moving** —
      not frozen in one pose, not a still rectangle that catches up a second later.
- [ ] Same for the pool reflections.
- [ ] No rectangle, smear or outline follows the character.
- [ ] The character stays fully drawn and on top the whole way.

> **This is the check the whole shared-renderer design exists for.** Route A
> cannot reveal this defect, because its sprite never overlaps an animated
> element — which is precisely why Route B exists. The flowers cycle every
> 6,160 ms and the pool every 4,800 ms, so a frozen patch would sit there long
> enough to be unmistakable. **Look for a patch of stillness, not a wrong
> colour.**
>
> It is also the clearest demonstration that the sprite rectangle is not the
> character's footprint: the feet are on the path the whole time while the drawn
> rectangle is over a flower bed.

### 4.9 Removal restores the scene exactly

```
trav off
```

- [ ] The character vanishes at once.
- [ ] The scene is indistinguishable from §4.1 — no residue anywhere.
- [ ] The flowers and pool animate normally.

### 4.10 The paced rate

```
trav A
trav fps 30
trav reset
```

Let it run **three minutes**, then:

```
trav report
```

Paste the whole block, through `END`.

- [ ] Pasted.

| Line | What to look at |
|---|---|
| `paced yes req 30 ach N.NN drawn N.NN` | `ach` is the **achieved application frame rate**. Should be close to 30 |
| `steps … miss N late Nus` | **`miss` should be 0** |
| `upd last … worst … budget 33333us` | worst update against the budget |
| `reg … lim 64 ovf 0 ndj 0` | **`ovf` and `ndj` must both be 0** |
| `fbw band … blank 986us` | `bandfits yes` is the only meaningful comparison |
| `gait adv … skip N` | **`skip` should be 0** at 30 FPS |

Then compare three workloads in one session:

```
trav off  → wait 60 s → trav report
trav A    → trav reset → wait 60 s → trav report
trav B    → trav reset → wait 60 s → trav report
```

- [ ] Three blocks pasted.

Finally, check the rate floors:

- [ ] `ach` ≥ **10** FPS — mandatory minimum.
- [ ] `ach` ≥ **20** FPS — desired minimum.
- [ ] `ach` ≈ **30** FPS — provisional target.

### 4.11 Compatibility with the animated environment

```
trav B
env on
```

Watch **two minutes** with everything running.

- [ ] No tearing anywhere.
- [ ] No shimmer in stationary scenery.
- [ ] No flicker.
- [ ] The character and the environment do not interfere with each other.

### 4.12 The 30-minute soak

```
trav B
trav fps 30
trav reset
```

Leave **30 minutes**, undisturbed, then:

```
trav report
env brief
memory
status
```

- [ ] Four blocks pasted.
- [ ] No reset — `up` kept counting.
- [ ] `dmaerr 0`, `stall 0`.
- [ ] `ovf 0`, `ndj 0`.
- [ ] `miss` — note it whatever it is.
- [ ] The character is still walking its route correctly.

---

## 5. If something goes wrong

| What you see | Probable cause | Send |
|---|---|---|
| The character faces the wrong way | atlas column selection | `trav status` |
| A frozen patch of flowers or pool behind it | the animated restore | `trav B`, then `trav report` |
| A smear or rectangle trailing it | previous bounds | which route, and `trav report` |
| Feet skating badly | stride calibration | try `trav stride … 35`, then say which looked better |
| Facing flickers at a corner | hysteresis | `trav hyst 3`, and `trav status` |
| It walks on water or a roof | the route | where exactly, and `trav status` |
| It appears on top of something it should be behind | **expected** — occlusion is unimplemented | note where, for the occlusion contract |
| Legs pedal while it stands still | the distance-driven phase | `trav report` |
| `miss` non-zero or `ach` below 20 | performance | the whole `trav report` |
| `ovf` or `ndj` non-zero | the dirty list | the whole block, and stop |

**Do not judge pixel correctness by eye alone.** The host comparison establishes
exactness; these checks establish that the exact thing runs on this panel and
looks right. If a check feels ambiguous, say it felt ambiguous.

---

## 6. What to report

**PASSED / FAILED / UNCONFIRMED** per check, plus what you saw for anything that
is not a clean pass. In order of value:

1. **§4.8** — the character over animated scenery.
2. **§4.5** — foot sliding, and which stride looked best.
3. **§4.10** — the paced rate blocks.
4. **§4.2** — `env brief` and `memory`.
5. §4.12 — the soak.
6. §4.3, §4.4, §4.6, §4.7 — appearance, cadence, turns, route.

---

## 7. Known limitations

| | |
|---|---|
| **The shared renderer beneath this is still physically unvalidated** | and this does not supersede it |
| Foreground occlusion | **not implemented.** The Traveler draws in front of everything; both routes avoid occluders |
| Foot sliding | **0.625 px/frame** at the supplied stride. Not zero and not claimable as zero |
| Vertical stride | **not measurable** from the artwork — the travel axis is invisible in the sprite |
| Navigation | **two verified routes only.** No general walkability map, and colour cannot produce one |
| Cadence | the reference speed is 1 part in 10,240 short of exact — 0.0098%, 0.35 s per hour |
| One character | the pool holds 16; a second has never been run |
| Stride projections | **artistic projections, not approved speeds** |

---

## 8. What is deliberately absent

No additional inhabitants. No butterflies and no birds — both paused. No weather
or seasons. No NPC simulation, schedules, tasks or interactions. No changes to
the approved environmental artwork or timings. No final Candidate B selection.
No M1-B.

---

## 9. Outstanding after this session

| | |
|---|---|
| The E06-B.1 shared-renderer validation | still open |
| Foreground occlusion artwork and renderer | `docs/art/M1A_CH02_OCCLUSION_CONTRACT.md` |
| A collision mechanism, so routes need not be hand-verified | not started |
| Stride and cadence approval | yours, after §4.5 |
| Additional inhabitants | not commissioned |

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

Survey and diagram regeneration, both read-only on the artwork:

```bash
python3 -I tools/ch02_survey.py
python3 -I tools/ch02_diagrams.py
```

---

## 11. Host validation

**534 tests, 534 passed, 22,732,131 assertions**, clean under AddressSanitizer
and UndefinedBehaviorSanitizer. `docs/art/M1A_CH02_PILOT.md` §10 maps each §12
requirement to its test.

**None of it establishes anything about this panel, this timing, the
beam-synchronised commit or stability.** That is this session.

---

## 12. The packaged artifact

| | |
|---|---|
| `lumen-m0.uf2` size | **4,198,400 bytes** |
| `lumen-m0.uf2` SHA-256 | **`cf71554e780c218c0b5cbef37cc45947bdc951b2ece6ffecadc8657febf6961c`** |
| Build commit | **`eba13d1fa8eacaeb98d7d851968eddd83f9216d5`** |
| Branch | `ch02-traveler-pilot` |
| Preserved | `/home/paulcoh/workplace/lumen/art-archives/lumen-m0-v0.2.8-m1a-ch02.uf2` |

**The build commit is one earlier than the commit containing this table**, by
construction: the firmware embeds its own source commit, so a checksum manifest
cannot carry the hash of the commit that carries it. Verify the file you flash
against the checksum here, not against a fresh build at `HEAD`. `CLAUDE.md` §9.

A copy is kept outside `dist/`, because `scripts/package_release.sh` wipes that
directory on every run — the policy that exists because an archive was lost that
way.

---

**Records:** `docs/art/M1A_CH02_ARTWORK_PROVENANCE.md`,
`docs/art/M1A_CH02_PILOT.md`, `docs/art/M1A_CH02_OCCLUSION_CONTRACT.md`.
