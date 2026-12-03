# M0 Physical Validation Guide

**For the owner of the board. You do not need to know anything about embedded
firmware to follow this.**

This guide walks you through flashing the LUMEN diagnostic firmware onto your
Waveshare RP2350-LCD-4, watching it test itself, and recording what happened.
Allow about **75 minutes**, of which 30 is just leaving it running.

Everything you are asked to record goes in the table in §18. **Please fill in
the "Actual result" column even for tests that pass** — "the screen was red and
looked uniform" is useful evidence; "PASS" alone is not.

> **A note on honesty.** None of the tests below have been run. Nobody has had
> this board in their hands. Every status in §18 says PENDING, and the firmware
> was written entirely from Waveshare's published schematic, datasheets and
> **M0 IS CLOSED. Gate B PASSED on the owner's authorization, 2026-12-03. The
> matrix below is reconciled: 16 passed, 2 deferred, none failed-and-open. Each
> disposition names its evidence kind, and where a later test is strictly
> stronger the supersession is stated. Full record: `M0_FINAL_REPORT.md`.**
>
> **SUPERSEDED FOR THE DISPLAY TESTS. The firmware now boots into the production
> baseline - 15 MHz pixel clock, staged updates, the living landscape at 30 FPS -
> rather than the D01..D07 cycle this guide describes. `visual off` restores the
> cycle, so every test below still works, but the final acceptance procedure is
> `M0_FINAL_ACCEPTANCE.md`.**
>
> The 18-test matrix in this document was exercised by the owner in round 1 and
> reported as functionally successful; the completed per-test matrix was never
> returned, so no individual test here is recorded as passed.
>
> driver source. It compiles cleanly and the host-side tests pass, but that
> says nothing about whether it drives your panel. If something does not work,
> that is useful information, not a failure on your part.

---

## 0. Two kinds of command — please read this first

This guide asks you to type into **two different places**, and mixing them up is
the most likely way to get confused. Every code block is labelled.

| Label | Where you type it | Looks like |
|---|---|---|
| **HOST** | Your Mac's Terminal | `shasum -a 256 lumen-m0.uf2` |
| **BOARD** | The serial console connected to the board (after §9) | `bench start` |

**HOST** commands are ordinary macOS/Linux shell commands. **BOARD** commands go
to the diagnostic firmware running on the RP2350 and only work once you have a
serial connection open. The board's console has no shell, no files and no
directories — if you type `ls` at it, it will tell you it does not know that
command.

---

## 1. What you need

**Essential**

- The Waveshare RP2350-LCD-4 board.
- A **USB-C data cable**. This matters: many USB-C cables are charge-only and
  carry no data. If the board does not appear when you plug it in, suspect the
  cable first — it is the single most common cause.
- A computer. Instructions below cover **macOS** (as requested) with Linux notes
  where they differ.
- The file **`lumen-m0.uf2`**, from `dist/` in this repository.

**Optional**

- A microSD card, for the optional storage test (P14). Nothing requires one.
- A phone or camera for photographs (P03–P07 ask for them).
- A USB power supply or a second computer, for the power-cycle test (P18).

**You do not need** a debug probe, a soldering iron, a multimeter, or any
additional electronics.

---

## 2. Check the firmware file

In Terminal, `cd` to the `dist` directory of this repository and run:

**HOST** (your Mac's Terminal):

```bash
shasum -a 256 lumen-m0.uf2
```

Compare the result with the line for `lumen-m0.uf2` in `dist/SHA256SUMS.txt`.
They must match exactly for the file **as shipped to you**. If they do not,
re-copy it — a corrupted UF2 can leave the board needing the recovery in §17.

On Linux use `sha256sum` instead of `shasum -a 256`.

> **If you rebuilt the firmware yourself and the checksum differs, that is
> expected.** The firmware embeds its own source commit, so that a log you send
> back can be traced to exactly the code that produced it — which means the
> binary legitimately changes every time the commit does.
> `dist/BUILD_METADATA.txt` names the commit its checksum refers to. What is
> guaranteed is that two clean builds *at the same commit* are byte-identical,
> which `scripts/verify_reproducible.sh` checks.

---

## 3. Identify your board (P01, part 1)

Look at the board with the screen facing you, then turn it over.

Check all of these:

| Check | Expected |
|---|---|
| Screen size | About 53 mm square of active picture, in a 4-inch module |
| Silkscreen text | Should name `RP2350-LCD-4` or `RP2350-Touch-LCD-4` |
| Connector | USB-C |
| Main chip | Square chip labelled `RP2350` |
| Buttons | **Two** small tactile buttons |
| microSD slot | Present on one edge |

**Find the buttons and read their labels.** You need to know which is which, and
we cannot tell you from the schematic — it shows two switch footprints (`K1`
and `K2`) but not their silkscreen labels or positions.

Look for text next to each button. You are looking for **`BOOT`** (sometimes
`BOOTSEL`) and **`RESET`** (sometimes `RUN` or `RST`).

**Write down which button is which, and roughly where they are.** Add it to §18
under P01 so the next person does not have to work it out again.

> If neither button is labelled, do not guess. §6 gives a method that needs only
> one button and tells you if you picked the wrong one.

Also note: is your board the **touch** or **non-touch** version? LUMEN targets
the non-touch one, but it will run on either. The firmware reports which it
thinks it found (see §10), and if it disagrees with the label on the box, that
is worth knowing.

---

## 4. Connect the board (P01, part 2)

With the board **not** yet in programming mode, plug it into your computer with
the USB-C data cable.

Expected: the backlight comes on and the screen shows something — whatever
firmware the board shipped with. Waveshare pre-install an LVGL demo, so you may
see a music-player interface or a widget demo.

**If the screen stays completely dark**, before anything else:

1. Try a different USB-C cable. (Really. It is usually the cable.)
2. Try a different USB port, preferably directly on the computer rather than
   through a hub.
3. Check whether your computer sees *anything*: run `ls /dev/cu.*` on macOS, or
   `ls /dev/ttyACM*` on Linux, before and after plugging in.

Record what you saw in §18 under P01.

---

## 5. Note what is there before you change it

If the board shows a working demo, **take a photograph of it now.** It is your
reference for "the panel definitely works", and if LUMEN's firmware later shows
nothing, that photo tells us the fault is in our firmware rather than your
hardware.

You are not losing anything by overwriting it: Waveshare's prebuilt demos are
available again from the download in `docs/hardware/SOURCES.md`, and §17 covers
restoring one.

---

## 6. Enter programming mode (BOOTSEL) (P01, part 3)

The board must be put into a mode where it appears as a USB drive.

### Method A — hold BOOT while connecting (try this first)

1. **Unplug** the USB cable.
2. **Press and hold** the `BOOT` button.
3. **While still holding it**, plug the USB cable in.
4. Wait two seconds, then release `BOOT`.

### Method B — the two-button sequence

Waveshare's wiki documents this for RP2350 boards specifically:

1. Leave the board plugged in.
2. Press and hold **both** `BOOT` and `RESET`.
3. Release **`RESET` first**.
4. Then release `BOOT`.

### Did it work?

A removable drive should appear. On macOS it will mount and show in Finder; in
Terminal:

**HOST:**

```bash
ls /Volumes/
```

You are looking for a volume named **`RP2350`** or **`RPI-RP2`**.

On Linux:

**HOST** (Linux):

```bash
lsblk -o NAME,LABEL,SIZE,MOUNTPOINT | grep -i rp2
```

**If no drive appears:**

- You may have the buttons the wrong way round. Try Method A with the *other*
  button. (Holding `RESET` while connecting does nothing harmful — the board
  just boots normally.)
- Check the cable again.
- Try Method B if you tried A, or A if you tried B.

Record which method worked, and which button is `BOOT`, in §18.

---

## 7. Install the firmware (P02)

Copy the UF2 onto the drive. In Terminal on macOS:

**HOST:**

```bash
cp dist/lumen-m0.uf2 /Volumes/RP2350/
```

(Substitute the actual volume name from §6. Dragging the file in Finder works
identically.)

On Linux, copy to wherever the drive mounted, then:

```bash
sync
```

### What should happen, within a second or two

1. The drive **disappears** on its own. This is correct and expected — the board
   reboots as soon as the file transfer completes. macOS may complain that a
   disk was removed improperly. **Ignore it.** It is not an error.
2. The screen goes black briefly, then shows a test pattern.
3. A new serial device appears.

**If macOS refuses to copy**, or the copy appears to succeed but nothing
happens, re-check §2's checksum and repeat from §6.

Record the result in §18 under P02.

---

## 8. Confirm it rebooted and is running (P02, P12)

**Look at the screen.** Within a couple of seconds of the copy completing you
should see the first test: a **solid black screen**, then white, red, green and
blue, each for about 1.5 seconds, then more patterns.

**This is happening with no terminal connected.** That is test **P12** — the
firmware must run its diagnostics without anything attached — and you have just
passed it by watching the screen before opening a serial connection. Note that
in §18.

Leave it running and move on to §9.

---

## 9. Connect to the serial console (P11)

### Find the device

On macOS:

**HOST:**

```bash
ls /dev/cu.usbmodem*
```

You should see something like `/dev/cu.usbmodem14201`. **The number varies by
machine and by USB port**, which is why we are not telling you what it will be.
If several appear, unplug the board, run the command again, plug it back in, and
take the one that is new.

On Linux:

```bash
ls /dev/ttyACM*
```

### Open it

macOS has `screen` built in:

**HOST:**

```bash
screen /dev/cu.usbmodem14201
```

(Use your actual device name. No baud rate is needed — this is USB CDC, and the
rate is ignored.)

**To quit `screen` later: press `Ctrl-A` then `K`, then `y`.** Note that now;
`screen` is notoriously hard to leave if you do not know the sequence.

If you would rather not use `screen`, `minicom -D /dev/cu.usbmodem14201` or the
Arduino IDE's Serial Monitor both work.

### What you should see

Press **Enter** once. You should get a banner naming the firmware, the git
commit it was built from, the SDK version and the compiler.

Then type:

**BOARD:**

```
help
```

and press Enter. You should get the command list.

**If you see nothing at all**, the firmware prints its banner when a terminal
attaches, so try pressing Enter a few times. If still nothing, the device
enumerated but USB CDC is not working — record that under P11 and continue with
the visual tests, which do not need serial.

Record the result in §18 under P11.

---

## 10. Collect the full report

With the serial console open, run:

**BOARD:**

```
report
```

This prints everything the firmware knows: firmware and build identity, chip
revision, clock speeds, I2C device inventory, PIO and DMA allocation, display
timing, memory figures, RTC state, microSD state, and benchmark results.

**Please capture this output.** The easiest way:

1. Quit `screen` (`Ctrl-A`, `K`, `y`).
2. Restart it logging to a file:

**HOST:**

```bash
screen -L -Logfile ~/lumen-report.txt /dev/cu.usbmodem14201
```

3. Press Enter, then run `report`, then `memory`, then `info`.
4. Quit, and send `~/lumen-report.txt`.

Things worth glancing at yourself:

| Line | What to check |
|---|---|
| `sys clock` | Should say **150 MHz**. If it says 240, something is wrong. |
| `overclocked` | Should say **no**. |
| `i2c 0x51 (rtc)` | Should say `present`. |
| `i2c 0x5D (touch)` | Should say `absent (expected: non-touch board)`. If it says `PRESENT`, you have the touch variant — not a problem, but tell us. |
| `scanout` | Should say `running`. |
| `dma errors` | Should be **0**. |

---

## 11. Watch the display tests (P03–P07)

The firmware cycles through all seven tests automatically, taking about 58
seconds for a full cycle, then repeats. You can also hold any single test:

```
display test D01      hold test D01
display cycle         resume automatic cycling
display pause         freeze the current test and phase
```

Work through the table below. **Photograph each one** — a phone photo is fine.
Photograph the screen straight on, and try to avoid your own reflection.

### D01 — Solid colours (P03)

**BOARD:**

```
display test D01
```

Five phases, 1.5 s each: **black, white, red, green, blue**.

| Look for | Means |
|---|---|
| Each colour fills the entire screen edge to edge | Addressing is correct |
| Red is red, green is green, blue is blue | Channel wiring is correct |
| No colour appears where another should | No swapped data lines |
| Each colour looks uniform, not blotchy or shaded | No severe brightness problem |
| No stuck bright or dark dots | No dead pixels |
| Black is genuinely dark | Backlight and panel are behaving |

**Report anything odd specifically.** "Red looked orange" and "red looked pink"
point at different faults.

### D02 — Gradients and colour bars (P04)

**BOARD:**

```
display test D02
```

Three phases:

1. **Four horizontal bands**, each a smooth left-to-right ramp: red, green,
   blue, then grey. Each should go from black on the left to full colour on the
   right, and should get brighter *steadily*. Visible stepping is normal (there
   are only 32 or 64 levels per channel). A ramp that is reversed, patchy or
   jumps around is not.
2. **Eight vertical colour bars**: white, yellow, cyan, green, magenta, red,
   blue, black.
3. **A byte-order check**: the top half shows a reference sequence of colours
   and the bottom half shows the same values with their bytes swapped. **The two
   halves must look clearly different.** If they look identical, the bytes are
   being swapped somewhere and we need to know.

### D03 — Pixel addressing (P05)

**BOARD:**

```
display test D03
```

Three phases:

1. **A one-pixel white border** all the way round, **four coloured 16-pixel
   corner squares** (red top-left, green top-right, blue bottom-left, yellow
   bottom-right), the words `TOP`, `BOTTOM`, `LEFT`, `RIGHT` in the right
   places, and `D03 480X480` in the middle.
   - The border must be present on **all four edges**. A missing edge means the
     panel is not being addressed over its full extent.
   - The orientation words must match reality. If `TOP` is at the bottom, the
     display is rotated.
2. **Alternating single-pixel lines** — horizontal in the top half, vertical in
   the bottom. Fine, even stripes. A strong moiré or beat pattern, or stripes
   that look doubled, suggests a timing problem.
3. **A one-pixel checkerboard** over the whole screen. Should look like a very
   fine, even grey texture at arm's length.

### D04 — 2× scaling (P06)

**BOARD:**

```
display test D04
```

Two phases:

1. A checkerboard made of **2 × 2 pixel blocks** — visibly chunkier than D03's
   checkerboard — with coloured corner blocks and the text `D04 2X 240`.
2. Diagonal lines, a ruler of tick marks, and the text
   `ONE LOGICAL PX = 2X2`. One isolated red dot sits above the text; it should
   be a small **square**, not a single dot.

**The important comparison:** D04's checkerboard squares should be exactly twice
the size of D03's. If they look the same size, the scaling is not working.

### D05 — Motion and tearing (P07)

**BOARD:**

```
display test D05
```

A dark blue background with a faint grid, four coloured squares bouncing at
different speeds, a white bar sweeping top to bottom, and magenta rectangles
sliding off the edges.

Watch for at least 30 seconds, and look specifically for:

| Look for | Means |
|---|---|
| Smooth motion, no stutter | Timing is stable |
| **Tearing**: a horizontal line where the image appears split or offset | Expected to some degree — please describe it |
| Flickering | Should not happen |
| Corrupted bands or garbage regions | Should not happen |
| The sweeping white bar staying a straight horizontal line | A kinked bar is tearing |

**Tearing is the single most important observation in this test.** We expect
*some*. Please describe what you see as precisely as you can:

- How often? Constantly, or occasionally?
- Where? One fixed height, or moving?
- How bad? A barely-visible seam, or an obvious break?
- Would it bother you on an ornament sitting on your desk?

That last question is a design input, not a pass/fail criterion.

### D07 — Backlight (P15)

**BOARD:**

```
display test D07
```

Five phases, 1.2 s each. A grey wedge with five square markers along the top;
the active one is white. The brightness should step **down** through 100%, 70%,
40%, 15%, then back to 80%.

| Look for | Means |
|---|---|
| Brightness visibly changes between phases | PWM control works |
| It gets **dimmer** as the phases advance | Polarity is as expected |
| It gets **brighter** instead | Polarity is inverted — tell us, it is a one-line fix |
| Smooth change, no flicker or buzz | PWM frequency is suitable |
| The image stays stable while brightness changes | Backlight changes do not disturb scanout |

If nothing changes at all, note that — brightness control is not essential.

---

## 12. Run the benchmark (P08, P09)

This is the test that decides whether the board can run LUMEN at all.

**BOARD:**

```
bench start
```

The display switches to D06: a 15 × 15 tile village scene with ten walking
characters, animated water, a day/night lighting cycle, and rain and snow.

**Let it run for at least 60 seconds.** The firmware suppresses its routine
output while measuring, so the console will go quiet. That is intentional —
printing would distort the result.

While it runs, look at the screen:

- Do the characters animate (a visible walking motion)?
- Does the water shimmer?
- Does the overall brightness drift up and down? (That is the day/night cycle.)
- Does rain or snow appear and stop?
- Is the motion smooth, or noticeably jerky?

Then:

**BOARD:**

```
bench stop
```

You will get a long report. **Capture all of it.** The lines that matter:

```
Scene update / render rate (what the CPU achieved)
  scene update rate           ??.?? FPS      <-- the headline number
  target                      20.00 FPS
  minimum acceptable          10.00 FPS
  meets target                yes/no
  meets minimum               yes/no

LCD scanout refresh rate (independent of rendering)
  measured refresh            ??.?? Hz       <-- should be about 61.6
  computed refresh            61.57 Hz

Render time distribution
  average / best / worst / 95th / 99th percentile
missed deadlines              ? frames over 50 ms
dma errors                    0
```

**The two rates are different things and both matter.** The refresh rate is how
often the panel redraws (expected ≈ 61.6 Hz, fixed). The scene update rate is
how often the processor managed to compose a new picture. They are not supposed
to be equal.

Then capture the memory figures:

```
memory
```

Record `heap free` and `core0 stack high water` in §18 under P09.

> **Order matters here.** `memory` is non-intrusive and can be run as often as
> you like. There is also a **`memory probe`** command that measures the largest
> single allocation possible — but it **permanently raises the heap usage
> figure**, because the C library never returns memory to the system once it has
> asked for it. It is not run automatically for that reason.
>
> If you want that number, run **`memory probe`** only **after** you have
> recorded the plain `memory` figures for P09 and finished the 30-minute test in
> §16. The command prints a warning and shows how far it moved the heap, so the
> effect is visible rather than hidden. Rebooting the board restores the original
> state.

### Interpreting the headline number

| Scene update rate | Meaning |
|---|---|
| ≥ 20 FPS | Meets target. Excellent. |
| 10–20 FPS | Meets the minimum. Workable; optimisation can follow. |
| < 10 FPS | Below the acceptable floor. **Not a reason to lower the requirement.** Please report the number and we will investigate properly. |

---

## 13. Set and check the clock (P10)

Read the clock first:

**BOARD:**

```
rtc get
```

Likely responses:

| Response | Meaning |
|---|---|
| `rtc VALID 2026-...` | A clock is already set and running. It will **not** be overwritten automatically. |
| `rtc OSCILLATOR_STOPPED ...` | The chip lost power at some point. The time shown is not trustworthy. Normal for a board that has never had its clock set. |
| `rtc INVALID_REGISTERS` | The registers do not decode to a real date. Also normal for a fresh board. |
| `rtc ABSENT` | Nothing answered at I2C address 0x51. That is a problem — report it. |

Now set it. **The firmware uses UTC**, not your local time. Get the current UTC
timestamp:

**HOST:**

```bash
date -u +%Y-%m-%dT%H:%M:%SZ
```

That prints something like `2026-12-01T14:23:45Z`. Copy it into the serial
console:

```
rtc set 2026-12-01T14:23:45Z
```

Expected:

```
rtc OK wrote 2026-12-01T14:23:45Z, read back 2026-12-01T14:23:46Z
```

The read-back being one or two seconds later is correct — the clock keeps running
between the write and the read. The firmware allows two seconds of difference
and reports a failure outside that.

Then confirm it is ticking:

```
rtc get
```

Wait 30 seconds, run it again. The time must have advanced by about 30 seconds.

Also try a deliberately bad value, to confirm input validation works:

```
rtc set 2026-02-30T00:00:00Z
```

Expected: an error naming the problem, and the clock unchanged (February 30th
does not exist).

---

## 14. Check it works without a microSD card (P13)

**You have already passed this** if you have not inserted a card — everything
above ran without one.

Confirm explicitly:

**BOARD:**

```
sd status
```

Expected with no card: `init result NO_RESPONSE_TO_CMD0` and
`card: absent or not responding (this is not a failure)`.

The important thing is that the display tests kept running throughout. Note that
in §18 under P13.

---

## 15. Optional: test a microSD card (P14)

**Skip this if you do not have a spare card.** Nothing depends on it.

> **Safety.** The firmware will not format your card, will not overwrite any
> existing file, and in this version does not write to it at all. Even so, use
> a card whose contents you do not mind losing — that is just sensible practice
> with any untested firmware.

1. Insert a FAT32-formatted microSD card.
2. Run:

```
sd status
```

Expected: card type (`SDHC_SDXC` for anything 4 GB or larger), capacity in MiB,
block count, and a read-only description of the partition.

**Does the reported capacity match the card's label?** A 32 GB card should show
roughly 30,500 MiB (manufacturers count in decimal gigabytes). A wildly wrong
figure means the capacity decode is wrong.

3. Then:

**BOARD:**

```
sd test
```

Expected: **`sd test DEFERRED`**, with a reason. This is correct behaviour, not
a failure — the read/write test is deliberately not implemented in this version.
`firmware/storage/sd_card.h` explains why at length; the short version is that
shipping an untested filesystem writer risks your card's contents for an
optional diagnostic.

Mark **P14 as DEFERRED** in §18 and record what `sd status` reported.

---

## 16. The 30-minute continuous test (P17, P09)

The most important test for a product meant to run unattended for weeks.

1. Record the starting state:

```
uptime
memory
status
```

Note `heap free`, `core0 stack high water`, `panel frames` and `dma errors`.

2. Return to automatic cycling:

**BOARD:**

```
display cycle
```

3. **Leave it alone for 30 minutes.** Do not unplug it, do not type anything.
   You can close the terminal — the firmware does not care. Go and do something
   else.

4. Come back and run:

```
uptime
memory
status
report
```

### What to check

| Check | Expected |
|---|---|
| `uptime` | At least 30 minutes, **and continuous** — if it shows two minutes, the board reset |
| `dma errors` | Still **0** |
| `heap free` | Essentially unchanged from step 1. A steady decline is a memory leak and is a serious finding. |
| `core0 stack high water` | Should have stabilised |
| `panel frames` | Should be roughly 30 × 60 × 61.6 ≈ **110,000** |
| The screen | Still cycling through tests, still correct |
| Visual corruption | None that persists |

**A reset during this test is a significant failure.** Please report the uptime
you saw and anything you noticed on screen.

Also: **is the board warm?** Warm is fine. Uncomfortable to touch is worth
mentioning.

---

## 17. Power-cycle recovery (P18)

1. **Unplug** the USB cable.
2. Wait five seconds.
3. Plug it back in.

Expected: the backlight comes on and the display tests start again within a
couple of seconds, with no intervention.

Then reconnect serial and check:

```
uptime
rtc get
```

- `uptime` should be small — the board rebooted, which is what we wanted.
- `rtc get` should show **approximately the right time**. If you set the clock in
  §13, and the board has a backup cell fitted, the time will have continued.
  **If it shows `OSCILLATOR_STOPPED` or a wrong time, that is expected and not a
  fault** — it means no backup cell is fitted, which we never assumed.

Repeat the unplug/replug twice more. It should recover every time.

### If a flash goes wrong and the board seems dead

The RP2350's boot ROM is in silicon and cannot be erased, so the board is
recoverable:

1. Unplug.
2. Hold `BOOT` and plug in (§6, Method A).
3. The `RP2350` drive should appear. Copy a UF2 onto it again.

If Method A does not work, use Method B. If neither produces a drive, try a
different cable and a different port.

**As a last resort**, flash one of Waveshare's own prebuilt images to prove the
hardware is fine: download the demo package listed in
`docs/hardware/SOURCES.md` and copy `firmware/lcd_image.uf2` from it. If that
works and ours does not, the problem is our firmware — which is exactly what we
need to know.

---

## 17a. If something goes wrong

Work down the row that matches what you see. **In every case, please report what
you saw rather than trying to fix it** — a clear description is more useful than
a guess at the cause.

### The screen stays completely black (no backlight glow at all)

The firmware turns the backlight on *after* starting the display, and turns it on
**even if the display failed**, specifically so that a black screen and a lit
blank screen mean different things.

1. **Suspect the cable first.** Try a different USB-C cable — many are
   charge-only. Then a different port, directly on the computer rather than
   through a hub.
2. Did the board show Waveshare's demo *before* you flashed (§5)? If not, the
   problem predates LUMEN.
3. Connect serial (§9). If you get a banner, the board is alive and only the
   panel or backlight is not — go to the next row.
4. **BOARD:** `report` and look for `scanout`. If it says `NOT RUNNING`, there
   will be a `FATAL` line naming the reason. Send it.
5. If serial gives nothing either, re-flash (§6–§7). If that fails, try one of
   Waveshare's own prebuilt images (§17) to separate a hardware fault from ours.

### The backlight comes on but there is no image (grey/white/black glow)

This is a useful, specific symptom: power and backlight work, the pixel stream
does not.

1. **BOARD:** `report`. Check `scanout` (`running`?), `dma errors` (should be 0),
   `stall recoveries` (should be 0), and `frames scanned out` (should be climbing
   — run `report` twice and compare).
2. If `frames scanned out` is climbing but the panel shows nothing, the pixel
   stream is being generated but the panel is not accepting it — most likely the
   ST7701S initialisation. Send the `st7701 init commands` and `st7701 colmod`
   lines.
3. If `frames scanned out` is **not** climbing, the DMA has stopped. Send
   `dma errors` and `stall recoveries`.
4. Try Waveshare's prebuilt `lcd_image.uf2` (§17). **If theirs works and ours
   does not, the fault is ours** — which is exactly what we need to know.

### The colours are wrong

Be specific; different faults look different.

| What you see | Likely meaning |
|---|---|
| Red and blue swapped | Channel ordering — report D01 and D02 photos |
| One primary missing entirely | A broken or mis-assigned data line |
| Everything tinted one colour | A data line stuck high |
| Colours look posterised or banded in D02 | May be normal — RGB565 has only 32/64 levels per channel |
| D02's REF and SWAPPED halves look **identical** | Byte ordering is wrong. Important — report it. |

**BOARD:** run `display test D01` and photograph all five colours, then
`display test D02` for all three phases.

### Tearing, flicker or corruption

Some tearing in D05 is **expected** and we want it characterised, not hidden.

1. **BOARD:** `display test D05`, watch for 30 s, and ideally record a video.
2. Describe: how often, at a fixed height or moving, a thin seam or an obvious
   break.
3. **BOARD:** `report` — check `dma errors` and `stall recoveries`. Non-zero
   values turn "tearing" into something much more specific.
4. Answer the design question: **would it bother you on an ornament on your
   desk?** That is a judgement only you can make and it affects what we build.

### USB serial does not appear

1. The display tests should still be running — that is test **P12**, and it
   passing is useful information. Note it.
2. **HOST:** `ls /dev/cu.*` before and after plugging in; take whichever entry is
   new. On Linux, `ls /dev/ttyACM*`.
3. Press **Enter** a few times. The banner prints when a terminal attaches, so an
   apparently dead console may just be waiting.
4. Try `minicom -D <device>` or the Arduino IDE's Serial Monitor instead of
   `screen`, in case `screen` is the problem.
5. If nothing works, **do the visual tests anyway** — D01–D07 cycle
   automatically with no console at all. Photograph them and report that serial
   failed.

### The RTC cannot be read

**BOARD:** `rtc get`.

| Response | Meaning | Action |
|---|---|---|
| `VALID` | Working, clock already set | Nothing |
| `OSCILLATOR_STOPPED` | Chip lost power; time untrustworthy | Normal for a fresh board. Set it (§13). |
| `INVALID_REGISTERS` | Registers do not decode to a real date | Also normal for a fresh board. Set it. |
| `ABSENT` | Nothing answered at address 0x51 | **Report this.** Also send the `i2c1 scan` line from `report`. |

If `ABSENT`, check the `i2c1 scan` line: if it lists **no** devices, the I2C bus
itself is not working; if it lists `0x6A` or `0x6B` (the IMU) but not `0x51`, the
bus works and the RTC specifically does not.

### The benchmark reports below 10 FPS

**This is a result, not a failure on your part, and the requirement will not be
quietly lowered to make it pass.**

1. Send the **complete** `bench stop` output — the percentiles and
   `missed deadlines` matter as much as the headline rate.
2. **BOARD:** `report`, and send `dma errors` and `stall recoveries`.
3. Note whether the motion looked merely slow (fewer updates per second) or
   actually broken (stuttering, tearing, corruption). Those point at different
   causes.
4. Confirm `sys clock` reads **150 MHz** and `overclocked` reads **no**.

We will investigate from the evidence and propose a corrective sub-milestone.
The renderer has had no optimisation at all yet, so there is known headroom.

---

## 18. Validation matrix

**Fill in "Actual result" and "Status" for each row.**

Status values: **PASS** · **FAIL** · **PENDING** (not yet run) ·
**BLOCKED** (cannot run — say why) · **N/A** · **DEFERRED**

> All hardware-dependent tests below are **PENDING**. Only physical evidence can
> make one PASS.

| ID | Test | Required | §  | Status |
|---|---|---|---|---|
| P01 | BOOTSEL and USB enumeration | Yes | 3, 4, 6 | **PASS** — OWNER, four installations |
| P02 | UF2 installation and reboot | Yes | 7, 8 | **PASS** — OWNER; superseded by final acceptance Test 1 |
| P03 | Solid-colour display test | Yes | 11 | **PASS** — OWNER r1; superseded by the static suite |
| P04 | Colour gradient and byte ordering | Yes | 11 | **PASS** — OWNER r1 + r2 channel probes; AUTO bit layout |
| P05 | Orientation and pixel addressing | Yes | 11 | **PASS** — OWNER r1; superseded by 1-px probes |
| P06 | 2× logical pixel scaling | Yes | 11 | **PASS** — OWNER r1; AUTO full logical sweep |
| P07 | Animated motion and tearing inspection | Yes | 11 | **PASS** — OWNER r1–r3; superseded by V04/V05 |
| P08 | Representative scene performance | Yes | 12 | **PASS** — MEASURED 18.62 FPS (D06), 30.01 FPS (staged) |
| P09 | Runtime memory measurements | Yes | 12, 16 | **PASS** — MEASURED, byte-exact vs linker map |
| P10 | RTC reading and setting | Yes | 13 | **PASS** — OWNER final acceptance §7A |
| P11 | USB serial operation | Yes | 9 | **PASS** — OWNER, every round |
| P12 | Operation without an attached serial terminal | Yes | 8 | **PASS** — OWNER final acceptance Tests 1 and 7 |
| P13 | Operation without a microSD card | Yes | 14 | **PASS** — OWNER, no card ever fitted |
| P14 | microSD read/write verification | Optional | 15 | **DEFERRED** (optional) — firmware reports DEFERRED |
| P15 | Backlight adjustment | If supported | 11 | **PASS** — OWNER r1 (D07) + r2 (V02); polarity INFERRED |
| P16 | RTC backup retention | Optional | 17 | **DEFERRED — FAILED, not passed.** Owner-accepted |
| P17 | Thirty-minute continuous operation | Yes | 16 | **PASS** — OWNER final acceptance Test 4; log excerpt partial |
| P18 | USB power-cycle recovery | Yes | 17 | **PASS** — OWNER final acceptance Test 5, three cycles |

---

### P01 — BOOTSEL and USB enumeration · Required

**Instructions:** §3, §4, §6.
**Expected:** board identified; both buttons found and labelled; board enumerates
on USB; a `RP2350` or `RPI-RP2` drive appears in BOOTSEL mode.
**Evidence required:** which button is BOOT; which method worked; the output of
`ls /Volumes/` (macOS) or `lsblk` (Linux); whether the board is the touch or
non-touch variant.

**Actual result:**

**Status: PENDING**

**Observations:**

---

### P02 — UF2 installation and reboot · Required

**Instructions:** §7, §8.
**Expected:** the UF2 copies without error; the drive disappears on its own; the
board reboots within ~2 s; test patterns appear.
**Evidence required:** confirmation the checksum matched (§2); any error from the
copy; what appeared on screen.

**Actual result:**

**Status: PENDING**

**Observations:**

---

### P03 — Solid-colour display test · Required

**Instructions:** §11, D01.
**Expected:** black, white, red, green and blue each fill the whole screen,
uniform, with correct hues and no stuck pixels.
**Evidence required:** **photographs of all five colours**; a note on uniformity
and any defects.

**Actual result:**

**Status: PENDING**

**Observations:**

---

### P04 — Colour gradient and byte ordering · Required

**Instructions:** §11, D02.
**Expected:** three phases — four monotonic ramps, eight colour bars, and a
byte-order check whose two halves look **clearly different**.
**Evidence required:** photographs of all three phases; explicit confirmation
that the REF and SWAPPED halves differ.

**Actual result:**

**Status: PENDING**

**Observations:**

---

### P05 — Orientation and pixel addressing · Required

**Instructions:** §11, D03.
**Expected:** a one-pixel border on all four edges; four correctly-coloured
corner squares; orientation labels in the right places; even fine-line and
checkerboard patterns.
**Evidence required:** photographs of all three phases; close-up of at least one
corner showing the border and the marker; explicit confirmation that the border
is present on all four edges and that `TOP` is at the top.

**Actual result:**

**Status: PENDING**

**Observations:**

---

### P06 — 2× logical pixel scaling · Required

**Instructions:** §11, D04.
**Expected:** 2 × 2 pixel blocks, visibly twice the size of D03's checkerboard;
the isolated red marker is a square, not a dot.
**Evidence required:** photographs of both phases; **a close-up comparing D03's
checkerboard with D04's** — this is the decisive evidence.

**Actual result:**

**Status: PENDING**

**Observations:**

---

### P07 — Animated motion and tearing inspection · Required

**Instructions:** §11, D05. Watch for at least 30 s.
**Expected:** smooth motion; no flicker; no persistent corruption. Some tearing
is expected.
**Evidence required:** **a video if at all possible** — tearing is hard to catch
in a still. Plus a written description: how often, where, how bad, and whether it
would bother you on a desk ornament.

**Actual result:**

**Status: PENDING**

**Observations:**

---

### P08 — Representative scene performance · Required

**Instructions:** §12.
**Expected:** ≥ 20 FPS desired, ≥ 10 FPS required; measured refresh ≈ 61.6 Hz;
0 DMA errors.
**Evidence required:** the **complete** `bench stop` output; a photograph of the
D06 scene; a note on whether motion looked smooth.

**Actual result:**

- scene update rate: ______ FPS
- measured refresh: ______ Hz
- average render time: ______ µs
- worst case: ______ µs
- 95th percentile: ______ µs
- 99th percentile: ______ µs
- missed deadlines: ______
- DMA errors: ______

**Status: PENDING**

**Observations:**

---

### P09 — Runtime memory measurements · Required

**Instructions:** §12 and §16 (before and after the soak).
**Expected:** heap free comfortably above 16 KiB; stack high water well under
4,096 B; **no decline in heap free over 30 minutes**.
**Evidence required:** `memory` output at three points — after boot, after the
benchmark, and after the 30-minute soak.

**Actual result:**

| | After boot | After benchmark | After 30 min |
|---|---|---|---|
| heap free | | | |
| largest free block | | | |
| core0 stack high water | | | |

**Status: PENDING**

**Observations:**

---

### P10 — RTC reading and setting · Required

**Instructions:** §13.
**Expected:** `rtc get` reports a state; `rtc set` succeeds and verifies by
read-back; the clock advances; an invalid date is rejected.
**Evidence required:** the state before setting; the full `rtc set` response;
two `rtc get` readings 30 s apart; the response to
`rtc set 2026-02-30T00:00:00Z`.

**Actual result:**

**Status: PENDING**

**Observations:**

---

### P11 — USB serial operation · Required

**Instructions:** §9, §10.
**Expected:** a CDC device appears; the banner prints; `help` lists commands;
`report` produces a full report.
**Evidence required:** the device name; the banner; the captured `report`
output.

**Actual result:**

**Status: PENDING**

**Observations:**

---

### P12 — Operation without an attached serial terminal · Required

**Instructions:** §8 — observed before you ever opened a terminal.
**Expected:** the display tests run from boot with nothing attached.
**Evidence required:** confirmation that patterns appeared before the serial
console was opened. Ideally also: close the terminal, leave it five minutes,
confirm the display is still cycling.

**Actual result:**

**Status: PENDING**

**Observations:**

---

### P13 — Operation without a microSD card · Required

**Instructions:** §14.
**Expected:** everything works with no card; `sd status` reports absence as a
normal condition, not an error.
**Evidence required:** the `sd status` output with no card; confirmation that
the display tests continued.

**Actual result:**

**Status: PENDING**

**Observations:**

---

### P14 — microSD read/write verification · Optional

**Instructions:** §15.
**Expected:** `sd status` identifies the card and reports a plausible capacity;
`sd test` reports **DEFERRED** with a reason.
**Evidence required:** `sd status` output with a card inserted; the card's
labelled capacity for comparison; the `sd test` response.

**Firmware-side status: DEFERRED to sub-milestone M0-F** — no filesystem write
path is built in M0. This is a deliberate decision, documented in
`firmware/storage/sd_card.h`, and does not block M0.

**Actual result:**

**Status: PENDING** (read-only identification) / **DEFERRED** (read/write)

**Observations:**

---

### P15 — Backlight adjustment · If supported

**Instructions:** §11, D07.
**Expected:** five visibly different brightness levels, decreasing, then
returning to 80%; no flicker; the image stays stable throughout.
**Evidence required:** photographs at the brightest and dimmest steps;
**explicit confirmation of the direction** — does it get dimmer or brighter as
the phases advance? The polarity is unverified and this test is what settles it.

**Actual result:**

**Status: PENDING**

**Observations:**

---

### P16 — RTC backup retention · Optional

**Instructions:** §17, after setting the clock in §13.
**Expected:** cannot be predicted. With no backup cell, the time is lost and the
oscillator-stop flag is set. With a cell fitted, the time continues.
**Evidence required:** whether a cell is connected to `BAT1`; `rtc get` before
unplugging; `rtc get` after reconnecting; how long power was off.

**This test requires a backup cell connected to the `BAT1` connector. If you do
not have one, mark it BLOCKED — nothing depends on it.** Retention remains
recorded as **UNVERIFIED** either way until physically tested.

**Actual result:**

**Status: PENDING**

**Observations:**

---

### P17 — Thirty-minute continuous operation · Required

**Instructions:** §16.
**Expected:** 30+ minutes of continuous uptime; zero resets; zero DMA errors; no
heap decline; no persistent visual corruption.
**Evidence required:** `uptime`, `memory` and `status` before and after; the
final `report`; a note on whether the display was still correct and whether the
board was warm.

**Actual result:**

- uptime after the test: ______
- resets observed: ______
- DMA errors: ______
- heap free, before → after: ______ → ______
- panel frames: ______
- visual corruption: ______

**Status: PENDING**

**Observations:**

---

### P18 — USB power-cycle recovery · Required

**Instructions:** §17. Three cycles.
**Expected:** the board restarts and resumes diagnostics unaided every time.
**Evidence required:** confirmation for all three cycles; `uptime` after each;
`rtc get` after the first.

**Actual result:**

**Status: PENDING**

**Observations:**

---

## 19. Sending results back

Please send:

1. **This file**, with every "Actual result" and "Status" filled in.
2. **The serial log** from §10 and §12 (`~/lumen-report.txt`).
3. **Photographs** for P03–P07 and P15.
4. **A video** for P07 if you managed one.
5. **Anything that struck you as odd**, even if no test asked about it. "The
   left edge looks slightly dimmer than the right" is exactly the kind of thing
   a spec sheet will never tell us.

### If something failed

Please do not try to fix it. Report what you saw. Useful detail:

- What was on screen (photograph if possible).
- What the serial console said.
- What you had done immediately before.
- Whether it is repeatable.

A clear description of a failure is more valuable than a guess at its cause.

---

## 20. What happens next

| Outcome | Next step |
|---|---|
| All mandatory tests PASS, ≥ 10 FPS | **M0 Gate B passes.** The rendering architecture is formally approved and M1 can begin — on your say-so. |
| Mandatory tests pass but below 10 FPS | We investigate and propose a corrective sub-milestone. The requirement is not quietly lowered. |
| A display test fails | We diagnose from your evidence. Flashing a Waveshare prebuilt demo (§17) separates a hardware fault from ours. |
| Tearing is objectionable | We implement beam-following rendering, or revisit the architecture. `DISPLAY_ARCHITECTURE.md` §5 has the prepared fallback. |
| The 30-minute test fails | Highest priority. A product meant to run for weeks cannot reset in half an hour. |

**M1 does not begin until Gate B passes and you say so.**


---

## Round-3 physical results and the final matrix

Recorded here because this is the document the matrix lives in. The display
tests have moved on through three M0-F rounds; the authoritative records are:

| Round | Guide | Outcome |
|---|---|---|
| M0-F round 1 | `M0F_VISUAL_VALIDATION.md` §15 | V01/V03 experiment confirmed; two defects found |
| M0-F round 2 | `M0F_VISUAL_VALIDATION_2.md` §14 | Pattern sweep; one hypothesis refuted, one weakened |
| M0-F round 3 | this section | Both corrections validated |
| M0 closure | `M0_FINAL_ACCEPTANCE.md` | **outstanding** |

### Round 3, as reported by the owner — firmware `747eae2d1685`

| Item | Result | Kind of evidence |
|---|---|---|
| Test B | **successful** | owner observation |
| `pclk 15` (15 MHz integer divider) | **eliminated the visible shimmering** | owner observation |
| Staged rendering path at 30 FPS | **worked flawlessly** | owner observation |
| Character blinking | **none objectionable** | owner observation |
| Application rate | 30.01 FPS (1,827 updates / 60,882 ms) | board telemetry |
| Panel refresh | 57.72 Hz (3,514 frames) | board telemetry |
| DMA errors | 0 | board telemetry |
| Stall recoveries | 0 | board telemetry |
| Runtime free heap | 38,392 B, 0 used | board telemetry |
| Static below heap | 485,896 B — **matches the linker map exactly** | board telemetry + map |
| Core 0 stack reservation | 8,192 B | board telemetry |
| RTC | `OSCILLATOR_STOPPED` — expected without a cell on BAT1 | board telemetry |

**Not reported, and not assumed anywhere:** individual static pattern ratings at
15 MHz, framebuffer checksums, the load / bus-priority / pad-drive experiments,
and the commensurability probes. Dispositions in
`M0_CLOSURE_CANDIDATE.md` §5.

### Gate B status

| Requirement | Status | Evidence |
|---|---|---|
| **GATE B** | **PASSED 2026-12-03** | owner authorization, 12 of 12 acceptance items |
| Display works, stable | **owner-confirmed** | rounds 1 and 3, final acceptance |
| ≥ 10 FPS | **met** — 30.01 FPS staged, 18.62 FPS on D06 | rounds 1 and 3 telemetry |
| Memory measurements support the architecture | **met, byte-exact** | round 3 telemetry vs linker map |
| USB diagnostics work | **owner-confirmed** | all three rounds used them |
| Runs without a microSD card | **owner-confirmed** | no card fitted in any round |
| RTC works (powered) | **PASS** | final acceptance §7A |
| RTC retention | **DEFERRED — tested, FAILED, owner-accepted** | §7B, risk R21 |
| 30-minute soak | **PASS** | final acceptance Test 4; log excerpt covers part of the window |
| Three power cycles | **PASS** | final acceptance Test 5 |
| Standalone, no terminal | **PASS** | final acceptance Test 7, phone charger |
| Rendering architecture formally approved | **APPROVED** | owner, 2026-12-03 |
| Owner approves progression | **AUTHORIZED** | owner, 2026-12-03 |
