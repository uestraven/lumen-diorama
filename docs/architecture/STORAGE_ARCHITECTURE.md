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

That is an argument from the source, and it leaves one residual: **a fitted card
holds those six pins at different potentials than an empty socket does.** The
argument covers software, not electrical coupling. Cheap to settle — re-run the
static candidate comparison once with the card installed and confirm it is still
stable — and recorded as a check in M1-B rather than assumed away.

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
| × times of day, 4 | 7.4 MB — tight with firmware and characters | Trivial |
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
