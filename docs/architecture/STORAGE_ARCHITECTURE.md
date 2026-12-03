# Storage Architecture — the hybrid tier model

**Owner decision, 2026-12-03: a 32 GB microSD card is physically installed.**

This document records that hardware fact, the three-tier storage model it
enables, and the one property that governs every decision below. It is
**planning and analysis only** — nothing here is implemented, and physical
microSD testing begins in M1-B.

---

## 1. The hardware fact

| | |
|---|---|
| Card | **32 GB microSD, installed in socket `SD1`** |
| Basis | **Owner confirmation, 2026-12-03** |
| Verified by firmware? | **No.** No `sd status` result from a fitted card has been reported |
| Card detect pin | **None exists.** Presence can only be established by attempting initialisation |

The socket, its 4-bit SDIO wiring and its SPI-mode aliases were already
documented as schematic facts in `docs/hardware/HARDWARE_REFERENCE.md` §8. What
is new is that a card is in it.

**Every figure in this document that concerns the card's behaviour is
calculated or inherited from the vendor driver, not measured.** Nothing has been
read from this card. M1-B exists to measure it.

### What this does not change

**The accepted M0 firmware has never run with a card fitted** — P13 passed with
an empty socket, every round. That result still stands, and the reason is in the
code rather than in a measurement: `main.cpp` deliberately does not bring up the
microSD bus at boot, and `sd::init_card()` is called lazily by `sd status` and
`sd test` only. GPIO10–15 are left unconfigured unless one of those commands is
typed. So a fitted card cannot alter the validated rendering or timing
behaviour, because no code path touches it.

That is an argument from the source, and it left one residual: **a fitted card
holds those six pins at different potentials than an empty socket does.** The
argument covers software, not electrical coupling.

**That residual is now closed by owner-reported physical evidence.**

> **The owner confirms the 32 GB card was physically installed during the M1-A
> static comparison of candidates A, B and C, and during the ten-character
> benchmark.** All three backgrounds were *perfectly stable* and the benchmark
> was *smooth and stable*.

So a fitted card does not perturb the panel. **Evidence level 0a: PASS** (§9d).
No repeat of the static comparison is required, and the `[UNVERIFIED]` note this
paragraph used to carry is resolved.

**What that result covers, exactly.** During those tests no `sd` command was
run, so the bus was never brought up and GPIO10–15 stayed unconfigured. The
claim is therefore precise, and worth stating in full rather than rounded up:

| | |
|---|---|
| **Established** | A fitted but **un-initialised** card, its six pins unconfigured, **does not disturb a live 480×480 scanout at 15 MHz** — over three detailed backgrounds and a ten-character workload |
| **Not established** | Anything about a card being *driven*. Initialisation, filesystem access, read performance and concurrent SD/scanout operation **all remain pending for M1-B** |

That distinction is the point of the ladder in §9d: the quiet case is now
evidence, and the active case — risk R28, the gate — is untouched by it.

---

## 2. The property that governs everything

**Flash is memory-mapped. The microSD card is not.**

| | Onboard QSPI flash | microSD |
|---|---|---|
| Access | **XIP — execute/read in place.** A pointer into flash is dereferenceable | Block transfers over SPI or SDIO |
| Cost to read an asset | **Zero SRAM.** The renderer reads flash addresses directly | **The asset must be copied into SRAM first** |
| Latency | Cache miss, sub-microsecond | Command, block read, and whatever the card's controller is doing |
| Determinism | Bounded | **Not bounded** — §4 |

This single difference is why **the card is storage, not additional working
memory**, and the owner's framing is exactly right. It is worth being explicit
about the trap it closes:

> LUMEN's artwork currently costs **zero SRAM** because it lives in flash and is
> read in place, a region at a time, into a staging band that already exists.
> Moving an asset to the microSD card does not extend that property — it
> **removes** it. An SD-resident asset must be copied into SRAM before it can be
> composed, and SRAM is already 93% committed by the framebuffer.

So the card adds 32 GB of *capacity* and **zero bytes of working memory**. It
makes the asset *library* effectively unlimited while leaving the *working set*
exactly as constrained as it was. Any design that treats the card as a way to
hold more live data has misread the architecture.

---

## 3. The three tiers

| Tier | Holds | Why there |
|---|---|---|
| **SRAM** 520 KiB | Framebuffer (460,800 B), staging band (11,520 B), simulation state, stacks | The only memory the scanout DMA can read. Fully committed; 19,852 B uncommitted after the 16 KiB reserve |
| **Onboard flash** 16 MB | Firmware, frequently accessed assets, **the fallback landscape** | Memory-mapped, zero SRAM cost, always present, deterministic |
| **microSD** 32 GB | Expanded environment artwork, seasonal / time-of-day / weather variants, additional environments, persistent world state | Capacity without limit, at the cost of a copy into SRAM and non-deterministic latency |

### The fallback landscape is not optional

**The device must remain fully functional with no card, an unreadable card or a
corrupt card.** This follows from what LUMEN is: *a world the user observes*,
where nothing may ever require attention. A diorama that shows an error because
a card is missing has failed at its one job.

Concretely, onboard flash must always contain a **complete, self-sufficient
Willowbrook**: one background, the full character set, water and smoke
overlays, and whatever a day's cycle needs. The card then supplies *variants* of
things that already exist in flash, never the only copy of anything.

| | Flash | microSD |
|---|---|---|
| Contains a playable world | **Always** | Never required to |
| Role | The floor | Enrichment above the floor |
| Missing | Impossible | **Normal, and silent** |

A missing card must produce a village, a log line, and nothing else. No
on-screen notice, no retry loop the owner can perceive, no degraded mode that
looks degraded.

Current flash usage is 1,102,396 B — **6.57% of 16 MB**, of which 979,224 B is
the three candidate backgrounds. A fallback set is affordable several times
over; flash is not the constraint and never has been.

---

## 4. Why frame-time access cannot be assumed

**Do not assume the microSD card can provide deterministic frame-time asset
access.** This is the owner's instruction and the arithmetic supports it on three
independent grounds.

### (a) Throughput is one to two orders of magnitude below the scanout

| Path | Clock | Theoretical ceiling | Basis |
|---|---|---|---|
| Scanout DMA reading SRAM | 15 MHz pclk × 2 B | **30 MB/s** during active pixels, 26.6 MB/s frame average | Calculated from the production timing |
| Current SPI-mode SD driver | SPI1 at 12.5 MHz, 1 bit | **1.56 MB/s** | `firmware/storage/sd_card.cpp` `kRunClockHz` |
| Vendor PIO SDIO driver | 20.83 MHz, 4 bits | **10.4 MB/s** | `HARDWARE_REFERENCE.md` §8, vendor `bsp_sd_card.c` |

Time to read one 480×480 RGB565 background, 460,800 B, at the theoretical
ceiling — so these are **optimistic**, before command overhead or filesystem
work:

| Path | Best case | Against a 33,333 µs frame budget |
|---|---|---|
| SPI mode, 12.5 MHz | **295 ms** | 8.8 frames |
| PIO SDIO, 4-bit | **44 ms** | 1.3 frames |

Even the fast path cannot deliver a full background inside a frame. This is not
a problem *provided* background changes are **transitions**, not per-frame work
(§5).

### (b) Worst-case SD latency is unbounded from the host's point of view

An SD card is a computer. Its controller performs wear levelling, garbage
collection and block remapping on its own schedule, and a read command issued
while it is busy can stall for **far longer than the mean** — a general property
of the medium, widely documented, not a figure measured for this card.

**Mean read latency is therefore the wrong statistic to design against.** M1-B
measures mean, worst case and percentiles precisely because the mean will look
reassuring and the tail is what would tear a frame.

### (c) The consequence is bounded, and that is the saving grace

The scanout DMA reads **SRAM only, never flash and never the card.** So a slow
or stalled SD read can delay *composition* but can never starve the *panel*.

| A slow read costs | A slow read cannot cause |
|---|---|
| Frame rate | Tearing |
| A late transition | A half-drawn frame |
| A dropped update | Loss of scanout |

This is the same trade that made flash-resident assets compatible with the M0
architecture, and it extends to the card. **Latency does not matter; stability
over weeks does** — and the architecture converts a storage stall into lateness
rather than instability.

**Design rule:** no SD read may ever occur on a path that must complete within a
frame. Reads are issued for transitions, prefetched ahead of need, or performed
while nothing is waiting on them.

---

## 5. How variants reach the panel without continuous redraw

**Retained requirement: localized animation, stable stationary scenery.** The
diorama updates what moved; a background that is not changing is not redrawn.
`fbhash` proving two identical CRC-32 values ten seconds apart is the evidence
standard, and it must keep passing.

**Explicitly rejected: full-screen continuous redraw, and video playback as a
substitute for the engine.** Streaming frames from the card would turn LUMEN
into a video player — continuous full-screen writes, no simulation, no
autonomy, and every property the M0 architecture was built to guarantee thrown
away to save authoring effort. It is not a shortcut to the living diorama; it is
a different and worse product.

So a variant change is a **transition**, and transitions are rare:

| Event | Frequency |
|---|---|
| Time-of-day background change | A few times a day |
| Weather change | Hours apart |
| Seasonal change | Four times a year |
| Calendar event artwork | Rarely, by definition |

Between transitions, nothing about the background is read, composed or written.

### The transition mechanism already exists and is already validated

`cand a | b | c` in the M1-A build composes a complete 480×480 background
through the 11,520-byte staging band in 40 band commits, and the owner reported
it **perfectly stable** on hardware. That is exactly the operation a background
swap needs. **Only the source changes — flash instead of SD.**

```
   microSD  ──block read──►  bounded buffer in SRAM
                                   │
                                   ├── composed into the staging band
                                   │   (background + characters + overlays)
                                   │
                                   └──► one band copied into the framebuffer
                                        40 bands = one complete background
```

A swept transition over several frames is also **artistically better** than an
instant flip — M1-A §4 already records this for day/night lighting. A sunset
that sweeps the screen over half a second reads as a sunset. An instant swap
reads as a glitch.

---

## 6. The SRAM arithmetic, which is the binding constraint

Not the card's capacity. Not flash. **SRAM**, as always.

| | Bytes |
|---|---|
| Total static now | 488,052 |
| Free | 36,236 |
| Safety reserve, preserved | **16,384** |
| **Uncommitted** | **19,852** |

Everything an SD path needs must fit in **19,852 bytes**, and the reserve is not
available to it.

| Candidate design | SRAM | Verdict |
|---|---|---|
| Reuse the existing staging band, sequencing read → compose → commit per band | **0** extra | Fits trivially. Composition stalls on each read, so a transition is slower |
| One extra 11,520 B band, so a read overlaps composition of the previous band | 11,520 | **Fits**, leaving 8,332 B before the filesystem's own needs |
| Double-buffer a full band, 2 × 11,520 | 23,040 | **DOES NOT FIT.** Exceeds the uncommitted 19,852 B |
| A smaller streaming unit, e.g. 2 × 4,096 B | 8,192 | Fits with room. Finer granularity, more read commands |
| FatFS objects and a sector buffer | ≈ 1.2–2 KiB **[ESTIMATE — must be measured]** | Comes out of the same 19,852 B |

**The headline finding of this analysis: double-buffering a full staging band
does not fit.** The obvious design is unavailable, which is worth knowing before
anyone implements it rather than after. The two viable shapes are the zero-cost
sequential one and a smaller streaming unit.

The FatFS figure is an **estimate from the library's documented structure
sizes, not a measurement of this build.** M1-B measures the real cost by
linking the driver and reading the map file. A plan that depends on an
unmeasured number should say which number that is.

---

## 7. What the card makes possible

With 32 GB, storage stops being a limit and **authoring effort becomes the
limit.** Worth stating plainly, because it changes which questions matter.

| Capability | Flash alone, 16 MB | With the card |
|---|---|---|
| Seasonal backgrounds, 4 | 1.8 MB — fits | Trivial |
| × times of day, 4 | 7.4 MB — **fits**, 47% of flash with firmware, characters and overlays (§9a.1) | Trivial |
| × weather variants, 3 | **22.1 MB — exceeds flash** | Trivial |
| Additional environments | A few | Effectively unlimited |
| Expanded character animation, seasonal costumes | Constrained | Effectively unlimited |
| Calendar-event artwork | Constrained | Effectively unlimited |
| Persistent world state | A flash sector, wear-budgeted | Either; flash remains the default |

One 480×480 RGB565 background is 460,800 B, so **32 GB holds roughly 69,000 of
them.** The full seasonal × time-of-day × weather matrix is 48 variants and
22.1 MB — which does not fit in flash and is 0.07% of the card.

**This is a capacity answer, not a feasibility answer.** Whether a variant can
be *loaded* in time is §4's question, and whether forty-eight backgrounds can be
*authored* to a consistent standard is a much harder question than either.

### Per-capability evaluation

What each capability the owner listed actually needs, beyond capacity.

| Capability | Needs | Pipeline support today | Real constraint |
|---|---|---|---|
| **Seasonal backgrounds** | 4 independently authored 480×480 images | **Yes** — exactly what `background_rgb565` already is | Authoring 4 consistent landscapes |
| **Time-of-day backgrounds** | 3–5 per season | **Yes**, same format | **16–20 images.** Authoring, and see below |
| **Weather variants** | Either whole backgrounds or overlays | Whole: **yes**. Overlays: `animation_overlay` exists but rain across the whole canvas is a new case | Whether weather is a variant or a layer — **undecided, and it should be** |
| **Expanded character animation** | More frames, more directions, work animations | **Yes** — `M1A_ANIMATION_SPEC.md` fixes the sheet format, and frame count is a manifest field | Authoring. Flash alone already affords far more than will be drawn |
| **Seasonal costumes** | A character sheet per season | **Yes**, as separate named sheets | ×4 the character art. The largest authoring cost on this list |
| **Calendar-event artwork** | Occasional overlays or whole backgrounds | **Yes** | Nothing technical. Rarity is the point |
| **Additional environments** | A manifest per environment | **Partly** — the importer is per-candidate, which generalises to per-environment, but the firmware links a fixed set of blobs | Needs an **indexed, discoverable** asset container on the card instead of linked symbols |
| **Persistent world state** | Atomic, wear-budgeted writes | **No** — M5 work, and R6's write path is still deferred | Stays in **flash**, below |

Two things fall out of that table that are worth saying separately.

**Weather needs a decision before it needs storage.** A whole-background variant
per weather state multiplies the authoring by three; a translucent overlay over
one background does not, but the renderer composites by skipping transparent
pixels with no alpha blending, so a rain veil is not expressible today. That is
a design question for M1-C, not a capacity question, and the card does not
answer it.

**Additional environments break the linking model, not the budget.** Candidates
A, B and C are three blobs with three symbols linked into the firmware, which
works for three and does not work for an open-ended library. An SD-resident
library needs an index on the card that the firmware reads at run time — a real
piece of design, deferred until the comparison justifies it, exactly as M1-A §4
requires.

### The card changes the day/night argument — and the owner is mid-decision

Worth flagging while the artistic selection is still open, as **information, not
a recommendation.**

`M1A_PLAN.md` §4 records one consequence the owner cannot see in a still image:
**Candidate A keeps cheap palette lighting that B and C give up.** An indexed
background re-lights with 256 palette writes; a raw RGB565 background re-lights
by touching all 230,400 pixels, which becomes a full staged recompose.

The card weakens that argument considerably:

| | Palette lighting (A) | Authored variants (B, C) |
|---|---|---|
| Day/night mechanism | Rewrite the palette | **Load a different background** |
| Cost in flash | One image | 4 images per season — 7.4 MB for 16, which **does not fit comfortably** |
| Cost on a 32 GB card | — | **0.02% of the card** |
| Artistic control | A mathematical tint of one painting | **Each hour of the day painted deliberately** |
| Transition | Instant flip | Swept over frames — which M1-A §4 notes may look better |

So with a card, "B and C give up cheap lighting" becomes "B and C trade a free
tint for authored variants, and storage for those variants is now free." A
hand-painted dusk is better than a tinted noon, and the thing that made that
impractical was flash capacity.

**This does not select a candidate, and it is not an argument for one.** It
removes a technical argument *against* two of them, which is a different thing.
The cost moves from flash to the art agent: sixteen deliberately painted
backgrounds is a great deal more work than one palette ramp, and whether that
work is worth doing is the owner's call. It is recorded here because the
selection is pending and this was not knowable when `M1A_PLAN.md` §4 was
written.

### Persistence stays in flash by default

M5 specifies world state in a wear-levelled flash sector precisely because the
card is not assumed to exist, and **that does not change** — the device must
work without a card, so the authoritative save cannot live on one. The card may
hold larger history, logs or snapshots that are genuinely optional.

---

## 8. Resource conflicts to settle in M1-B

Identified from the existing pin and peripheral allocation; **none measured.**

| Resource | Situation | Risk |
|---|---|---|
| **PIO** | Display uses 4 state machines across pio1 + pio2. **PIO0 was deliberately left entirely free for an SDIO driver** — that decision, taken in M0, now pays off | Low. The reservation exists |
| **GPIO** | SD on GPIO10–15; display locked to GPIO base 16 and the LCD data bus is GPIO24–39. No overlap | Low |
| **DMA** | Scanout uses `DMA_IRQ_1`; **`DMA_IRQ_0` was left for a future SD driver** | Low. Also reserved in M0 |
| **Memory bus** | Scanout DMA reads SRAM at up to 30 MB/s continuously. An SD DMA writing into SRAM adds a second master | **Medium — the real one.** Contention could extend scanout read latency. PIO has no TX-underrun status bit (risk R15), so an underrun shows as a visible smear and cannot be counted |
| **Interrupts** | Scanout completion is the only vsync signal there is | Medium. SD interrupt handling must not delay it |
| **SPI1** | Current SD driver uses it at 12.5 MHz. The LCD's config SPI is bit-banged on GPIO2/3 and idle after boot | Low |
| **CPU** | Core 1 is unused and untested (risk R11). An SD driver on core 1 is attractive and unproven | Medium |

**The memory-bus item is the one that could invalidate the architecture**, and
it is the one host tests cannot touch. M1-B measures visual stability during
sustained SD reads, with the panel live.

---

## 9. What is explicitly not being changed

| | |
|---|---|
| The validated M0 rendering architecture | **Locked.** `M0_FINAL_REPORT.md` §13 |
| Single native 480×480 RGB565 framebuffer in SRAM | Unchanged |
| 11,520-byte bounded staging band | Unchanged |
| Staged complete-region composition, beam-aware commits | Unchanged |
| 15 MHz pixel clock, divider 5, 57.726 Hz | Unchanged |
| 150 MHz rated clock, no overclocking | Unchanged |
| The 16 KiB SRAM safety reserve | **Preserved** |
| Localized animation; stationary scenery not redrawn | **Retained as a requirement** |
| Operation with no card | **Required, and must stay required** |
| The installed card's contents | **Not formatted, not modified, not written** without explicit owner authorisation |

---

## 9a. Active-background restoration — the conflict the owner identified

**This is the sharpest problem in the whole storage design, and §4's rule does
not by itself solve it.**

### The conflict

The staged renderer composes each dirty region **complete** — background first,
then smoke, then depth-sorted characters — because composing
background-then-sprites is what made characters blink in M0-F. That design is
locked, and it has a consequence:

> **Every frame in which anything moves requires clean background pixels for the
> region underneath it.**

Those reads are *random-access* (wherever the characters are), *small*
(a character footprint), *numerous* (up to 24 merged regions), and
**unavoidably inside the frame**. If the active background lives only on the
microSD card, the restore path becomes an SD read path — and §4 forbids exactly
that.

So §4's rule and "the active background is on SD" are **incompatible**. One of
them has to give, and it is not §4.

### Why flash and SD are not interchangeable here

| | Flash | microSD |
|---|---|---|
| Access | Memory-mapped, random, byte-addressable | Block transfers, 512 B minimum |
| A 40×56 region of a 480-wide image | 56 strided reads from a pointer | 56 strided reads **through a block device** |
| Cost | XIP cache miss, sub-microsecond | Command + block + whatever the card is doing |
| Determinism | Bounded | **Unbounded** (R29) |

The strided access pattern is the problem. A region 40 px wide out of a 480 px
row touches 56 non-contiguous 80-byte spans. Flash serves that from a pointer.
A block device must fetch a 512-byte block per span — **56 block reads for one
character's background**, times up to ten characters, every frame.

### The five approaches, evaluated

The owner asked for all five to be investigated and **not assumed feasible**.
The arithmetic below is **calculated, not measured**, and ranks them as a
hypothesis for M1-B to confirm or refute.

#### 1. Flash-resident active environment assets — **the leading candidate**

Keep whichever environment is currently displayed in flash, where the restore
path already works, costs zero SRAM, and is deterministic. This is what the
M1-A build does today.

**The decisive finding: the whole principal set fits in flash anyway.**

| | Per background | × 16 principal variants | Share of 16 MB |
|---|---|---|---|
| Candidate B or C, 480×480 raw RGB565 | 460,800 B | **7,372,800 B** | **43.9%** |
| Candidate A, 240×240 indexed 8bpp | 57,600 B | **921,600 B** | **5.5%** |

Add firmware (≈123 KB), ten characters (≈246 KB at B's size), water and smoke
overlays (≈150 KB): **under 48% of flash for the entire sixteen-variant
principal set at B's resolution, and under 9% at A's.**

> **The owner's sixteen-background target does not need the microSD card.** It
> fits in onboard flash with more than half the flash still free. That makes the
> card *headroom for growth beyond the principal set* — weather effects,
> calendar artwork, costumes, additional environments, expanded animation —
> rather than a prerequisite for the thing being planned.

That reframing dissolves the conflict rather than managing it, which is why it
leads. It also means the restore path never changes: it reads flash, exactly as
it does now and as the owner has already validated.

**The pending candidate selection moves this by 8×** — 7.4 MB against 0.9 MB —
so it is worth knowing before the choice, not after.

#### 2. Dedicated flash storage written during transitions — **possible, with real hazards**

Reserve a flash region and copy a background from SD into it when the
environment changes. Only needed if the variant library outgrows flash, which
§9a.1 says the principal set does not.

The owner asked for five specific evaluations. All five raise problems:

| | Finding |
|---|---|
| **Endurance** | A 460,800 B background spans **113 4 KiB sectors**. Four lighting changes a day is ~1,460 transitions a year; at a 100,000-cycle-per-sector rating **[vendor-typical for the W25Q128JV family — confirm against the datasheet]** that is ~68 years, halved again by A/B banking. **Endurance is not the problem** |
| **Execution restrictions** | Code and data must not be fetched over XIP while the flash is erasing or programming. Anything that runs during the write must be RAM-resident |
| **XIP availability** | Unavailable for the duration of each erase or program operation. The main loop runs from flash and will simply stall — which is **lateness, not instability**, and acceptable |
| **Scanout continuity** | **The hazard. See below** |
| **Power-loss recovery** | A power cut mid-erase leaves the region garbage. Needs **A/B banks plus a validity marker and a checksum**, so the old background stays authoritative until the new one is complete and verified. Costs 2 × 460,800 = 921,600 B of flash, which is affordable |

**Scanout continuity is the hazard, and the code says why.**

`firmware/hal/rgb_scanout.cpp` does **not** self-chain the framebuffer DMA. The
completion interrupt handler re-arms it every frame:

```cpp
// Re-arm for the next frame.
dma_channel_set_read_addr(static_cast<uint>(chan), g_framebuffer, true);
```

So **if interrupts are masked for longer than one frame period — 17.3 ms at
57.726 Hz — the DMA is never re-armed and the panel stops being fed.** A single
4 KiB sector erase is **~45 ms typical and up to ~400 ms worst case**
**[vendor-typical figures; confirm against the datasheet]** — 2.6 and 23 frame
periods. Masking interrupts across a flash erase would kill the scanout
outright.

The design is nonetheless **not** obviously impossible, because the handler was
already written for this:

```cpp
void __no_inline_not_in_flash_func(dma_vblank_handler)() {
```

It is RAM-resident by construction, and its body touches only SRAM globals and
DMA registers. So the requirement is precise and checkable:

> **Every interrupt that can fire during a flash write, and everything it
> touches, must be RAM-resident — and interrupts must stay enabled.**

Two specific audit items, found by reading the handler rather than assuming:

| Hazard | Why |
|---|---|
| `g_vblank_cb` | The handler calls a function pointer. **If its target is flash-resident, the ISR stalls inside the callback with XIP down** — and that is a 45 ms stall inside an interrupt handler |
| `time_us_32()` and the SDK DMA inlines | Must be confirmed RAM-resident or fully inlined. From the **map file**, not by inspection |

Writing a whole background is ~113 erases plus ~1,800 page programs:
**roughly 5–6 seconds** of intermittent XIP unavailability
**[calculated from the same vendor-typical timings]**. Chunking it one sector at
a time, with XIP restored between, keeps each window to one erase.

**Verdict: deferred, not rejected.** It is the right mechanism *if* the library
ever outgrows flash. It should not be built before then, because its failure
mode is a dead panel or a corrupted environment, and §9a.1 means it is not
currently needed.

#### 3. Bounded background caches in SRAM — **does not fit**

Cache the background under each character in SRAM, refreshed as characters move.

| | Bytes |
|---|---|
| One character's restore footprint, candidate B, 40×56 px with movement margin | 2,240 px → **4,480 B** at RGB565 |
| **Ten characters** | **44,800 B** |
| Uncommitted SRAM | **19,852 B** |

**It is 2.3× over budget.** Indexed 8bpp halves it to 22,400 B, which is *still*
over. Working backwards from what is available:

| Characters cacheable | SRAM |
|---|---|
| 4 | 17,920 B — fits, 1,932 B left |
| 5 | 22,400 B — **does not fit** |
| 10 | 44,800 B — **does not fit** |

> **An SRAM background cache supports about four characters, not ten.** Since
> ten inhabitants is a product requirement and four is not, this approach cannot
> carry the restore path on its own.

It remains useful as an *optimisation* over a working flash path — never as the
mechanism that makes an SD-resident background viable.

#### 4. Predictive region prefetching — **fragile, and bounded by the same SRAM**

Prefetch the background where a character is *about* to be.

**Latency is not the obstacle.** Characters move 5–10 px/second, so there are
seconds of lead time — far more than any SD read needs. Two other things are:

| Problem | |
|---|---|
| **The prefetched tiles still live in SRAM** | So §9a.3's arithmetic applies unchanged. Prefetching does not create memory |
| **A wrong prediction is a frame-critical read** | The moment the simulation mispredicts — a character stops, turns, or is rerouted — the renderer needs background it does not have, inside the frame. That is precisely what §4 forbids, reintroduced as a *rare* event, which is the worst kind: it would present as an occasional unexplained artefact |

Coupling the renderer's correctness to the simulation's prediction accuracy
trades a deterministic path for a usually-right one. **Rejected as a primary
mechanism.**

#### 5. Memory requirements and latency guarantees — the summary table

| Approach | Extra SRAM | Latency guarantee | Verdict |
|---|---|---|---|
| **1. Flash-resident active environment** | **0** | **Bounded** — XIP cache miss | **Leading.** And the principal set fits |
| 2. Flash region written at transitions | 0 steady-state | Bounded once written | Deferred. Hazards in §9a.2; not needed yet |
| 3. SRAM background cache | 44,800 B for ten | Bounded if resident | **Does not fit.** ~4 characters, not 10 |
| 4. Predictive prefetch | Same as 3 | **Not guaranteed** on a misprediction | Rejected as primary |
| 5. Active background on SD, read per frame | 0 | **None** (R29) | **Incompatible with §4** |

**Nothing above is assumed feasible.** The ranking is arithmetic, and the
arithmetic is calculated from documented sizes and vendor-typical timings, not
measured on this board. M1-B validates it.

### Consequence: a hard architectural rule

> **The active environment is always flash-resident.** The microSD card holds
> the *library*; flash holds what is *on screen*. An environment is promoted
> into flash before it becomes active, never streamed while it is active.

This preserves §4 without weakening it, keeps the validated restore path
untouched, and costs zero SRAM. **It is an explicit M1-B acceptance
requirement** — `M1B_STORAGE_FEASIBILITY.md` task S13.

---

## 9b. Environmental artwork strategy — sixteen principal backgrounds

**A planning target, not an authorised art-production task.** No artwork is
commissioned by this document, and the three-candidate comparison is unaffected.

| | |
|---|---|
| Seasons | spring, summer, autumn, winter |
| Principal lighting conditions | **dawn, day, dusk, night** |
| **Principal backgrounds** | **4 × 4 = 16** |

Flash cost: **7,372,800 B (43.9%)** at candidate B or C's resolution, **921,600 B
(5.5%)** at candidate A's. Both fit, so the principal set is a flash-resident
set and §9a's conflict does not arise for it.

### Variant consistency is a hard requirement, not a style note

All sixteen variants are the **same place** at different times of year and day.
That is an engineering requirement, because **one set of metadata serves all
sixteen**:

| Must be identical across all variants | Why |
|---|---|
| Scene geometry — where the cottage, bridge, stream and path are | Characters walk routes defined once |
| Perspective and horizon | A shifted horizon makes depth sorting wrong for some variants |
| **Animation coordinates** — water rectangles, chimney origin | The `regions` block is shared. A pond that moves 3 px in winter is an artefact in winter only |
| **Navigation routes** — walkable polylines and widths | A route that works in summer and clips a snowdrift in winter is a bug reported as an art problem |
| Occlusion boundaries | Same |
| Canvas dimensions | Enforced by the importer already |

> **One `regions` block per environment, shared by every variant of it.** Not
> one per variant. If the geometry drifts, the metadata is wrong for some
> variants and right for others, and the symptom appears only at certain times
> of year — the hardest class of bug to reproduce.

**Recommended authoring method, for the art agent to confirm:** author the
geometry once and re-light it, rather than painting sixteen independent
pictures. Lighting, foliage, snow, sky and water colour change; **nothing moves.**
A deliberate exception — a tree in leaf versus bare — must not move the trunk or
the occlusion boundary.

The importer can enforce part of this, and should: variants declared as a set
must share dimensions, `logical_scale` and the `regions` block. That is a small
amount of validation standing between the art agent and a whole class of
seasonal-only bugs. **Not implemented** — M1-B.

### Gradual transitions without visible redraw artefacts

A transition writes all 40 bands of the panel. Doing it in band order is a
**visible wipe down the screen**, which is exactly the "objectionable visible
redraw artifact" to avoid.

Three approaches, none implemented:

| Approach | Cost | Artefact |
|---|---|---|
| **Sequential bands**, top to bottom | 40 commits | A wipe. **Objectionable** |
| **Scattered band order** — bit-reversed or interleaved | 40 commits, **identical cost** | Reads as a **dissolve** rather than a wipe |
| **Alpha cross-fade** between old and new | Needs blending (§9c) and both images available | The best-looking; the most expensive |

**The scattered-order trick costs nothing and is the first thing to try.**
Committing bands in a scattered sequence rather than 0,1,2…39 turns a wipe into
a dissolve for the price of reordering a loop. If that is good enough, no
blending and no second image source is needed at all.

Spreading the 40 commits over several frames is also already safe: each band
commit is individually atomic and beam-aware, which is the property the M0
architecture guarantees and the owner validated. **Four bands per frame is ten
frames — about 333 ms**, a deliberate, gentle change.

A genuinely gradual dawn is a sequence of *small* changes rather than one big
one: the sky warming over minutes, as a series of localised region updates. That
is the diorama working as designed, not a transition at all — and it is where
§9c's blending becomes interesting.

---

## 9c. Weather architecture — effects, not a background per condition

**Owner's direction, adopted: prefer independently animated environmental
effects over authoring a complete background for every weather condition.**

The arithmetic agrees emphatically:

| | Backgrounds | Flash at B's resolution |
|---|---|---|
| 16 principal variants | 16 | 7.4 MB — **fits** |
| × 3 weather conditions as whole backgrounds | **48** | **22.1 MB — exceeds 16 MB flash** |
| × 3 weather conditions as **effects** | **16** | 7.4 MB + a few effect assets |

So weather-as-variants is the one thing on the roadmap that **forces** the card
onto the active-background path and collides with §9a. Weather-as-effects keeps
the principal set flash-resident. **The storage architecture and the artistic
preference point the same way**, which is worth stating because they could
easily have conflicted.

It is also better art. Three authored rain-variants of sixteen backgrounds is
forty-eight paintings whose rain cannot move. One animated rain effect works
over all sixteen, falls, and responds to wind.

### Bounded RGB565 alpha blending

Fog, rain veils, lighting washes and a cross-fade all need one thing LUMEN does
not have: **blending**. The renderer currently composites by *skipping*
transparent pixels, with no alpha blend at all, so a translucent veil is
inexpressible.

**The constraint is already satisfied by the existing architecture**, which is
the pleasant part. Blending happens **inside the 11,520-byte staging band**,
after the background is composed into it and before the band is committed:

```
background ──► staging band ──► blend effect over the band ──► commit
               (11,520 B, exists)        in place, no new buffer
```

**No full-screen blending buffer. No second framebuffer.** Not as a restriction
accepted reluctantly — band-local blending genuinely needs neither, because the
band *is* the working surface and it is already there.

The standard packed-RGB565 blend, two multiplies instead of three:

```c
// a in 0..32.  rb holds R and B; g holds G.  Fields cannot collide:
// after the <<5 implied by the multiply, B occupies bits 5-9 and R bits 16-20.
uint32_t s_rb = src & 0xF81Fu, s_g = src & 0x07E0u;
uint32_t d_rb = dst & 0xF81Fu, d_g = dst & 0x07E0u;
uint16_t out = (uint16_t)((((s_rb * a + d_rb * (32 - a)) >> 5) & 0xF81Fu)
                        | (((s_g  * a + d_g  * (32 - a)) >> 5) & 0x07E0u));
```

Worst intermediate is `0xF81F * 32 = 2,032,608`, well inside 32 bits, so there
is no overflow to guard. **32 alpha levels is ample** for fog and lighting; even
8 would do.

Cost, **calculated at an assumed ~10 cycles per pixel on the M33 — not
measured**:

| Blended area | Pixels | At 150 MHz |
|---|---|---|
| A localised fog patch, 160×120 | 19,200 | **≈ 1.3 ms** |
| A quarter of the panel | 57,600 | ≈ 3.8 ms |
| The whole panel | 230,400 | ≈ 15.4 ms — **46% of a 30 FPS frame budget** |

**This is why localised is preferred, and it is a stronger reason than memory.**
Full-screen blending needs no buffer, but it costs half the frame budget;
localised fog costs 4% of it. The cycle estimate is the figure to replace with a
measurement first.

**Not implemented, and not during M1-A.** Recorded so that the effect
architecture is designed against the staging band from the start rather than
retrofitted — and because `draw_asset_region()` is the natural place for it,
which keeps it in the engine where it is host-testable.

---

## 9d. Evidence ladder — presence is not capability

**Owner's direction: distinguish physical card presence from successful
initialisation, filesystem access and concurrent operation.** They are separate
claims, and the two that have evidence are the two that say least.

| Level | Claim | Evidence | Status |
|---|---|---|---|
| **0** | A 32 GB card is **physically installed** | **Owner report, 2026-12-03** | **ESTABLISHED** |
| **0a** | A fitted, **un-initialised** card does not perturb a live scanout | **Owner-reported physical validation**: the card was installed throughout the M1-A static comparison and the ten-character benchmark; A, B and C all perfectly stable, benchmark smooth and stable | **PASS** |
| **1** | The card **initialises**: type, capacity from CSD, block addressing | None. No firmware has read it | **PENDING** — S1 |
| **2** | The **filesystem** is readable, and reads are CRC-verified | None | **PENDING** — S3, S4 |
| **3** | **Concurrent SD access and live scanout** are safe | None | **PENDING — THE GATE** (S9, risk R28) |

**Levels 0 and 0a establish nothing about levels 1–3.** A card can be present and
unreadable; readable and slow; fast and still fatal to the scanout. Presence is
a hardware fact that makes the investigation worth doing — it is not a result.

**0a is a real result, and a narrow one.** It was earned on hardware across
three detailed backgrounds and a ten-character workload, which is strong
evidence — for the **quiet** case. The card's six pins were unconfigured
throughout, because no `sd` command was run. It says nothing about what happens
once the bus is clocked, which is level 3 and remains **the gate** (risk R28).

The ladder is laid out this way precisely so that a genuine result at one level
cannot be read as progress at another.

**Levels 1, 2 and 3 remain pending, and no SD feasibility test has been run.**
Apart from level 0a, nothing in this document reports a measurement from the
card, and nothing should be read as one.

---

## 10. Decisions recorded here

| Decision | Rationale |
|---|---|
| **Three tiers: SRAM working set, flash fallback + hot assets, SD variant library** | §3 |
| **The card is storage, not working memory** — it is not memory-mapped, so an SD asset costs SRAM that a flash asset does not | §2 |
| **Onboard flash always holds a complete, self-sufficient Willowbrook** | §3. The device must work with no card, silently |
| **No SD read on any path that must complete within a frame** | §4 |
| **Variant changes are transitions, swept through the existing staging band — never continuous full-screen redraw, never video playback** | §5 |
| **Double-buffering a full staging band does not fit in the uncommitted SRAM** | §6. 23,040 B against 19,852 B |
| **World state stays in flash** | §7. The card is not assumed to exist |
| **Read-only mounting first; the owner's card is never written without authorisation** | §1, M1-B |
| **THE ACTIVE ENVIRONMENT IS ALWAYS FLASH-RESIDENT.** The card holds the library; flash holds what is on screen | §9a. An M1-B acceptance requirement |
| **An environment is promoted into flash before it becomes active, never streamed while active** | §9a |
| **The sixteen-variant principal set fits in flash — 43.9% at B's resolution, 5.5% at A's — so the card is headroom, not a prerequisite** | §9a.1, §9b |
| **An SRAM background cache supports ~4 characters, not 10 — it cannot carry the restore path** | §9a.3 |
| **Predictive prefetch rejected as a primary mechanism**: a misprediction is a frame-critical read | §9a.4 |
| **Runtime flash programming deferred, not rejected.** Its hazard is the scanout: the framebuffer DMA is re-armed by an ISR, so masking interrupts across a 45 ms erase kills the panel | §9a.2 |
| **One `regions` block per environment, shared by every variant** — geometry, perspective, animation coordinates and routes identical across all sixteen | §9b |
| **Scattered band order for transitions** — a dissolve instead of a wipe, at identical cost | §9b |
| **Weather is independently animated effects, not a background per condition** | §9c. 48 whole backgrounds would be 22.1 MB and exceed flash |
| **Blending happens in the existing 11,520-byte staging band** — no full-screen blending buffer, no second framebuffer | §9c |
| **Card presence establishes nothing about initialisation, filesystem access or concurrent operation** | §9d |

---

## 11. Status

**Documentation and planning only.** No code, no driver, no filesystem, no
measurement. The three-candidate artistic comparison is **not interrupted** and
no resolution strategy is selected.

| | |
|---|---|
| Hardware availability | **Recorded** — a 32 GB card is installed |
| Architecture direction | **Recorded** — the hybrid tier model above |
| Physical microSD feasibility testing | **M1-B.** `docs/milestones/M1B_STORAGE_FEASIBILITY.md` |
| Current phase | **M1-A, at the character-art handoff.** Unaffected |

### Review, 2026-12-03

**Approved by the owner, with four additions**, all incorporated above and all
documentation only:

| Addition | Where |
|---|---|
| Active-background restoration — the conflict, five approaches, and an **M1-B acceptance requirement** | §9a, risk R32, task S13 |
| Sixteen principal backgrounds as a **planning target, not authorised production** | §9b, risk R34 |
| Weather as **independently animated effects**, with bounded blending in the existing staging band | §9c |
| **Presence is not capability** — a four-level evidence ladder | §9d |

| Still true | |
|---|---|
| The M1-A comparison plan | **Preserved and uninterrupted** |
| Candidate B | The owner's **preliminary** preference, **not** the final selection |
| M1-B | **Not begun** |
| All SD feasibility tests | **Pending** |

**The question that was outstanding is answered.** The owner confirms the card
was installed throughout the static comparison and the ten-character benchmark.
**Evidence level 0a: PASS** — a fitted, un-initialised card does not disturb a
live scanout, and no repeat comparison is required.

Levels 1–3 — initialisation, filesystem access, read performance and concurrent
SD/scanout stability — **remain pending for M1-B**, and level 3 is still the
gate.
