# Project Status

**Updated: 2026-12-04 — M0 CLOSED; the FOURTEEN-ELEMENT FIXED ENVIRONMENT IS ARTISTICALLY ACCEPTED ON HARDWARE (E06-A, all sixteen checks); canopy perceptibility CLOSED, R43 and R47 closed; fixed-scenery production CONCLUDED; E06-B butterflies prepared, not authorised; quantitative requirements still OUTSTANDING**

| | |
|---|---|
| **Milestone** | M0 — Hardware Validation and Repository Initialization |
| **Gate A** | **PASS** |
| **Gate B** | **PASSED 2026-12-03** |
| **M0** | **COMPLETE** — closed on the owner's explicit authorization |
| **M1** | **M1-A IN PROGRESS — the fourteen-element fixed environment is ARTISTICALLY ACCEPTED on hardware.** Fixed-scenery artistic production **CONCLUDED**; **quantitative engineering requirements OUTSTANDING**; artistic selection **PENDING**; E06-B butterflies **prepared, not authorised** |
| **Reprioritised** | **Environmental animation ahead of further character animation production** (owner, 2026-12-03). LUMEN is primarily a living diorama; the environment must feel alive independently of its inhabitants. **A change of order, not of scope** — no Traveler work is discarded |
| **M7** | Battery-operation evaluation and the production configuration mechanism |
| **Storage** | **32 GB microSD installed** 2026-12-03. Hybrid architecture recorded; feasibility testing is **M1-B Task S** |
| **Blocking** | **The owner's final artistic selection**, then animation assets from the art agent. `docs/art/M1A_ANIMATION_SPEC.md` |
| **Latest physical result** | A, B, C all **perfectly stable**; benchmark **smooth and stable**; preliminary preference **Candidate B**. `docs/milestones/M1A_PHYSICAL_VALIDATION.md` |
| **Final report** | `docs/milestones/M0_FINAL_REPORT.md` |

---

## Where things stand

**M0 is complete.** The owner completed final physical acceptance on 2026-12-03,
confirmed all twelve acceptance items, approved the hardware and rendering
architecture, and authorized formal closure. Gate B is **PASSED**. The full
record is `docs/milestones/M0_FINAL_REPORT.md`.

| | |
|---|---|
| Accepted firmware | `v0.0.5-m0-rc1`, re-released unchanged as **`v0.1.0-m0`** |
| SHA-256 | `605913cb5873e3ddd201fcf446dc83e6c6ba3f00b69828a65e42911cd4299fca` |
| Build commit | `6ecf1b388cb8` — **not** the closure commit; see the final report §12 |
| Acceptance matrix | 16 passed, 2 deferred, 0 failed-and-open |

Both visual defects found during M0-F have corrective implementations the owner
physically validated, and both are the firmware's default at boot.

| Defect | Correction | Owner's verdict |
|---|---|---|
| Character blinking in the multi-object scene | Staged complete-region composition into an 11,520-byte band | "worked flawlessly" at 30 FPS |
| Fine shimmer on detailed imagery | 15 MHz integer-divider pixel clock | "eliminated the visible shimmering" |

Neither mechanism claim is stronger than the evidence: the blink fix is
supported by 345 host tests *and* the owner's observation; the shimmer fix is a
practical correction whose electrical mechanism was never measured, and no panel
timing compliance is claimed.

Round-3 telemetry closed two long-standing questions. The measured refresh rate
was **57.72 Hz against 57.726 Hz computed**, confirming the timing arithmetic
describes the hardware. And the runtime memory figures matched the linker map
**to the byte** — 485,896 bytes below the heap, 38,392 bytes of heap region,
zero used — which is the first exact agreement between the two and confirms the
no-dynamic-allocation rule on real hardware.

### Power and date/time, decided 2026-12-03

The owner has decided how LUMEN is powered and how it learns the time. Recorded
in `docs/architecture/POWER_AND_TIME.md`; **none of it is implemented during
M0**.

| | |
|---|---|
| Power now | Continuous USB-C, the primary development configuration |
| Power later | Rechargeable battery **evaluated in M7**, after the enclosure |
| RTC backup hardware | **Optional**, given a reliable date/time configuration mechanism |
| RTC retention | **Tested, failed, explicitly DEFERRED for M0.** Not passed. |
| Startup | Decide whether the RTC time is trustworthy; if yes, run synchronised |
| If not trustworthy | **Fallback daytime operation**, no real-world sync, valid time adopted the moment it arrives |
| Persisted timestamps | **Never presented as current time** after an unknown interruption - a lower bound only |
| Internal representation | **UTC**; offset and DST applied above the RTC driver |
| Persisted | Time-zone configuration and owner preferences. Not the current time. |
| Configuration | USB serial retained for development; a desktop utility and physical enclosure controls to be evaluated for production; **no touch assumed** |
| Normal operation | **No menus, no overlays, no prompts.** Ever. |

This closed the last item that needed an owner decision rather than a
measurement, and it overruled one of this project's own recommendations: a
flash-persisted timestamp is only a lower bound on the current time, and
presenting it as the time would mean a confidently wrong clock.

## Storage — a 32 GB microSD card is installed

**Recorded 2026-12-03. Documentation and planning only; nothing implemented, and
the artistic comparison is not interrupted.**

Three tiers: **SRAM** for the framebuffer, staging band and simulation;
**onboard flash** for firmware, hot assets and a **complete fallback
Willowbrook**; **microSD** for seasonal, time-of-day and weather variants,
additional environments and expanded animation.
`docs/architecture/STORAGE_ARCHITECTURE.md`.

| The governing property | |
|---|---|
| Flash is **memory-mapped** | A flash asset is read in place at **zero SRAM cost** |
| The card is **not** | An SD asset must be **copied into SRAM** first |

So the card adds unlimited capacity and **zero working memory**. It is storage,
not more RAM — and SRAM remains the binding constraint at **19,852 B
uncommitted** after the 16 KiB reserve.

| Finding from the arithmetic | |
|---|---|
| Full background, 460,800 B, at the SPI ceiling | **295 ms** — 8.8 frames |
| Same over 4-bit PIO SDIO | **44 ms** — 1.3 frames |
| So frame-time access | **Cannot be assumed.** Variant changes are swept transitions, never per-frame work |
| Double-buffering a full staging band | **23,040 B — does not fit.** Risk R31 |
| Seasonal × time-of-day × weather, 48 variants | 22.1 MB — exceeds flash, 0.07% of the card |
| The card's actual behaviour | **Entirely unmeasured.** No firmware has read it |

**The accepted M0 firmware has never run with a card fitted, and cannot be
affected by one**: `main.cpp` does not bring up the SD bus at boot and
`init_card()` is lazy, so GPIO10–15 stay unconfigured unless `sd status` or
`sd test` is typed. That is an argument from the source; electrical coupling
from a fitted card is **[UNVERIFIED]** and is a cheap check in M1-B.

**The gate is risk R28** — whether sustained SD reads disturb the live panel.
PIO has no TX-underrun bit (R15) and the panel has no tearing-effect output, so
an underrun shows as a visible smear and **cannot be counted in software**. It
is settled by the owner's eyes, with `fbhash` on both sides to localise the
cause. A negative result is survivable: flash alone already holds a complete
village.

Test plan: `docs/milestones/M1B_STORAGE_FEASIBILITY.md`. **The card is never
formatted or written without explicit owner authorisation**, and read-only
mounting comes first.

### Review addendum, 2026-12-03 — approved, with four additions

The owner approved the architecture and the feasibility plan, and added four
considerations. All are **documentation only**; none is implemented.

| | |
|---|---|
| **Active-background restoration** | The owner identified a real conflict: dirty regions are composed **complete**, so every frame in which anything moves needs clean background pixels underneath it — a frame-critical read. **An SD-resident active background is therefore incompatible with the no-frame-critical-reads rule** (R32), and now an explicit **M1-B acceptance requirement** (S13) |
| **What dissolves it** | **All sixteen planned variants fit in flash** — 43.9% at candidate B's resolution, 5.5% at A's. The card is headroom beyond the principal set, not a prerequisite for it. Adopted rule: the active environment is always flash-resident |
| **Environmental artwork** | **Sixteen principal backgrounds** — 4 seasons × dawn/day/dusk/night. **A planning target, not authorised production.** One `regions` block serves all sixteen, so geometry, perspective, animation coordinates and routes must be identical across variants (R34) |
| **Weather** | **Independently animated effects, not a background per condition** — 48 whole backgrounds would be 22.1 MB and exceed flash. Needs bounded RGB565 blending **inside the existing staging band**; no full-screen blend buffer, no second framebuffer |
| **Runtime flash programming** | Evaluated and **deferred, not rejected**. The hazard is specific: the framebuffer DMA is re-armed by an ISR, so masking interrupts across a ~45 ms sector erase (2.6 frame periods) kills the panel. Endurance is fine; scanout continuity is not (R33) |
| **SD evidence** | **Presence is not capability.** Four-level ladder in `STORAGE_ARCHITECTURE.md` §9d |

### Evidence level 0a: PASS — the card was installed during the comparison

**The owner confirms the 32 GB card was physically installed during the M1-A
static comparison of candidates A, B and C and during the ten-character
benchmark**, both of which were stable. So a fitted card does not disturb the
panel, **no repeat comparison is required**, and the `[UNVERIFIED]` note in
`HARDWARE_REFERENCE.md` §8 is resolved.

**The claim is narrow, deliberately.** No `sd` command was run during those
tests, so the bus was never clocked and GPIO10–15 stayed unconfigured. What is
established is that **a fitted, un-initialised card does not disturb a live
scanout** — strong evidence for the quiet case, and silent about the active one.

| microSD evidence | Status |
|---|---|
| Card physically installed | **ESTABLISHED** |
| A fitted, un-initialised card does not disturb the scanout | **PASS** — owner-reported, over three backgrounds and a ten-character workload |
| Initialisation: type, capacity, block addressing | **PENDING** |
| Filesystem access, CRC-verified reads | **PENDING** |
| Read performance and latency tail | **PENDING** |
| **Concurrent SD access with a live scanout** | **PENDING — the gate** (risk R28) |

Taken with M0's P13, the two socket states are now both covered: operation with
**no card**, and operation with a card **fitted and idle**. Neither says
anything about operation with the bus clocked, which is what M1-B exists to
find out.

---

## M1-A — artistic resolution study

**In progress, at the character-art handoff.** Three artistic approaches were
compared on the physical panel; the owner chooses. Plan: `M1A_PLAN.md`;
physical results: `M1A_PHYSICAL_VALIDATION.md`.

| Built | |
|---|---|
| R24 fixed | The heartbeat reports the active visual mode; one shared description so `status` and the heartbeat cannot disagree |
| Verbosity control | `log quiet | normal | verbose`. Production should eventually default to quiet |
| Ten-character benchmark | `visual bench` + `visual bench status`, reporting every metric the brief lists. Six regression tests |
| Asset pipeline | `tools/asset_import.py` - validates against the spec, converts, packs a flash blob, generates the header. **63 self-checks**, wired into `scripts/check_tools.sh` |
| Asset specification | `docs/art/M1A_ASSET_SPEC.md` - the art-agent handoff |
| Animation specification | `docs/art/M1A_ANIMATION_SPEC.md` - four directions, sheet layout, water-phase format, region metadata. All four implemented as importer validation |
| Comparison procedure | `M1A_COMPARISON_PROCEDURE.md` - written now so artwork is authored against a known comparison |
| M0 archived | `releases/v0.1.0-m0/`, binary committed, provenance verified |

| Delivered since | |
|---|---|
| Three backgrounds imported | A 240×240 indexed (251 colours, 2×), B and C 480×480 raw RGB565. Every figure the art agent reported was reproduced independently |
| Conversion verified | `asset_import.py compare` against the art agent's own RGB565 simulations: **230,400 of 230,400 pixels identical for all three**. What the owner approved in the previews is byte-for-byte what is in flash |
| All three in one build | `cand a | b | c`, composed once and held, no reflash between, nothing drawn over the artwork |
| Engine asset reader | `draw_asset_region()` - indexed or raw, 1× or 2×, region-clipped, host-tested with 20 tests and four mutations caught |
| Flash | 979,224 bytes of artwork, **5.84% of 16 MB**. Zero SRAM |

| Physically validated | |
|---|---|
| A, B, C rendered and held | **Perfectly stable**, all three, on the panel at 15 MHz |
| Ten-character benchmark | **Smooth and stable** |
| Worst exposed framebuffer write | **668 µs**, inside the 986 µs blanking interval - 1.8% of the mean update |
| Memory | heap used **0 B**, stack high-water 1,776 B of 8,192, 0 DMA errors, 0 stall recoveries |
| Static physical visual validation | **COMPLETE** |
| Validated build archived | `releases/v0.2.0-m1a-static/`, `3c2056e5…1f93bfae`, 2,221,568 B |

| Character designs | **ALL NINE APPROVED** - owner, 2026-12-03. CH01 Miller, CH02 Traveler, CH03 Gardener x A, B, C. The Candidate C Traveler refinement request is **superseded** |
| Character animation contract | **COMPLETE** - `docs/art/M1A_CHARACTER_CONTRACT.md`. **36 frames each**, 4 directions x (1 idle + 8 walk); atlases 64x216 (A, C) and 128x432 (B); 249,408 B of flash for all nine, **zero SRAM** |
| **Motion Study 04** | **APPROVED as an anatomical motion reference** - owner, 2026-12-03. 8 frames, 150 ms/pose, 1200 ms/cycle, 100 steps/min, 40 displayed px/cycle, 33.33 px/s. All six derivable parameters checked mutually consistent. `docs/art/M1A_MOTION_STUDY_04.md` |
| **Candidate B right-facing Traveler** | **APPROVED** by the owner, 2026-12-03 |
| **Candidate B Traveler, toward / left / away** | **DELIVERED** as a complete four-direction 128x432 atlas; 647/647 checksums, 36/36 frame equivalence, 31 colours, zero RGB565 key collisions, nine right-facing frames byte-identical to the approved pilot - **all independently reported, NOT project importer results**. **Artistic approval PENDING** |
| CH01 Miller, CH03 Gardener, candidates A and C animation | **NOT produced** |
| **Physical Traveler pilot** | **PLANNED** - `docs/milestones/M1A_TRAVELER_PILOT.md`. **Implementation does not begin until the owner approves the complete directional artwork** |
| Anchor reconciliation | Delivered anchor `[16,46]`; lowest opaque row varies 42-46, which is **correct anatomy, not a defect**. The older lowest-row rule is replaced: drawing **below** the anchor is an error, a **floating idle** frame is a warning, lifted feet in walk frames are correct. No approved pixels change. Risk R36 |
| Directional stride | L/R 40 px per cycle, toward/away 16 px - both tables sum correctly, cadence identical at 100 steps/min. The **0.40 projection factor is an artistic approximation, NOT adopted as a production constant** (R37) |
| Architectural separation | **APPROVED** - simulation movement / distance-driven animation phase / fixed sprite-local anchor / anatomical ground contact |
| Production walking range | **25-33 px/s to investigate** (75-100 steps/min). 33.33 px/s retained as the approved study baseline. **Calm comes from destinations, pauses and activities, not slow walking** |
| Foot skating | Distance phasing **reduces** it and bounds residual slip to ~5 displayed px per pose. **It does not eliminate it, and that is unvalidated physically** |

| Still blocked | |
|---|---|
| **Artistic selection** | **The owner's.** Preliminary preference is Candidate B; the final selection is **pending** |
| Production sprite sheets | Not commissioned. The contract is agreed; the art is not drawn. **Paused**, not cancelled |
| **Environmental animation** | **Contract COMPLETE** — `docs/art/M1A_ENVIRONMENT_CONTRACT.md`. E01 waterwheel, E02 waterfall, E03 river, E04 smoke, E05 vegetation. Ambient wildlife deferred. **Artwork production is the next step** |
| **E01 waterwheel** | **PHYSICALLY ACCEPTED** - owner, 2026-12-03: *"it looks very good."* 3.125 RPM, 16 phases, 2,400 ms loop, **0 DMA errors, 0 stall recoveries**, 38,248 B free heap, stack high-water lower bound 2,020 B of 8,192, reserve preserved. `docs/milestones/M1A_E01_ACCEPTANCE.md` |
| E01 still pending | **Background-restoration hash verification** and **formal soak acceptance**. The full visual inspection record (phases, flicker, wobble, axle) was **not supplied** and is not claimed |
| **E02 water animation** | **IMPLEMENTED AND PACKAGED.** `lumen-m0.uf2`, 2,824,704 B, SHA-256 `726b4d32be9468566870a938799d31b776d20368273712fdedd6abb604190d73`, built from `512cc0fc0dd9`. Suggested tag `v0.2.2-m1a-e02`, **pre-release**. **Physical validation PENDING** - `docs/milestones/M1A_E02_PHYSICAL_VALIDATION.md` |
| E02 approved assets | **E02-A tailrace** `[86,269,61,51]`, 8 frames, 120 ms, 960 ms loop, 49,776 B. **E02-B downstream wake** `[104,320,85,16]`, 10 frames, 160 ms, 1,600 ms loop, 27,200 B. Combined animation payload with E01: **289,520 B** |
| E02 verification, reproduced by the project importer | 72/72 package checksums; background **and the E01 atlas** byte-identical to our committed copies; 8/8 and 10/10 unique frames; **zero stationary-pixel violations across all 34 frames**; three rectangles disjoint (asserted at compile time); max unmerged dirty area **11,113 px = 4.823%** |
| E02 timing | Three **independent** clocks, combined pattern repeating only at **4,800 ms** = LCM(2400, 960, 1600). Measured: two or more elements change on 14.3% of redraws, all three on 1.5% |
| **E03 complete water system** | **PHYSICALLY ACCEPTED** - owner, 2026-12-03. All ten reported checks passed: currents natural, bridge convincing, pool complements, earlier animations satisfactory, **no 2.4-second stutter**, no scenery flicker, no shimmer or tearing, peaceful, **restoration checksum matches**, 30-minute soak completed. `docs/milestones/M1A_E03_ACCEPTANCE.md` |
| The 2.4-second prediction | **The alignment is real and its consequence is not visible.** The owner looked for it specifically and did not see it. So **no scheduling budget is introduced** - there is now evidence one is not needed, rather than merely no evidence that one is |
| **Post-soak telemetry** | **STILL NOT SUPPLIED after two accepted reviews.** Twenty-two observations, two checksums and two soak outcomes were given; application rate, skipped phases, worst framebuffer write, DMA errors, stall recoveries, stack high-water and heap base/limit were not. **"The soak completed" and "there were no DMA errors" are different claims, and only the first was made.** `docs/milestones/M1A_OUTSTANDING_VALIDATION.md` |
| **E04 chimney smoke** | **PHYSICALLY ACCEPTED** - owner, 2026-12-04. All twelve reported checks passed: sufficiently visible at native resolution, **emerges naturally from the vents**, rise natural, dissipation convincing, loop transition not distracting, complements the environment, all eight water animations satisfactory, **no 2.4-second stutter at nine elements**, no scenery flicker, no shimmer or tearing, **restoration checksum matches**, 30-minute soak completed. `docs/milestones/M1A_E04_ACCEPTANCE.md` |
| E04 artifact | Option A continuous, `[318,15,42,49]`, 8 frames, 200 ms, 1,600 ms loop, 32,928 B. `lumen-m0.uf2` 3,466,240 B, SHA-256 `17705c1083e5d95eb13e288fdb6b4f91e68da07cf387a4cecfbb77b5a57163f6`, from `c070c2e98bc3`. Tag `v0.2.4-m1a-e04` |
| Three questions E04 settled | **525 changed pixels (0.23% of the panel) do read as atmosphere** at native size; the **capped chimney** reads correctly, so smoke leaving the vents rather than a solid cap was the right call; and the 2.4-second alignment is **still not perceptible at nine elements** (13.22%, up from 12.32%) |
| **E05 vegetation movement** | **APPROVED FOR INTEGRATION, IMPLEMENTED AND PACKAGED.** Owner, 2026-12-04: *"this iteration is approved for integration. i think they are on the subtler side and we can add more life."* Three elements: **E05-A willow `[405,83,43,73]`** 14->9 frames, 200 ms, 5,000 ms cycle; **E05-B canopy `[159,35,40,33]`** 14->6, 220 ms, 6,180 ms; **E05-C flowers `[144,432,40,35]`** 13->9, 220 ms, 6,160 ms. `lumen-m0.uf2` 3,657,216 B, SHA-256 `4df7d3f9159d109a7891ac2fce1760a8c86b5af905553c9bdc69615327758d85`, from `7faa972`. Tag `v0.2.5-m1a-e05`, pre-release. **Physical validation PENDING** - `docs/milestones/M1A_E05_PHYSICAL_VALIDATION.md` |
| **E05 QUANTITATIVE BASELINE** | **FIRST SUBSTANTIAL TELEMETRY SESSION, owner 2026-12-04** - `docs/milestones/M1A_E05_TELEMETRY.md`. 733 s uptime, twelve elements. **Panel refresh 57.7244 Hz measured against 57.726 computed (0.003%)** - third confirmation. **Worst dirty area 36,308 px OBSERVED** - exactly the compile-time constant. Worst total update **15,565 us** (46.70% of the 30 FPS budget, 89.8% of one panel frame), worst compose **12,434 us**, worst fb write **873 us**, blanking 986 us, beam waits **4,065** worst **1,874 us**. **DMA errors 0, stall recoveries 0** over 42,312 frames. **Heap used 0 B**; 21,128 B free above the 16 KiB reserve; stack **2,240 B of 8,192**. **THIS IS THE REFERENCE BASELINE** for E06 and moving-object comparison |
| **R26 CLOSED** | The 2,040 B static-SRAM discrepancy is explained exactly: the budget script counts the SDK's **2,048-byte `.heap` section as static**, while the firmware measures to `__end__` which sits **below** it; and the firmware's address arithmetic includes **8 B of inter-section padding** the sum misses. **+2,048 - 8 = 2,040.** Both figures are right for what they measure, and the script's is the conservative one. Open and unexplained since M1-A static |
| **The sequence mechanism confirmed** | **1,699 avoided redraws against 1,703 predicted - 0.2%.** The claim that a resting element writes nothing was supported only by arithmetic and host tests; it is now measured. **~3.30 million pixels of composition not performed.** Skipped poses **0** for all three vegetation elements |
| **Vegetation rates** | willow **1,410**, canopy **795**, flowers **1,142** - all three low against prediction by **the same 4%**, across three different cycle lengths. A timing error would scale with the period; a shorter counted interval explains it exactly (~704 s of the 733 s uptime). **So the clocks are exact and the gap is in when counting started** |
| **The canopy question, settled** | **795 frame changes, 0 skipped, against 797 predicted. The canopy animation is RUNNING CORRECTLY** - its invisibility is an artistic finding, not a scheduling failure. E06-A stands, now on evidence rather than inference |
| **Still not supplied** | **Application update rate (R25)**, `env updates`, `most in one update`, `every element changed`, `regions last`, the dirty-list overflow flag, per-element counters for **E01-E04** (so **skipped 0 is established for the three vegetation elements only**), and **any soak figure**. 733 s is **12.2 minutes** - not a soak, and not claimed as one |
| **Scheduler decision, on evidence** | **No generalised environmental rendering scheduler is introduced.** The worst case was reached, cost 46.7% of the budget, produced zero errors, and the owner saw no stutter. A scheduler exists to refuse work that does not fit; **this workload fits.** That is evidence one is not needed rather than an absence of evidence that one is |
| **E05 physical review** | **PARTIAL ACCEPTANCE, owner 2026-12-04.** Nine checks passed: willow and flower animations visible and correct, natural return to rest, no stretching or wobble, no scenery flicker, all nine earlier animations satisfactory, **no recurring stutter**, no shimmer or tearing, **restoration checksum matches**. **TWO UNCONFIRMED:** canopy function, and the 30-minute soak. `docs/milestones/M1A_E05_PARTIAL_ACCEPTANCE.md`. **Complete E05 acceptance is NOT declared** |
| **E05 intensity, per element** | **Willow APPROPRIATE** (875 px, 2.65 px) · **Flowers APPROPRIATE** (404 px, 2.05 px) · **CANOPY TOO SUBTLE** (195 px, 1.95 px) · overall **more life needed** |
| **The measured finding** | **Footprint, not displacement, is what failed.** 1.95 px against the flowers' 2.05 px is not a perceptible difference in travel; **195 px against 404 px** is a factor of two in how much of the scene moves. Risk R43 named the uncertain band and the panel has now answered it per element |
| **Locked by owner decision** | **Willow and flower artwork and timing.** A global vegetation increase is **not** wanted. The existing canopy animation is **retained as the comparison baseline**, not deleted |
| **E06-A PHYSICALLY ACCEPTED** | **ALL SIXTEEN CHECKS PASSED, owner 2026-12-04.** All three canopy regions **clearly visible**, movement reads as **one passing breeze**, intensity **appropriate**, trunk and branches stationary, no stretching or wobble, natural return to rest, willow/flowers/water/smoke satisfactory, no stutter, no flicker, no shimmer or tearing, **compact telemetry `END` marker present**, **restoration checksum matches**, **30-minute soak completed**. Owner: canopy intensity **appropriate**, overall vitality **SATISFIED**. `docs/milestones/M1A_E06A_ACCEPTANCE.md` |
| **The canopy perceptibility concern is CLOSED** | 195 px rejected -> **2,363 px accepted**. **A3 alone at 527 px, against a hillside backdrop and below the 600 px target, read anyway** - which narrows the threshold further than the E05 review could and makes the footprint criterion a usable design tool. **R43 CLOSED** |
| **R47 CLOSED and proven** | The `END` marker was present in a real session. **But "the marker was present" says nothing about what the report contained** - and no figure from that block was supplied |
| **FIXED-SCENERY PRODUCTION CONCLUDED** | `docs/milestones/M1A_ENVIRONMENT_ACCEPTANCE.md`. Fourteen elements, **157 source / 129 runtime frames**, payload 861,128 B, worst dirty 44,456 px (19.30%), 91 pairs disjoint, flash 11.85%, **zero resident artwork SRAM**. **No further variations without new owner authorisation** |
| **Artistic acceptance is NOT engineering acceptance** | **CORRECTED 2026-12-04 by the owner.** This row read *no fourteen-element quantitative measurement exists*. **A partial one does** - `docs/milestones/M1A_E06A_TELEMETRY.md`: worst update **18,709 us**, runtime static **487,040 B**, free heap **37,248 B**, heap used **0**, stack **2,240 B** (lower bound), stall recoveries **0**, breeze **OK**. **Two quantitative hardware records exist**, a complete twelve-element session and a partial fourteen-element one, and **neither is complete quantitative acceptance**. R46's three write durations and the forced/natural attribution are still **implemented and never read back**, so the worst-case dirty area at fourteen remains **unmeasured and unattributed**. **R25 addressed in code, not closed** |
| **Runtime memory accounting is NOT linker-map accounting, and the two now agree to the byte** | 487,040 B runtime against **489,080 B** from the map: **exactly 2,040 B**, which is the SDK's 2,048 B `.heap` section the script counts and the firmware does not (it measures to `__end__`, where `.heap` begins), less 8 B of inter-section padding the sum misses. The same 2,040 B separates 37,248 B runtime free heap from the script's 35,208 B. **The script's figure is conservative and remains the budget; the runtime figure is a measurement.** Never substitute one for the other. Risk R26 |
| **Worst update, fourteen elements: 18,709 us** | Against **15,565 us** at twelve: **+3,144 us, +20.2%**. Two different sessions of different (one unreported) length, so it is a **comparison, not a scaling law** - and two elements were added while the least efficient in the scene (330 px/band) was retired. 18,709 us is **56.1% of the 33,333 us period at 30 FPS**, which is arithmetic and **not** evidence that 30 FPS was achieved: environment mode does not pace itself |
| **Stack high-water is UNCHANGED from twelve to fourteen elements** | **2,240 B of 8,192 - 27.3%**, a **lower bound**, at both element counts. What the architecture predicts: per-element state is static and the only stack-resident structure that scales with the workload is the dirty list, already sized for 40 in both builds. So E06-B.1's **2,624 B** projection now rests on a fourteen-element measurement - and is **still arithmetic** |
| **DMA errors at fourteen elements are NOT KNOWN** | **Stall recoveries were reported as 0. DMA errors were not reported.** They are separate counters and one does not imply the other |
| **E06-B.1 SHARED MOVING-OBJECT FOUNDATION** | **IMPLEMENTED, HOST-VALIDATED PIXEL-EXACT, NOT ON HARDWARE.** Tag `v0.2.7-m1a-e06b1`, pre-release. One composer (`compose_region()`) and one dirty list for fixed environmental animation **and** independently moving transparent objects. Record `docs/milestones/M1A_E06B1_INTEGRATION.md`, handoff `docs/milestones/M1A_E06B1_PHYSICAL_VALIDATION.md` |
| **Both E06-B defects fixed, and they were two** | **R45's double write** - two owners in one region written twice, exposing a half-finished state to a scanout that never stops - and **the static restore**, where recomposing an arbitrary region drew the background only and left frozen out-of-phase artwork trailing a sprite for up to 6 s. **Fixing the first would not have fixed the second** |
| **Pixel correctness established by comparison, not by eye** | The incremental renderer is checked against a **complete reference render of the same logical state, pixel for pixel, after every step** - on a background whose every pixel encodes its coordinates and atlases whose every pixel encodes (frame, x, y). Includes a **180-step deterministic random walk** of spawns, despawns, motion and irregular element phases, and a **negative control** that reproduces the old broken restore and which the comparison correctly fails. **508 tests, 22,730,327 assertions, ASan+UBSan clean** |
| **A defect of my own, caught by its own test** | The first implementation added every object's previous rectangle unconditionally - necessary when it moved, but for a **parked** object `prev == cur`, so its rectangle would have been dirty on every update forever: a continuous redraw of something not changing. `MovingObject::needs_redraw` now tracks appearance changes, and **sub-pixel motion crossing no pixel boundary is not a change**. A second: the dirty collection iterated `draw_order()`, which omits **hidden** objects - exactly the ones that most need erasing |
| **R38 FIXED IN CODE** | `kMaxDirtyRegions` **40 -> 64**, the bound **asserted** (`kEnvElementCount + 2 x kMaxMovingObjects <= kMaxDirtyRegions`), pool bounded at **16** with a refused spawn returning -1. Real ceiling **46**, which 40 did not fit. Overflow is **non-corrupting** (proven: 144 rectangles into 64 slots, every one still covered, output still exact) **and now detectable** (`ovf`, `ndj` in both reports). Stack 648 -> 1,032 B: **+384 B, a projection of 2,624 B of 8,192 - not a measurement** |
| **R25 ADDRESSED, NOT CLOSED** | `VisualMode::kMovingObjects` is the first **genuinely paced** mode: `obj_step()` refuses a step that is not due and counts one that became due while the previous was still running. `scene report` prints requested FPS, achieved rate, drawn rate, **missed deadlines**, worst overrun and the worst update beside the 33,333 us budget. **Closable by one capture; none supplied** |
| **Occlusion is NOT implemented, and says so** | The importer already carries a representation - `occlusion_mask`, **1 bit per pixel packed little-endian**, `y * width + x`, set bit = foreground occludes, 28,800 B for 480x480. **No renderer has ever read one and Candidate B supplies none.** `SceneState::occlusion` is a named hook that is always null. **Diagnostic sprites therefore render IN FRONT of all scenery**, stated in both reports and in the handoff |
| **The sprites are not artwork** | Synthetic engineering patterns at **14x12** (butterfly scale, derived) and **32x48** (inhabitant scale): white one-pixel edge, transparent corners, per-frame colour and marker pixel, frame-advancing hatch, and a **footprint that changes between frames, asserted at compile time**. **No production wildlife artwork or behaviour was produced, and the final species, dimensions and event frequency remain unprescribed** |
| **Twelve deterministic scenarios, A-L** | Every scenario's motion is a pure function of a step counter, so a re-run is identical. Host-side scenario L: **27 rectangles before merging, 14 after, worst 31,696 px (13.76%)** - a rectangle and pixel count with **no timing in it**. **Scenario L is an engineering stress test, not a production performance claim** |
| **E06-B.1 memory, measured from the link map** | Static SRAM **489,080 -> 491,344 B, +2,264 B**: object pool 1,484, shared scene description 392, `ObjStats` 104, scenario slots 48, nine new `EnvStats` counters 36, `SceneState` 20. Flash: diagnostic sprite data **12,976 B** (`constexpr`, so flash-resident, **zero SRAM**). Free **32,944 B**, reserve **preserved** with 16,560 B spare |
| **The fourteen-element capture is PARTIAL, not missing** | **Corrected 2026-12-04.** Archived as `M1A_E06A_TELEMETRY.md`. What is still absent is specific: the **worst dirty area**, the **forced/natural split**, regions and bands, compose duration, the **three write durations**, the beam waits, the **DMA error count**, the **skipped poses** and the session's **elapsed interval** - without which none of the rest could be made into a rate. One `env brief` prints all of it, and it remains the highest-value item in the E06-B.1 handoff. **The raw serial capture for the partial record was not received and has not been reconstructed** |
| **CH02-P2 CHARACTER PERSPECTIVE IMPLEMENTED, OFF BY DEFAULT** | **Owner physical feedback 2026-12-04:** the overall impression is *mostly satisfactory*, but the **fixed character size is inconsistent with Willowbrook's perspective**. **NOT Traveler acceptance.** Implemented a reusable 2.5D depth-scale engine: 13 destination heights 42..54 px over the walkable depth span, hinged on a measured anchor, scaled around the approved [16,46] pivot, with the scale applied once to both screen speed and stride. Record `docs/art/M1A_CH02_PERSPECTIVE.md`, handoff `docs/milestones/M1A_CH02_PERSPECTIVE_VALIDATION.md` |
| **THE COTTAGE DOOR IS THE CALIBRATION POINT, AND THE OWNER FOUND IT** | My door detector found nothing (only 5-6 px specks); the owner said *"i can confirm there is a door"*, I rendered a crop and **looked**, and there it was. Measured: **28x54 px, threshold at y=243**. A ~1.9 m door gives **28.4 px/m**, and the character's own scale - 48 px at 1.7 m, derived two milestones earlier by a completely different route - is **28.2 px/m**. **They agree within 1%**, so a character at the door is drawn at its authored 32x48 and `unity_y=243` is MEASURED |
| **THE ANCHOR IS MEASURED; THE GRADIENT IS NOT** | Three attempts at a second human-scale reference **failed and are recorded**: dark-opening detection finds only decorative specks; **the river's apparent width is dominated by its meander and runs the WRONG WAY** (20 px at y=150, 4 at y=200, 26 at y=260 - far-to-near ratio **0.70**); and the garden fence agrees only if you assume its height. The waterwheel is consistent with the same ~28 px/m at y~228, so **the background's perspective is WEAK** - which is exactly why the owner's modest **+-12.5%** is right and a larger range would fight the artwork |
| **THE DEPTH CURVE IS HINGED, NOT A SINGLE LINE** | y=243 sits only 50 rows into a 243-row span, so one straight line from 42 to 54 px would draw the character **44 px at the door**: the one measured figure would be the one the curve missed. Two segments - far..unity maps to 42..48, unity..near to 48..54 - so both ends reach their limits and the measurement is exact |
| **ONE-PIXEL INCREMENTS BEAT FIVE TIERS ON EVERY AXIS AND COST NOTHING** | **13 sizes, ~20 ground rows apart, 1 px per change** against 5 sizes 60 rows and **3 px** apart. No step is ever larger than one pixel, asserted across the whole span |
| **RUNTIME SAMPLING CHOSEN, DECIDED BY THE TEN-INHABITANT PROJECTION** | Approach A: **55,296 B of flash, 3.3% at ten characters**. Approach B pre-scaled variants: 278,640 B for five tiers, **723,168 B for 13 increments - and 43.1% of flash at ten characters**. Affordable once, fails at the population the project is heading for. A also keeps **exactly one copy** of the approved atlas, so "do not modify the source artwork" holds by construction. **Nearest neighbour only** - a blended edge would invent a colour outside the palette or blend the magenta key into the outline |
| **THE SCALE IS APPLIED ONCE, TO TWO THINGS AT ONCE** | Screen velocity **and** the stride the gait is measured against. They cancel in the cadence (`screen_speed / (stride x scale) == reference / stride`), so a distant character **slows on screen and keeps its step rate**. Scaling only the velocity makes it mince; only the stride makes it glide. Asserted: at 50% scale the screen distance halves and the gait advances **identically** |
| **PERSPECTIVE DISABLED IS BIT-IDENTICAL** | At exactly 1.0 the unscaled code paths are taken verbatim and `set_dest_size(0,0)` takes the unscaled draw. Compared position, distance, phase, advances, skips, turns and facing over a four-segment route. **Perspective ships OFF**, so the build boots as the one the owner is running |
| **ANCHOR PRESERVED WITH ONE ROUNDING CONVENTION** | Shared by the bounds calculation and the draw - two roundings would make the character bob or drift, which is the "unintended movement caused by scaling alone" the brief forbids. Checked at all 13 heights, in both directions, bounds bit-identical and the position untouched. **Perspective scale never enters depth sorting**: swapping two characters' sizes must not reorder them |
| **ROUTE C IS SEARCH-DERIVED, NOT HAND-DRAWN** | Breadth-first over anchors clean at **all three** extreme sizes, then line-of-sight simplified until no waypoint could be removed: **16 waypoints, 392 anchors, y 210..470 = 261 rows, 11 of the 13 heights, ZERO hard exclusions**. Every waypoint is load-bearing. Four hand-picked sweeps were tried first and all crossed exclusions |
| **A FAR-TO-NEAR ROUTE CANNOT AVOID THE BRIDGE'S ANIMATED RECTANGLE** | The bridge is the only river crossing. And a rule treating all dark structure as unwalkable **cannot cross at all**, because the stone bridge deck IS dark structure - so Route C keeps the established standard (no anchor on water, vegetation or dark structure) and accepts the `e03_b_bridge` overlap, which usefully exercises the restore **at a non-unity scale** |
| **CH02-P2 resources** | Static SRAM 493,376 -> **493,724 B, +348**; free **30,564 B**, reserve **preserved** with 14,180 B spare; **flash UNCHANGED at 1,377,232 B - no new artwork**. Dirty area per sprite: 1,176 px smallest, 1,536 authored, **1,944 largest (+27%)**; ten characters at the largest size = 38,880 px, **16.9% of the panel** before merging. **Region and band counts are unchanged by scaling.** Composition time and worst update at larger sizes are **NOT measured** and the handoff captures them |
| **562 tests, 24,354,288 assertions, ASan+UBSan clean** | Including a **240-step perspective sweep reference-compared after every step**, scale-only restoration across all 13 heights, simultaneous move-and-resize over animated elements, per-band clipping equivalence, and 1:1 equality between the scaled and unscaled blits |
| **CH02 TRAVELER ARTISTICALLY ACCEPTED - ALL 36 FRAMES** | **Owner 2026-12-04:** front-facing walking approved, rear-facing walking approved, complete environment movement satisfactory, **no further corrections**. Combined with the earlier approvals, all 36 Candidate B frames are approved and the artwork is **LOCKED byte-identically**. Delivery `LUMEN_CH02_B_resumed_review.zip`, **41,490,176 B**, SHA-256 `7cacffbcd6e753bd06d5694e63ac3085c50d550b7884d6b5218803850f724a7a`, preserved in two locations. Record: `docs/art/M1A_CH02_ARTWORK_PROVENANCE.md` |
| **Every delivery claim reproduced independently** | **340/340** internal checksums; **20/20** previously approved frames byte-identical to the declared locked hashes; **36/36** atlas cells matched to the delivered frames **by pixel comparison, not by filename**; 32x48 native and 128x432 atlas confirmed; **binary alpha - only 0 and 255, no intermediate value anywhere**; **zero** RGB565 key collisions; 30 opaque colours + key = **31**; and **all 36 frames byte-identical to the embedded `final_review` delivery**, so the resumed review generated no new artwork, exactly as its own `checks.json` says |
| **The anchor rule holds** | Declared **[16,46]**; **18 of 36** frames reach row 46 and **none draws below it** - the ground-plane rule, satisfied. The delivery's own amendment states the same 18/36 independently |
| **The importer needed NO change; only the archived contract was stale** | `M1A_CHARACTER_CONTRACT.md` describes **20** frames and a lowest-drawn-row anchor rule, both superseded - a banner now says so. The importer already validated 4 directions across, 9 rows down, the fixed `DIRECTIONS` order and the `foot_anchor`. **36 of 36 frames reconstruct EXACTLY from the built blob**, so the delivery's "importer compatibility is not certified" is now certified. Payload **55,296 B at 1 B/px**, 31-entry palette, **zero SRAM** |
| **THE COMPOSITOR COULD NOT DRAW THIS ARTWORK AT ALL** | It drew `Rect{0, frame*fh, ...}` - **column zero, always** - so a directions-across sheet rendered every character **facing down**. `draw_asset_frame()` already took a source rect; only the caller was fixed. One field, `MovingObject::col`, plus `set_cell()`. This closes CLAUDE.md's standing warning that *"a four-direction sprite sheet cannot be drawn by either"* |
| **CH02 locomotion implemented in `engine/`** | `CharacterWalk`: idle, walking, 8.8 sub-pixel position with the integration remainder carried, four facings whose values **are** the atlas columns, a stable pivot [16,46] held **apart** from the depth reference, ground-distance hysteresis, **distance-driven gait**, natural start and stop with the phase retained, and `advance(dt_us)` so movement is independent of display refresh |
| **33.333 px/s IS NOT REPRESENTABLE in 8.8 fixed point** | 40 px per 1,200 ms truncates to 8,533 of 8,533.33, so one reference cycle covers **10,239 of 10,240** units and the gait lands **one row short**: 1 part in 10,240, **0.0098%**, 0.35 s of cadence drift per hour, invisible at 5 px per row. **Recorded with its arithmetic rather than rounded away**, so it cannot later be mistaken for a phase bug. Not fixable by rounding - 8,534 overshoots |
| **FOOT SLIDE MEASURED FROM THE ARTWORK, and the artist already solved most of it** | Naive bound `stride/8` = **5.0 px/frame** horizontally. But the planted foot is **drawn sweeping backward at 4.375 px/frame** through a 5-frame stance, so the residual at the projected 40 px stride is **0.625 px/frame - 8x better**. The artwork's own **implied stride is 32-38 px/cycle (centre 35)** against the projected 40, so 35 would take slide to ~zero. `trav stride right 35` tries it **without touching a pixel of artwork**. **Zero slide is not achievable** with discrete native frames and is not claimed |
| **Down and up strides are NOT MEASURABLE from the artwork** | The travel axis is **y** while the only visible foot motion is in **x**, dominated by the lift. Reported as not derivable. **My first analysis estimated them anyway and produced -64 px/cycle** - three errors at once: no foot separation (the bottom-row pixel jumps between feet), a facing-dependent sign treated as fixed, and a direction whose travel axis the measurement cannot see |
| **COLOUR CANNOT DECIDE WALKABILITY HERE** | The conservative classifier gives **31,172 path px (13.5%)** and **29.4% "other"** - and sampling shows "other" is the **sunlit path tone `(253,208,158)`, the same warm family as thatch**. Admitting it would admit roofs. So the **negatives are reliable** (water, vegetation, dark structure) and the **positives are not**: a route is machine-checked against the negatives, and the judgement that ground is a path is the owner's. Largest connected walkable region **2,821 px**; longest straight runs **33 px horizontal, 31 vertical**; largest all-walkable rectangle **25x4**. **The surface is narrow and winding** |
| **TWO ROUTES, because one cannot test the restore** | **Route A** is the art agent's illustrative route, independently assessed: 110 anchor positions, **no hard exclusions**, nothing off-panel, **and its sprite overlaps NONE of the fourteen animated rectangles** - so it cannot reveal a frozen patch. **Route B** exists for that: 142 positions, no hard exclusions, sprite over **`e05_flowers` 142/142 and `e03_c_pool` 116/142**, both slow-phased (6,160 and 4,800 ms) so a stale patch would persist long enough to see. Its stride distances match the brief's projections exactly, so **the projections came from that route** |
| **The sprite rectangle is NOT the ground footprint** | 1,536 px drawn against **one** anchor pixel. Route B is the demonstration: the feet are on the path the whole way while the drawn rectangle sits over a flower bed and a pool |
| **CH02 pilot resources** | Static SRAM 491,344 -> **493,376 B, +2,032**; free **30,912 B**, reserve **preserved** with 14,528 B spare; flash 1,321,936 -> **1,377,232 B (8.21%)**, **+55,296 exactly** - the Traveler and nothing else. **All 15 pre-existing asset records byte-identical in metadata AND payload.** Dirty rectangles with 14 elements + 1 character: **16 of 64**. Pool: **1 of 16**. Zero resident artwork SRAM, zero per-frame heap, zero frame-critical SD reads |
| **Host validation: 534 tests, 22,732,131 assertions, ASan+UBSan clean** | Including a walking character reference-compared against a complete repaint **after every step** while three elements animate, exact restoration on removal, all 36 cells distinguishable, and an idle character surviving redraws it did not cause |
| **Occlusion contract prepared, NO artwork fabricated** | `docs/art/M1A_CH02_OCCLUSION_CONTRACT.md`. Surveyed the occluders Candidate B needs - **bridge parapets, fences, tree trunks, foreground vegetation, building corners, the mill housing** - and specified the mask (1 bpp, 28,800 B, black/white only, no anti-aliasing) and the renderer step it needs: **a masked pixel must be restored from the element's CURRENT frame, not the static background**, or E06-B.1's defect returns. **Unrestricted scene navigation is NOT claimed** |
| **E06-B BUTTERFLIES PAUSED** | **Owner 2026-12-04:** butterfly production **paused** while the complete environment is reassessed; **E06-C birds are the next artistic priority**. The motion studies remain **PENDING ARTISTIC APPROVAL - neither approved nor rejected**. Record: `docs/art/M1A_E06B_PAUSE.md`. **The three approved static concepts and the delivered motion studies are NOT IN THIS REPOSITORY and never were** - `assets/e06b_prep/` holds engineering diagrams about *where* a butterfly could fly, not artwork *of* one |
| **E06-C BIRDS PREPARED AND ACCEPTED, NOT AUTHORISED FOR IMPLEMENTATION** | **Owner accepted the preparation 2026-12-04**; the sky geometry findings and the C1 pilot corridor are preserved, and the proposed sprite dimensions are **approved for ARTISTIC EXPLORATION, not final production selection**. **Autonomous bird implementation is NOT begun.** Contract `docs/art/M1A_E06C_CONTRACT.md`, commission `M1A_E06C_ART_PROMPT.md`, package `M1A_E06C_HANDOFF_PACKAGE.md`, diagrams `assets/e06c_prep/` |
| **E06-C archive: generated and validated, NOT DELIVERED** | `LUMEN_E06C_ART_HANDOFF.zip`, **31 files, 2,727,391 B**, SHA-256 `3825da8eb5198581fb8cb48ccf2e0319edc6b70119ad6b479c8b59ae4f56cc29`, byte-reproducible, at `/home/paulcoh/workplace/lumen/art-archives/`. **No external upload performed, per owner instruction.** Owner delivery and art-agent receipt tracked **separately**, both **PENDING**; `scp`/`rsync` commands from the owner's computer in the package record §2. **The commission must not begin until receipt is confirmed.** The first build's digest `1c452506...` was superseded by adding the artwork provenance document and was never delivered |
| **BUTTERFLY ARTWORK SUPPLIED, VERIFIED AND PRESERVED** | Owner supplied both originals 2026-12-04. `LUMEN_E06B_concepts.zip` **13,529,436 B** SHA-256 `b54d31637e2542f6c02cc018fbdc465bf180213759fdab4db0000541cb39c3ac`; `LUMEN_E06B_motion_studies.zip` **51,201,535 B** SHA-256 `c6558364c7e99bc308fcbd18394987e5520de8a083d4ec2b05c9dfb026a0e7fe`. **Both match the owner's stated digests exactly**, and their internal checksums verify **91/91** and **237/237**. Preserved byte-identically in two locations. Record: `docs/art/M1A_E06B_ARTWORK_PROVENANCE.md` |
| **Three static concepts APPROVED; motion studies PENDING REASSESSMENT** | BF01 copper, BF02 azure, BF03 lemon - three poses each, all **14x12 8-bit indexed**, pivot **(7,5)** identical in every frame, 49-66 opaque px, <=10 palette entries. **The delivery matches the 14x12 tile the contract derived.** Motion studies: 4 orientations x 6 frames x 3 species = **72 frames**, plus hover, directional and flight previews and an **exploratory** landing study. **Neither approved nor rejected.** No firmware integration attempted |
| **Non-uniform wingbeat durations ARE expressible - the gcd is 10 ms** | The delivery specifies per-frame durations (BF01 60/50/50/60/50/60 = 330 ms; BF02 300; BF03 350). `AnimPhase` carries one `period_ms`, so this looked inexpressible - but **gcd = 10 ms**, so a 10 ms logical period with a 33/30/35-step sequence reproduces every timing exactly, and the displayed-frame dirty test means the extra steps cost **zero redraws**. The mechanism built for resting vegetation, applied to a different problem. **A finding, not a plan** |
| **The art agent independently hit the two-anchor conflict** | `timing_and_anchors.json`: *"depth_anchor: not defined for airborne sprite; renderer layer required; importer foot_anchor deferred"* - the same conclusion `MovingObject` reached by holding pivot and depth apart with `ObjLayer` compared first. **Artwork and renderer agreed independently**, which is the best evidence the separation is real |
| **ARTIFACT PRESERVATION POLICY ADOPTED** | `CLAUDE.md` §9, eight rules, owner-required after I destroyed an archive. `dist/` is disposable; durable locations are mandatory; **every reference archive needs a reproducible committed generator**; cleanup must never delete a sole copy; originals are preserved byte-identically; large originals may live outside Git **with committed provenance and checksums**; **package creation is not delivery**; owner and art-agent receipt are **separate** |
| **E06-B ARCHIVE RECOVERED - payload byte-identical, container not** | Original `LUMEN_E06B_ART_HANDOFF.zip` 3,592,643 B SHA-256 `004c7f9f41061855ae8ac70f83f5117983d0356457c22499eff9ab0a15ee84ca` was **destroyed by my own packaging run**. Rebuilt as `LUMEN_E06B_ART_HANDOFF_RECOVERED.zip` 3,619,823 B SHA-256 `a1d1e2db05fb6451277b8642e701de29263b25b466f9d9a34f7f14126a0d32a2`: **all 51 payload files verified byte-identical individually**, because the art agent's own delivery carried a verbatim copy of the handoff tree with its per-file digests. **The container differs and that is not claimed otherwise.** Recovery was LUCK, not design - which is why policy rule 3 exists |
| **AUDIT: five art-agent originals have ONE copy each** | `docs/ARTIFACT_AUDIT.md`. E01-E04 and the background review (**180,143,210 B**) are **tracked in Git** from before `/assets/*.zip` was ignored - **an ignore rule does not untrack an existing file**. Git is durable, but it is the location that already failed: E05's 116.03 MiB zip was rejected by GitHub's 100 MiB limit, and **E04's 88.3 MiB is under it but close**. Two inconsistent strategies now coexist. **Recommended: copy all five into `art-archives/` too** - 172 MiB of disk, no history change. **Not done: it duplicates 172 MiB unasked** |
| **`LUMEN_E06A_ART_HANDOFF.zip` RETURNED - the ORIGINAL, not a rebuild** | Recorded as absent and unrecoverable-as-a-container (no surviving delivery embedded a verbatim copy, so no rebuild was attempted). **The owner still had it and supplied it 2026-12-04.** Verified against the figures recorded before the loss: **7,032,057 B** and SHA-256 **`5fe34bcebc50e3c5494f5594f4e6165e5898bb2520927735daab63ce6213c1a3`**, both exact; 85 entries; `testzip()` clean; **84 of 84 internal checksums verified**; zero unlisted members. **No container mismatch to disclose** - the difference between this and the E06-B rebuild. No generator written: the original is in hand and the commission is complete, so rule 3's purpose is served; recorded as a deliberate omission |
| **SINGLE-COPY FINDING CLOSED - archival duplication done** | Owner authorised 2026-12-04. The five Git-tracked originals (E01-E04 + background review) plus the returned E06-A handoff were copied into `art-archives/`, **verified byte-identical two ways - full `cmp` AND SHA-256** - adding **187,175,267 B (178.5 MiB)**; 126 GiB free of 493 GiB remains. **Git-tracked copies untouched, no history rewritten, nothing uploaded.** `cp -n` throughout, so no existing permanent copy could be overwritten. **Every surviving art-agent original now exists in at least two locations: 13 of 13.** `.git` is still 329 MB - duplication does not shrink it, and only a history rewrite would, which is not worth doing |
| **THE SKY IS A WEDGE, AND A BIRD CANNOT CROSS THE PANEL** | Measured: open sky is **19,702 px, 8.55%**, and **none of it is below row 149**. The great tree reaches row 0 on the left, so there is **no left-edge opening at any sprite height** and **no full-width crossing altitude at any height from 8 to 24 px**. Entry and exit are the top edge **x 276-479** or the right edge **rows 0-55**. The familiar "bird drifts in one side and out the other" is **not available in this artwork** |
| **"SKY IS BLUE" IS WRONG HERE, AND IT NEARLY BECAME DESIGN** | The tailrace at (116,294) is `(170,213,250)`; open sky at (300,40) is `(113,180,252)` - **the river is lighter and bluer than the sky**. A colour-only classifier called **40.9% of the tailrace and 35.3% of the lower outflow "sky"**, which would have authorised a flight corridor along the river at row 437. **Open sky is defined structurally: the sky-coloured region 4-connected to the top edge.** 13,352 sky-coloured pixels are rejected by connectivity - the size of the mistake avoided |
| **Four animated elements sit INSIDE the sky** | `e04_smoke` **95.1%**, `e06a_canopy_main` 45.6%, `e06a_canopy_lower` 41.2%, `e06a_canopy_tip` 26.2%. The other ten are **0%**. So a bird **will** cross animated elements and the shared compositor is not optional - C1 crosses the smoke on **42 of its 204 columns** |
| **Band alignment is a 2x cost lever** | A 12-row sprite inside one 12-row staging band costs **one** band commit; straddling a boundary costs **two**. On C1 only **y=12 and y=24** of the twenty available altitudes are aligned. Recommend **y=24** |
| **The pool binds before the dirty list** | Five birds + ten inhabitants + two butterflies is **17 objects against `kMaxMovingObjects` 16**, while using only **48 of 64** dirty regions. The answer is a **spawn priority** - an inhabitant must never lose a slot to a bird - **not a bigger array** |
| **The >=600 moving-pixel target does NOT transfer to birds** | It was derived for **in-place vegetation sway** (195 px failed, 404 passed). A bird **translates** 204 px; a ~90-opaque-pixel sprite is ~15% of that figure and is expected to read by a different mechanism. **Stated as an assumption to be tested on hardware, and listed first in the E06-C acceptance criteria** - if it fails, the sprite sizes change and the artwork is redone |
| **A realistic bird is usable; a realistic butterfly was not** | At the scene's 28 px/m: swallow **9.2 px** wingspan, sparrow **6.2**, dove **14.3**. The butterfly's 2.0 px forced a ~6x stylisation; a dove needs ~1.4x. Recommended canvases **18x10 / 14x10 / 22x12**, ceiling **24x14** |
| **Birds cost ZERO new SRAM** | The 16-slot pool is already allocated and measured at 1,484 B; the 64-region dirty list is already 1,032 B of stack; artwork is flash-resident. All three species, both directions, ten frames each: **6,352 B of flash - 0.0379%** |
| **`dist/LUMEN_E06B_ART_HANDOFF.zip` WAS DESTROYED by my own packaging run** | `scripts/package_release.sh` wipes `dist/` by design and the zip had **no committed generator**. The **contents** survive - every source file is committed - and the art agent's delivered copy is unaffected; the **packaged bytes** are gone. Fixed three ways: the E06-C builder is **committed**, **deterministic** (two builds compared byte-identical), and a copy is kept **outside the repository**. A rebuilt E06-B archive would be an *equivalent* package, not the same one |
| **E06-B BUTTERFLIES** | **FEASIBILITY PREPARED, NOT AUTHORISED** - `docs/art/M1A_E06B_CONTRACT.md`, commission `docs/art/M1A_E06B_ART_PROMPT.md`, diagrams `assets/e06b_prep/`, archive `dist/LUMEN_E06B_ART_HANDOFF.zip` (3,592,643 B, SHA-256 `004c7f9f41061855ae8ac70f83f5117983d0356457c22499eff9ab0a15ee84ca`, 52 files, validated twice with zero failures) |
| **E06-B sprite scale, derived not guessed** | A 48-px character at 1.7 m gives **28 px/m**, so a realistic 7 cm wingspan is **2.0 px** - unusable against a measured visibility floor of 195 moving px. Scaled instead from the scene's own small objects: **violet flower heads are 12x9 px median, 16x18 px largest**. Proposal **14x12 tile, wingspan 10-12 px** - a deliberate **6x** stylisation, with 16x14 as the ceiling |
| **E06-B principal requirement** | **Restoring a sprite's previous position must reproduce the CURRENT environmental animation frame.** `compose_band()` takes one atlas and one frame index, so for an arbitrary region it draws **the static background only** - leaving a rectangle of frozen, out-of-phase artwork trailing the sprite for up to a full cycle (**4.8 s** for the pool, **6 s** for the canopy). **Separate from R45's double-write problem: a single correctly-ordered committer would still restore the wrong pixels** |
| E06-B crossing cost, measured | A 14x12 sprite over all **219,023** positions: **73.3% cross no animated rectangle**, 24.6% cross one, 2.1% cross two, **none cross three**. And **the most natural place for a butterfly is on top of an animated element** - Z1 crosses `e05_flowers` in 2,300 positions. Z2 (garden) and Z3 (path) cross nothing, so a pilot there would need no new composition - but that is a butterfly that never visits a flower |
| E06-B capability review | **Eight of the nine mechanisms the brief lists already exist**, most physically validated at M0-F: positions, transparent sprites, frame selection, previous+current dirty rectangles, transitive merging, staged composition, beam-aware commits, multiple moving objects. **Missing: the animated-frame composer, the shared commit loop, a bounded pool with lifetimes, spawn/despawn, and foreground occlusion** (importer yes, renderer no, no candidate supplies a mask) |
| E06-B projections, calculated | One butterfly **+0.14 points** of worst dirty area; two **+0.29**; two plus ten inhabitants **27.26%**. Three designs of 14x12x6 indexed frames: **~3 KB, 0.018% of flash**. A pool of 8: **192 B of the 19,088 B usable**. **The constraint is the dirty list** - fourteen elements, two butterflies and ten inhabitants is **38 of 40** |
| ~~E06-A packaged artifact~~ | **APPROVED (Variation C), IMPLEMENTED AND PACKAGED.** Owner 2026-12-04: Variation C approved, A and B **excluded as standalone configurations** (A1 and A2 remain approved components of C). Three regions: **A1 main `[126,26,92,48]`** 16->9 frames, **A2 tip `[218,0,60,32]`** 16->10, **A3 lower `[86,74,54,58]`** 16->10; all 200 ms phase, 3,200 ms gust, **2,800 ms hold, 6,000 ms cycle**, offsets **500 / 0 / 1,000 ms**. Tag `v0.2.6-m1a-e06a`, pre-release. **Physical validation PENDING** - `docs/milestones/M1A_E06A_PHYSICAL_VALIDATION.md`. Record: `docs/art/M1A_E06A_INTEGRATION.md` |
| **The visibility problem, addressed** | Moving footprints **1,088 / 748 / 527 = 2,363 px**, against the **195 px** that failed and the **404 px** (flowers) that passed. **12x the retired element.** A3 at 527 is below the 600 px target and has a hill backdrop - flagged in the contract before the artwork existed |
| **E05-B canopy RETIRED** | Removed from the active configuration and **not linked into the firmware at all.** A1's rectangle **contains** the old `[159,35,40,33]`, so a `constexpr` scan of the entry table fails the build if anything sits there. Source assets preserved in `assets/e05_vegetation/`; **all four delivered manifests (baseline, A, B, C) and the A/B previews preserved in `assets/e06a_canopy/historical/`** |
| **The coordinated breeze is STRUCTURAL** | One 6,000 ms cycle, offsets only. A **larger** offset LEADS (added before the modulo), so **A3 -> A1 -> A2, outward from the trunk**. The phase is derived from absolute elapsed time, so **nothing stores a start instant that could drift**: compile-time asserts pin the shared cycle and the 500 ms ladder, `env_breeze_coordinated()` reports it at run time, and host tests check it after pause, resume, hold, reconfigure and reset |
| **One honest nuance** | The offsets are exactly 500 ms apart, but the visible **departure** spacing is **700 ms then 300 ms**, because A1's sequence carries three leading rest steps where A2's and A3's carry two. **The order is as approved; the spacing is the artwork's.** My first test asserted 500/500 and was wrong |
| **Silhouette verified, after correcting my own metric** | Per frame against the resting frame's own foliage extent: max extension **4 px right (A1), 3 px (A2), 8 px left (A3)**, summed leaf-run width **+1.1% / +1.9% / +2.0%** - a leaf leaning, not a canopy growing. An earlier metric of mine counted a leaf **arriving** in sky as growth and would have reported a false finding |
| **E06-A verification** | 391/391 delivery checksums; background **and all twelve live atlases byte-identical**; **48/48** atlas-to-frame equivalence; **frame 0 AND the final source frame byte-identical to the approved background for all three**; **zero** stationary-pixel violations; 9/10/10 unique frames; derived sequences matching the delivery; **all 91 pairs disjoint** |
| **Instrumentation delivered** | **R47 CLOSED in firmware** - `env brief`, ~25 lines against `env status`'s ~150, abbreviated keys, two elements per line, **and a terminating `END` marker so truncation becomes detectable rather than silent** (not yet proven by a capture). **R46 CLOSED** - per-**band** and per-**region** write maxima alongside the sum, plus a second conflation found and fixed: `max_beam_wait_us` held the per-update **total**, so **the 1,874 us figure was that, not the worst single wait**. **Redraw accounting** - `advance_reason()` reports why a draw happened, and forced/natural draws, forced updates, natural all-element changes, max natural simultaneous and **max forced vs natural dirty area** are counted apart, so the next worst-case observation can be **attributed** |
| **R25 STILL OPEN** | `env brief` reports `ticks`, `drawn`, `tickrate` and `panelrate` separately and labels them **`UNPACED notfps`**. Environment mode returns before the frame pacer, so **no paced application FPS has been measured and none is claimed** |
| **Timing deliberately unchanged** | The combined pattern falls **951,720,000 ms -> 9,240,000 ms (2.57 hours)**, because the retired canopy's 6,180 ms carried a factor of **103** unique in the scene, and the new 6,000 ms cycles **divide** the other eleven elements' own period. **The loss of a number nobody engineered** - flagged as fragile in the contract, and the owner directed that timing must not be changed to optimise it |
| Fourteen-element baseline, measured | **157 source -> 129 runtime frames**, payload **861,128 B** (unpadded **861,126** = the projected figure exactly; 2 B of alignment on the willow), worst dirty **44,456 px (19.30%)**, flash **11.85%**, static SRAM **+264 B measured**, free 35,208 B, **zero resident artwork SRAM**, reserve preserved |
| E06-A band cost | The retired element was **330 px/band - the worst in the scene**; A1/A2/A3 are **883 / 640 / 626**. Net **+9 band-commits**, and the three are separated **vertically** (bands 0-2, 2-6, 6-10) - three side-by-side columns of the same area would cost **15** bands |
| ~~E06-A canopy refinement CONTRACT~~ | Superseded by delivery. Contract and handoff: - `docs/art/M1A_E06A_CANOPY_REFINEMENT.md`, handoff `docs/art/M1A_E06A_ART_PROMPT.md`, diagrams `assets/e06_prep/` at native and enlarged scale. **Three variations: A Moderate** (A1 alone, 4,416 px, 5 bands, worst dirty 17.10%), **B Expressive** (A1+A2, 6,336 px, 8 bands, 17.94%), **C Passing breeze** (A1+A2+A3 sharing one cycle with ordered offsets, 9,468 px, 13 bands, 19.30%). **Recommendation: A alone first**, as a selectable `canopy baseline|refined` variant on the `env currents` precedent |
| **The perceptibility criterion** | **The panel bracketed the threshold: 195 moving px FAILS, 404 PASSES.** Design target **>= 600 moving px**, a 50% margin above the known-good figure; stretch 875 (the willow). **This replaces "pick a cluster with a clean silhouette"**, which is how the 195 px element was chosen and which optimised for the wrong thing |
| **Synchronisation is paid per BAND, not per region** | Derived from the telemetry: **162,556 band commits over the counted interval, 4,065 beam waits - 2.50% blocked**, worst **1,874 us**. So **px/band is the cost metric**, and the current canopy element is the **least efficient in the scene at 330** against A1's 883. **Shape beats size: A1 split into three side-by-side columns costs 15 bands against 5** for the same pixels, because every column spans the same rows. Vertical stacking costs 1.4x. **Never split a leaf mass horizontally** |
| **The 11-day pattern is fragile** | The twelve-element combined pattern is 951,720,000 ms **only because the canopy's 6,180 ms cycle carries a factor of 103**, unique in the scene. The other eleven elements alone repeat at **2.57 hours**. A refined canopy cycle of 6,600 ms would give 2.6 hours. **The 11 days was an accident, not a design property** - recorded so nobody reports a regression in a number that was never engineered |
| **R25 is a capture problem, not a measurement gap** | Verified in `visual.cpp`: `g_frames` increments once per update in the environment branch and `visual status` prints the derived rate. It was **truncated**. Two cautions: **environment mode is unpaced** (the branch returns before the frame pacer), so the figure is a free-running tick rate and the 33,333 us budget is a production target rather than a limit that mode enforces; and the number worth quoting is **`drawn / elapsed`**, not `ticks / elapsed` |
| **Instrumentation proposal** | **PREPARED, NOT IMPLEMENTED** - `docs/architecture/INSTRUMENTATION_PROPOSAL.md`. **Most "missing" telemetry was never missing**: `env status` is ~135 lines and the three commands ~210, so a burst into a bounded scrollback loses the middle. Proposed: a compact **`env brief`** (~25 lines, abbreviated keys, two elements per line, **a terminating `END` marker so truncation becomes detectable**), plus per-region framebuffer write (R46), a forced/natural redraw split, and **one missing `print_kv_u32` for the beam-wait total that is already accumulated**. ~20 B of static SRAM total |
| ~~E06-A proposal~~ | Superseded by the contract above |
| ~~E06-A preparation~~ | **PREPARED, NOT COMMISSIONED** - `docs/art/M1A_E06A_CANOPY_REFINEMENT.md`, diagrams `assets/e06_prep/`. Three candidate rectangles, all disjoint from the twelve locked: **A1 `[126,26,92,48]`** 4,416 px / **616** silhouette px (against the current 360), **A2 `[218,0,60,32]`** 1,920 / 226, **A3 `[86,74,54,58]`** 3,132 / 450. **Recommendation: A1 alone first, as a selectable `canopy baseline|refined` variant** so the A/B happens on the panel. Needs **no new renderer mechanism** |
| E06-A measured ceiling | The tree's legible moving edge is **4,218 px** of foliage within 3 px of visible sky. The current element reaches **360** of it and moves **195**. A1 alone: worst dirty 15.76% -> **17.10%**, flash **11.28%** |
| **Proposed E06 scope** | **EXPLORATORY, awaiting owner approval** - `docs/art/M1A_E06_SCOPE.md`. E06-A canopy (feasible now), E06-B butterflies, E06-C birds, E06-D falling leaves, E06-E aquatic life. **B, C and D are one mechanism with three behaviours**; E additionally needs a mask-restricted water draw the owner declined once |
| **Moving-object architecture** | **ASSESSED** - `docs/architecture/MOVING_OBJECTS.md`. **One blocking conflict:** the twelve-element renderer commits each element independently, which is safe only because all 66 rectangle pairs are disjoint. **A moving object's rectangle overlaps theirs**, so environmental and moving-object rendering must share one dirty list and one composition pass - or the region is written twice and the M0-F blink defect returns |
| Moving objects, what already exists | **Eight of twelve mechanisms**, and most ran on hardware at M0-F: 8.8 fixed-point positions, **previous+current dirty rectangles** (the hardest part), transitive merging, depth ordering, transparent indexed sprites with a source rect, flash-resident assets, complete-region composition, movers over animated water. **Missing:** the shared commit loop, foreground occlusion in the renderer (importer has it, no candidate supplies a mask), a bounded pool with lifetimes, spawn/despawn, and dirty-list headroom |
| **R38 reopens** | The full workload needs **58 dirty rectangles before merging** against `kMaxDirtyRegions` **40**: 14 environmental + 24 for twelve wildlife objects + 20 for ten characters. **Raise to 64 (+384 B of stack) and bound the object pool at 8** - the bound is derived from the list, not guessed |
| E06 combined projection, calculated | Twelve elements today **15.76%** (measured) -> canopy refinement **19.30%** -> + wildlife **20.40%** -> + ten inhabitants **28.07%** and **4.49 MB/s** flash read, against the 25% / 3.46 MB/s costed point. **Zero resident sprite SRAM**; a pool of 8 costs **192 B** of the 19,088 B usable after the reserve |
| Twelve-element baseline | **123 approved source frames -> 106 runtime frames after dedup**, payload **696,440 B**, worst dirty **36,308 px (15.76%)**, flash **10.85%**, static SRAM **+424 B measured**, **zero resident artwork SRAM**, reserve preserved. All **66** rectangle pairs disjoint, asserted at compile time |
| **Five quantities separated** | Logical phase, phase duration, runtime frame, resting hold and displayed frame were one number for E01-E04 because water and smoke never rest. The dirty test now compares the **displayed frame**, so a phase transition resolving to the frame already shown writes nothing: **10 / 7 / 10 redraws per cycle against 25.00 / 28.09 / 28.00** for the obvious implementation - **2.50x / 4.01x / 2.80x** fewer, and **zero** at rest |
| E05 resting holds | **Carried exactly as durations.** The canopy's 3,100 ms at a 220 ms phase is **14.09 phases** - a uniform-period atlas cannot express it without rounding an approved timing |
| E05 deduplication | **Derived from the pixels in RGB565, first-occurrence order**, so the mapping cannot disagree with the artwork. 41 source frames -> **24** runtime frames, **63,710 B saved (39.5%)**. The willow's resting pose recurs at **six of its fourteen** logical phases |
| E05 rest-frame proof | **Frame 0 AND the final logical phase are byte-identical to the approved background over the WHOLE rectangle**, mask included - 3/3. A stronger property than any element has had: rest *is* the approved art, a sway cannot leave residue, restoration is exact by construction |
| **E05 latent defect fixed** | The first `advance()` after configure/resume/hold charged the clock's distance as **skipped phases**, so enabling an element mid-cycle inflated the one telemetry figure the acceptance gate requires to be zero. Now synchronises without counting skips, and **skips count displayed poses, not logical phases**. E01-E04 timing and appearance untouched |
| E05 verification | 219/219 checksums; background **and all eight prior water atlases byte-identical**; **82 previously approved frames preserved**; **41/41** atlas-to-frame equivalence; **zero stationary-pixel violations**; moving footprints **875 / 195 / 404 px** against masks of 1,559 / 328 / 596 - reproducing the art agent's figures exactly |
| **Twelve-element timing** | Combined pattern **951,720,000 ms = 11.0 days**, up from 4,800 ms. **The nine accepted elements still align every 2.40 s (1,500/hour)**, but all twelve align **once an hour** in simulation: 53% of those alignments have no vegetation joining, 43% one, 3% two, **0.07% three** |
| E05 collision declined, not resolved | The riverbank's **tall white flower spires** have their tops inside the locked `e03_c_pool` rectangle, proven stationary there, so a swaying spire would break at `y = 390`. The delivered flowers element sits at **`y 432-466`** and avoids it entirely. The spires stay still |
| ~~E05 preparation~~ | Technical preparation, superseded by delivery. `docs/art/M1A_E05_CONTRACT.md`, `docs/art/M1A_E05_ART_PROMPT.md`, diagrams `assets/e05_prep/`. Reconciliation: `docs/art/M1A_E05_INTEGRATION.md` §2 |
| **E05 contract key finding** | **A masked overlay cannot move a leaf.** The background, behind a frond, *contains the frond* - there is no "behind the foliage" layer anywhere in the project - so a restore writes the frond back. Masked overlays can make vegetation shimmer; they cannot make it move. **Opaque RGB565 tiles, with the vacated pixel authored by the art agent inside the permitted-change mask** |
| E05 contract second finding | **"Resting vegetation" built from duplicate atlas frames does not rest.** The dirty test compared the phase *index*, so identical successive frames would redraw the whole rectangle, forever, for no visible change. **Confirmed and resolved in delivery**: the sequence mechanism cut the approved artwork's redraws by 2.50x, 2.80x and **4.01x**, and the canopy's hold turned out to be inexpressible without it |
| E05 rest-frame contract | **Frame 0 must be byte-identical to the approved background crop, whole rectangle.** A stronger property than any element has had: rest *is* the approved art, `e05 off` is trivially exact, and the sway cannot leave a residue |
| E05 vegetation survey | **30,597 foliage px (13.28%)** against a current worst case of 30,449 px - animating all of it would **double** the worst case, so E05 is a selection problem. Only **952 px (3.1%)** of foliage borders sky. **444 px (1.5%) lie inside the nine locked rectangles and every one is already proven stationary** - unavailable to E05 |
| E05 collisions found | The riverbank's **tall white flower spires are cut in half** - their tops `y 370-389` belong to `e03_c_pool` - so a swaying spire breaks at `y = 390`. And the **blossom crown and willow fronds interpenetrate** (`x 400-409`, `y 109-148`): no vertical line separates them, so the rectangles must abut at `x = 399/400` |
| ~~E05 resources, calculated~~ | Superseded by measurement. The contract projected 16.69% for one pilot element and 22.62% for four; **the delivery's three elements come to 15.76%**, because the art agent chose rectangles far smaller than the contract proposed - the willow is 3,139 px against a proposed 8,000 |
| E05 resources, measured | Flash **1,819,532 B (10.85%)**, +94,880 B; static SRAM **488,816 B**, +**424 B**; free **35,472 B**, reserve preserved; **zero** resident artwork SRAM; sequence tables **0 B SRAM** (`constexpr`, in flash). Flash read worst **2.18 MB/s** = 15.8% equivalent coverage, now **below** the 3.46 MB/s / 25% costed point; SRAM traffic worst **6.54 MB/s** plus 26.6 MB/s scanout. 12 regions against a limit of 40, **22** with ten characters |
| **M4 wind state** | **PROPOSED DIRECTION ONLY** - `docs/architecture/M4_WIND_STATE.md`. A wind state **selects between authored sequences**; it never scales, shears or deforms a frame at run time. **Nothing in the vegetation or smoke path may consult the RTC.** No weather engine during E05 |
| **Complete-environment gate** | **PROPOSED, not in force** - `docs/milestones/M1A_ENVIRONMENT_ACCEPTANCE_GATE.md`. Eight entry conditions, four hard quantitative thresholds (skipped phases 0, worst write inside 986 us, DMA errors 0, stall recoveries 0), ten visual checks. **Entry condition 8 - one telemetry session - is the only one no coding session can satisfy** |
| Nine-element baseline | **82 frames, 598,896 B payload, 30,449 px worst dirty (13.22%)**, flash **10.28%**, **zero resident SRAM**, reserve preserved. All **36** rectangle pairs disjoint, asserted at compile time |
| **Offline compositing proven** | The delivery was background-matched binary-alpha. Composited offline into opaque RGB565 - background pixel where alpha is 0, source where 255 - and verified per-pixel: **0 mismatches** across all 8 frames. **No runtime alpha, no particles, no sprites, no extra framebuffer, no quantisation, no resident SRAM** |
| E04 verification | 275/275 checksums; background **and all eight water atlases byte-identical**; alpha confirmed binary-only; 8/8 unique frames; **zero stationary-pixel violations**; moving footprint **525 px** of a 536-px mask |
| Smoke-specific calm check | Smoke changes **25.5%** of its rectangle against the calmest water element's 52.6%. **Water thresholds were not applied.** No discrepancy, no waiver |
| Timing deliberately unchanged | E04's 1,600 ms loop divides 4,800, so the combined pattern **stays at 4,800 ms**. The contract had recommended 220 ms (52.8 s); the owner approved 200 ms and directed that timings not change merely to extend a repetition period - **recorded as a test** so the figure cannot be misquoted |
| Intermittent variant | **NOT integrated.** Artwork, the 57-frame bank, binary-alpha source and soft-alpha masters all **preserved** in `assets/e04_smoke/`, unused |
| **M4 smoke activation** | **Architectural direction APPROVED and recorded** - `docs/architecture/M4_SMOKE_ACTIVATION.md`. Playback is separate from activation policy; the seam `env_smoke_set_active()` exists so M4 replaces a caller, not the renderer. **Nothing in the smoke path consults the RTC and nothing may.** Not implemented |
| ~~E04 preparation~~ | Technical preparation, superseded by delivery. `docs/art/M1A_E04_CONTRACT.md`, `docs/art/M1A_E04_ART_PROMPT.md` |
| E04 key finding | **The chimney is CAPPED** - vent slots beneath the cap, not an open flue, so smoke must be seen leaving the vents rather than materialising above a solid cap. Cap top at y=48, 48 rows of clear sky above, **no existing smoke**, tree foliage clears x>=280 |
| E04 recommendation | Opaque RGB565 tiles at `[280,0,64,68]`, 4,352 px, **16-32 frames at 220 ms**. **No alpha blending needed** - the background behind is static, so dissipation is painted. **Zero new renderer features**; adding a ninth element is a manifest entry, an enum value and a table row |
| E04 resources, calculated | Flash +0.83% (16 fr) to +1.25% (24 fr), total **11.31%**; **zero resident SRAM**; expected dirty +0.29%; worst case 12.32% -> **14.21%**; 9 regions against a limit of 40; **zero overlap cost** |
| E04 timing finding | 220 ms introduces a factor of 11 no other loop has, stretching the whole scene's combined pattern from **4.8 s to 52.8 s** |
| ~~E03 packaged artifact~~ | **ALL FIVE E03 ELEMENTS IMPLEMENTED AND PACKAGED.** `lumen-m0.uf2`, 3,394,560 B, SHA-256 `baf6f3dee06dc2e62096b6fda3f4b833eeb0b08397f2ec2d58994e528d479d4d`, from `a3d52ddaca5f`. Tag `v0.2.3-m1a-e03`, pre-release. **Physical validation PENDING** - `docs/milestones/M1A_E03_PHYSICAL_VALIDATION.md` |
| Eight elements, 74 frames | E01 wheel, E02-A/B tailrace and wake, E03-A1/A2/A3 currents, E03-B bridge, **E03-C pool (PRODUCTION, promoted from experimental)**. Animation payload **565,968 B**; flash **10.07%**; **zero SRAM** for assets; reserve preserved |
| E03 verification | 189/189 checksums; background and all three earlier atlases **byte-identical**; 40/40 unique new frames; **zero stationary-pixel violations across all 74 frames**; **all 28 rectangle pairs disjoint**, asserted at compile time |
| **Calm-water checks PASSED** | Executed against E02-A calibration: all five E03 elements calmer on luminance spread, changed fraction and amplitude. Amplitude gradient wheel 41.8 -> tailrace 23.2 -> pool 6.0. No threshold adjusted, no discrepancy |
| **Measured finding: the worst case is not rare** | **Every approved phase duration divides 2,400 ms**, so all eight change together about **every 2.4 s** - 27 times in 67.2 s - redrawing 28,391 px (12.32%). Expected to be a rare alignment; it is not. The 280 ms current experiment makes it **9x rarer** (3 occurrences). Perceptibility unknown; a named physical check |
| ~~E03 contract (superseded)~~ | Provisional geometry and the optional-pool separation are **superseded on delivery**. APPROVED: E03-A directional currents, E03-B bridge channel. OPTIONAL: E03-C pool reflections, reviewable not locked. NOT REQUIRED: eddies. **Not implemented** - `docs/art/M1A_E03_CONTRACT.md`, `docs/art/M1A_E03_ART_PROMPT.md` |
| E03 regions, measured and verified disjoint | E03-A1 `[20,150,58,185]` 41.5% water, E03-A2 `[140,336,110,56]` 30.8%, E03-B `[289,384,95,40]` 43.1%; optional E03-C `[300,424,180,56]` 55.6%. All disjoint from the locked E01/E02 rectangles and from each other |
| E03 resource estimates | **Currents + bridge:** E03 flash 165,520 B, total 9.35%, expected dirty 2.24%, **worst 13.80%**. **Plus optional pool:** +80,640 B, total 9.83%, expected 2.61%, **worst 18.18%** - the pool alone is 4.4% of the panel, which is why optional is the right call |
| E03 timing finding | A 280 ms current phase introduces a factor of 7 absent from the existing loops, stretching the whole scene's combined pattern from **4.8 s to 33.6 s**. Free, and the cheapest defence against visible repetition |
| Flash and SRAM after E02 | **1,403,860 B flash (8.37%)**, static SRAM 488,220 B, 36,068 free, reserve **preserved**, **zero SRAM** for animation assets |
| E02 headline finding | **This background has no waterfall.** It has a millrace, a downstream pool, two small eddies, and one turbulent foam patch at the wheel's foot (`[94,260,58,50]`, 697 foam px) - the only cascade-like feature |
| E02 wheel interaction, measured | 385 water-like px inside the wheel tile; **368 of them outside the permitted-change mask**, so stationary in all 16 frames. 124 above the hub (headrace, behind), 314 below (tailrace, in front) |
| E02 key mechanism | Drawing the wheel tile **restricted to its permitted-change mask** is **provably bit-identical** to drawing it whole - every pixel outside the mask already equals the background - so it frees 368 px for a layer BEHIND the wheel while keeping all 16 frames byte-identical |
| E01 artifact, for reference | **PACKAGED.** `lumen-m0.uf2`, 2,657,792 B, SHA-256 `a6ff58f6f1374e59a2a86fd71cd4cffb8f352acbd3c54450afb3b7d4bc783133`, built from `3ded31b0f083`. **Physical validation PENDING** - `docs/milestones/M1A_E01_PHYSICAL_VALIDATION.md` |
| E01 approved configuration | 16 frames, 150 ms a phase, 2,400 ms loop, 3.125 RPM (eightfold symmetry: 8 loops = 1 revolution, 19.2 s). Rect `[78,188,82,81]`, raw RGB565 opaque tiles, 212,544 B flash, **zero SRAM** |
| E01 verification, reproduced by the project importer | 76/76 package checksums; supplied background **byte-identical** to the committed candidate B; 2,013 distinct RGB565; permitted mask 4,101 px; **0 pixels outside the mask differ from the background across all 16 frames**; moving footprint 3,742 px; 16/16 unique frames |
| Environmental architecture | **APPROVED** by the owner, 2026-12-03, subject to clarifications. **First pilot: E01 waterwheel alone, Candidate B.** E02-E05 not commissioned |
| Waterwheel region | **`[76,184,86,90]`, 7,740 px, hub ~`[105,230]`** - owner-supplied, provisional artistic bounds |
| Wheel representation | **RGB565 forced**: the crop has **2,369 distinct RGB565 colours** against an indexed ceiling of 256, so pixel-identity and an indexed tile are mutually exclusive. RGB565 overlays are **not supported by the importer today** |
| Environment budget | **280,696 B flash (1.67%)**, total **8.57%** with the Traveler. **Zero SRAM** for assets, **+256 B of stack** (not static SRAM) for a larger dirty list |
| Four conflicts found before production | **56.5% of declared water rects is stationary scenery** -> masked overlays; **no background behind the wheel** -> opaque RGB565 tiles; **the waterfall lies 82% inside the wheel tile** -> merge them; **dirty capacity 27 against 24** -> raise to 40. Risks R38-R41 |
| Bandwidth, corrected | Expected **2.11 MB/s**, worst **5.47 MB/s** - which is **58% above** the previously costed 3.5 MB/s, not on it. An earlier comparison of coverage against bandwidth was wrong and is corrected |
| Environmental comparison procedure | **Written** — `docs/milestones/M1A_ENVIRONMENT_COMPARISON.md` |
| Three specified code changes | `draw_asset_frame()`, a transparent index on `AssetImage`, and a timing field in the importer. **Identified and specified, not written** |
| Final animated comparison | **Not done** - no animation assets exist |
| Characters, water phases, occlusion masks | **Not supplied.** Not fabricated |
| Animation regions | `preliminary_regions.json` holds estimates only - bridge routes, water rectangles and chimney clearance all need refinement, and several route segments are diagonal |
| Achieved application rate at 30 FPS | **Unavailable** - truncated from the owner's log, not reconstructed. Risk R25 |

**The artwork is preliminary.** All three were BOX-resampled from generated
1254×1254 sources rather than authored at target resolution, so the strict
native-authorship requirement is **not met**; they are accepted for physical
comparison only. `assets/M1A_SUBMISSION.md` records the submission, its
checksums and the art agent's own caveats.

One finding worth the owner's attention before choosing: **raw RGB565
backgrounds (candidates B and C) give up the cheap palette-based day/night
lighting that M4 depends on.** Not a reason to prefer A, but invisible in a
still picture and better heard before the choice than after. `M1A_PLAN.md` §4.

### How it started

The firmware ran on the owner's board, brought the panel up, produced real
benchmark figures (18.62 FPS against D06, 61.58 Hz refresh, 99.97 % render CPU,
zero DMA errors), and the owner reported one material visual defect: the picture
looked **dim and flashy rather than stationary**.

M0-F round 1 investigated that, implemented seven controlled modes, and the
owner tested them. **The main hypothesis was confirmed**: V01 and V03 show a
byte-identical picture and differ only in whether the firmware keeps writing it;
V01 was stable and V03 flickered. V05 and V06 — localized updates with one
character — were stable to 60 FPS.

Round 1 left two defects, now treated separately:

**Defect A, character blinking in V07.** Three characters plus animated water
and smoke blinked several times a second. Root cause: a localized update restored
the background under each character and redrew the characters in a later pass, so
the panel could be shown a frame with the characters missing — and on the frames
where the pond was recomposed, the gap was longest. Fixed by composing each dirty
region complete in an 11,520-byte staging buffer and copying the finished region
in, so no intermediate state ever reaches the panel.
`docs/milestones/M0F_BLINK_INVESTIGATION.md`.

**Defect B, a fine shimmer on detailed imagery.** Present in V01, where the
framebuffer is written once and never again; unaffected by backlight; absent on
flat colour. **Not a rendering defect** — `fbhash` now proves the framebuffer is
unchanged while it happens. Four candidates remain: marginal RGB data setup time,
DMA starvation, panel inversion, and coupling into the two panel colour inputs
this board leaves undriven. 26 static patterns exist to tell them apart. No
speculative fix has been applied and none will be without evidence.
`docs/milestones/M0F_SHIMMER_INVESTIGATION.md`.

**The completed per-test matrix has not been returned to this repository.** No
individual test is recorded as passed here, the eighteen functional tests stay
PENDING, and so do the eleven visual criteria (S1–S5, A1–A6). The owner's
`bench` figures above are their report, not a result this repository verified.

On the software side: zero warnings under `-Werror`, 328 host tests with
16,138,929 assertions clean under AddressSanitizer, UndefinedBehaviorSanitizer and
LeakSanitizer, memory budget derived from the linker map with 47.9 KiB free
against a 16 KiB requirement, and `lumen-m0.uf2` built, checksummed and
reproducible.

---

## Completed

| Area | Result |
|---|---|
| Repository and structure | Initialised, branch `main` |
| Toolchain | Arm GNU 14.2.Rel1 (SHA-256 verified), Pico SDK 2.3.1 (tag-pinned), TinyUSB initialised |
| Scripts | 11, covering setup, verification, build, test, packaging, reproducibility and hygiene |
| Hardware audit | Complete to the limit of published documentation; 4 discrepancies, 10 open questions |
| GPIO map | All 48 pins, cross-checked between the schematic and the vendor BSP |
| Display architecture | 5 candidates evaluated, Architecture B selected with fallbacks per failure mode |
| Memory budget | Derived from the ELF, enforced at build time |
| Diagnostic firmware | D01–D07, benchmark, RTC, read-only microSD, 17-command serial console |
| Visual diagnostics (M0-F) | V01–V07, independently selectable; localized dirty-region updates; `bl` / `fps` / `vsync` controls |
| Staged updates (M0-F r2) | Complete-region composition into a bounded staging band; transitive dirty-region merging; beam-aware commits; legacy path retained for A/B |
| Isolation workloads (M0-F r2) | 8 configurations, one scene element at a time, on either update path |
| Shimmer diagnostics (M0-F r2) | 31 static patterns, framebuffer checksum, pad drive/slew, DMA bus priority, bus-load generator |
| Timing experiment (M0-F r3) | Runtime pixel-clock selection (16 / 15 / 12.5 MHz), live timing in every report, host-tested scanout timing arithmetic |
| Host tests | 264 passing |
| Validation package | 20-section owner guide, 18-test matrix; plus a 14-section visual guide with the V01–V07 comparison checklist |
| Documentation | 14 documents |

## Measured

| Metric | Value | How |
|---|---|---|
| Host tests | 328 passing / 0 failing | `scripts/run_tests.sh --asan` |
| Assertions | 16,138,929 | test harness |
| Firmware flash | 106,308 B (0.63% of 16 MB) | `arm-none-eabi-size` |
| Firmware SRAM, static | 487,884 B (93.06% of 512 KiB) | linker map |
| — framebuffer | 460,800 B | `nm`, symbol size |
| — staging band | 11,520 B | `nm`, symbol size |
| — load-generator scratch | 1,024 B | `nm`, symbol size |
| — everything else | 14,540 B | derived |
| Free SRAM | 36,404 B (35.6 KiB) | derived |
| Uncommitted after the 16 KiB margin | 20,020 B (19.6 KiB) | derived |
| Core 0 stack usable | 8,192 B | `__StackTop − __StackLimit`; spans both non-striped banks because core 1 is never started |
| UF2 size | 192,000 B | build output |
| Computed refresh rate | 61.57 Hz | `display_timing.h`, from the PIO loop counts |
| Computed scanout bandwidth | 28.4 MB/s | derived |
| Vertical blanking window | 925 µs | derived |

## Measured on hardware — owner-reported

From the owner's `bench report` after flashing v0.0.1-m0. Reported, not verified
here, and all against the D06 workload, which M0-F left untouched.

| Metric | Value |
|---|---|
| Application render rate, D06 | 18.62 FPS (53.7 ms period) |
| Worst-case render time, D06 | 53.919 ms |
| Render CPU utilisation, D06 | 99.97 % |
| Localized update rate, V06 | 60.00 FPS |
| Localized mean update time, V06 | 9,358 µs — **dominated by the vblank wait**, not by writing |
| Pixels per localized update, V06 | 3,072 |
| Measured refresh rate | 61.58 Hz (16.24 ms) |
| Free heap reported | 51,092 B |
| DMA errors | 0 |

Zero DMA errors means the transfers completed. It is **not** evidence that the
picture was visually correct — the owner's report says it was not.

The 9,358 µs figure was measured around the whole update including the wait for
vertical blanking, so it does **not** show that writing overran the 925 µs
blanking interval. The firmware now reports wait, compose and framebuffer-write
times separately, so the next round returns that as a number.

## Not measured — needs hardware

Whether the staged update path stops the blinking; the framebuffer-write
interval on hardware; which static patterns shimmer and whether orientation,
contrast, line count or processor load changes it; whether pad drive strength
helps or hurts, and in which direction; backlight polarity; panel colour
accuracy; runtime heap use; stack high-water mark; RTC accuracy and retention;
microSD behaviour; 30-minute stability; power-cycle recovery; and whether the
staged path introduces a seam between bands.

Every one of these appears in a validation matrix as PENDING.

---

## Deferred

| Item | Why | Blocks M0? |
|---|---|---|
| microSD filesystem write (M0-F) | An untested from-scratch FAT32 writer risks the owner's card for an optional test. Policy implemented and host-tested; only the backend is absent. | No |
| External static analysis | `clang-tidy` unavailable on this host. GCC's full warning set plus sanitizers used instead. | No |
| macOS verification | No macOS host available. Expected to work; deliberately not claimed. | No |
| Beam-following rendering | Only worth implementing if P07 shows tearing is objectionable. | No |
| Core 1 | No shared-state problem exists yet. Revisit when M1 measurements justify it. | No |
| Enclosure measurement | No published dimensions. Blocks M6, not M0. | No |

---

## Immediate next steps

1. **Owner:** flash the round-2 `dist/lumen-m0.uf2` and work through
   `docs/milestones/M0F_VISUAL_VALIDATION_2.md` (~50 minutes).
2. **Owner, Part A:** the legacy-versus-staged A/B in V07, the eight-workload
   isolation sweep on both paths, and the `visual status` block including
   `worst write fits in blanking`.
3. **Owner, Part B:** both `fbhash` values, the 26-pattern sweep, and
   specifically `vstripe1` against `hstripe1`, plus whether processor load and
   pad drive strength change anything — and in which direction.
4. **Then:** fold the staged path into the M1 renderer if it holds up; and for
   the shimmer, either act on whichever candidate the patterns identify or, if
   it points at the panel, obtain the ST7701S data sheet or ask Waveshare.
5. **Also outstanding:** the completed 18-test functional matrix from
   `M0_PHYSICAL_VALIDATION.md`, which Gate B still needs.

**M1 does not begin until Gate B passes and the owner says so.**

---

## Top risks

| # | Risk | Severity |
|---|---|---|
| R1 | No schematic exists for the non-touch board; the pinout is assumed | High |
| R2 | The display path cannot be tested without hardware | High |
| R10 | Long-term stability unproven; 30 minutes is not weeks | High |
| R3 | 150 MHz may be insufficient (Waveshare use 240 MHz) | Medium — the owner measured 18.62 FPS at 150 MHz, above the 10 FPS floor but below the 20 FPS target, at 99.97 % CPU |
| R4 | Tearing may be objectionable | Medium |
| R5 | Performance may fall below 10 FPS | Low — 18.62 FPS measured on D06; a localized update path should raise it further |

Full register with mitigations: `docs/RISKS.md`.
