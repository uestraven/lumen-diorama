# M0-F Visual Validation, Round 2 — Windows 11 + PuTTY

> **PARTLY COMPLETED. The owner returned the §8 pattern sweep; those results are
> recorded in §14 below and supersede the PENDING markers for C1–C3. Part A (the
> blink A/B and the isolation sweep), §7 (`fbhash`) and §9–§10 (load and pad
> drive) were NOT returned and remain outstanding — they are carried into
> `M0F_VISUAL_VALIDATION_3.md`.**

**For the owner. Your round-1 results split the problem cleanly in two, and this
round tests each half separately.**

What you found:

| | |
|---|---|
| V01, V02 | stable, with a slight fine shimmer |
| V03, V04 | visible flickering |
| V05, V06 | stable, up to 60 FPS |
| V07 | **each character blinks several times a second** |
| The shimmer | fine, across the whole image, unaffected by brightness, absent on solid colours |

Two unrelated defects:

- **Defect A — the blinking.** Our bug. Found, explained, fixed; this round
  checks the fix and asks you to confirm where the defect first appears.
  Reasoning: `M0F_BLINK_INVESTIGATION.md`.
- **Defect B — the shimmer.** **Not** a rendering bug: in V01 the firmware
  writes the framebuffer once and never again, so nothing we draw can be
  responsible. Four candidate causes remain, in the signal path and the panel.
  This round runs an experiment designed to tell them apart. Reasoning:
  `M0F_SHIMMER_INVESTIGATION.md`.

Allow about **50 minutes**: 20 for Part A, 30 for Part B. Part B is the more
valuable half — Defect A we understand, Defect B we do not.

> **One honest warning.** Part B may end with "we cannot fix this from
> firmware". The experiments are designed so that even that answer comes with
> evidence rather than a shrug.

---

## 0. Two kinds of command

| Label | Where you type it |
|---|---|
| **WINDOWS** | PowerShell or Command Prompt on your PC |
| **BOARD** | The PuTTY window connected to the board |

---

## 1. Flash the new firmware

**WINDOWS** — verify the download first:

```powershell
Get-FileHash .\lumen-m0.uf2 -Algorithm SHA256 | Format-List
```

Compare with the checksum in the release notes. It must match exactly.

Then:

1. Unplug the board.
2. Hold **BOOT**, plug the USB-C cable in, release **BOOT**.
3. A removable drive appears, named `RP2350` or `RPI-RP2`.
4. Drag `lumen-m0.uf2` onto it.
5. The drive disappears by itself and the board reboots — **this is correct.**
   Ignore any Windows warning about a device removed unexpectedly.

If no drive appears: try a different USB-C cable first (many are charge-only),
then hold **BOOT** and **RESET** together, release **RESET** first, then
**BOOT**.

---

## 2. Connect with PuTTY

1. **Device Manager** → **Ports (COM & LPT)**. Find the new entry, e.g.
   `USB Serial Device (COM5)`. Note the number — it differs per machine and per
   USB port.
2. **PuTTY** → Connection type **Serial** → Serial line `COM5` → Speed `115200`
   (ignored; this is USB CDC) → **Open**.
3. Press **Enter**. You should get a banner.

### Set these two before you start

- **Window → Lines of scrollback**: **20000**.
- **Session → Logging** → **All session output**, file e.g.
  `C:\Users\<you>\lumen-m0f-r2.log`. **This is how you send the numbers back.**

**BOARD:**

```
help
```

You should see two new sections: `CONTROLLED VISUAL DIAGNOSTICS` and
`SHIMMER INVESTIGATION`.

---

# PART A — the character blinking

## 3. What changed

Localized updates now work differently. Instead of rubbing out the background
under each character and drawing the characters back afterwards, each changed
rectangle is now built **complete** — scenery, water, smoke and characters
together — in a separate buffer, and the finished rectangle is copied onto the
screen in one go. The screen never holds a half-finished state.

Both methods are available, so you can switch between them:

```
visual path staged     the new way (the default)
visual path legacy     the old way, which blinked
```

## 4. The headline A/B

**BOARD:**

```
visual 7
bl 100
fps 20
visual path legacy
```

Watch for 30 seconds. Then:

```
visual path staged
```

Watch for 30 seconds. Then switch back and forth a few times.

| Question | Your answer |
|---|---|
| On **legacy**, do the characters blink as before? | |
| On **staged**, do they stop blinking? | |
| On **staged**, does anything *else* look wrong — a seam, a trail, a flicker in the pond? | |
| Is the stationary scenery completely still on staged? | |
| Any tear line — a horizontal split across the image? | |
| Which would you rather look at? | |

> If staged still blinks, the cause is **not** the update order and we need to
> know that immediately — it would mean this whole analysis is wrong.

**Photograph or video both if you can.** A video of legacy then staged is the
single most useful artefact from Part A.

## 5. The isolation sweep — where does it first break?

Eight workloads, each adding one element. Brightness, frame rate, artwork and
movement speed are identical in all of them.

**BOARD:**

```
visual iso
```

prints the list. Then run each one on **legacy** first:

```
visual path legacy
visual iso 1
```

Watch each for **20 seconds** and record. Then repeat the whole sweep on
`visual path staged`.

| # | Workload | Legacy: blinking? | Staged: blinking? |
|---|---|---|---|
| 1 | 1 character | | |
| 2 | 3 characters, separate rows | | |
| 3 | 3 characters, crossing paths | | |
| 4 | animated pond only | | |
| 5 | chimney smoke only | | |
| 6 | 3 characters + pond | | |
| 7 | 3 characters + smoke | | |
| 8 | everything (V07) | | |

> **The number that matters is the first row where legacy misbehaves.** Our
> prediction: 1–5 clean, 6 and 7 start to show it, 8 worst. If something
> different happens — especially if 2 blinks with no environment animation at
> all — say so, because it means the window is longer than we think.

For workload 3, also note:

| Question | Your answer |
|---|---|
| When two characters walk through each other, does one pass cleanly in front? | |
| Any flicker where they overlap? | |

## 6. The numbers

**BOARD:**

```
visual iso 8
visual path staged
fps 20
```

Wait 30 seconds, then:

```
visual status
```

Copy the whole block into your notes. The important lines:

| Line | Expected | Your result |
|---|---|---|
| `application rate` | about 20 FPS | |
| `measured refresh` | about 61.58 Hz | |
| `of which framebuffer write` | a few hundred µs at most | |
| `framebuffer write, worst` | | |
| `blanking interval available` | 925 µs | |
| `worst write fits in blanking` | **yes** | |
| `dirty regions last update` | 1 to 5 | |
| `dma errors` | 0 | |
| `stall recoveries` | 0 | |
| `beam waits` | any number is fine | |

> **`worst write fits in blanking` is the measurement this round was built to
> get.** Round 1 reported a single 9,358 µs figure for the whole update, most of
> which turned out to be time spent *waiting* and writing nothing. The firmware
> now separates the two, so if it says `NO`, we finally know by how much.

Then repeat at other rates and record what looks best:

```
fps 10
visual status
fps 15
visual status
fps 30
visual status
```

| Requested | Achieved | Framebuffer write, worst | Looks? |
|---|---|---|---|
| 10 | | | |
| 15 | | | |
| 20 | | | |
| 30 | | | |

**Visual stability matters more than frame rate.** If 15 FPS looks calmer than
30, say so and we will take 15.

Optional, if you have time:

```
visual beam off
visual beam on
```

| Question | Your answer |
|---|---|
| Any difference with `beam off`? | |

---

# PART B — the fine shimmer

**This is the more important half.** Take your time with §8.

## 7. First, prove the image is frozen

**BOARD:**

```
visual 1
bl 100
fbhash
```

Wait **10 seconds**, looking at the screen. Then:

```
fbhash
```

| Check | Your result |
|---|---|
| First CRC-32 value | |
| Second CRC-32 value | |
| `framebuffer since last check` | |
| Was the shimmer visible during those 10 seconds? | |

> If the two values are identical and the screen still shimmered, then the image
> in memory did not change by one bit while you watched it move. **That rules
> out every line of drawing code in the project** and is the single most
> valuable fact you can establish. Please record both values verbatim.

## 8. The pattern sweep

**BOARD:**

```
pat list
```

This prints all 26 patterns with their exact colour values. Select one with its
name, e.g.:

```
pat vstripe1
```

Each is drawn once and held. **Look at each for about 10 seconds.** Rate the
shimmer 0–3:

**0** none · **1** barely · **2** clearly · **3** strong

Work down the table in order — the uniform ones first, so you have a baseline.

| Pattern | What it is | Shimmer 0–3 | Notes |
|---|---|---|---|
| `black` | solid black | | |
| `white` | solid white | | |
| `red` | solid red | | |
| `green` | solid green | | |
| `blue` | solid blue | | |
| `gray25` | uniform 25% gray | | |
| `gray50` | uniform mid gray | | |
| `gray75` | uniform 75% gray | | |
| `teal` | uniform intermediate colour | | |
| `checker1` | 1-pixel chequerboard | | |
| `checker1p` | same, shifted one pixel | | |
| `checker2` | 2-pixel chequerboard | | |
| `checker4` | 4-pixel chequerboard | | |
| **`vstripe1`** | **1-pixel vertical stripes** | | |
| `vstripe2` | 2-pixel vertical | | |
| `vstripe4` | 4-pixel vertical | | |
| **`hstripe1`** | **1-pixel horizontal stripes** | | |
| `hstripe2` | 2-pixel horizontal | | |
| `hstripe4` | 4-pixel horizontal | | |
| `vred1` | 1-pixel vertical red/black | | |
| `vgreen1` | 1-pixel vertical green/black | | |
| `vblue1` | 1-pixel vertical blue/black | | |
| `vredgreen1` | 1-pixel vertical red/green | | |
| `vlow1` | 1-pixel vertical, barely different grays | | |
| `gradient` | smooth gradient | | |
| `texture` | detailed pixel-art texture | | |

### The one comparison that decides it

```
pat vstripe1
pat hstripe1
pat vstripe1
pat hstripe1
```

**Same colours, same contrast, same stripe width. The only difference is
whether the stripes run up-and-down or across.**

| Question | Your answer |
|---|---|
| Does `vstripe1` shimmer? | |
| Does `hstripe1` shimmer? | |
| Which is worse, and by how much? | |

> Vertical stripes make the data lines to the panel change on every single pixel;
> horizontal stripes hold them steady along each row. If vertical shimmers and
> horizontal does not, the cause is in the timing of those data lines, and we
> know what to do next. If both shimmer the same, it is something else and §9
> and §10 will say which.

Also worth noting:

| Question | Your answer |
|---|---|
| Does the shimmer get worse as the stripes get finer (4 → 2 → 1 px)? | |
| Do the uniform grays shimmer at all? | |
| Does `vlow1` (3 lines changing) shimmer less than `vstripe1` (16 changing)? | |
| Does the shimmer have a direction, or a pattern you can describe? | |

## 9. Does processor load affect it?

**BOARD:**

```
pat vstripe1
load off
```

Look for 10 seconds. Then:

```
load on
```

Look for 20 seconds. Then `load off` again, and repeat once.

| Question | Your answer |
|---|---|
| Does `load on` make the shimmer **worse**? | |
| Does anything else change — tearing, a shifted image, horizontal displacement? | |

Then:

```
busprio high
```

| Question | Your answer |
|---|---|
| With `busprio high`, is it better, worse or the same? | |
| With `busprio high` **and** `load on`? | |

Leave it as:

```
load off
busprio default
```

> If load makes it worse, the display is being starved of data and we can fix
> that properly. If load changes nothing, contention is not the cause.

## 10. Does edge speed affect it, and in which direction?

**BOARD:**

```
pat vstripe1
pads drive 4
pads slew slow
```

That is the default. Then try the extremes:

```
pads drive 12
pads slew fast
```

Look for 15 seconds, then:

```
pads drive 2
pads slew slow
```

| Setting | Shimmer 0–3 | Notes |
|---|---|---|
| `drive 4`, `slew slow` (default) | | |
| `drive 12`, `slew fast` | | |
| `drive 8`, `slew fast` | | |
| `drive 2`, `slew slow` | | |

| Question | Your answer |
|---|---|
| Which setting is **best**? | |
| Does more drive make it better or worse? | |

> **The direction is the answer.** Better with more drive means the data is
> arriving too late and we can fix the timing. Worse with more drive means the
> edges are coupling into two panel inputs this board leaves unconnected — which
> we cannot fix in firmware, but at least we would know.

Then put it back and check the detailed scene again with your best setting:

```
pads drive <your best>
visual 1
```

| Question | Your answer |
|---|---|
| With your best pad setting, is the diorama noticeably better? | |
| Is it good enough to live with? | |

## 11. Finally, a look with fresh eyes

```
visual 7
visual path staged
fps 20
bl 80
```

| Question | Your answer |
|---|---|
| Ignoring the shimmer, is this the calm living diorama you wanted? | |
| Is the shimmer something you would notice on your desk, or only when hunting for it? | |
| If we could not improve the shimmer at all, would this still be acceptable? | |
| What bothers you most now? | |

> That third question is a real decision point, and it is yours. Please answer
> it plainly.

---

## 12. Acceptance criteria

**Nothing below is marked passed. Only you can mark it, and only from what you
actually see.**

### Carried over from round 1

| # | Criterion | Round 1 | Now |
|---|---|---|---|
| S1 | Static image appears stationary | met, with shimmer | **PENDING** |
| S2 | No perceptible unintended flicker | **not met** (shimmer) | **PENDING** |
| S3 | No unintended brightness changes | met | **PENDING** |
| S4 | Crisp pixel boundaries | met | **PENDING** |
| S5 | Satisfactory brightness | met | **PENDING** |
| A5 | At least 10 application FPS | met (60) | **PENDING** |
| A6 | No DMA errors or stall recoveries | met (0, 0) | **PENDING** |

### Defect A — V07 must demonstrate

| # | Criterion | Status |
|---|---|---|
| B1 | No perceptible character blinking | **PENDING** |
| B2 | No temporary character disappearance | **PENDING** |
| B3 | No unintended background flashing | **PENDING** |
| B4 | Stable stationary scenery | **PENDING** |
| B5 | Correct overlapping character composition | **PENDING** |
| B6 | Character, water and smoke animate independently | **PENDING** |
| B7 | Satisfactory frame pacing | **PENDING** |

### Defect B — the investigation must establish

| # | Criterion | Status |
|---|---|---|
| C1 | Which static patterns exhibit shimmering | **PENDING** |
| C2 | Which patterns do not | **PENDING** |
| C3 | Whether it depends on spatial frequency, orientation, contrast or colour | **PENDING** |
| C4 | Whether any justified firmware change resolves it | **PENDING** |
| C5 | Any remaining hardware limitation, with evidence | **PENDING** |

20 FPS remains the target. **Visual stability is not to be traded for frame
rate.**

---

## 13. Sending results back

Please return:

1. **This file**, with every table filled in
2. **The §8 pattern table** — the single most useful artefact of the round
3. **The `vstripe1` vs `hstripe1` answer** in §8, and the **direction** answer
   in §10
4. **Both `fbhash` values** from §7
5. **The `visual status` block** from §6
6. **The PuTTY log**
7. **A video of legacy then staged in V07**, if you can
8. **Your answer to the third question in §11**

### If something is worse than before

Say so. The staged path could introduce an artefact we have not predicted — a
seam between bands, a trail, a region that stops refreshing. Finding that now is
the point of the round.

---

## 14. Results as returned by the owner

The §8 pattern sweep, on firmware commit `81c7cfdb92e9`:

| Pattern | Severity |
|---|---|
| `gray25` | none |
| `gray50` | none |
| `gray75` | none |
| `checker1` | moderate |
| `checker1p` | moderate |
| `checker2` | moderate |
| `vstripe1` | moderate |
| `hstripe1` | slight |
| `vstripe2` | **severe** |
| `vstripe4` | **severe** |
| `vred1` | moderate |
| `vgreen1` | moderate |
| `vblue1` | moderate |
| `vredgreen1` | moderate |
| `gradient` | moderate |
| V01 static landscape | slight |

Also confirmed: backlight brightness has no effect; solid white, red, green and
blue are clean; the artefact is visible directly to the eye, not only through a
camera.

### What these resolved

| Criterion | Outcome |
|---|---|
| C1 — which patterns shimmer | **answered**: everything with detail that changes along a row |
| C2 — which do not | **answered**: all uniform fields, including all three grays |
| C3 — dependence on frequency, orientation, contrast, colour | **partly answered**: orientation yes, colour no, spatial frequency **non-monotonically** |
| C4 — whether a firmware change resolves it | **still PENDING** |
| C5 — remaining hardware limitation | **still PENDING** |

### What they changed

- **Panel inversion flicker on mid-tones: refuted.** All three grays clean.
- **Coupling into the undriven `LCD_R0`/`LCD_B0` inputs: weakened.** Severity is
  identical across patterns switching 5, 6, 11 and 16 data lines.
- **Vertical worse than horizontal: confirmed**, which points at per-pixel data
  timing along a row.
- **2- and 4-pixel stripes worse than 1-pixel: unpredicted**, and now the most
  informative single data point. Analysed in `M0F_TIMING_INVESTIGATION.md` §4.

### Not returned, and therefore not assumed anywhere

`fbhash` values, the legacy-versus-staged V07 comparison, the isolation sweep,
and the load, bus-priority and pad-drive experiments. All carried into round 3.
