# M0-F Defect A — Character blinking in the multi-object scene

> **OUTCOME: the owner validated the staged path and reported it "worked
> flawlessly" at 30 FPS, with no objectionable character blinking.** Staged
> complete-region composition and the 11,520-byte bounded staging band are now
> the production baseline and are selected at boot.
>
> Telemetry from that run: 1,827 updates in 60.882 s (30.01 FPS), 3,514 panel
> frames (57.72 Hz), 3 dirty regions and 12 staging bands in the last update,
> 2.00% of the panel updated, **0 DMA errors, 0 stall recoveries**.
>
> The legacy path is retained as a diagnostic (`visual path legacy`) so the
> defect can still be reproduced, and the magnitude question below is partly
> answered: see `M0_CLOSURE_CANDIDATE.md` §2 for what the telemetry does and
> does not establish about the framebuffer-write interval, which was in the
> truncated part of the log.

**Status: the defect was CONFIRMED by construction and by test, and the fix has
now been physically validated by the owner under the reported test conditions.**

Treated as a separate problem from the residual shimmer
(`M0F_SHIMMER_INVESTIGATION.md`). Nothing here assumes that correcting one
corrects the other, and the evidence says they are unrelated: this defect is in
code that writes the framebuffer, and the shimmer is present when nothing
writes to the framebuffer at all.

---

## 1. The evidence

From the owner's physical validation:

| Mode | Workload | Result |
|---|---|---|
| V01 | static, composed once | stable (fine shimmer — defect B) |
| V02 | static, manual backlight | stable (fine shimmer — defect B) |
| V03 | full-frame redraw, identical content | **visible flickering** |
| V04 | full-frame redraw + 1 character | **visible flickering** |
| V05 | localized, 1 character | **stable** |
| V06 | localized, 1 character, paced | **stable to 60 FPS** |
| V07 | localized, 3 characters + pond + smoke | **each character blinks several times a second** |

Retained measurements, unchanged by this round:

| Quantity | Value |
|---|---|
| D06 representative workload | 18.62 FPS |
| V06 localized workload | 60.00 FPS |
| V06 mean update time | 9,358 µs |
| V06 pixels written per update | 3,072 |
| Measured LCD refresh | ~61.58 Hz |
| DMA errors | 0 |
| Scanout stall recoveries | 0 |
| Free heap reported | 51,092 B |
| System clock | 150 MHz, rated |
| Framebuffers | one, native RGB565 |

The V05/V06-versus-V07 contrast is the whole investigation: the same code path,
the same panel, the same frame rate, and one is stable while the other is not.
Whatever is wrong is in what V07 does *extra*.

---

## 2. What the measurement does and does not say

**The 9,358 µs figure is not 9,358 µs of framebuffer writing.** It was measured
around the whole of `visual_tick`, which at that point included
`scanout_wait_vblank`. With `fps 60` requested against a 61.58 Hz panel, that
wait averages roughly half a frame — about 8 ms — so the reported mean is
dominated by time spent writing *nothing*.

That matters because the natural reading of "a 9.358 ms update against a 925 µs
blanking interval" is "the update overruns blanking by 10x", and the figure does
not support it. Nor does it refute it. **The firmware was not measuring the
quantity that matters.**

It is now. `visual status` reports four separate numbers:

```
update total, last            wait + compose + commit
  of which vblank wait        writing nothing
  of which compose            off-screen, invisible to the panel
  of which framebuffer write  EXPOSED to the scanout  <- the one that matters
blanking interval available   925 us
worst write fits in blanking  yes / NO
```

Everything in §4 below should be read as a mechanism that is live *if* the
framebuffer write interval exceeds the blanking interval, and the next round of
physical validation will report that interval as a number rather than an
inference. Estimating it from the host would be worthless: the composition cost
is dominated by flash access patterns and bus contention that no host test
reproduces.

---

## 3. The audit

Every item the brief listed, with what the code actually does.

| Audited | Finding |
|---|---|
| Dirty-region construction | Was implicit: each character's previous rectangle, the pond on a phase change, the smoke column every frame. No merging of any kind. |
| Dirty-region merging | **Absent.** Overlapping rectangles were composed independently, so shared pixels were written more than once per update. |
| Previous and current sprite bounds | Both correct. `mover_rect` is a pure function of time; previous positions were tracked in `g_prev_mover`. |
| Overlapping dirty regions | The previous and current rectangles of one character overlap almost completely — the characters move 5 to 10 logical pixels per *second*, so at 60 updates per second they usually have not moved a whole pixel. Both rectangles were composed anyway. |
| Background restoration | Correct in isolation, and host-tested: a restored region is bit-identical to the same region of a full compose. **This is what made the defect invisible to the old tests.** |
| Character redraw ordering | All characters drawn *after* all background restoration. This is the defect; see §4. |
| Depth sorting | Was absent from the localized path entirely. Irrelevant in the default scene, where the three characters walk on separate rows and can never overlap — which also meant sprite-over-sprite composition was never exercised. Now implemented and tested, with an isolation workload that makes the paths cross. |
| Animation frame validity, transparency | Correct. Frames are in range for all inputs; sprite art stays inside its 16x24 box; the transparent index is honoured. |
| Water animation updates | Confined to the pond, phase-gated, and only recomposed when the phase changes. Correct, and 20,480 physical pixels when it happens — the largest single write in the update. |
| Chimney-smoke updates | Was recomposed **every frame**, whether or not the smoke had changed. Its own frame advances every 300 ms, so most of that work was wasted. |
| Interactions between independently animated objects | **The defect.** See §4. |
| Framebuffer write timing relative to scanout | Writes began at the vertical blanking interrupt when `vsync` was on, which bounds the exposure only if the whole update fits in 925 µs. Unmeasured at the time; now measured. |
| Whether intermediate rendering states become visible | **Yes, by construction.** See §4. |

### Can restoring one object's previous region erase another object?

**Yes.** `compose_background_region` draws the background and nothing else. Any
character inside that rectangle is erased, and nothing in that pass puts it
back.

### Can animated environmental regions overwrite character sprites?

**Yes, for the pond.** Characters 1 and 2 walk on rows 136–160 and 160–184; the
pond covers logical rows 144–208 and columns 144–224. Their paths cross it.

**No, for the smoke, in the shipped scene.** The smoke column of cottage 0 sits
at rows 23–43, and no character's path goes near it. This is a geometric fact
about the diagnostic scene, not a general property — and it meant the test the
brief asked for ("environmental animation overlapping character bounds") would
have been vacuous. The smoking cottage is now selectable so a test can put the
smoke where the characters are; cottage 2's column genuinely covers them, and
that is what the test uses. The shipped V07 still smokes cottage 0.

### Does every modified region contain the complete intended composition?

It did **not**. It does now — that is the fix.

---

## 4. Root cause

### A1 — The update exposes a state in which a character has been erased and not redrawn · CONFIRMED defect, magnitude unmeasured

The old update, in order:

```
1. for each character: recompose the BACKGROUND under its previous rectangle
2. if the water phase changed: recompose the pond        (20,480 px)
3. recompose the smoke column and redraw the smoke
4. for each character: draw it at its new position
```

Between step 1 and step 4 the framebuffer holds a frame with the characters
missing. The scanout DMA is reading the framebuffer continuously — there is no
moment when it is not — so that state is displayed if the beam passes a
character's rows while it lasts.

Why this hurts V07 and not V05:

| | V05 | V07 |
|---|---|---|
| Work between erasing a character and redrawing it | the next statement | two other characters' restores, the pond on phase changes, and the whole smoke column |
| Characters erased per update | 1 | 3 |

The characters move 5 to 10 logical pixels per second, so at 60 updates per
second **each character is erased and redrawn in essentially the same place
roughly sixty times a second**. The probability of the scanout catching that
window scales with its length, and V07's window is longer than V05's by however
long the environment work takes.

The blink rate is consistent with this. The application rate was 60 Hz against a
61.58 Hz panel, so the phase between "the character is erased" and "the beam
reaches the character's rows" drifts at about 1.58 Hz. Each alignment produces a
visible gap. "Several times a second" fits; so does the 3.1 Hz water-phase rate,
which lengthens the window further on the frames where the pond is recomposed.

### A2 — The pond recompose erases the characters that walk through it · CONFIRMED defect, intermittent

Independent of A1 and strictly worse where it applies: step 2 recomposed the
pond as background only, erasing any character standing in it until step 4.

Two corrections to the obvious version of this story, both found by writing the
test rather than by reasoning:

- **Character 0 cannot be affected.** Its row (112–136) does not intersect the
  pond (144–208). Only characters 1 and 2 can be.
- **It takes time to start happening.** At 5 to 10 logical pixels per second,
  character 2 first reaches the pond after about **12 seconds** of animation
  time and character 1 after about **19 seconds**. Before that, A2 cannot occur
  at all.

Since the owner reports *each* character blinking, and from the start,
**A2 cannot be the whole explanation and A1 must be the dominant mechanism.**
The first version of this document asserted A2 as the main cause; the test
`compose_region.includes_characters_that_cross_the_pond` failed at the tick that
story required, which is how the error was found. Both defects are real and both
are fixed by the same change.

### A3 — Wasted work in every update · CONFIRMED, contributory

Three findings, all of which lengthen the window A1 depends on:

1. **The static overlays were not culled.** Restoring a 16x24 character
   footprint ran the fence as 240 individually clipped `put_logical_pixel`
   calls and the chequer patch as 196 more, none of which could write a pixel
   inside that rectangle. Per update, with three characters and the smoke, that
   is on the order of 2,000 clipped calls doing nothing. The overlays are now
   culled against the region first, and the fence rail is drawn as a run rather
   than pixel by pixel.
2. **Water tiles were composed whole and clipped.** A region overlapping two
   water tiles cost 512 clipped per-pixel calls to write a handful. Now
   intersected with the region first.
3. **The smoke column was recomposed every frame** rather than only when its
   frame changed, which is every 300 ms.

### A4 — Overlapping regions were written more than once · CONFIRMED defect

Without merging, a character's previous and current rectangles - which overlap
almost entirely - were each composed in full. Apart from the wasted work, the
second write re-exposes pixels the first had already finished.

---

## 5. What was considered and is not supported

| Hypothesis | Verdict |
|---|---|
| Characters leave the framebuffer because of an animation-frame or transparency bug | **Refuted.** Frame indices are in range for all inputs, sprite art is inside its box, and the composition is bit-identical to a full redraw. Host-tested. |
| Dirty regions miss a rectangle, so a stale character survives | **Refuted** by test, both before and after the change. |
| Depth sorting is wrong, so a character is hidden behind scenery | **Refuted.** The characters are drawn last, over everything. With crossing paths, order is now deterministic and tested. |
| The 9,358 µs update does not fit in the 925 µs blanking interval | **Not established.** The figure is dominated by the vblank wait. The actual write interval was not measured and is now instrumented. |
| The whole scene is being redrawn in V07 | **Refuted.** The pixel count per update is a few thousand, not 230,400. |
| Judder from the 60 Hz application rate beating against the 61.58 Hz panel | **Plausible as a contributor, not as the cause.** A beat produces uneven motion, not a character vanishing. It does explain why a blink from A1 would appear at a low, regular rate. |
| The scanout engine is faulting | **Refuted.** Zero DMA errors and zero stall recoveries — which says the transfers completed and nothing about how the picture looked. |

---

## 6. The fix

### Complete-region composition

A dirty region is now composed **complete**: terrain, water at the current
phase, static overlays, smoke, and every character intersecting it in depth
order. One call, one finished result. `compose_region()` in
`engine/src/still_scene.cpp`.

This removes A2 and A4 outright: no write can erase something it does not also
redraw, and the region is written once.

### Staging, so no intermediate state can be seen

A1 is not fixed by reordering, because any composition done *in* the framebuffer
passes through intermediate states. The region is therefore composed in a
staging buffer, off-screen, where its duration does not matter, and the finished
region is copied in. The framebuffer transitions directly from the old content
to the new content.

```
                      compose (off-screen, duration irrelevant)
  scene state  ───────────────────────────────────►  staging band
                                                          │
                                        one memcpy per row │  ◄── the only
                                                          ▼      exposed step
                                                     framebuffer
```

Bounded by construction: one band, 480 x 12 physical pixels, **11,520 bytes**,
statically allocated. A second full-resolution framebuffer would be 460,800
bytes and is out of scope; this is 2.5% of that. Regions taller than a band are
committed band by band, so the exposed write is at most 11,520 bytes — about
3 µs of copying, against a 925 µs blanking interval.

Memory after the change:

| | Bytes |
|---|---|
| Framebuffer | 460,800 |
| Staging buffer | 11,520 |
| Load generator scratch (diagnostics only) | 1,024 |
| Everything else static | 14,540 |
| **Total static** | **487,884** |
| Free | 36,404 |
| Required reserve | 16,384 |
| **Uncommitted after the reserve** | **20,020** |

### Dirty-region merging

`DirtyList` accumulates rectangles and merges any that overlap, transitively, so
the regions it yields are disjoint. Overflow widens an existing region rather
than dropping one — correctness is preserved, only the work grows, and the
console reports it if it ever happens.

### Scanout-aware commits

With `visual beam on` (the default), a band whose rows the scanout is currently
inside waits for it to pass before being copied. The wait is bounded by the
band's height in line periods — about 388 µs — so a torn band becomes
impossible rather than merely unlikely. `visual beam off` copies immediately,
for comparison.

### What was deliberately not done

- **No second full-resolution framebuffer.** Not needed; not affordable.
- **No change to the panel's registers.** Unrelated to this defect.
- **No overclocking.** 150 MHz, rated.
- **No resolution change.** Native 480x480.
- **The legacy path was kept**, selectable with `visual path legacy`, so the
  defect can be reproduced on demand and the fix compared against it on an
  identical workload. A fix that cannot be turned off cannot be demonstrated.

---

## 7. The isolation experiments

Eight workloads, `visual iso 1` to `visual iso 8`, each adding one element.
Brightness, pacing, artwork and movement timing are identical across all of
them; only the workload changes. Each can be run on either update path.

| # | Workload | What it isolates |
|---|---|---|
| 1 | 1 character | Matches V05, which was stable. The control. |
| 2 | 3 characters, separate rows | More characters, no environment. Paths cannot overlap. |
| 3 | 3 characters, crossing paths | Sprite-over-sprite composition and depth order. |
| 4 | Animated pond only | The environment alone. |
| 5 | Chimney smoke only | The other environment element alone. |
| 6 | 3 characters + pond | A1's window lengthened by the pond; A2 once they reach it. |
| 7 | 3 characters + smoke | A1's window lengthened by the smoke. |
| 8 | Full V07 | Everything. |

**The expected result if A1 is the mechanism:** 1 and 2 stable, 3 stable, 4 and
5 stable, 6 and 7 begin to blink, 8 worst — on the legacy path. On the staged
path, all eight stable.

A different pattern would mean something else is going on, and that is worth
more than a confirmation. In particular: if workload 2 blinks on the legacy path
with no environment animation at all, the window is longer than this analysis
assumes; if workload 8 blinks on the *staged* path, the cause is not the update
order.

---

## 8. Automated verification

`tests/test_dirty.cpp`, `tests/test_staged_update.cpp` — 328 host tests in total
now, 16,138,929 assertions, clean under AddressSanitizer,
UndefinedBehaviorSanitizer and LeakSanitizer.

The two properties that matter:

**Equivalence.** After hundreds of localized updates, with characters crossing
the pond, crossing each other, reversing direction and the environment animating
underneath, the framebuffer is byte-identical to a full compose of the state it
has reached. No residue, no trails, no seams, at five different band heights.

**Atomicity.** After *every individual band copy*, every pixel of the
framebuffer equals either what the previous frame showed or what the next frame
will show — never anything else, and in particular never background where a
character belongs. This is the property the old path violated, and
`atomicity.the_legacy_path_violates_it_which_is_the_defect` demonstrates the
violation rather than merely describing it.

That test also asserts that the legacy path's **finished** frame is correct,
which is precisely why the old tests passed: they compared finished frames, and
the finished frame was never wrong. The defect lived entirely in the states
passed through on the way there.

Also covered: band geometry tiles a region exactly at every height from 1 to 40
rows; `blit_region` writes nothing outside either surface; a staging surface
addresses pixels in scene coordinates; overlapping sprites compose identically
region-by-region and in full; characters entering and leaving the pond leave no
residue; environment animation over a character stays atomic; the pond is dirty
only when its phase changes; and each animated element is actually drawn and
only where it belongs.

### Mutation-tested

Every test above was checked by breaking the code it covers and confirming the
failure:

| Mutation | Caught by |
|---|---|
| `compose_region` omits the characters | 2 tests |
| `compose_region` omits the smoke | 2 tests |
| `compose_region` ignores the clip | 4 tests |
| `collect_dirty` forgets the previous position | 2 tests |
| `collect_dirty` never dirties the pond | 7 tests |
| `DirtyList` merge made non-transitive | 1 test |
| `blit_region` drops the last row | 6 tests |
| Depth order reversed | 1 test |

The "forgets the previous position" mutation **survived the first version of
these tests**, because every equivalence run stepped time by a few tens of
milliseconds and the characters move slowly enough that they had not moved a
whole pixel — so the old and new rectangles were identical and the old one was
never needed. The runs now step coarsely enough that the characters genuinely
travel, and the mutation is caught. A test that cannot fail is worse than no
test, because it is counted as evidence.

### What the tests cannot establish

That the panel no longer blinks. They establish that the framebuffer never
contains a frame with a character missing from it; whether the glass looks right
is a physical observation and only the owner can make it. **Defect A is not
classified as resolved.**

---

## 9. Outstanding

- The framebuffer write interval on hardware, now instrumented, still unknown.
- Whether the staged path is visibly stable in workload 8.
- Whether the beam-aware commit makes any difference, or is unnecessary cost.
- Whether 20 FPS is reachable with the staged path at this workload. Visual
  stability is not to be traded for it.
