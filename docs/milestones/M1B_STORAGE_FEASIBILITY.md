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
```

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
| 7 | Whether a fitted card perturbs the panel **electrically**, with no code touching it | Cheap to check: re-run the static comparison with the card in |
| 8 | Core 1's suitability for SD work | Risk R11; core 1 has never run |
