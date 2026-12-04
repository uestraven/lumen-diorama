# Partial Fourteen-Element Hardware Baseline — E06-A

| | |
|---|---|
| Supplied by | The owner, as a correction to the E06-B.1 handoff, 2026-12-04 |
| Configuration | **Fourteen** environmental elements, Candidate B, `v0.2.6-m1a-e06a` |
| Status | **PARTIAL.** Eight figures supplied. **Not complete quantitative acceptance** |
| Supersedes | Nothing. It stands **alongside** `M1A_E05_TELEMETRY.md` (twelve elements), which remains valid for what it measured |

**This record corrects an error in the E06-B.1 handoff and in several status
documents, which stated that the twelve-element E05 session was the project's
only quantitative hardware evidence. It was not. A partial fourteen-element
capture had been supplied.**

---

## 1. The figures, exactly as supplied

| Figure | Value |
|---|---|
| Worst update duration | **18,709 µs** |
| Runtime static allocation | **487,040 B** |
| Free heap | **37,248 B** |
| Heap used | **0 B** |
| Core-0 stack high-water | **2,240 B** — a **lower bound** |
| Stall recoveries | **0** |
| Breeze coordination | **OK** |

Seven quantities and one state. Nothing below adds to them.

### The raw capture

**The owner's message states that the original serial capture accompanies it.
No capture file was received in this session** — the message carried the
summarised figures above and no attachment. The raw text has therefore **not**
been archived, and this document is the normalised record only.

Per the standing rule that the original serial output is preserved alongside
any normalised record, the raw capture should be added to this file when it is
available. **It has not been reconstructed and must not be.**

---

## 2. What is NOT in this record

Every field below was part of the capture requested at E06-A acceptance and is
**not among the figures supplied**. None is inferred, and none may be quoted
from the twelve-element session as though it were a fourteen-element figure.

| Not supplied | Why it matters |
|---|---|
| **Worst dirty area** | The headline figure the performance analysis wants. The static projection is 44,456 px (19.30%); **no measured fourteen-element figure exists** |
| **Forced vs natural attribution** | `env on` forces all fourteen to commit in one update and produces exactly the dirty-area figure a natural alignment would. Without the split, a worst case cannot be attributed — which is why the split was implemented |
| Regions, bands per update | |
| Compose duration | |
| **Framebuffer write: per-band, per-region and the per-update sum** | R46's three durations. Implemented in `v0.2.6`, **never read back** |
| Beam waits — count, total, worst band, worst update | |
| **DMA errors** | **Stall recoveries were reported as 0. DMA errors were not reported.** The two are separate counters and one does not imply the other |
| Phase changes, skipped poses, avoided redraws, per element | The sequence mechanism's return, and the one figure the gate requires to be zero |
| Panel frame count and refresh rate | |
| Tick rate | |
| Application frame rate | Environment mode is unpaced and cannot produce one. Risk R25 |
| Elapsed interval of the session | **So none of the above can be converted into a rate even if it were supplied** |

---

## 3. Runtime accounting vs linker-map accounting — the figures agree

The two memory numbers in this project are **both correct and deliberately
different**, and this capture confirms the relationship rather than
contradicting it.

| | Value | Source |
|---|---|---|
| Runtime static allocation | **487,040 B** | the firmware, measuring to `__end__` |
| Linker-map static, `v0.2.6` | **489,080 B** | `scripts/check_memory.py`, summing section sizes |
| **Difference** | **2,040 B** | |

**2,040 B is exactly the documented offset.** Risk R26:

- the script counts the SDK's **2,048 B `.heap`** section, which the firmware
  does not, because the firmware measures up to `__end__` = `__bss_end__` =
  `0x20076D78`, which is where `.heap` *begins*;
- plus **8 B** of inter-section padding the section sum misses.

**+2,048 − 8 = 2,040.** The two accountings differing by precisely that amount
is a consistency check passing, not a discrepancy.

The same offset appears in the free figures:

| | Value |
|---|---|
| Runtime free heap | **37,248 B** |
| Script's free (heap + margin), `v0.2.6` | **35,208 B** |
| Difference | **2,040 B** |

**The script's figure is the conservative one and remains the one to budget
against.** Quote the runtime figure as a runtime measurement and the script
figure as the budget; never substitute one for the other.

**Heap used is 0 B**, consistent with the no-dynamic-allocation-after-init rule
across the whole project.

---

## 4. Worst update duration — what can and cannot be said

| | |
|---|---|
| Fourteen elements, measured | **18,709 µs** |
| Twelve elements, measured (`M1A_E05_TELEMETRY.md`) | **15,565 µs** |
| Difference | **+3,144 µs, +20.2%** |

**Both are worst-case single observations from different sessions of different
lengths**, and the elapsed interval of this one was not supplied. So:

- The comparison is a **comparison**, not a scaling law. Two elements were added
  and one retired between the two builds, the retired one was the least
  efficient in the scene at 330 px/band, and the three new regions are
  883/640/626. Nothing here licenses extrapolation to a further element count.
- **18,709 µs is 56.1% of the 33,333 µs period at 30 FPS.** That arithmetic is
  sound, and what it does *not* establish is that the mode achieved 30 FPS:
  **environment mode is not frame-paced** — `visual_tick()`'s `kEnvironment`
  branch returns before the deadline check — so 33,333 µs is a production target
  rather than a limit that mode enforces. Risk R25.
- A worst case says nothing about how often it occurs. The frequency figure
  (`natural_all_change`, `max_natural_simultaneous`) was **not supplied**.

---

## 5. Stack — the projection now rests on a fourteen-element measurement

| | |
|---|---|
| Core-0 stack high-water | **2,240 B of 8,192 — 27.3%**, a **lower bound** |
| Same figure at twelve elements | **2,240 B** |

The figure is **unchanged between twelve and fourteen elements**, which is what
the architecture predicts: the per-element state is static, and the only
stack-resident structure that grows with the workload is the dirty list, which
was already sized for 40 regions in both builds.

It is a **lower bound** — the high-water mark is sampled, not continuously
tracked — so the true figure is ≥ 2,240 B.

**Consequence for E06-B.1:** the `kMaxDirtyRegions` 40 → 64 raise adds 384 B to
a stack-resident local, projecting **2,624 B of 8,192 — 32.0%**. That projection
now rests on a fourteen-element measurement rather than only on a twelve-element
one. **It is still arithmetic** and must be replaced by a `memory` reading from
a build that contains the raise — which no capture yet covers.

---

## 6. Breeze coordination

**OK.** The three E06-A regions share one 6,000 ms cycle and differ only by
`phase_offset_ms`, and `env_breeze_coordinated()` confirms at run time that all
three are present, on one cycle, with the 500 ms offset ladder intact.

This is a structural property rather than a maintained one — the phase derives
from absolute elapsed time plus a fixed offset, so no operation stores a start
instant that could drift — so `OK` is a confirmation that the compiled
configuration is the approved one, not evidence that drift was survived.

It corroborates the owner's artistic observation that the gust reads as one
passing breeze travelling outward from the trunk.

---

## 7. What this record does and does not establish

**Establishes:**

| | |
|---|---|
| A fourteen-element configuration **ran on the board** and reported telemetry | |
| Runtime and linker-map memory accounting **agree**, to the documented 2,040 B | |
| **No heap is used at run time** | |
| The stack high-water is **unchanged** from twelve to fourteen elements | |
| The worst update at fourteen elements is **18,709 µs** | |
| Stall recoveries: **0** | |
| The coordinated breeze is **intact in the shipped configuration** | |

**Does not establish:**

| | |
|---|---|
| Complete quantitative acceptance of the fourteen-element environment | **Explicitly not claimed** |
| The worst dirty area at fourteen elements | Not supplied |
| Blanking containment | No write duration was supplied, and it would not be provable from one anyway |
| Any application frame rate | Environment mode cannot produce one |
| That DMA errors were zero | **Not reported.** Stall recoveries were |
| That no poses were skipped | Not reported |
| Anything about the E06-B.1 moving-object path | This capture predates it entirely |

---

## 8. Standing corrections

Several documents stated that the twelve-element E05 session was the project's
only quantitative hardware record. **That was wrong** and is corrected in:

- `docs/milestones/M1A_E06B1_PHYSICAL_VALIDATION.md` §4.2
- `docs/milestones/M1A_E06B1_INTEGRATION.md` §13
- `docs/milestones/M1A_OUTSTANDING_VALIDATION.md`
- `docs/milestones/M1A_ENVIRONMENT_ACCEPTANCE.md` §4
- `docs/milestones/M1A_E06A_ACCEPTANCE.md`
- `docs/PROJECT_STATUS.md`
- `CLAUDE.md`

The accurate statement is: **there are two quantitative hardware records — a
complete twelve-element session and a partial fourteen-element one — and
neither amounts to complete quantitative acceptance of the current scene.**

---

**No firmware was modified by this correction.**
