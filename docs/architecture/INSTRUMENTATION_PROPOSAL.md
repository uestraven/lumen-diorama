# Minimal Instrumentation Improvements

**Proposed 2026-12-04, after interpreting the first substantial telemetry
session. NOTHING HERE IS IMPLEMENTED, and none of it is implemented during the
current documentation-only task.**

> **The headline finding: most of the "missing" telemetry is not missing from the
> firmware. It was truncated out of the serial capture.** Five of the six gaps
> below are output problems, not measurement problems — which makes them cheaper
> to fix than they look.

---

## 1. What actually went wrong

The owner's session supplied 25 figures and lost about eight. Checking each
against the source:

| Gap | Is it measured? | Is it printed? |
|---|---|---|
| Application update rate (R25) | **YES** | **YES** — `visual status`, `rate_centi_hz` |
| `env updates` / `with a redraw` | **YES** | **YES** — `env status` |
| `two or more changed` | **YES** | **YES** |
| **`every element changed`** | **YES** | **YES** |
| **`most in one update`** | **YES** | **YES** |
| `regions, last` / `bands, last` | **YES** | **YES** |
| Dirty-list overflow flag | **YES** | **YES** — `visual status` |
| Per-element skipped poses, E01–E04 | **YES** | **YES** — one line per element |
| **Total beam-wait time in `env status`** | **YES** | **NO — accumulated and never printed** |
| **Per-region framebuffer write (R46)** | **NO** | — |
| **Forced vs natural redraw** | **NO** | — |

**So only two of the eleven need new measurement.** The rest exist and were
printed; the capture did not survive.

### Why the capture did not survive

Counted from `firmware/diagnostics/console.cpp`:

| Command | Output calls |
|---|---|
| `env status` — summary block | **51** |
| `report_env_element` — per element | up to **17**, ×12 elements |
| `visual status` | **51** |
| `memory` | **22** |

| | |
|---|---|
| **`env status` alone** | ≈ **135 lines** — nine non-vegetation elements at ~5 lines, three vegetation at ~13, plus a 51-line summary |
| **The three commands together** | ≈ **210 lines** |
| What survived | The figures the owner reported cluster at the **ends** of blocks and in the per-element vegetation sections. The simultaneity counters sit in the **middle** of the summary |

**A 210-line burst into a terminal with a bounded scrollback loses the middle.
That is the whole defect.**

---

## 2. The proposal: one compact command

### `env brief` — a fixed, dense, truncation-resistant block

**One screen. Roughly 25 lines. No per-element detail, no explanatory prose, no
rules.** Every figure the acceptance gate asks for, in a fixed order, so a
partial capture is still diagnosable by position.

```
  ENV BRIEF  v0.2.5  up 733s  frames 42312  refresh 57.72Hz
  el 12  upd 21980  drawn 8104  multi 2341  all 1  most 12  fwd 12
  dirty last 3139 worst 36308 (15.75%)  regions last 1 worst 12  bands worst 13
  compose last 1538 worst 12434 us   fbw last 114 worst 873 sum / 412 region
  total last 1917 worst 15565 us   blank 986 us   fits yes
  beam waits 4065  total 182340  mean 45  worst 1874 us
  dma err 0  stall 0  ovf 0
  app rate 29.7/s (target 30)
  heap base 20076D78 limit 20080000 used 0 free 37512  resv ok 21128
  stack 2240/8192
  period 951720000 ms
  e01   ch 4693 sk 0 av 0     e02a  ch 5867 sk 0 av 0
  e02b  ch 4400 sk 0 av 0     e03a1 ch 3520 sk 0 av 0
  e03a2 ch 3520 sk 0 av 0     e03a3 ch 3520 sk 0 av 0
  e03b  ch 2347 sk 0 av 0     e03c  ch 1173 sk 0 av 0
  e04   ch 3520 sk 0 av 0
  e05a  ch 1410 sk 0 av 563  ph 13/14 fr 0 REST
  e05b  ch  795 sk 0 av 797  ph 13/14 fr 0 REST
  e05c  ch 1142 sk 0 av 343  ph 12/13 fr 0 REST
  END
```

**The figures above are illustrative placeholders in the measured format — not
measurements.** `END` is deliberate: its presence proves the capture is
complete.

| Design choice | Why |
|---|---|
| **Two elements per line** where they fit | Halves the per-element line count |
| **Abbreviated keys** | `ch` / `sk` / `av` for changes, skipped, avoided. The format is documented here and in the validation procedure; terseness buys completeness |
| **No prose, no rules, no section dividers** | The existing reports carry explanatory text that is valuable when read and fatal when captured |
| **A terminating `END` marker** | Truncation becomes **detectable** rather than silent — the single most valuable line in the block |
| **Fixed field order** | A partial capture can still be read positionally |
| `env status` kept unchanged | It is the readable report. `env brief` is the capturable one. **Two audiences, two formats** |

---

## 3. The three items that need new measurement

### 3a. R46 — per-region framebuffer-write duration

| | |
|---|---|
| **The problem** | `EnvStats::max_commit_us` is the **sum** across every commit in one update — up to twelve regions, each **independently beam-synchronised**. So "873 µs against a 986 µs blanking interval" compares a distributed sum against one interval, and is **not** proof of containment |
| **The fix** | Track `max_region_commit_us` alongside the per-update sum: one more comparison in `commit_physical_region()`, four bytes of state |
| **Why it matters now** | **E06-A makes one region 3.3× larger.** The question "does a bigger region's single write still fit in its window" cannot be answered by the current statistic, and it is the question Variation A raises |
| Cost | ~4 B, one comparison per region. **No behavioural change** |
| Better still | A `max_band_commit_us` too, since the **band** is the unit that actually waits |

### 3b. Forced redraws versus natural phase changes

| | |
|---|---|
| **The problem** | `env_enable()` calls `force_redraw()`, so `env on` makes **all twelve elements commit in the next tick** regardless of phase — producing exactly **36,308 px**, the same figure a natural twelve-way alignment would produce. **The statistics cannot tell them apart**, so the one observation of the predicted worst case cannot be attributed |
| **The fix** | Count them separately. `PhaseTracker::advance()` already knows which case it is in — it returns true from the `force_` branch — so the renderer needs one extra counter and one flag through `env_tick()` |
| Proposed fields | `EnvStats::forced_updates`, `forced_dirty_px`, and a `max_natural_dirty_px` distinct from `max_dirty_px` |
| **What it buys** | **`max_natural_dirty_px` is the figure the performance analysis actually wants.** The forced figure measures a diagnostic command; the natural one measures the scene |
| Cost | ~12 B of statistics, one bool parameter |

### 3c. Total beam-wait time in `env status`

| | |
|---|---|
| **The problem** | `EnvStats::beam_wait_us` is **accumulated by the firmware and never printed.** `visual status` prints its own equivalent; the environmental report prints only the **count** and the **worst** |
| Consequence | The **mean** beam wait is unknown, so the per-band cost model in `M1A_E06A_CANOPY_REFINEMENT.md` §6 has 4,065 waits and a 1,874 µs worst case and **no average** |
| **The fix** | **One `print_kv_u32` call.** The field already exists and is already maintained |
| Cost | **Zero.** This is a missing line of output, not a missing measurement |

---

## 4. R25 — the application update rate

**Checked in the source rather than assumed. It is measured, it is printed, and
it was truncated.**

| | |
|---|---|
| Where | `firmware/diagnostics/visual.cpp` increments `g_frames` once per update in the `VisualMode::kEnvironment` branch, and `visual_stats().rate_centi_hz` derives the rate from it. `visual status` prints it |
| Why it was absent | **Truncation**, like the other eight. `visual status` is ~51 output calls and the figure is not at the end |
| **So R25 needs no new counter** | It needs `env brief` (§2), and one `visual status` capture |

### But the figure means something narrower than "FPS", and that matters

**In environment mode there is no frame pacing.** The `kEnvironment` branch
returns *before* the `g_requested_fps` deadline check, so the render loop runs
as fast as it can and `env_tick()` does almost nothing on the vast majority of
iterations.

| | |
|---|---|
| What `rate_centi_hz` would report in this mode | **How often `env_tick()` was called** — a free-running loop rate, very likely far above 30/s |
| What it is **not** | A rendered-frame rate comparable to the provisional 30 FPS target |
| **Consequence for the measured headroom** | The worst total update of **15,565 µs** was compared against a **33,333 µs budget that this mode does not enforce.** The comparison is still the right planning figure — 30 FPS is the production target — but it is not a utilisation measurement of anything currently running |
| **The honest statement** | A worst-case update occupies **15,565 µs during which no other update occurs**, and the panel continues scanning out regardless because the framebuffer DMA is re-armed from the vblank interrupt |
| What would make the figure directly meaningful | Measuring under the **paced** path, or reporting **updates that drew** separately from total ticks. `env status` already separates `env updates` from `with a redraw`; **both belong in `env brief`** |

> **The useful rate is `drawn / elapsed`, not `ticks / elapsed`.** An unpaced
> loop that calls `env_tick()` ten thousand times a second and draws eight times
> a second is working exactly as designed, and only one of those two numbers
> describes the workload.

## 5. Cost, and what it is not

| Item | New measurement | New state | New output |
|---|---|---|---|
| `env brief` | none | none | **one new command, ~25 lines** |
| 3a per-region / per-band write | one comparison each | ~8 B | 2 fields |
| 3b forced vs natural | one flag through `env_tick()` | ~12 B | 3 fields |
| 3c beam-wait total | **none** | **none** | **1 line** |
| 4 application rate | **none — already measured** | **none** | 2 fields: ticks **and** drawn |
| **Total** | | **≈ 20 B of static SRAM** | |

| | |
|---|---|
| Against the conservative budget | **20 B of 19,088 B — 0.10%** |
| 16 KiB reserve | **unaffected** |
| Render-path cost | **three integer comparisons per update.** No allocation, no formatting in the hot path |
| **What this is not** | A telemetry framework, a logging subsystem, a ring buffer, or a host-side capture tool. **Five counters and one compact print** |

---

## 6. Recommended order

| | | Why |
|---|---|---|
| **1** | **3c — print the beam-wait total** | Zero cost, one line, and it completes a cost model that is currently missing its average |
| **2** | **`env brief`** | **The single highest-value item.** It converts eight "missing" figures into captured ones without measuring anything new, and the `END` marker makes future truncation detectable instead of silent |
| **3** | **4 — settle R25**, by reading the source first | It may already be measured. Checking is cheaper than adding |
| **4** | **3b — forced vs natural** | Needed before any performance claim about the worst case means what it says |
| **5** | 3a — per-region and per-band write | Needed **before** E06-A's larger region is evaluated, and the reason R46 exists |

**Items 1 to 3 need no new measurement at all.** Items 4 and 5 are a handful of
counters.

---

## 7. Scope

| | |
|---|---|
| This proposal | **PREPARED. Not implemented, and not during this task** |
| Firmware | **UNALTERED** |
| R25 | **OPEN as a capture problem, not a measurement one.** §4 — and the rate to quote is `drawn / elapsed` |
| R46 | **OPEN.** §3a is its fix |
| What it would close | The simultaneity counters, per-element skipped poses for E01–E04, the beam-wait mean, the forced/natural distinction, and the truncation itself |
| What it cannot close | **The 30-minute soak**, which is a session the owner runs, not a figure the firmware prints |

**Related:** `M1A_E05_TELEMETRY.md` (the session this came from and §7's list of
gaps), `M1A_OUTSTANDING_VALIDATION.md` (the register), `docs/RISKS.md` R25 and
R46, `M1A_E06A_CANOPY_REFINEMENT.md` §9 (why E06-A wants 3a).
