# M1-B Task S — microSD Storage Feasibility

**Planned, not started.** A focused feasibility investigation added to M1-B by
owner decision on 2026-12-03, after confirming a 32 GB microSD card is installed.

Architecture and rationale: `docs/architecture/STORAGE_ARCHITECTURE.md`.
This document is the **test plan**: what gets measured, how, in what order, and
what each result would mean.

**Nothing here runs during M1-A.** The three-candidate artistic comparison is
not interrupted.

---

## 1. The question

**Can the microSD card serve expanded environmental artwork without
destabilising the validated rendering architecture?**

Decomposed into three questions that can actually be answered:

| | Question | Answered by |
|---|---|---|
| **Q1** | Does the card work at all on this board, and how fast is it? | Tasks S1–S6 |
| **Q2** | Does using it disturb the panel? | Tasks S7–S10 — **the one that matters** |
| **Q3** | Does it fail safely? | Tasks S11–S12 |
| **Q4** | Can dirty regions still be restored from clean background pixels? | **Task S13 — an acceptance requirement** |

**Presence is not capability.** A 32 GB card is installed and — **owner-reported
physical validation, 2026-12-03** — was installed throughout the M1-A static
comparison and the ten-character benchmark without disturbing the panel
(evidence level 0a, **PASS**). That is a real result for the **quiet** case: no
`sd` command was run, so the bus was never clocked and GPIO10–15 stayed
unconfigured.

**It establishes nothing about the three claims this task exists to settle.**
Initialisation, filesystem access and read performance have **no evidence behind
them**, and concurrent SD/scanout operation — level 3, **the gate** — is exactly
the case 0a does not cover. Ladder in `STORAGE_ARCHITECTURE.md` §9d.
**All SD feasibility tests remain pending.**

**Q2 is the whole investigation.** A card that reads at 10 MB/s and costs one
visible artefact per transition is useless to this project; a card that reads at
1 MB/s and is invisible is a success. The scanout has no frame memory, no
tearing-effect output, and PIO cannot report a TX underrun (risk R15) — so an
underrun appears as a visible smear and **cannot be counted in software**. Q2 is
settled by the owner's eyes, not by a counter.

---

## 2. Non-negotiable constraints

| | |
|---|---|
| **Do not format the installed card** | Without explicit owner authorisation |
| **Do not modify existing contents** | Without explicit owner authorisation |
| **Read-only mounting initially** | Write paths come later, and only with authorisation |
| **Preserve the 16 KiB SRAM safety reserve** | It is not available to the SD path |
| **Do not change the validated M0 rendering architecture** | `M0_FINAL_REPORT.md` §13 is locked |
| **Do not assume deterministic frame-time access** | `STORAGE_ARCHITECTURE.md` §4 |
| **The device must remain functional with no card** | Including an unreadable or corrupt one |

The existing non-destructive test policy — never format, never overwrite, remove
only our own file, verify by checksum — is already implemented and host-tested
in `engine/src/storage.cpp` and `tests/test_storage.cpp`. **It was written for
exactly this moment and must be the only path that ever writes.**

> The owner's card presumably has the owner's data on it. An untested
> filesystem writer does not fail by reporting a failed test; it fails by
> corrupting that data. This is why write support was deferred in M0 and why it
> stays deferred until read paths are proven and the owner authorises writing.

---

## 3. Tasks

### S1 — Physical card detection

Attempt initialisation and report the result. There is **no card-detect pin**,
so presence can only be inferred from an initialisation attempt; the firmware
already reports the attempt's outcome rather than claiming to detect anything.

| Record | |
|---|---|
| `sd status` init result | one of the seven `InitResult` values |
| Card type | SDSC v1 / SDSC v2 / **SDHC-SDXC expected** for 32 GB |
| Capacity from CSD | compare against 32 GB nominal |
| Block count | |

**Pass:** initialisation succeeds, type and capacity are plausible.
**A 32 GB card must report as SDHC/SDXC with block addressing.** If it reports
byte addressing, the CSD decode is wrong and every later measurement is
suspect.

### S2 — Interface and pin assignment verification

The non-touch board has **no published schematic** (risk R1). The SD pin
assignment is inherited from the touch variant and is an **assumption**.

| Check | Method |
|---|---|
| SPI mode works on GPIO10/11/12 + 15 as software CS | S1 succeeding is the proof |
| 4-bit SDIO on GPIO10–15 | Only provable by running an SDIO driver |
| No interference with GPIO16+ | Display pins are a separate window; confirm by observation |

**S1 succeeding establishes the SPI-mode pinout empirically**, which is worth
more than the inherited schematic. SDIO remains unproven until S6.

### S3 — Filesystem compatibility

| Check | |
|---|---|
| MBR partition table readable | Already implemented, read-only |
| BPB / filesystem type | FAT32 expected on a 32 GB card; exFAT possible and **would need a different driver** |
| Cluster size, reserved sectors, FAT count | Read and report |
| Directory enumeration | Read-only |

**Report what is on the card; change nothing.** If it is exFAT, say so and stop
— exFAT support is a separate decision with licensing and complexity
implications, not something to discover halfway through an implementation.

### S4 — Read-only mount

Mount read-only, list a directory, read a known file, verify by CRC-32.

The checksum machinery exists and is host-tested (`engine/src/checksum.cpp`).
**Verify every read.** A silently wrong byte in a background is a visual
artefact that will be investigated as a renderer bug.

### S5 — Sequential and random-read performance

Two access patterns, because they are what the architecture actually does.

| Pattern | Why | Target |
|---|---|---|
| **Sequential**, 460,800 B — one full background | The transition case | Measure MB/s |
| **Small-region random**, 512 B–4 KiB at scattered offsets | A sprite frame, a water phase, a region of a large image | Measure MB/s and per-read latency |

Random reads will be **much** slower per byte than sequential; that is expected
and is why the architecture prefers whole-asset transition reads over
region-level access.

Compare against the calculated ceilings: **1.56 MB/s** for SPI at 12.5 MHz,
**10.4 MB/s** for 4-bit PIO SDIO at 20.83 MHz
(`STORAGE_ARCHITECTURE.md` §4). A measurement far below the SPI ceiling points
at command overhead or the filesystem, not at the card.

### S6 — Read latency: mean, worst case, percentiles

**The most important measurement in the task, and the one most likely to be
reported badly.**

| Statistic | Why |
|---|---|
| Mean | The least useful. Will look reassuring |
| **Worst case** | What would tear a frame |
| p50 / p90 / p99 / p99.9 | Where the tail actually lives |

Use the existing histogram machinery (`engine/include/lumen/stats.h`), which is
host-tested. **Its percentiles are bucket upper bounds and never understate** —
say so when quoting them, per the project's measurement rules.

Sample size must be large enough to see the tail: a card's garbage collection
may stall one read in thousands. **Run tens of thousands of reads, not
hundreds.** A clean worst case over 500 reads establishes nothing about a card
that stalls every 10,000.

If SDIO is implemented, run S5 and S6 on **both** paths. The comparison is the
evidence for choosing one.

### S7 — SRAM overhead of the driver and filesystem

Measured from the linker map, not estimated.

| Component | Budget |
|---|---|
| Driver static state | |
| Filesystem objects, sector buffers | `STORAGE_ARCHITECTURE.md` §6 estimates 1.2–2 KiB. **Replace the estimate with the map figure** |
| Streaming buffers | A design choice, §6 |
| **Total available** | **19,852 B.** The 16 KiB reserve is excluded and stays excluded |

`scripts/check_memory.py` already enforces the reserve and fails the build if it
is breached. **Do not relax it.** If the SD path does not fit, the path changes,
not the reserve.

Recall from §6 of the architecture document: **double-buffering a full 11,520-byte
staging band needs 23,040 B and does not fit.** Confirm from the map rather than
trusting that arithmetic.

### S8 — Resource conflict audit

| Resource | Check |
|---|---|
| PIO | SDIO must use **PIO0**, reserved for it since M0. The display's 4 state machines across pio1/pio2 must be untouched |
| DMA | SD must use **`DMA_IRQ_0`**, reserved since M0. Scanout owns `DMA_IRQ_1` |
| GPIO | SD on 10–15; display locked to base 16; LCD data on 24–39. Confirm no claim overlaps |
| Interrupts | Scanout completion is the **only** vsync signal. SD handling must not delay it |
| Core 1 | Unused and untested (risk R11). Using it is attractive and unproven; if used, that is a separate validation |

### S9 — Simultaneous LCD scanout and SD access — **the critical test**

Sustained SD reads with the panel live, for a long time, on static artwork where
any artefact is obvious.

```
cand b            a detailed background, composed once and held
fbhash            baseline CRC-32
<sustained SD reads for 10+ minutes>
fbhash            must be IDENTICAL
```

| Observe | Pass |
|---|---|
| Any shimmer, flicker, tearing, smear or band | **None** |
| `fbhash` before and after | **Identical** — proves the framebuffer was untouched |
| DMA errors, stall recoveries | **0** |
| Panel frame counter | Advancing at ~57.7 Hz throughout |

**Why static artwork:** if `fbhash` is unchanged and the panel still shows a
defect, the cause is downstream of the framebuffer — bus contention starving the
scanout DMA — which is precisely the hypothesis under test. A moving scene
cannot separate those.

**This is the test that can invalidate the architecture.** If sustained SD reads
visibly disturb the panel, the card cannot be read while the display is live,
and the design question becomes whether reads can be confined to blanking
intervals — 986 µs at a time — or to moments when the scene is quiescent.

### S10 — Streaming a native RGB565 background through bounded buffers

The real operation: read a 480×480 background from the card and get it onto the
panel through the **existing** staging band, band by band, with no full-screen
buffer.

```
microSD ──block read──► bounded buffer ──compose──► staging band ──commit──► framebuffer
                                                   (11,520 B, 40 bands)
```

| Measure | |
|---|---|
| Total transition time, card to panel | |
| Worst per-band read | |
| Worst **exposed framebuffer write** | compare against 986 µs blanking |
| Visible artefact during the sweep | **must be none** |
| Peak SRAM | within 19,852 B |

**Baseline for comparison already exists.** `cand a | b | c` performs this exact
composition from flash, and the owner reported it perfectly stable with a worst
exposed write of 668 µs. **The difference between that and the SD-sourced
version is the cost of the card** — a clean A/B with one variable, which is why
it is worth doing this way rather than inventing a new test.

**Avoid a full-screen decompression or staging buffer.** 460,800 B does not
exist, and the M1-A brief already forbids it.

### S11 — Visual stability during asset loading

S9 tests reads with a static scene; S11 tests reads with the diorama **running**.

| Scenario | Expect |
|---|---|
| Characters animating while a background is read | Animation may slow; must not stutter visibly or tear |
| A transition triggered mid-animation | Swept, clean |
| Repeated transitions, back to back | No accumulation of artefacts |

The architecture's claim is that a storage stall costs **frame rate, not
stability** (`STORAGE_ARCHITECTURE.md` §4). S11 is where that claim is either
confirmed or refuted by observation.

### S12 — Failure recovery

**The device must remain fully functional with no card.** Four cases:

| Case | Required behaviour |
|---|---|
| **No card fitted** | Village runs from flash. A log line. **Nothing on screen** |
| Card present, initialisation fails | Same |
| Card readable, filesystem unrecognised or corrupt | Same |
| Card fails **mid-read**, having worked | Fall back to the flash asset; never show a partial background |

| Must never happen | |
|---|---|
| An error message on the panel | LUMEN is observed, not operated |
| A retry loop the owner can perceive | |
| A hang, or a reset | A reset after nine days is a product failure |
| A partially drawn background held on screen | |

**Test by removing the card**, with the owner's agreement — the socket is
push-pull and this is non-destructive. Test corrupt-filesystem handling against
**host mocks**, not by corrupting the owner's card.

### S13 — Active-background restoration — **an acceptance requirement**

**Added by owner direction. This is a pass/fail acceptance requirement for
M1-B, not an investigation that may report inconclusively.**

#### The requirement

> **Dirty-region restoration must have access to clean background pixels with a
> bounded, frame-compatible latency, for every region updated in every frame.**

The staged renderer composes each dirty region **complete** — background, then
smoke, then depth-sorted characters — because background-then-sprites is what
made characters blink in M0-F. So every frame in which anything moves needs
clean background pixels underneath it, at random positions, inside the frame.

**An active background held only on microSD cannot satisfy this** (§4, risk
R29). `STORAGE_ARCHITECTURE.md` §9a works the conflict through and ranks five
approaches; the leading one is that **the active environment is always
flash-resident**, which also happens to fit — all sixteen principal variants
occupy 43.9% of flash at candidate B's resolution and 5.5% at A's.

#### What S13 must establish

| # | Must show | Method |
|---|---|---|
| 1 | Restoration from a **flash-resident** background holds the existing performance, with the full character count | `visual bench` with real artwork. Baseline exists: worst exposed write 668 µs, mean update 21,389 µs |
| 2 | Worst-case restore latency per region is **bounded and measured** | Instrument `compose_region()` separately from the commit |
| 3 | No SD read occurs on any restore path | **By construction and by audit**, not by measurement — a code-level invariant, so assert it in review |
| 4 | An environment can be made active **only after** it is flash-resident | Design review of the promotion path |
| 5 | The approach ranking in §9a is confirmed or corrected **by measurement** | The arithmetic is calculated, not measured |

#### Acceptance

| | |
|---|---|
| **PASS** | Restoration is flash-backed, bounded, and measured at the full character count with no visible artefact |
| **FAIL** | Any restore path can reach the card, or restore latency is unbounded |

**A FAIL is not a storage problem; it is an architecture problem**, and the
response is to re-scope the variant library, never to relax §4.

> **The honest expectation going in:** S13 passes trivially *if* the active
> environment stays in flash, because that is what the M1-A build already does
> and what the owner already validated. The work is in proving the invariant
> holds as the library grows — not in making restoration work.

### S14 — Runtime flash programming — **evaluation only, conditional**

**Only investigated if the variant library is shown to outgrow flash.** §9a.1
says the principal sixteen do not, so this task may be skipped entirely — and
skipping it is the preferred outcome, because its failure modes are a dead panel
and a corrupted environment.

If it is investigated, the owner named five evaluations:

| # | Evaluate | Known going in |
|---|---|---|
| 1 | **Flash endurance** | 113 sectors per background, ~1,460 transitions/year, 100,000-cycle rating **[vendor-typical, confirm against the W25Q128JV datasheet]** → decades. **Not the problem** |
| 2 | **Execution restrictions** | Nothing may be fetched over XIP during erase or program |
| 3 | **XIP availability** | Unavailable per operation. The main loop stalls, which is **lateness, not instability** — acceptable |
| 4 | **Scanout continuity** | **THE HAZARD.** See below |
| 5 | **Power-loss recovery** | Needs A/B banks, a validity marker and a checksum, so the old background stays authoritative until the new one verifies. 921,600 B of flash |

**Why scanout continuity is the hazard, established by reading the code rather
than assumed:**

`firmware/hal/rgb_scanout.cpp` does **not** self-chain the framebuffer DMA — the
completion ISR re-arms it every frame. **If interrupts are masked for longer
than one frame period (17.3 ms at 57.726 Hz), the DMA is never re-armed and the
panel stops.** A 4 KiB sector erase is ~45 ms typical and up to ~400 ms worst
case **[vendor-typical; confirm against the datasheet]** — 2.6 and 23 frame
periods.

The handler is already `__no_inline_not_in_flash_func` and touches only SRAM
globals and DMA registers, so this is not hopeless. The requirement is precise:

> **Every ISR that can fire during a flash write, and everything it touches,
> must be RAM-resident — and interrupts must stay enabled throughout.**

Two audit items, both **from the map file, not by inspection**:

| Hazard | |
|---|---|
| `g_vblank_cb` | The ISR calls a function pointer. A flash-resident target means a ~45 ms stall **inside an interrupt handler** |
| `time_us_32()`, SDK DMA inlines | Confirm RAM-resident or fully inlined |

**Exit for S14:** a written feasibility verdict with the map-file audit behind
it. **No implementation.** Building a runtime flash writer that is not needed is
how a dead panel gets shipped.

### S15 — Transition quality — no objectionable redraw artefact

A variant change writes all 40 bands. **Band order is the whole question.**

| Order | Cost | Expected artefact |
|---|---|---|
| Sequential, top to bottom | 40 commits | **A visible wipe. Objectionable** |
| **Scattered** — bit-reversed or interleaved | 40 commits, **identical** | Reads as a **dissolve** |
| Spread over N frames, 4 bands per frame | 10 frames ≈ 333 ms | Gentler either way |

**Try scattered order first; it costs nothing.** Reordering a loop may convert a
wipe into a dissolve outright, in which case no blending and no second image
source is needed.

Each band commit is already individually atomic and beam-aware, so spreading a
transition across frames is safe by construction — the property the M0
architecture guarantees and the owner validated.

| Measure | |
|---|---|
| Visible artefact, each band order | **Owner's observation.** The deciding evidence |
| Transition wall-clock time | |
| Worst exposed framebuffer write during a transition | against 986 µs |
| `fbhash` stable once the transition completes | must be |

### S16 — Bounded RGB565 alpha blending — feasibility and cost

For fog, rain veils, lighting washes and a cross-fade. The renderer currently
*skips* transparent pixels with no blending, so a translucent veil cannot be
drawn at all.

**Blending happens inside the existing 11,520-byte staging band**, after the
background is composed into it and before the band is committed. **No
full-screen blending buffer and no second framebuffer** — not a restriction
accepted reluctantly, but a consequence of the band already being the working
surface.

| Measure | Calculated estimate to replace |
|---|---|
| Cycles per blended pixel on the M33 | assumed ~10, **unmeasured** |
| A 160×120 localised patch | ≈ 1.3 ms |
| Whole panel | ≈ 15.4 ms — **46% of a 30 FPS budget** |

The per-pixel cost is the figure to measure first: everything else scales from
it. Implementation belongs in `draw_asset_region()`, in the engine, where it is
host-testable — a blend is pure arithmetic and exactly the kind of thing the
two-tier rule exists for.

**Not implemented during M1-A.**

---

## 4. Order, and why

```
S1 ─ S2 ─ S3 ─ S4        does it work at all?            fail here and stop
                 │
                 ├─ S5 ─ S6        how fast, and how bad is the tail?
                 ├─ S7 ─ S8        what does it cost, what does it collide with?
                 │
                 └─ S9 ──────────  DOES IT DISTURB THE PANEL?   ◄── the gate
                      │
                      ├─ S10 ─ S11   the real operation
                      └─ S12         does it fail safely?

S13  ACTIVE-BACKGROUND RESTORATION - an acceptance requirement, runs regardless
S14  runtime flash programming - ONLY IF the library outgrows flash. Prefer to skip
S15  transition quality - scattered band order first, it costs nothing
S16  bounded RGB565 blending - measure cycles per pixel before designing anything
```

**S13 is independent of S1–S12 and must pass either way.** It is about where the
*active* background lives, not about whether the card works — and its leading
answer (flash-resident, `STORAGE_ARCHITECTURE.md` §9a) is what the M1-A build
already does. A card that fails every other task does not excuse a restore path
that can reach it.

**S14 should ideally never run.** The principal sixteen variants fit in flash,
so runtime flash programming is an optimisation for a library that does not yet
exist, with a dead panel as its failure mode.

**S9 is a gate, not a step.** If sustained SD reads disturb the panel, S10 and
S11 are measuring something that cannot be shipped in that form, and the right
response is to re-scope — reads confined to blanking, or to quiescent moments —
not to proceed and report the numbers.

S1–S4 can run on the SPI driver that already exists. S5–S6 are worth running on
SPI **first**: if the SPI path is fast enough for transitions, 4-bit SDIO is an
optimisation rather than a prerequisite, and the simpler path wins. Deciding
that before writing a PIO SDIO driver saves the driver.

---

## 5. Exit criteria

| | Required |
|---|---|
| Card detected, type and capacity correct | **Yes** |
| Filesystem read-only mounted, reads CRC-verified | **Yes** |
| Sequential and random throughput measured | **Yes** |
| Latency mean, worst case and percentiles measured, over a sample large enough to see the tail | **Yes** |
| SRAM cost measured **from the map**, reserve intact | **Yes** |
| Resource conflicts audited | **Yes** |
| **Sustained SD reads cause no visible panel disturbance** | **Yes — the gate** |
| A background streamed from card to panel through bounded buffers, no visible artefact | **Yes** |
| All four failure cases degrade silently to the flash fallback | **Yes** |
| Card not formatted, contents not modified | **Yes** |
| **Active-background restoration is flash-backed, bounded and measured at the full character count** | **Yes — S13, an acceptance requirement** |
| No SD read reachable from any restore path, by audit | **Yes — S13** |
| Transition band order produces no objectionable artefact | **Yes — S15** |
| Per-pixel blend cost measured, if blending is pursued | S16, if pursued |
| Runtime flash programming verdict written, if the library outgrows flash | S14, conditional |

**Exit:** a recommendation on whether, and how, the microSD card is used for
expanded artwork — with measurements behind it, and the owner's physical
observation behind the stability claim.

A **negative** result is a legitimate exit. "The card works but cannot be read
while the panel is live" is a finding, and the architecture survives it: flash
alone already holds a complete Willowbrook, and the variant library becomes a
smaller ambition rather than a broken feature.

---

## 6. What this task will not do

| | |
|---|---|
| Format the card, or modify its contents | Without explicit owner authorisation |
| Implement filesystem write | Read paths first, then authorisation |
| Change the M0 rendering architecture | Locked |
| Spend the 16 KiB reserve | Preserved |
| Treat the card as working memory | It is not memory-mapped; `STORAGE_ARCHITECTURE.md` §2 |
| Implement full-screen continuous redraw or video playback | Explicitly rejected; §5 of the architecture document |
| Make the device depend on a card | It must work without one, silently |
| Run during M1-A | The artistic comparison is not interrupted |
| Allow the **active** background to live on the card | `STORAGE_ARCHITECTURE.md` §9a; S13 is an acceptance requirement |
| Build a runtime flash writer | S14 is an **evaluation**. No implementation |
| Introduce a full-screen blending buffer or a second framebuffer | §9c. Blending happens in the existing staging band |
| Author the sixteen principal backgrounds | **A planning target, not an authorised art-production task** |
| Select the final artistic resolution | The owner's. Candidate B is a **preliminary** preference |

---

## 7. Known unknowns going in

| # | Unknown | Consequence |
|---|---|---|
| 1 | Whether SD DMA into SRAM disturbs the scanout | **The gate.** S9 |
| 2 | Whether the inherited SD pinout is right for the non-touch board | S1 settles it empirically |
| 3 | The card's filesystem — FAT32 or exFAT | exFAT needs a different driver |
| 4 | Worst-case stall length of this particular card | Needs a large sample; cards differ by orders of magnitude |
| 5 | Real SRAM cost of a filesystem | Estimated at 1.2–2 KiB, **unmeasured** |
| 6 | Whether PIO SDIO is needed at all | S5 on SPI may make it unnecessary |
| ~~7~~ | ~~Whether a fitted card perturbs the panel electrically~~ | **RESOLVED — it does not.** The card was installed throughout the M1-A static comparison and the ten-character benchmark; all three backgrounds perfectly stable, benchmark smooth and stable. Evidence level 0a, **PASS**. No re-test required |
| 8 | Core 1's suitability for SD work | Risk R11; core 1 has never run |
| 9 | Whether any ISR reachable during a flash write touches flash — `g_vblank_cb` above all | Decides whether runtime flash programming is possible at all (S14, risk R33) |
| 10 | Real cycles per blended RGB565 pixel on the M33 | Estimated at ~10; everything in S16 scales from it |
| 11 | Whether scattered band order alone makes a transition acceptable | If yes, blending is not needed for transitions (S15) |
| 12 | Whether the art agent can hold geometry identical across 16 variants | A drifting pond is a seasonal-only artefact — the hardest kind to reproduce (R34) |
