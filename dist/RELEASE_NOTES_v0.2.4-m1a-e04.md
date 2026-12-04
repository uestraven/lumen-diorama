# LUMEN v0.2.4 — M1-A E04 Chimney Smoke

**PHYSICALLY ACCEPTED 2026-12-04.** All twelve owner-reported checks passed,
background restoration checksum matches, 30-minute soak completed.
`docs/milestones/M1A_E04_ACCEPTANCE.md`.

**Quantitative telemetry was not supplied** — application rate, skipped phases,
worst framebuffer write, DMA errors, stall recoveries, stack high-water and heap
base/limit remain **unavailable**. `docs/milestones/M1A_OUTSTANDING_VALIDATION.md`.

Nine environmental animations on Candidate B: the complete water system, plus
continuous smoke from the cottage chimney. **The first thing in Willowbrook that
says somebody lives there.**

| | |
|---|---|
| **Artifact** | `lumen-m0.uf2`, **3,466,240 bytes** |
| **SHA-256** | `17705c1083e5d95eb13e288fdb6b4f91e68da07cf387a4cecfbb77b5a57163f6` |
| **Built from** | `c070c2e98bc37763ea5e0cfcd3db894e4fcf6302` |
| **Procedure** | `docs/milestones/M1A_E04_PHYSICAL_VALIDATION.md` |

## E04

| | |
|---|---|
| Rectangle | `[318, 15, 42, 49]` — 2,058 px |
| Frames | **8**, continuous emission |
| Phase / loop | 200 ms / **1,600 ms** |
| Payload | **32,928 B** opaque RGB565 |
| Permitted-change mask | 536 px; **moving footprint 525 px** |
| Emission point | `[326, 60]` — the right vent exit of the **capped** chimney |

**Nine elements, 82 frames, 598,896 B of animation payload, 30,449 px worst-case
dirty area — 13.22% of the panel.** Flash **10.28%**; **zero resident SRAM** for
artwork; 16 KiB reserve preserved.

## Offline compositing, and its proof

The art agent delivered **background-matched binary-alpha** frames. They were
composited offline against the authoritative background and stored as opaque
RGB565 — background pixel where alpha is 0, source pixel where it is 255.

**Compositing is a selection, not a blend**, so it is exact by construction, and
it was verified per-pixel: **0 mismatches across all eight frames.**

**No runtime alpha blending, no particle engine, no dynamic sprites, no extra
framebuffer, no palette quantisation, no resident artwork SRAM** — none
introduced, per the brief.

> 3,365 source pixels are opaque but only **525** ever differ from the sky after
> RGB565 conversion. The background-matched encoding means the faintest edges
> convert to the same value as the sky behind them — the dissipation is
> genuinely gradual, and the smoke occupies about a quarter of its own tile.

## Verification, reproduced rather than reported

275/275 checksums. The background **and all eight previous water atlases** are
byte-identical to our committed copies. Source alpha confirmed **binary only**.
8/8 unique frames. **Zero stationary-pixel violations.** All **36** rectangle
pairs disjoint, asserted at compile time. Every nine-element total confirmed.

**Smoke-specific calm validation, not water thresholds.** Smoke changes 25.5% of
its rectangle against the calmest water element's 52.6% — calmer on the measure
that matters for smoke. No discrepancy found, no threshold waived.

## Timing: the pattern deliberately did not change

E04's 1,600 ms loop already divides 4,800, so the **combined phase pattern stays
at 4,800 ms**. The E04 contract had recommended 220 ms, which would have
stretched it to 52.8 s; the owner approved 200 ms and directed that approved
timings not be changed merely to extend a mathematical repetition period. **That
decision is recorded as a test**, so the figure cannot later be misquoted.

E04 therefore joins the ~2.4-second all-element alignment, adding **0.90 points**
to the worst case. The owner looked for the resulting artefact at eight elements
and did not see it; the procedure asks for it to be re-checked at nine.

## Not selected, and preserved

**The intermittent smoke variant is NOT integrated.** Its artwork, the full
57-frame phase bank, the binary-alpha source and the soft-alpha masters are all
preserved under `assets/e04_smoke/`, unused.

## M4 architectural direction recorded

`docs/architecture/M4_SMOKE_ACTIVATION.md`. **Smoke playback is separate from
smoke activation policy.** The seam exists — `env_smoke_set_active()` — and M4
will replace a *caller*, not the renderer.

**Nothing in the smoke path consults the RTC and nothing may**: smoke that
stopped because the clock was unset would be a visible symptom of a missing
battery, which `POWER_AND_TIME.md` forbids. M1-A displays continuous smoke
whenever the element is enabled.

Gradual plume formation and dissipation is recorded as a future requirement,
with authored ramp frames as the candidate and a run-time alpha ramp explicitly
the approach to resist.

## Tests

**434 passing, 22,642,149 assertions**, clean under ASan/UBSan/LSan. Importer
self-test 80 checks. Firmware 0 warnings.

New: the offline-compositing equivalence property as a unit test rather than a
one-off script result; all 36 rectangle pairs; the nine-element baseline totals;
E04 being the only element above the waterline; nine-element background
restoration to bit-identity; toggling smoke leaving the eight water elements
untouched; nine elements never skipping a phase at 30 FPS; smoke running on its
own clock despite sharing 200 ms with three currents; and the combined period
staying at 4,800 ms.

## Not in this build

No physical validation. The 1.6-second loop cannot vary — a tile atlas is a
fixed cycle, and continuous emission was selected over intermittent. No
time-of-day scheduling. No per-update rendering scheduler. Combined
environmental and ten-character performance is unmeasured and remains a separate
gate.

E05 vegetation, wildlife, further character animation, candidates A/C and M1-B
are not started. **Candidate B remains the preliminary artistic preference, not
the final selection.**
