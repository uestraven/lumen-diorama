# Environmental Animation — Physical Comparison Procedure

**For the owner.** The first time Willowbrook moves on its own.

Allow about **40 minutes**, most of it looking rather than typing.

> **Planned, not ready.** This procedure cannot run until the environmental
> artwork exists and the changes in `docs/art/M1A_ENVIRONMENT_CONTRACT.md` §10
> are implemented. It is written now so the artwork is authored against a known
> comparison, as the static comparison was.
>
> **The first run covers the waterwheel alone.** Owner's direction: E01 is the
> first environmental pilot and E02–E05 are not commissioned. §2 is written for
> all five because the procedure outlives the first run; **for the wheel-only
> pilot, run §1, §2's E01 row, §4, §5 and §6 and skip the rest.**

---

## Before you start

| | |
|---|---|
| What is in the build | Candidate B's approved background, plus up to five animated environmental elements, each independently switchable |
| What you are judging | Whether the **environment feels alive on its own** — with no characters at all |
| What is **not** being judged | The artistic candidate. This is Candidate B only |
| What to watch for above all | **Flicker in scenery that should be still** |

### The one question this procedure exists to answer

**Does the scene feel alive with nobody in it?**

That is the premise of the whole reprioritisation. A watermill whose wheel turns
and whose stream moves is a place, even when empty. If the answer is no, the
elements or their speeds are wrong, and that is worth knowing before ten
characters are animated on top.

### The specific technical risk

Animated water is drawn as a **mask** over the background: only water pixels are
painted, and the stonework, banks and plants beside them come from the background
and are never touched. That is deliberate — **56.5% of the obvious rectangular
water regions is stationary scenery**, measured on your approved artwork, and
redrawing it every phase is how flicker gets in.

**If the masks are imperfect, you will see scenery shimmer at the edge of the
water.** It is the single most important thing to look for, and §4 is about
nothing else.

---

## 0. Two kinds of command

| Label | Where you type it |
|---|---|
| **WINDOWS** | PowerShell or Command Prompt on your PC |
| **BOARD** | The PuTTY window connected to the board |

---

## 1. Flash and verify

**WINDOWS:**

```powershell
Get-FileHash .\lumen-m0.uf2 -Algorithm SHA256 | Format-List
```

Compare against the full 64-character checksum in the release notes.

1. Unplug the board. 2. Hold **BOOT**, plug in USB-C, release **BOOT**.
3. Drag the UF2 onto the `RP2350` drive. 4. It reboots. That is correct.

**PuTTY:** Serial, your `COMn`, 115200. Set **Session → Logging → All session
output** to `C:\Users\<you>\lumen-env.log` **before** you start — the
application-rate line was truncated last time.

---

## 2. One element at a time

**Each element alone, over the still background.** This is how a flickering mask
is found; with everything moving at once it hides.

**BOARD** — for each in turn, look for **at least 45 seconds**:

```
env off
env e01          waterwheel
```

| Element | Command | Look for |
|---|---|---|
| **E01** waterwheel | `env e01` | Rotation closes seamlessly — no jump as it comes round. **Nothing beside the wheel moves**, and the foreground stone wall still occludes it correctly. **The first pilot** |
| **E02** waterfall | `env e02` | Falls convincingly. **Rock and stonework beside it perfectly still** |
| **E03** river | `env e03` | Drifts, does not pulse. **Banks and reeds perfectly still** |
| **E04** chimney smoke | `env e04` | Rises and dissipates. Does not visibly restart. Does not clip at the top |
| **E05** vegetation | `env e05` | **Subtle.** A stir, not a wave. Easy to miss, and that is correct |

For each, fill this in:

| | E01 | E02 | E03 | E04 | E05 |
|---|---|---|---|---|---|
| Convincing? | | | | | |
| **Any flicker in nearby still scenery?** | | | | | |
| Loop visibly repeating? | | | | | |
| Speed right — too fast, too slow? | | | | | |
| **Any visible rectangle edge or seam?** | | | | | |

> **A visible rectangle edge** means a reconstructed patch does not match the
> approved artwork around it. Report it immediately — it is ours to fix and it is
> not a judgement call.

---

## 3. All together

```
env all
```

Look for **three minutes**, then again from across the room.

| Question | Your answer |
|---|---|
| **Does the scene feel alive with nobody in it?** | |
| Is it peaceful, or busy? | |
| Does anything draw the eye more than it should? | |
| Does anything look mechanical or obviously looped? | |
| Would you be happy glancing at this for a year? | |
| Is anything moving that should be still? | |

### If a per-update rendering budget is in the build

Environmental phase changes may be **deferred by one update** when several want
to change at once. **Whether that is visible is not established** — it is not
claimed to be imperceptible, and deferral under load is systematic rather than
random, so it would bias toward the busiest moments.

| Question | Your answer |
|---|---|
| With everything moving, does any element **stutter or hesitate**? | |
| Does it happen more when more is moving? | |
| `env status` → `deferrals` and `max consecutive deferrals` | |
| Is the worst deferral count bounded, or climbing? | |

> Starvation prevention means **no element may be deferred indefinitely.** A
> climbing maximum is a defect, not a tuning question.

| Question | Your answer |
|---|---|
| Which element contributes most? | |
| Which contributes least? | |
| Anything you would remove? | |
| Anything missing? | |

---

## 4. Flicker hunt — the important part

Technical faults, not artistic judgements. **Report any of these immediately.**

```
env all
```

Then look **specifically at the boundaries** — where moving water meets still
stone, where the wheel meets the mill, where vegetation meets what is behind it.

| | Seen? Where? |
|---|---|
| **Shimmer or crawl in stationary scenery** | |
| A thin line of pixels pulsing at a water edge | |
| Scenery inside a water area appearing to move | |
| A rectangular patch slightly different from around it | |
| Any element leaving a trail or residue | |
| Tearing — a horizontal split | |
| Whole-image flicker | |

### Prove the still parts are still

```
env off
fbhash
```

wait **10 seconds**, then `fbhash` again.

| Record | Result |
|---|---|
| First CRC-32 | |
| Second CRC-32 | |
| `UNCHANGED`? | |

> With all animation off the framebuffer must be **bit-identical** after ten
> seconds. If it is not, something is writing when nothing should be.

---

## 5. Speed and timing

```
env all
fps 30
env status
```

| Check | Expected | Your result |
|---|---|---|
| `application rate` | **capture the whole line** | |
| `dirty area, mean` | ≈ 3% of panel, environment only | |
| `dirty area, worst` | up to **20%** | |
| `regions merged, worst` | under 40 | |
| `framebuffer write, worst` | **inside 986 µs** | |
| `dma errors` | **0** | |
| `stall recoveries` | **0** | |
| `heap used` | **0 bytes** | |
| `core0 stack high water` | well under 8,192 | |

Then slower and faster, to judge the pace rather than the mechanism:

```
env speed 70
env speed 130
env speed 100
```

| | Your answer |
|---|---|
| Is 100% the right overall pace? | |
| Which element wants to be slower? | |
| Which wants to be faster? | |

---

## 6. Memory

```
memory
```

| Check | Expected | Your result |
|---|---|---|
| `heap used` | **0 bytes** | |
| SRAM reserve | **≥ 16,384 B** | |
| `core0 stack high water` | well under 8,192 | |

> Environmental artwork costs **zero SRAM** — read from flash in place. The only
> SRAM change is 256 bytes for a larger dirty-region list.

---

## 7. Your verdict

| Question | Your answer |
|---|---|
| **Does the environment feel alive without characters?** | |
| Is it peaceful enough to live with? | |
| Which elements are approved as they are? | |
| Which need revision, and how? | |
| Anything to add or remove? | |
| **Any flicker anywhere?** | |

**Revisions are expected.** Legitimate outcomes include "the wheel is too fast",
"the vegetation is invisible — make it more", "the vegetation is too much — make
it less", and "the river is right but the waterfall pulses".

**No artistic candidate is selected by this procedure**, and candidates A and C
have no environmental animation yet.

---

## 8. What to send back

1. **This file**, with the tables filled in
2. Your verdict from §7
3. Both `fbhash` values from §4
4. The `env status` block from §5 — **the whole thing**
5. The PuTTY log
6. **Photographs**, and if you can, a short **video** — looped animation is one
   of the few things a still photograph cannot show

### Every command

```
env off              all environmental animation off, background held
env e01 .. e05       one element at a time
env all              everything
env status           full report
env speed <pct>      global speed scale, for judging pace
fbhash               CRC-32 of the framebuffer; run twice
fps 30               pacing target
memory               runtime memory
status               what is showing, clock, path
```
