# M0-F — Visual Stability and Brightness: Root-Cause Investigation

> **OUTCOME, now that the owner has tested it.**
>
> | This document's claim | What the hardware said |
> |---|---|
> | C1 day/night palette multiplier causes the dimness and pulsing | Consistent: the unlit V01/V02 were bright enough and had no pulsing. |
> | C2/C3 full-frame redraw during scanout causes the flashing | **CONFIRMED by the V01-versus-V03 experiment** - identical picture, stable when written once, flickering when rewritten. |
> | Localized updates are the fix | **Confirmed for one sprite** (V05, V06 stable to 60 FPS). **Not sufficient for three sprites plus environment animation** (V07 blinks), which is a second defect - see `M0F_BLINK_INVESTIGATION.md`. |
> | C9 ST7701S initialisation, residual | Still open, and now the leading candidate for the newly reported shimmer - see `M0F_SHIMMER_INVESTIGATION.md`. |
> | - | **Unpredicted: a fine shimmer on detailed imagery**, absent on flat colour, independent of backlight, present when the framebuffer is never written. Investigated separately. |
>
> Kept as written otherwise; it is the record of what was predicted before the
> measurement.

**Question:** the owner reports the display looks *dim* and *flashy* rather than
a stationary image.

**Answer: two independent causes, and the dominant one is intentional
diagnostic behaviour being seen for the first time on real hardware — not a
defect in the display pipeline.** A second, genuine rendering defect also
contributes.

Findings are labelled **[CONFIRMED]** (established from code and the owner's
own measurements, with the arithmetic shown), **[HYPOTHESIS]** (consistent with
the evidence but not yet separable), or **[REFUTED]**.

---

## 1. Summary of causes

| # | Cause | Symptom | Status | Fix |
|---|---|---|---|---|
| **C1** | **Day/night palette multiplier** scales every colour by 40/255…255/255 on a 40-second cycle | **Both** — dim *and* flashy | **[CONFIRMED]** | Removed from all V-modes; D06 keeps it for benchmark continuity |
| **C2** | **Full-frame redraw during active scanout** — 53.9 ms render vs 16.24 ms scanout | Flashy, sprites blink | **[CONFIRMED]** | Localized dirty-region updates (V05/V07) |
| **C3** | **Opaque terrain pass erases sprites** before redrawing them | Sprites blink at ~18 Hz | **[CONFIRMED]** | Same as C2 |
| **C4** | Backlight at 80 % rather than 100 % | Dim, mildly | **[CONFIRMED]** | Manual control; V-modes default to 100 % |
| C5 | Backlight PWM polarity inverted | Dim | **[REFUTED]** | — |
| C6 | PWM frequency too low → visible flicker | Flashy | **[REFUTED]** | — |
| C7 | RGB565 conversion losing brightness | Dim | **[REFUTED]** | — |
| C8 | DMA/scanout faults | Flashy | **[REFUTED]** | — |
| C9 | ST7701S initialisation (gamma, inversion, COLMOD) | Dim | **[HYPOTHESIS]**, residual | Not changed — out of scope by instruction |
| C10 | Application frame pacing jitter | Flashy | **[HYPOTHESIS]**, minor | `fps` pacing added |

**The two symptoms have different dominant causes.** "Dim" is mostly C1 and C4
multiplying together. "Flashy" is C1 (a slow global ramp) plus C2/C3 (fast
per-frame tearing) — two quite different time-scales, which is consistent with
a single informal description covering both.

---

## 2. C1 — the day/night palette multiplier · [CONFIRMED]

### What the code does

`Scene::update()` computes a lighting level on a 40-second triangle wave:

```cpp
const std::uint32_t phase = ticks_ms_ % 40000u;
const std::uint32_t half  = phase < 20000u ? phase : 40000u - phase;  // 0..20000
const std::uint32_t level = 40u + (half * 215u) / 20000u;             // 40..255
light_ = level;
```

and `Scene::current_palette()` applies it to **every** palette entry:

```cpp
out[i] = scale_brightness(out[i], light_, 255);
```

### The arithmetic

| `light_` | Colour scale | × 80 % backlight | When |
|---|---|---|---|
| 40 | **15.7 %** | **12.5 %** | trough, every 40 s |
| 147 (mean) | 57.6 % | 46.1 % | time-average |
| 255 | 100 % | 80 % | peak, every 40 s |

So the scene continuously ramps between **12.5 % and 80 %** of achievable
brightness, with a 40-second period, spending most of its time near the middle.

### Why this explains both complaints

- **Dim:** the time-averaged colour scale is 57.6 %, not 100 %. Nearly half the
  available brightness is being discarded in software before the backlight is
  even considered.
- **Flashy:** a global brightness oscillation affecting every pixel on the panel
  is, from a viewing position, exactly "the whole picture keeps changing
  brightness". It is slow (40 s) rather than a flicker, but a decorative
  ornament that never settles reads as unstable.

This is **working as designed** — D06 was built to exercise palette-driven
lighting because M4 needs it. It had simply never been seen on a panel. The
owner's report is the first time the design met a human eye, and the answer is
that a 6.4× brightness swing is far too aggressive for an ambient object.

### Fix

All seven V-modes use `still_palette()`, which is the **base palette with no
multiplier at all**. Asserted by
`tests/test_still_scene.cpp::still.background_has_no_global_lighting_multiplier`,
which requires full-scale primaries to appear on screen.

D06 keeps the multiplier, so the M0 benchmark numbers stay comparable.

**Design consequence for M4, recorded now:** the real day/night cycle must be
far gentler and far slower — a plausible band is roughly 70–100 % over a 24-hour
mapping, not 16–100 % over 40 seconds. That is an M4 decision, not an M0-F one.

---

## 3. C2 and C3 — full-frame redraw during scanout · [CONFIRMED]

### The timing, from the owner's own measurements

| Quantity | Value | Source |
|---|---|---|
| Application render time, worst case | **53.919 ms** | owner's `bench` |
| Application rate | 18.62 FPS (53.7 ms period) | owner's `bench` |
| Panel scanout period | **16.24 ms** (61.58 Hz) | owner's `bench` |
| Render CPU utilisation | **99.97 %** | owner's `bench` |

```
53.9 ms render ÷ 16.24 ms scanout = 3.3 panel frames per render pass
```

**The panel displays the framebuffer 3.3 times while the CPU is part-way through
composing it.** There is no point at which the framebuffer holds a complete,
settled frame for a whole scanout.

### What the renderer does, in order

`Scene::render()`:

1. `draw_terrain()` — **opaque**, all 225 tiles, overwrites the entire frame
2. `draw_decorations()`
3. `draw_villagers()`
4. `draw_particles()`

Two separate artefacts follow:

**C2 — a moving composition boundary.** Composition proceeds top-to-bottom while
scanout proceeds top-to-bottom at a different rate. Each displayed frame is part
new content, part previous content, with the seam at a different height every
time. That is textbook tearing, visible as bands sweeping the screen.

**C3 — sprites blink.** This is the worse of the two. Step 1 is opaque: it
*erases* last frame's sprites. Sprites are not redrawn until step 3. For the
interval between "terrain covered this region" and "sprite redrawn here", that
region has **no sprite at all** — and the panel refreshes ~3 times during one
render pass, so it captures that empty intermediate state. The sprites therefore
visibly blink at roughly the render rate (~18 Hz), which is squarely in the most
perceptible flicker band.

### Why 99.97 % CPU makes it unavoidable

With the CPU rendering continuously, there is no moment when the framebuffer is
quiescent. Even a perfect vblank-synchronised writer could not help: a full
frame is 230,400 pixel writes, and the blanking interval is 925 µs. At the
measured ~4.3 ns per pixel-write-equivalent (53.9 ms / 230,400 × overdraw) a
full frame needs about 54 ms — **58× more time than blanking provides.**

**The brief's instruction not to assume 925 µs suffices for a full frame is
correct, and the measurement confirms it by a factor of 58.**

### Fix

Localized dirty-region updates. V05 and V07 restore the background only where a
sprite *was*, draw it where it *is*, and touch nothing else:

| Mode | Physical pixels written per update | Share of panel |
|---|---|---|
| V03/V04 full redraw | 230,400 | 100 % |
| V05 one sprite | ~3,072 | **1.3 %** |
| V07 three sprites + pond + smoke | ~60,000 | **26 %** |

V05's 1.3 % comfortably fits inside one blanking interval, so with
`visual vsync on` the panel never scans a half-written region at all.
`tests/test_still_scene.cpp::still.localized_updates_touch_far_less_than_a_full_frame`
asserts the V07 workload stays under half a frame.

---

## 4. C4 — backlight duty · [CONFIRMED], minor

`kOperatingBrightnessPercent = 80`, so the backlight runs at 80 % duty. Combined
with C1's 57.6 % average colour scale, the product is **46 % of achievable
brightness** on average.

Fix: V-modes default to **100 %**, and `bl <0..100>` sets any value at any time.
100 % is the manufacturer's own full-on state (their `lcd_flush_rgb` example
uses it), so it is within documented limits.

**Recommendation for normal operation: 80 %.** It is the value the vendor's own
LVGL demo ships, and an ornament running for weeks has no reason to drive its
backlight at maximum. The brightness problem was C1, not the backlight.

---

## 5. Refuted hypotheses

Each was checked rather than assumed, because a wrong guess here would have sent
the fix in the wrong direction.

### C5 — inverted backlight polarity · [REFUTED]

`backlight_set()` computes `level = (wrap/100) × (100 − percent)`, which is
inverted relative to duty. Tabulating it:

| Requested | Compare level | Duty high | Backlight if active-low |
|---|---|---|---|
| 0 % | 1000 | 99.9 % | **0.1 %** |
| 50 % | 500 | 50.0 % | **50.0 %** |
| 80 % | 200 | 20.0 % | **80.0 %** |
| 100 % | 0 | 0.0 % | **100 %** |

The mapping is **monotonic and correct end to end** on the active-low
assumption, and it is byte-for-byte the vendor's formula. Critically, the owner
observed D07's brightness steps and did **not** report them running backwards —
which is the test that distinguishes the two polarities. **Polarity is correct.**

Residual: absolute luminance is unmeasured. Brightness findings here are
**subjective physical observations**, as instructed.

### C6 — PWM frequency too low · [REFUTED]

5 kHz carrier, `wrap = 1000`, and `clkdiv = f_sys / (5000 × 1000) = 150 MHz /
5 MHz = 30.0` — an exact integer, well inside the PWM divider's 1–255 range.
5 kHz is ~80× above the flicker-fusion threshold and matches the vendor exactly.
**Cannot produce visible flicker.**

### C7 — RGB565 conversion losing brightness · [REFUTED]

Full-scale white is `0xFFFF`, driven onto GPIO24–39 in ascending bit order with
no shuffling. The panel runs COLMOD `0x60` (RGB666) with `LCD_R0`/`LCD_B0`
unconnected, so maximum red and blue are 62/63 rather than 63/63 — a **1.6 %**
loss on two channels. Real, and far too small to matter. Asserted by
`test_color.cpp::color.bit_layout_matches_panel_wiring`.

### C8 — DMA or scanout faults · [REFUTED]

The owner reports **zero DMA errors and zero stall recoveries** across 54
minutes. Per the brief's instruction, that is *not* taken as evidence of
visually correct rendering — it only rules out bus faults and halted channels.
Measured refresh 61.58 Hz against a predicted 61.57 Hz (0.016 % error) confirms
the PIO timing is exactly as computed, so the scanout engine is behaving.
**The artefacts are upstream of the DMA, in what the CPU puts in the
framebuffer.**

---

## 6. Residual hypotheses

### C9 — ST7701S initialisation · [HYPOTHESIS]

The init sequence sets `0x21` (Display Inversion On) and COLMOD `0x60`, with
gamma and charge-pump tables copied verbatim from the vendor. Those tables are
panel-module-specific and not derivable from the ST7701S datasheet.

**Deliberately not changed.** The brief forbids modifying undocumented panel
voltage, charge-pump or gamma settings merely to increase brightness, and that
is the right call: guessing at charge-pump voltages on hardware we cannot
measure risks the panel. If V02 at 100 % backlight with an unlit palette still
looks dim, this becomes the leading remaining candidate and the next step is
Waveshare support, not experimentation.

V02 exists precisely to make that judgement possible.

### C10 — frame pacing · [HYPOTHESIS], minor

At 99.97 % CPU the render loop runs flat out, so successive frame intervals vary
with scene content. Irregular update timing makes motion look less smooth, but
it cannot by itself cause brightness changes. `fps <n>` adds monotonic pacing so
V06 can separate "jerky because irregular" from "jerky because slow".

---

## 7. Framebuffer and scanout audit

Answering §5 of the brief point by point.

| Question | Finding |
|---|---|
| Is the whole framebuffer cleared before composition? | **No explicit clear** — but `draw_terrain()` is opaque over all 225 tiles, which is equivalent to one. Worse than a clear, in fact: it erases sprites and then takes until step 3 to put them back. |
| Does background reconstruction introduce visible intermediate states? | **Yes — this is C3**, the dominant flashing mechanism. |
| Does DMA read pixels while the CPU is modifying them? | **Yes, continuously.** 99.97 % CPU with a 3.3× rate mismatch means there is no quiescent moment. |
| Do modified regions intersect the active scanout position? | **Yes, unavoidably**, for a full-frame redraw. For localized updates with `vsync on`, no. |
| Is `scanout_estimated_active_row()` accurate enough to schedule writes? | **For blanking detection, yes.** It is derived from the vblank interrupt timestamp and a 31.906 µs line period; over one frame the error is bounded by interrupt latency (microseconds) against a 925 µs window. **For per-row chasing, not yet proven** — that needs a hardware measurement nobody has made. V05/V07 therefore use the coarse, safe form: wait for blanking, then write. |
| Can frame timing be synchronised to scanout safely? | **Yes for small updates.** `scanout_wait_vblank()` is a bounded wait on the frame counter. Not for full frames (§3). |
| Do localized updates reduce visible artifacts? | **Expected to eliminate them** for V05 — 1.3 % of the panel, inside blanking. **Requires physical confirmation**; that is what this handoff is for. |
| Are operations repeated unnecessarily for stationary content? | **Yes, massively.** D06 recomposes 225 static tiles every frame to animate ten 16×24 sprites. That is the 99.97 % CPU figure's origin. |

### Feasibility of the five options

| Option | Verdict |
|---|---|
| 1. Avoid full-frame clears | **Done.** V05/V07 never clear. |
| 2. Localized dirty-region composition | **Done and host-tested.** Required adding a clip rectangle to `Surface` so one composition routine serves both whole frames and small regions — if they were separate code paths they could drift, and a drift shows as a seam. |
| 3. Scanout-aware writes | **Done, coarse form.** Wait for blanking, then write. Per-row beam chasing is specified but not implemented: it needs the accuracy measurement above. |
| 4. Bounded region or scanline staging buffers | **Evaluated, not implemented. Not needed.** A staging buffer helps when you must assemble a region before committing it. With blanking-synchronised writes the commit window is already safe, so a staging buffer would add SRAM and a copy for no benefit. Worth revisiting only if per-row chasing is ever required. |
| 5. Improved frame pacing | **Done.** `fps <n>`, monotonic deadlines, resynchronises rather than bursting when it falls behind. |

Not done, per instruction: no second framebuffer, no PSRAM, no overclocking, no
architecture redesign.

---

## 8. What the V-modes are designed to prove

Each isolates exactly one variable. The sequence is a bisection.

| Mode | Writes after setup | Animation | Decides |
|---|---|---|---|
| **V01** | **none** | none | Can the panel hold a perfectly stable image at all? If V01 flickers, nothing the renderer does is responsible — the cause is the panel, the backlight or the scanout engine. |
| **V02** | none | none | Is the panel bright enough at 25/50/75/100 %, with no software dimming anywhere? Isolates C4 and C9 from C1. |
| **V03** | 230,400/frame | **none** | Does redrawing *identical* content cause flashing? If V03 flashes but V01 does not, the act of writing during scanout is the cause — independent of anything changing. **This is the decisive test for C2/C3.** |
| **V04** | 230,400/frame | 1 sprite | Adds motion to V03. Separates "writing during scanout" from "content changing". |
| **V05** | ~3,072/frame | 1 sprite | Same motion as V04, localized. If V05 is clean and V04 is not, dirty-region updates are the fix. |
| **V06** | ~3,072/frame | 1 sprite, paced | Does update *rate* affect perceived stability, separately from update *size*? |
| **V07** | ~60,000/frame | 3 sprites, pond, smoke | The intended LUMEN behaviour: a stationary diorama with localized life. |

**The V01 → V03 → V05 progression is the experiment.** V01 establishes the
floor, V03 adds writes without content change, V05 shrinks the writes. Each step
changes one thing.

---

## 9. What this investigation does *not* establish

Stated plainly, because the temptation to over-claim here is strong.

- **No screenshot or host test establishes physical display stability.** 264
  host tests prove the localized path leaves no residue *in memory*. Whether the
  panel looks stable is a question only a human looking at the panel can answer.
- **The fix is predicted, not demonstrated.** C2 and C3 are confirmed as
  mechanisms from code and timing; that localized updates *eliminate the visible
  artefact* is an expectation awaiting V01/V03/V05 comparison.
- **Brightness remains subjective.** No luminance meter was used, and none is
  available. All brightness findings are subjective physical observations.
- **C9 is unresolved** and will stay unresolved unless V02 shows the panel is
  still dim at 100 % with an unlit palette.
- **The previous M0 performance evidence stands unchanged.** The 18.62 FPS,
  61.58 Hz and zero-error results were measured against D06, which is
  untouched. V-mode rates are a different workload and are not comparable.

---

## 10. Expected before/after

| Metric | D06 (measured by the owner) | V05 (predicted) |
|---|---|---|
| Pixels written per update | 230,400 | ~3,072 |
| Share of panel per update | 100 % | 1.3 % |
| Fits in 925 µs blanking? | **No**, by ~58× | **Yes** |
| Global brightness oscillation | 12.5 % → 80 %, 40 s period | **none** |
| Stationary content rewritten | every frame | **never** |
| Application rate | 18.62 FPS | not yet measured; expected far higher, and now pace-limited rather than capability-limited |

**These are predictions.** The owner's V-mode run replaces them with
measurements.
