# M0 Final Acceptance — Windows 11 + PuTTY

**For the owner. This is the last M0 procedure. About 50 minutes, of which 30 is
the board running on its own while you do something else.**

Both visual problems are fixed and you have already confirmed both. This is not
another investigation — it checks that the board comes up correctly **on its
own**, stays stable for half an hour, survives being unplugged, and that the
clock behaves as expected.

**Nothing here repeats a diagnostic you have already completed.** The pattern
sweep, the pixel-clock comparison and the staged-path comparison are done and
their results stand.

---

## What changed since you last flashed

| Before | Now |
|---|---|
| Booted into the D01–D07 test cycle | **Boots straight into the living landscape** |
| 16 MHz pixel clock, shimmer | **15 MHz, the configuration you validated** |
| Needed `visual 7`, `pclk 15`, `fps 30` typed in | **No commands needed at all** |

Everything you used before is still there — `visual off` brings back the
D01–D07 cycle, `pclk 16` the old timing, `visual path legacy` the old renderer.
None of them is the default now.

---

## 0. Two kinds of command

| Label | Where you type it |
|---|---|
| **WINDOWS** | PowerShell or Command Prompt on your PC |
| **BOARD** | The PuTTY window connected to the board |

---

## 1. Flash

**WINDOWS:**

```powershell
Get-FileHash .\lumen-m0.uf2 -Algorithm SHA256 | Format-List
```

Must match the checksum in the release notes exactly.

1. Unplug the board.
2. Hold **BOOT**, plug in USB-C, release **BOOT**.
3. Drag `lumen-m0.uf2` onto the `RP2350` / `RPI-RP2` drive.
4. The drive vanishes and the board reboots. That is correct.

---

## 2. Test 1 — does it come up right on its own?

**Do not open PuTTY yet.** Just look at the screen.

| Question | Your answer |
|---|---|
| Does the landscape appear within a few seconds? | |
| Are three characters walking? | |
| Is the pond shimmering and smoke rising from a chimney? | |
| Is everything else perfectly still? | |
| Any shimmer in the scenery? | |
| Any character blinking or vanishing? | |

> This is the whole point of the release: the validated configuration, with
> nobody typing anything.

Now open PuTTY (Serial, your `COMn`, 115200) and set **Session → Logging → All
session output** to `C:\Users\<you>\lumen-m0-acceptance.log` before you continue.

Press **Enter**, then:

```
status
```

| Check | Expected | Your result |
|---|---|---|
| Boot line says `production baseline` | pixel clock 15 MHz, ~57.72 Hz, 30 FPS | |
| `pclk` line | 15 MHz, divider 5 (integer) | |
| `update path` | staged | |

If the boot banner has scrolled away:

```
pclk status
visual status
```

---

## 3. Test 2 — static landscape stability

**BOARD:**

```
visual 1
bl 100
```

Look for **30 seconds**.

| Question | Your answer |
|---|---|
| Completely stationary? | |
| Any shimmer, at all? | |
| Pixel edges crisp? | |
| Brightness steady? | |

Optional, and the only thing we still have no evidence for — it takes 15
seconds:

```
fbhash
```

wait 10 seconds, then:

```
fbhash
```

| Record | Your result |
|---|---|
| First CRC-32 | |
| Second CRC-32 | |
| Says `UNCHANGED`? | |

> Two identical values prove the firmware is not writing to the picture while
> you watch it. It is the one piece of this we have never actually measured.

---

## 4. Test 3 — the animation at 30 FPS

**BOARD:**

```
visual 7
fps 30
bl 80
```

Look for **60 seconds**, then:

```
visual status
```

| Check | Expected | Your result |
|---|---|---|
| `application rate` | ~30 FPS | |
| `measured refresh` | ~57.72 Hz | |
| `of which framebuffer write` | a few hundred µs | |
| `framebuffer write, worst` | | |
| `worst write fits in blanking` | **yes** | |
| `beam wait, worst update` | | |
| `beam wait, mean per update` | | |
| `dma errors` | **0** | |
| `stall recoveries` | **0** | |

| Question | Your answer |
|---|---|
| Characters move without blinking? | |
| Scenery completely still? | |
| Any seam, trail or region that stops updating? | |

> The beam-wait figures are new. Your last run left about 6 ms per update
> unaccounted for and we think it went there — these lines will say. Nothing is
> wrong either way; we simply could not see it before.

---

## 5. Test 4 — the 30-minute soak

**BOARD** — take a baseline reading first:

```
memory
visual status
```

Copy both blocks into your notes. Then:

```
visual 7
fps 30
bl 80
```

**Leave it alone for 30 minutes.** You can close PuTTY or leave it open; the log
will capture anything printed. Glance at it occasionally.

| Question | Your answer |
|---|---|
| Any flickering at any point? | |
| Any shimmering appearing over time? | |
| Any character disappearing, even briefly? | |
| Did the picture ever freeze? | |
| Did the board reset? (the banner would reappear) | |

After 30 minutes:

```
memory
visual status
report
```

| Check | Expected | Your result |
|---|---|---|
| `heap used` | **0 bytes**, same as before | |
| `heap region` / free heap | **38,392 B**, unchanged | |
| `core0 stack high water` | well under 8,192 | |
| `dma errors` | **0** | |
| `stall recoveries` | **0** | |
| `uptime` | about 30 minutes | |

> Memory must be *identical*, not merely similar. The firmware does not allocate
> after start-up, so any movement at all is worth investigating.

---

## 6. Test 5 — three power cycles

Three times, in full:

1. Unplug USB-C.
2. Wait 10 seconds.
3. Plug it back in.
4. **Without typing anything**, watch the screen.

| Cycle | Landscape returns on its own? | Any corruption or wrong colours? | Characters animating? |
|---|---|---|---|
| 1 | | | |
| 2 | | | |
| 3 | | | |

After the third:

```
status
visual status
```

| Check | Expected | Your result |
|---|---|---|
| `pclk` | 15 MHz, divider 5 | |
| `update path` | staged | |
| `dma errors` | 0 | |

---

## 7. Test 6 — the clock

Two parts. The first is a firmware check and should pass. **The second is
already done and deferred — there is nothing to run.**

### Part A — set it and read it back

Get the current UTC time. **WINDOWS:**

```powershell
(Get-Date).ToUniversalTime().ToString("yyyy-MM-ddTHH:mm:ssZ")
```

**BOARD** — paste that value in:

```
rtc set 2026-12-03T14:30:00Z
```

(using your actual value, not that one)

```
rtc get
```

| Check | Expected | Your result |
|---|---|---|
| `rtc set` says | `OK` with a verified read-back | |
| `state` | **VALID** | |
| `time (utc)` | within a second or two of what you set | |
| `set this session` | yes | |

Wait 30 seconds, then `rtc get` again:

| Check | Expected | Your result |
|---|---|---|
| Has the time advanced by ~30 s? | yes | |
| `state` still `VALID`? | yes | |

> If this part passes, the RTC and its driver work. That is the part M0 requires.

### Part B — retention across a power cut · **ALREADY TESTED, DEFERRED, DO NOT REPEAT**

You tested this and it failed: the clock does not survive a power cut, because
nothing is fitted on the `BAT1` backup connector. **That result is recorded and
the question is closed for M0.**

| | |
|---|---|
| Status | **DEFERRED by owner decision.** Not passed. |
| Cause | Missing backup hardware, not a firmware defect — audit in `M0_CLOSURE_CANDIDATE.md` §6 |
| Consequence | The wall-clock time is lost on every power interruption |

**Nothing is required of you here.** You have decided that RTC backup hardware
is optional provided a reliable date/time configuration mechanism exists, and
that battery operation will be evaluated in M7. The firmware will determine at
startup whether the time is trustworthy, run a **fallback daytime village** when
it is not, and adopt a valid time the moment one is supplied — with no menu and
no prompt, ever. The full decision record is
`docs/architecture/POWER_AND_TIME.md`.

So after a power cycle, `rtc get` reporting `OSCILLATOR_STOPPED` is the expected
and accepted behaviour of the board as it stands. If you want the clock set for
the soak, just set it again — it will hold until the next power interruption.

---

## 8. Test 7 — autonomous operation

```
visual 7
fps 30
bl 80
```

Close PuTTY completely. **Unplug the USB cable from your PC and power the board
from something that is not a computer** — a phone charger or a USB power bank.

Leave it for **10 minutes**.

| Question | Your answer |
|---|---|
| Does it run correctly with no computer attached? | |
| Same picture as with PuTTY connected? | |
| Any difference at all? | |

> USB serial has no host in this configuration. The firmware is written not to
> block on it, but that has never actually been tested with no host present —
> and "the owner's only interaction is to supply power" is the product's premise.

---

## 9. Results summary

| # | Test | Pass / Fail / Deferred |
|---|---|---|
| 1 | Boots into the production baseline unaided | |
| 2 | Static landscape stable | |
| 3 | Staged animation at 30 FPS | |
| 4 | 30-minute soak clean | |
| 5 | Three power cycles | |
| 6 | Runtime memory stable | |
| 7 | RTC set and read-back | |
| 8 | RTC retention | **DEFERRED — tested, failed, deferred by owner decision. Not passed.** |
| 9 | Autonomous, no terminal | |
| 10 | Zero DMA errors and stall recoveries throughout | |

| Question | Your answer |
|---|---|
| **Do you approve the rendering and timing architecture?** | |
| **Do you approve closing M0 and starting M1?** | |
| Anything still bothering you? | |

RTC retention no longer needs an answer here: you have already deferred it.

---

## 10. What to send back

1. **This file**, with the tables filled in
2. **The PuTTY log** — it contains every `visual status`, `memory` and `report`
3. **Your answers to the two approval questions in §9**
4. A photograph of the landscape if you like, though we have had those

### If anything fails

Say which test and what you saw. The fallbacks are all one command:

| Problem | Fallback |
|---|---|
| Shimmer is back | `pclk 16` — the old timing, for comparison |
| Characters blinking | `visual path legacy` reproduces the old behaviour |
| Want the old test cycle | `visual off` |
| Something else entirely | `report` captures everything at once |

Nothing in this release removes anything you had before.
