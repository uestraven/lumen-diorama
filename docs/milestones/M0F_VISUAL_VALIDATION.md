# M0-F Visual Validation, Round 1 — Windows 11 + PuTTY

> **COMPLETED. The owner ran this round and returned results; they are recorded
> in §15 below and supersede every PENDING marker in this document. Round 2 is
> `M0F_VISUAL_VALIDATION_2.md`.**
>
> Kept unchanged apart from this header and §15, because it is the record of
> what was asked and what was answered.

**For the owner. You already have the board working — this is about how it
*looks*.**

Allow about **35 minutes**. You will step through seven controlled test modes,
each of which stays on screen until you change it, and record what you see.

> **What we think is going on.** Two things, and the bigger one is our own
> doing. D06 — the scene you were watching — deliberately ramps a global
> day/night brightness multiplier between **16 % and 100 % every 40 seconds**,
> and it redraws the *entire* screen while the panel is in the middle of
> displaying it. The first explains both the dimness and a slow pulsing; the
> second explains sprites blinking. Full reasoning:
> `docs/milestones/M0F_VISUAL_INVESTIGATION.md`.
>
> These modes have **no** brightness ramp, **no** weather and **no** palette
> animation. If the picture still looks dim or unstable in V01, that tells us
> something quite different, and it is important that you report it.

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

Compare against the checksum in the release notes. It must match exactly.

Then:

1. Unplug the board.
2. Hold **BOOT**, plug the USB-C cable in, release **BOOT**.
3. A removable drive appears in Explorer, named `RP2350` or `RPI-RP2`.
4. Drag `lumen-m0.uf2` onto it.
5. The drive disappears on its own and the board reboots — **this is correct.**
   Ignore any Windows warning about a device being removed unexpectedly.

If no drive appears: try a different USB-C cable first (many are charge-only),
then hold **BOOT** and **RESET** together, release **RESET** first, then
**BOOT**.

---

## 2. Connect with PuTTY

1. **Device Manager** → **Ports (COM & LPT)**. Find the new entry — something
   like `USB Serial Device (COM5)`. **Note the number**; it differs per machine
   and per USB port. If several are listed, unplug the board, look again, and
   take whichever disappears.
2. Open **PuTTY**.
3. Connection type: **Serial**.
4. Serial line: **`COM5`** (your number).
5. Speed: anything — **115200** is fine. This is USB CDC; the speed is ignored.
6. Click **Open**.
7. Press **Enter**. You should get a banner.

### Two PuTTY settings worth setting now

- **Window → Lines of scrollback**: raise to **20000**. The `report` output is
  long.
- **Session → Logging**: choose **All session output**, set a file such as
  `C:\Users\<you>\lumen-m0f.log`. This is how you send results back. Set it
  before you start.

**BOARD:**

```
help
```

You should see the command list, including a `CONTROLLED VISUAL DIAGNOSTICS`
section.

---

## 3. The commands you will use

| Command | What it does |
|---|---|
| `visual 1` … `visual 7` | Select mode V01…V07. Stays until you change it. |
| `visual off` | Back to the old D01–D07 cycling |
| `visual status` | Rates, pixel counts, DMA errors |
| `bl 25` / `bl 50` / `bl 75` / `bl 100` | Fixed backlight percentage |
| `fps 10` / `fps 15` / `fps 20` / `fps 0` | Requested update rate; `0` = unpaced |
| `visual vsync on` / `off` | Whether localized writes wait for blanking |
| `report` | Everything |

`visual V01` also works if you prefer.

---

## 4. V01 — static image · **the most important test**

**BOARD:**

```
visual 1
bl 100
```

The screen composes a detailed diorama **once** and then the firmware **never
writes to the framebuffer again**. The panel keeps scanning it out normally.

You should see: grass, a path crossing, a pond, three cottages with doors and
lit windows, chimneys, trees along the top, a thin fence rail, a fine
black-and-white chequered patch top-left, and six saturated colour swatches down
the right edge.

**Stare at it for a full 30 seconds.** Then answer:

| Question | Your answer |
|---|---|
| Is the image **completely stationary**? | |
| Any flicker, shimmer, pulsing or breathing? | |
| Any brightness change over 30 s? | |
| Are pixel edges **crisp**, or soft/smeared? | |
| Does the chequered patch look cleanly chequered, or grey/moiré? | |
| Is the fence rail a clean thin line? | |
| Is it **bright enough** at `bl 100`? | |
| Any bands, lines or corrupted regions? | |

> **This is the decisive measurement.** If V01 is perfectly stable, the panel and
> scanout engine are fine and the problem is entirely in how we draw. If V01
> flickers, the cause is something else entirely and we need to know immediately.

**Photograph it.** Straight on, avoiding your reflection.

---

## 5. V02 — brightness reference

**BOARD:**

```
visual 2
```

Same still image. Now step through brightness **manually** — nothing cycles:

```
bl 25
bl 50
bl 75
bl 100
```

| Setting | Bright enough? | Usable in a lit room? | Notes |
|---|---|---|---|
| `bl 25` | | | |
| `bl 50` | | | |
| `bl 75` | | | |
| `bl 100` | | | |

| Question | Your answer |
|---|---|
| Does brightness **increase** as the number increases? | |
| If it **decreases**, say so — that is an inverted polarity and a one-line fix | |
| Any flicker or buzz at any setting? | |
| Which setting would you want for an ornament on your desk? | |
| At `bl 100` with no software dimming, is the panel still dimmer than you expected? | |

> That last question matters. There is no colour scaling in these modes at all,
> so if it still looks dim at 100 %, the remaining candidate is the panel's own
> initialisation — and the next step would be asking Waveshare, not guessing.

---

## 6. V03 — identical full-frame redraw · **the decisive comparison**

**BOARD:**

```
visual 3
bl 100
```

**Exactly the same picture as V01.** The only difference: the firmware now
redraws the entire screen, continuously, with **identical content**. Nothing in
the image is changing.

| Question | Your answer |
|---|---|
| Does it still look **as stable as V01**? | |
| Any flashing, banding or shimmer that was not in V01? | |
| Does it look dimmer or different from V01? | |
| Describe any difference, however slight | |

> **This is the experiment.** The picture is byte-for-byte what V01 showed. If
> V03 flashes and V01 did not, then **the act of writing to the framebuffer while
> the panel is reading it** is the cause — not anything changing on screen. That
> would confirm our main hypothesis exactly.

Switch back and forth a couple of times to be sure:

```
visual 1
visual 3
visual 1
```

---

## 7. V04 — full redraw with one moving character

**BOARD:**

```
visual 4
```

Same background, plus one character walking left and right. The whole screen is
redrawn every frame — the old approach.

| Question | Your answer |
|---|---|
| Does the **background** stay stable, or does it flash? | |
| Does the character **blink** or flicker? | |
| Is there a tear line — a horizontal split in the image? | |
| Is motion smooth? | |

---

## 8. V05 — the same motion, localized · **the proposed fix**

**BOARD:**

```
visual 5
```

**Identical character, identical speed, identical background.** The only
difference: the firmware now updates **only** the small rectangles around the
character — about **1.3 %** of the screen instead of 100 %.

| Question | Your answer |
|---|---|
| Is the background **completely still** now? | |
| Does the character still blink, or is it steady? | |
| Any tearing? | |
| Does the character leave a **trail or smear** behind it? | |
| Compared with V04, is this better, worse or the same? | |

> A trail would mean background restoration is imperfect. We test that
> exhaustively in software, but only the panel can confirm it.

**Then try turning the scanout synchronisation off and on:**

```
visual vsync off
visual vsync on
```

| Question | Your answer |
|---|---|
| Any visible difference with `vsync off`? | |

Flip between V04 and V05 a few times — that A/B is the clearest evidence:

```
visual 4
visual 5
```

---

## 9. V06 — controlled frame pacing

**BOARD:**

```
visual 6
fps 10
```

Wait 20 seconds, then:

```
visual status
```

Record the **application rate**. Repeat for 15 and 20:

```
fps 15
visual status
fps 20
visual status
```

| Requested | Achieved (from `visual status`) | Motion smooth? | Any flashing? |
|---|---|---|---|
| 10 FPS | | | |
| 15 FPS | | | |
| 20 FPS | | | |

| Question | Your answer |
|---|---|
| Which rate looks best for a calm ornament? | |
| Does a higher rate look better, or just faster? | |

> `visual status` reports the **application rate** and the **LCD refresh rate**
> separately. They are different numbers and both are correct — the panel always
> refreshes about 61.6 times a second no matter how often we update it.

---

## 10. V07 — environmental animation · **the intended look**

**BOARD:**

```
visual 7
fps 15
bl 80
```

Three characters walking, a shimmering pond, and smoke rising from a chimney.
Everything else is perfectly still. No weather, no brightness ramp.

**Watch for a full minute.**

| Question | Your answer |
|---|---|
| Do all the stationary parts stay **completely still**? | |
| Do the three characters move without blinking? | |
| Does the pond shimmer **only in the pond**? | |
| Does the smoke animate only above the chimney? | |
| Any full-screen flashing? | |
| Any tearing? | |
| **Does this look like a calm, living diorama you would want on your desk?** | |
| What still bothers you, if anything? | |

> That last pair is the real acceptance test. Everything else is diagnostics.

**Photograph it, and record a short video if you can.**

Then capture the numbers:

```
visual status
memory
report
```

---

## 11. Visual comparison checklist

Fill in the comparison — this is the most useful single artefact you can return.

| | V01 static | V03 full redraw, no change | V04 full redraw + sprite | V05 localized + sprite | V07 environment |
|---|---|---|---|---|---|
| Background completely still? | | | | | |
| Any flicker or pulsing? | | | | | |
| Any full-screen flashing? | | | | | |
| Tear line visible? | | | | | |
| Sprite blinks? | n/a | n/a | | | |
| Sprite leaves a trail? | n/a | n/a | | | |
| Pixel edges crisp? | | | | | |
| Brightness steady? | | | | | |
| Acceptable for an ornament? | | | | | |

### The three comparisons that decide the outcome

| Compare | If they look the same | If they differ |
|---|---|---|
| **V01 vs V03** | Writing during scanout is *not* the problem — look elsewhere | **Confirms our main hypothesis.** Writing during scanout is the cause. |
| **V04 vs V05** | Localized updates did not help; we need a different approach | **Confirms the fix works.** |
| **V01 vs V07** | The intended design is as stable as a frozen image — the goal | Tells us what still needs work |

---

## 12. Final checks

```
visual status
```

| Check | Expected | Your result |
|---|---|---|
| `dma errors` | 0 | |
| `stall recoveries` | 0 | |
| `measured refresh` | ~61.58 Hz | |

```
memory
```

| Check | Expected | Your result |
|---|---|---|
| `heap region` | ~51,368 bytes | |
| `core0 stack usable` | 8192 bytes | |
| `core0 stack high water` | well under 8192 | |

> Do **not** run `memory probe` until you have recorded the above. It
> permanently raises the heap usage figure — the command warns you and shows how
> far it moved things. Rebooting resets it.

---

## 13. Acceptance criteria

**Nothing below is marked passed. Only you can mark it, and only from what you
actually see.**

### Static image (V01 / V02)

| # | Criterion | Status |
|---|---|---|
| S1 | Appears stationary | **PENDING** |
| S2 | No perceptible unintended flicker | **PENDING** |
| S3 | No unintended brightness changes | **PENDING** |
| S4 | Crisp pixel boundaries | **PENDING** |
| S5 | Satisfactory brightness at a safe backlight setting | **PENDING** |

### Animated scene (V05 / V07)

| # | Criterion | Status |
|---|---|---|
| A1 | Stationary background preserved | **PENDING** |
| A2 | No objectionable screen tearing | **PENDING** |
| A3 | No objectionable full-screen flashing | **PENDING** |
| A4 | Localized animations display consistently | **PENDING** |
| A5 | At least 10 application FPS | **PENDING** |
| A6 | No DMA errors or stall recoveries | **PENDING** |

20 FPS remains the desired target. **Visual stability is not to be traded for
FPS** — if a lower rate looks better, say so and we will take the lower rate.

---

## 14. Sending results back

Please return:

1. **This file**, with every answer and status filled in
2. **The §11 comparison table** — the single most useful item
3. **The PuTTY log** (`C:\Users\<you>\lumen-m0f.log`)
4. **Photographs** of V01, V02 at 25 % and 100 %, V05 and V07
5. **A video of V04 and V05** if you can — the difference between them is the
   whole question, and it is hard to catch in a still
6. **Your plain opinion.** "V07 looks right but the pond is distracting" is more
   useful than any measurement.

### If something is worse than before

Say so. It is entirely possible that localized updates introduce an artefact we
have not predicted — a seam, a trail, a region that does not refresh. That is
exactly what this round is for, and finding it now is the point.

---

## 15. Results as returned by the owner

Recorded verbatim in substance. These supersede the PENDING markers above.

| Mode | Result |
|---|---|
| V01 static | Stable, with **slight fine shimmering** |
| V02 brightness | Stable, with slight fine shimmering |
| V03 identical full redraw | **Visible flickering** |
| V04 full redraw + sprite | **Visible flickering** |
| V05 localized | **Stable** |
| V06 localized, paced | **Stable up to 60 FPS application rate** |
| V07 environment | **Each character visibly blinks several times per second** |

On the shimmer:

- Resembles fine shimmering across the entire image — **not** moving bands and
  **not** geometric distortion.
- **Unaffected by backlight brightness.**
- **Not visible** on the solid white, red, green or blue diagnostic screens.

Measurements returned:

| Quantity | Value |
|---|---|
| D06 representative workload | 18.62 FPS |
| Localized diagnostic workload | 60.00 FPS |
| Mean localized update time | 9,358 µs |
| Pixels in the last update | 3,072 |
| LCD refresh rate | ~61.58 Hz |
| DMA errors | 0 |
| Scanout stall recoveries | 0 |
| Free heap | 51,092 B |

### What this established

**The V01-versus-V03 comparison came out as predicted.** The two display a
byte-identical picture and differ only in whether the firmware keeps writing it;
V01 was stable and V03 flickered. That confirms the round-1 hypothesis: writing
a full frame into the framebuffer while the panel is scanning it out is what
produced the flashing in D06. V05 being stable confirms that localized updates
address it for a single sprite.

**V07 did not follow.** Three characters plus animated water and smoke blinked,
and a localized update is supposed to be the fix. That is a second, narrower
defect in the update path, investigated in `M0F_BLINK_INVESTIGATION.md`.

**The shimmer was not predicted at all**, and the three properties above rule
out the renderer, the backlight and palette scaling. It is investigated as a
separate problem in `M0F_SHIMMER_INVESTIGATION.md`.

### Acceptance criteria, as resolved by this round

| # | Criterion | Outcome |
|---|---|---|
| S1 | Appears stationary | met, with the shimmer noted |
| S2 | No perceptible unintended flicker | **NOT MET** — the shimmer |
| S3 | No unintended brightness changes | met |
| S4 | Crisp pixel boundaries | met |
| S5 | Satisfactory brightness at a safe backlight setting | met |
| A1 | Stationary background preserved | met in V05, **not in V07** |
| A2 | No objectionable screen tearing | met |
| A3 | No objectionable full-screen flashing | met in V05/V06, **not in V03/V04** |
| A4 | Localized animations display consistently | **NOT MET** — V07 |
| A5 | At least 10 application FPS | met — 60.00 |
| A6 | No DMA errors or stall recoveries | met — 0 and 0 |

M0-F remains open on S2 and A4.
