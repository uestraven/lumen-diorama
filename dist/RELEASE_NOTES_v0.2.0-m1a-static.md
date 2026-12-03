# LUMEN v0.2.0 — M1-A Static Background Comparison

**Pre-release. Three preliminary backgrounds in one build, for your artistic
comparison.** No resolution strategy has been selected.

---

## What this is

Three backgrounds for the same watermill scene, all three linked into one
firmware. You switch with one command — no reflashing between them, so the
comparison is genuinely like-for-like.

| | Authored | Stored as | On the panel |
|---|---|---|---|
| **A** classic 16-bit | 240 × 240 | indexed 8bpp, 251-colour palette | exact 2× nearest neighbour |
| **B** native detail | 480 × 480 | raw RGB565 | 1:1 |
| **C** mixed resolution | 480 × 480 | raw RGB565 | 1:1 |

```
cand status      all three, with formats and flash sizes
cand a           candidate A, composed once and held
cand b           candidate B
cand c           candidate C
```

Each is composed **once** and then held — nothing redraws a stationary
background, and `fbhash` will prove it. **Nothing is drawn over the artwork**:
no label, no border, no overlay. You are judging the picture.

**Start here:** `M1A_STATIC_COMPARISON.md`, about 25 minutes.

---

## ⚠ The artwork is preliminary

The art agent has recorded that all three were **BOX-resampled from generated
1254 × 1254 source illustrations** rather than authored at their target
resolutions, and that candidate A was then reduced to a 256-colour palette by
median cut. **The strict native-authorship requirement is not met.** They are
accepted for this physical comparison only.

**Not supplied, and not fabricated:** characters, water animation phases,
chimney smoke, occlusion masks. `preliminary_regions.json` holds coordinate
*estimates* — its bridge routes, water rectangles and chimney clearance all need
refinement and none of it is treated as navigation data.

This is an **intermediate gate**. You may ask for revisions to any candidate,
and "none of these" is a legitimate answer.

---

## What was verified

**Every figure the art agent reported was reproduced independently** by the
project's own importer — dimensions, PNG colour type, bit depth, interlace flag,
distinct RGB565 counts, full opacity.

**The conversion is pixel-identical to the supplied simulations:**

| Candidate | Pixels compared | Identical |
|---|---:|---:|
| A (at 2×) | 230,400 | **230,400 (100%)** |
| B | 230,400 | **230,400 (100%)** |
| C | 230,400 | **230,400 (100%)** |

**What you approved in the previews is byte-for-byte what is in flash.** No
material conversion difference exists.

Also checked: no pixel of the magenta transparency key appears in any of the
three, so none can be misread as having transparent regions.

---

## One thing invisible in a picture

**Candidate A keeps a trick the others give up.** A is indexed, so the day/night
lighting M4 will add is nearly free — rewrite the 251-entry palette and the
whole scene re-lights instantly.

B and C store full-colour pixels, so re-lighting means touching all 230,400 of
them: a sweep across the screen over a few frames rather than an instant change.
That still works and might look better. But it changes what the day/night cycle
costs, and you cannot see it in a still image.

**Not a reason to pick A.** A thing to know while choosing.

---

## Artifact

| | |
|---|---|
| File | `lumen-m0.uf2` |
| Size | 2,221,568 bytes |
| **SHA-256** | `3c2056e5c89bb97e8fe7f98b51c327a121aeb97e3a3f83a3a69ea0ed1f93bfae` |
| Build commit | `b51538778e8161903610ceef80254a5f3880bea0` |

```powershell
Get-FileHash .\lumen-m0.uf2 -Algorithm SHA256 | Format-List
```

Much larger than before because it carries 979 KB of artwork. Reproducible:
byte-identical across two independent clean builds, which also confirms the
asset importer is deterministic.

**The accepted M0 artifact is untouched** — archived at `releases/v0.1.0-m0/`,
still `605913cb5873e3ddd201fcf446dc83e6c6ba3f00b69828a65e42911cd4299fca`.

---

## Budget

| | |
|---|---|
| Artwork in flash | **979,224 B — 5.84% of 16 MB** |
| Total flash | 1,102,396 B — 6.57% |
| **Artwork in SRAM** | **0 bytes** — read from flash in place |
| Static SRAM | 488,052 B (93.09%), 36,236 B free |
| Uncommitted after the 16 KiB reserve | **19,852 B** |

The M0 production baseline is unchanged: 150 MHz rated, 15 MHz pixel clock,
57.726 Hz, one 480 × 480 RGB565 framebuffer, staged composition, 11,520-byte
staging band, beam-aware commits, no PSRAM, no overclocking.

---

## Also in this build

The **ten-character benchmark**, kept entirely separate from the artwork — it
runs the crude diagnostic sprites over the diagnostic scenery, so its numbers
stay comparable with M0's. No diagnostic character is ever drawn over a
candidate background.

```
visual bench         enter the benchmark
visual bench status  the full report
```

It remains a **diagnostic workload, not the production simulation**, and says so
in its own output.

---

## Verification

| | |
|---|---|
| Host tests | **371 passing**, 19,277,952 assertions, clean under ASan/UBSan/LSan |
| Firmware | 0 warnings under `-Werror` |
| Asset pipeline | 40 self-checks (`scripts/check_tools.sh`) |
| Memory | within budget, reserve intact |
| Reproducible | byte-identical across two clean builds |

17 new tests cover the asset reader — indexed and raw, 1× and 2×, region
clipping, band offsets, staging-surface addressing, and that a 240 × 240 asset
at 1× does not read past its own data. Four mutations were confirmed caught; one
survived at first because every fixture reaching the scaled path was square, and
non-square fixtures now cover it.

---

## Assets in this release

| File | What it is |
|---|---|
| `lumen-m0.uf2` | The comparison firmware |
| `M1A_STATIC_COMPARISON.md` | **Start here.** The comparison procedure |
| `M1A_PLAN.md` | The M1-A engineering plan and candidate architecture |
| `M1A_ASSET_SPEC.md` | The asset specification the artwork was authored against |
| `M0_FINAL_REPORT.md` | The M0 closure report |
| `SHA256SUMS.txt`, `BUILD_METADATA.txt` | Checksums and provenance |

---

## Remaining limitations

- **The artwork is preliminary** and not natively authored. Accepted for
  comparison only.
- **No characters, water animation, smoke or occlusion masks.** Not supplied,
  not fabricated.
- **Animation regions are estimates.** Bridge routes need refinement, water
  rectangles include stationary scenery, chimney clearance needs verification —
  candidate A's is ~19 logical rows against a suggested 20.
- **Candidate C's character/environment cohesion is untested** — its
  lower-resolution character sprites do not exist yet.
- **Character perspective and scale are unresolved.**
- **Ten-character performance with real artwork is still unknown.** The
  benchmark uses diagnostic sprites.
- **Flash read behaviour under strided reads is now exercised but not
  characterised** — the candidates read whole rows, which is the friendly case.
- M1 memory headroom remains ≈ 19.9 KB against a ≈ 16.4 KB projection.
- Carried from M0: shimmer mechanism never instrumentally established, no panel
  timing compliance, RTC retention deferred, incremental-vs-clean build
  discrepancy, battery unspecified. See `docs/RISKS.md` — 24 risks.
