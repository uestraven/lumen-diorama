# LUMEN v0.2.3 — M1-A E03 Complete Water System

**Pre-release. Physical validation pending.**

Candidate B's complete animated water system: eight environmental animations on
eight independent clocks.

| | |
|---|---|
| **Artifact** | `lumen-m0.uf2`, **3,394,560 bytes** |
| **SHA-256** | `baf6f3dee06dc2e62096b6fda3f4b833eeb0b08397f2ec2d58994e528d479d4d` |
| **Built from** | `a3d52ddaca5fc45606cb0e2b3f469cfcbaa28394` |
| **Procedure** | `docs/milestones/M1A_E03_PHYSICAL_VALIDATION.md` |

## The eight elements

| Element | Rectangle | Frames | Phase | Loop | Payload |
|---|---|---|---|---|---|
| E01 waterwheel | `[78,188,82,81]` | 16 | 150 ms | 2,400 ms | 212,544 B |
| E02-A tailrace | `[86,269,61,51]` | 8 | 120 ms | 960 ms | 49,776 B |
| E02-B wake | `[104,320,85,16]` | 10 | 160 ms | 1,600 ms | 27,200 B |
| **E03-A1** approach | `[45,302,41,28]` | 8 | 200 ms | 1,600 ms | 18,368 B |
| **E03-A2** middle | `[64,338,114,28]` | 8 | 200 ms | 1,600 ms | 51,072 B |
| **E03-A3** outflow | `[348,437,131,42]` | 8 | 200 ms | 1,600 ms | 88,032 B |
| **E03-B** bridge | `[291,380,100,55]` | 8 | 300 ms | 2,400 ms | 88,000 B |
| **E03-C** pool | `[83,368,88,22]` | 8 | 600 ms | 4,800 ms | 30,976 B |
| | | **74** | | | **565,968 B** |

**Pool reflections are production**, enabled by `env on`, with independent
diagnostic control retained.

| | Bytes | Share |
|---|---|---|
| Flash | **1,688,684** | **10.07%** of 16 MB |
| Static SRAM | 488,360 | 93.14% |
| Free | 35,928 | |
| Reserve | 16,384 | **PRESERVED** |
| **SRAM for animation assets** | **0** | |

## Verification, reproduced rather than reported

189/189 package checksums. The background and **all three previously approved
atlases** are byte-identical to our committed copies. 40/40 new frames unique
after RGB565 conversion. **Zero stationary-pixel violations across all 74
frames.** All **28** rectangle pairs disjoint, asserted at compile time. Payload
565,968 B, worst-case dirty 28,391 px / 12.322% — every figure matching.

### The calm-water checks passed

Executed as specified, calibrated against E02-A. **All five E03 elements are
calmer than the approved tailrace on luminance spread, changed fraction and
amplitude alike.** No threshold needed adjusting; no discrepancy found.

Amplitudes read as a gradient from most to least dramatic: wheel 41.8, tailrace
23.2, wake 12.0, currents 12.6/7.3, bridge 7.8, **pool 6.0**.

## The engineering finding

**The worst case is not rare — it recurs about every 2.4 seconds.**

Every approved phase duration divides 2,400 ms: 150, 120, 160, 200, 300 and 600
all do. So every 2,400 ms all eight elements cross a phase boundary together and
the full **28,391 px / 12.32%** is redrawn in one update — **27 times in 67.2
seconds**, measured.

This was expected to be a rare alignment and it is not, which is why the brief's
instruction to measure rather than infer from disjointness was the right one. It
is not necessarily a problem: 12.32% is inside what the architecture has handled,
and the staged renderer turns an overrun into lateness rather than instability.
Whether it is *perceptible* is the question §4.9 and §4.10 of the procedure
settle.

**The 280 ms experiment makes it nine times rarer.** 280 does not divide 2,400,
so all-eight alignment falls from 27 occurrences to **3** in the same window —
every ~22.4 s instead of every ~2.4 s. The experiment now has an engineering
justification alongside the artistic one, and **the 200 ms default stands**
unless the owner says otherwise.

## Tests

**425 passing, 21,934,385 assertions**, clean under ASan/UBSan/LSan. Importer
self-test 80 checks. Firmware 0 warnings.

New: eight simultaneous elements, all 28 rectangle pairs, the approved loop
lengths, the 4,800 ms default and 33,600 ms experimental combined periods **and
the minimality of both**, the simultaneous-change distribution, skipped-phase
accounting, retiming the currents without restarting them in step, complete
eight-element background restoration, toggling one element leaving seven
untouched, per-element frame addressing, and E03-A3's placement two pixels from
the panel corner.

**My guessed simultaneous-change figures were wrong and the test caught it:**
all eight change together 19 times per ten cycles, not never, and the most in
one update is 8, not 4. That is how the 2.4-second alignment was found.

## Not in this build

No physical validation. No per-update rendering budget — whether one is needed
is what the telemetry decides, and it will be proposed with evidence rather than
added speculatively or paid for by reducing animation quality. Combined
environmental and ten-character performance is unmeasured and remains a separate
gate. Mask-restricted wheel rendering and additional water layers were not
introduced. The headrace is not animated.

E04 smoke, E05 vegetation, wildlife, eddies, further water animation, character
animation, candidates A/C and M1-B are not started. **Candidate B remains the
preliminary artistic preference, not the final selection.**
