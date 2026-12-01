# Display Architecture Investigation

**M0-B §7.3 — the most important engineering task in M0.**

**Recommendation: Architecture B** — a single native-resolution RGB565
framebuffer resident in SRAM, scanned out continuously by DMA, rendered into
directly by the CPU with dirty-region updates and flash-resident indexed assets.

**Status: recommended, not approved.** A production architecture cannot be
approved until physical benchmark results exist. See §10.

---

## 1. The problem

The ST7701S is driven over a **parallel RGB interface**. That interface has no
frame memory on the controller side. Unlike an SPI display with GRAM — where you
write a region and the controller holds it — an RGB panel must be fed pixels
**continuously, forever**, in time with a clock the host also generates. There is
no idle state. If the pixel stream stops, the image is gone.

The arithmetic that makes this hard:

```
480 × 480 × 2 bytes  = 460,800 bytes = 450 KiB   one native framebuffer
RP2350 SRAM                          = 520 KiB
remaining                            =  70 KiB

two native framebuffers              = 900 KiB   impossible
```

The intended artwork resolution is 240 × 240, scaled 2× to 480 × 480. **A
lower-resolution artwork buffer does not by itself remove the requirement for
native-resolution scanout**: whatever the CPU draws at, the panel still demands
230,400 pixels per frame at 16 MHz.

---

## 2. What the manufacturer actually does

Read from Waveshare's demo package (checksums in `docs/hardware/SOURCES.md`).
This section answers each question the brief poses.

### 2.1 Where the framebuffer lives

**Internal SRAM, on the heap.** From `examples/lvgl/lv_port/lv_port_disp.c` —
the production path, since the LVGL factory demo is the board's preinstalled
firmware:

```c
#define MY_DISP_HOR_RES (480)
#define MY_DISP_VER_RES (480)
rgb_info.framebuffer1 = malloc(MY_DISP_HOR_RES * MY_DISP_VER_RES * sizeof(uint16_t));
```

That is a **450 KiB `malloc` on a 520 KiB part**, plus a 9,600-byte LVGL draw
buffer. So the manufacturer's own shipping configuration is a single full native
framebuffer in internal SRAM — the thing the brief asks whether is possible.
It is, and it is what they ship.

### 2.2 Static or dynamic allocation

**Dynamic**, and handled badly. `bsp_st7701.c`:

```c
if (rgb_info->framebuffer1 == NULL) {
    printf("Error: Framebuffer1 is NULL\r\n");
    return;
}
```

A 450 KiB allocation failure on this part is entirely plausible, and the
response is to print and return — leaving the display driver half-initialised
with the PIO state machines never started. LUMEN allocates statically instead
(§5).

### 2.3 Is full-resolution continuous scanout required?

**Yes.** `rgb_info.width = 480; rgb_info.height = 480` prime the PIO state
machines, and the `rgb` program pulls exactly one FIFO entry per pixel clock
while DE is asserted. There is no path that feeds fewer pixels.

(The `lcd_flush_rgb` example sets `LCD_HEIGHT 240`, which drives only 240 active
lines. The ST7701S has no scaler, so this displays half a screen. It is not a
usable model and we ignore it.)

### 2.4 How DMA transfers framebuffer data to the display

One DMA channel, `DMA_SIZE_16`, read-increment, write-fixed, paced by the DREQ
of the `rgb` state machine's TX FIFO:

```c
channel_config_set_transfer_data_size(&c0, DMA_SIZE_16);
channel_config_set_read_increment(&c0, true);
channel_config_set_write_increment(&c0, false);
channel_config_set_dreq(&c0, pio_get_dreq(RGB_COLOR_DATA_PIO, rgb_sm, true));
```

The DMA writes 16-bit values into the 32-bit TX FIFO register; the PIO places
them in the low half-word, which `out pins, 16` consumes. Because the data bus
is wired GPIO24..39 in ascending RGB565 bit order, **no byte or channel
shuffling happens anywhere** — a `uint16_t` in the framebuffer is literally what
appears on the panel pins.

**Critically**, Waveshare set `transfer_size = 480 × 240`, i.e. **half a frame**,
and re-arm the DMA from the completion interrupt. The transfer therefore
completes **mid-frame**. §6 explains why we changed this.

### 2.5 Does the driver support indexed-colour source buffers?

**No.** The framebuffer is `uint16_t*` throughout and the PIO shifts 16 bits per
pixel. There is no palette anywhere in the hardware path: not in the DMA (which
cannot do lookups), not in the PIO (which has no table memory), and not in the
ST7701S in RGB mode.

Indexed colour is therefore purely a *source asset* format in LUMEN. Expansion
to RGB565 happens on the CPU during rendering. That is still a large win — it is
what keeps assets in flash — but it is not something the scanout path can do.

### 2.6 Is DMA/PIO-based scanline expansion feasible?

Partly, and it is the basis of Architecture C. See §4 and §8.

The PIO could in principle be reprogrammed to emit each pixel twice (`out pins,
16` twice per `pull`), halving the FIFO entries needed per line. It cannot
expand *vertically*, because it has no memory to re-read a line from, and it
cannot do palette lookup. So the useful version is: keep a small 240×240 indexed
buffer, have the CPU expand one line into a native line buffer, and ping-pong two
line buffers with chained DMA. Feasible, and risky — §8.

### 2.7 Does rendering into the active framebuffer cause tearing?

**Yes, in principle.** With a single buffer there is no way to make an update
atomic with respect to a scanout that never stops.

In practice the exposure is bounded and, for LUMEN, small:

- A tear is only visible if the beam crosses a region **while** it is being
  written. The window is the duration of that region's write, not the whole
  frame.
- Dirty-region updates shrink that window to the rectangles that actually
  changed. In a village scene that is ten 16×24 sprites and some water — a few
  percent of the panel.
- The frame-complete interrupt gives a known reference time, so
  `scanout_estimated_line()` can report where the beam is and the renderer can
  draw behind it.

And the product helps: LUMEN is a slowly-changing ambient scene viewed from a
desk, not a 60 FPS action game. A one-frame discontinuity on a walking villager
at 61.6 Hz is on screen for 16 ms. Physical test **P07** is specifically there
to find out whether this reasoning survives contact with the panel.

### 2.8 Do dirty-region updates reduce CPU work without disrupting scanout?

**Yes, and this is the key asymmetry of the architecture.** The scanout DMA runs
at a fixed cost regardless of what the CPU does: 230,400 transfers per frame,
always. The CPU's work is completely decoupled from it. Writing 5,000 pixels
instead of 230,400 is a 46× reduction in CPU work with **zero** effect on
scanout.

This is why the render rate and the refresh rate are different numbers, and why
the firmware reports them separately.

### 2.9 Is synchronisation to vertical blanking available?

**Yes, but only indirectly.** The panel has no tearing-effect output and the
ST7701S in RGB mode provides no frame-sync signal back to the host.

What exists: the scanout DMA completes at the end of the last active line, which
is the start of the vertical front porch. Its completion interrupt is therefore
a vertical-blanking signal. `scanout_wait_vblank()` and
`scanout_estimated_line()` are built on it.

The window is **29 lines = 925 µs**, which is ample for pointer swaps and
bookkeeping but nowhere near enough to redraw a frame (230,400 pixel writes in
925 µs would need 139,000 cycles at 150 MHz — about 0.6 cycles per pixel).

### 2.10 Do SRAM banking or bus contention create material limits?

**Contention exists and is quantifiable; banking helps rather than hurts.**

Sustained scanout bandwidth:

```
460,800 bytes/frame × 61.57 Hz = 28.4 MB/s   average
during active lines: 16 M transfers/s         peak (= the pixel clock)
```

The RP2350's SRAM0–7 are word-striped on address bits [3:2] across four banks
per 256 KiB region (datasheet §2.2). Consecutive framebuffer words therefore
live in different banks with independent AHB ports, so the scanout DMA's reads
and the CPU's writes mostly do not collide. The bus fabric has six manager
ports; at 150 MHz the aggregate is far above 28 MB/s.

**[UNVERIFIED]** The actual cost to CPU throughput can only be measured. D06
measures it indirectly: render time with scanout running *is* the number that
matters, and it is what the benchmark reports.

---

## 3. Memory model, stated plainly

| Consumer | Bytes | KiB |
|---|---|---|
| Native framebuffer, 480×480×2 | 460,800 | 450.0 |
| **Main striped SRAM** | **524,288** | **512.0** |
| Remaining in striped SRAM | 63,488 | 62.0 |
| Core 0 stack (SCRATCH_Y, separate bank) | 4,096 | 4.0 |
| Core 1 stack (SCRATCH_X, separate bank) | 4,096 | 4.0 |

The stacks live in the two non-striped 4 KiB banks and **do not** compete with
the framebuffer. That is worth 8 KiB and is easy to miss.

Measured for the M0 diagnostic firmware (`scripts/check_memory.py`):

| | Bytes | KiB |
|---|---|---|
| `.bss` (incl. framebuffer) | 464,920 | 454.0 |
| `.data` | 7,704 | 7.5 |
| `.heap` (reserved minimum) | 2,048 | 2.0 |
| `.ram_vector_table` | 272 | 0.3 |
| **Total static** | **474,944** | **463.8** |
| of which framebuffer | 460,800 | 450.0 |
| of which everything else | 14,144 | 13.8 |
| **Free** | **49,344** | **48.2** |

Against a required 16 KiB safety margin, that leaves **32,960 bytes (32.2 KiB)**
of genuinely uncommitted SRAM for runtime heap growth and future simulation
state. Full breakdown: `MEMORY_BUDGET.md`.

---

## 4. The candidate architectures

### Architecture A — single native framebuffer, direct rendering

Draw straight into the scanned-out buffer at native resolution with no
dirty-region tracking: redraw everything each frame.

| Criterion | Assessment |
|---|---|
| SRAM | 450 KiB framebuffer. 62 KiB left. |
| CPU | **Worst of all options.** 230,400 pixel writes per frame. At a very optimistic 2 cycles/pixel that is 460,800 cycles = 3.07 ms at 150 MHz — so ~2.5 ms–8 ms per frame just to clear, before drawing anything. |
| DMA/PIO complexity | Lowest. One channel, one transfer, one interrupt per frame. |
| Timing risk | Lowest. |
| Tearing risk | **Highest.** Every pixel is rewritten every frame, so the beam is always crossing freshly-written memory. |
| Implementation complexity | Lowest. |
| Board compatibility | Proven — it is what the vendor ships. |
| Suitability for animation | Poor. Wastes the decoupling the architecture offers. |

### Architecture B — single native framebuffer, dirty regions, flash assets ✅

As A, but the renderer tracks what changed and rewrites only those rectangles,
compositing from 8-bit indexed assets held in flash with a palette indirection.
The logical 240×240 coordinate system is expanded 2× during composition; there
is no intermediate logical framebuffer.

| Criterion | Assessment |
|---|---|
| SRAM | 450 KiB framebuffer. **48.2 KiB measured free.** Assets cost **zero** SRAM — 2,048 B of tiles and 6,144 B of sprites live in `.rodata` in flash. |
| CPU | Proportional to what moved. Ten 16×24 sprites at 2× = 10 × 1,536 physical pixels = 15,360 writes, plus their backgrounds: well under 50,000 writes per frame versus 230,400 for A. |
| DMA/PIO complexity | Same as A: one channel, one whole-frame transfer, one interrupt per frame in vblank. |
| Timing risk | **Lowest.** 925 µs of slack to re-arm the DMA (§6). |
| Tearing risk | Low and bounded. Only changed rectangles can tear, and `scanout_estimated_line()` allows drawing behind the beam. |
| Implementation complexity | Moderate: dirty-rect bookkeeping plus a 2× indexed blitter. Both already written and host-tested. |
| Board compatibility | **Proven.** Identical hardware configuration to the vendor driver, which ships on this board. |
| Suitability for animation | **Best fit.** A mostly-static village with small moving elements is exactly the workload this favours. |

### Architecture C — indexed logical framebuffer, real-time scanline expansion

Keep a 240×240 8-bit indexed buffer (57,600 B). Expand each logical row into a
native 480-pixel RGB565 line buffer on the fly, ping-ponging two line buffers
with chained DMA.

| Criterion | Assessment |
|---|---|
| SRAM | **57,600 B + 2 line buffers (1,920 B) ≈ 58 KiB. Frees ~390 KiB.** Overwhelmingly the best on memory. |
| CPU | ~10% at 150 MHz for the expansion itself: one logical row serves two physical rows, so 240 rows × 480 writes per frame, ~2 cycles each ≈ 230,000 cycles ≈ 1.5 ms per frame. But it is **unavoidable, hard-real-time** work every single frame. |
| DMA/PIO complexity | **Much higher.** Needs chained channels plus a control-block channel to reset read addresses, or a ring-buffer trick with padded line buffers. 29,760 line boundaries per second. |
| Timing risk | **High.** The CPU must fill the next line buffer within 31.9 µs, every line, forever. A flash XIP cache miss, a USB interrupt, or any `printf` can blow the deadline — and a missed deadline is a visible defect on that line of *every* frame until the phase drifts. |
| Tearing risk | **Lowest of all** — the expansion reads a buffer the renderer can double-buffer cheaply at 57.6 KiB each. |
| Implementation complexity | **Highest.** |
| Board compatibility | Plausible but **entirely unvalidated**; no vendor or third-party precedent on this board. |
| Suitability for animation | Good, if it works. |

### Architecture D — scanline/tile composition with no full framebuffer

Compose each scanline from the tilemap and sprite list just in time, with no
framebuffer at all. The classic 1990s console approach.

| Criterion | Assessment |
|---|---|
| SRAM | Smallest: a few line buffers, ~4 KiB. |
| CPU | **Highest and hardest.** Per line: walk the tilemap, find overlapping sprites, resolve priority, composite 480 pixels — within 31.9 µs, with no opportunity to amortise across frames. |
| DMA/PIO complexity | As C, plus per-line sprite search. |
| Timing risk | **Highest.** Worst case is a line where many sprites overlap, and the deadline is per-line with no slack anywhere. |
| Tearing risk | None by construction. |
| Implementation complexity | **Very high**, including a per-line sprite limit that becomes a visible art constraint. |
| Board compatibility | Unvalidated. |
| Suitability for animation | Excellent in principle; this is how the SNES did it — in dedicated silicon, with a hardware sprite engine we do not have. |

### Architecture E — external PSRAM-assisted rendering

| Criterion | Assessment |
|---|---|
| Everything | **Excluded by constraint 4** ("do not require external PSRAM") and by the unknown population of footprint U11. The vendor driver's `enabled_psram` path also *copies* from PSRAM into SRAM transfer buffers, so it adds a memory copy rather than removing one. |

Retained only as a contingency if a future milestone's memory needs cannot be
met any other way, and then only after confirming the chip is fitted.

---

## 5. Recommendation: Architecture B

Three reasons, in order of weight.

**1. It is the only option with hardware precedent.** The most dangerous thing
in M0 is that we cannot test the display path at all. Architecture B uses an
identical hardware configuration to the driver that ships working on this board:
same PIO programs, same timing, same pixel clock, same single native
framebuffer. Every other option changes the part of the system we cannot
validate. Choosing the validated configuration converts our largest unknown into
a near-certainty.

**2. The memory budget closes, measured, with margin.** 48.2 KiB free against a
16 KiB requirement. We do not need Architecture C's 390 KiB saving (§9), so
paying its timing risk would be buying something we have no use for.

**3. The timing risk is the lowest available.** The whole-frame DMA gives 925 µs
to re-arm, against C and D's 31.9 µs per-line deadline — a factor of 29. And the
one place B *could* go wrong (frame-boundary re-arm) is a once-per-frame event in
blanking, not a 29,760-per-second event in the middle of active video.

### Changes from the vendor implementation

| Change | Reason |
|---|---|
| Static framebuffer, not `malloc` | Cannot fail at run time; appears in the linker map with its exact size; makes remaining SRAM a compile-time quantity (§2.2) |
| Whole-frame DMA, not half-frame chunks | 925 µs of re-arm slack instead of ~500 ns (§6) |
| `PIO_FIFO_JOIN_TX` on the data state machine | Doubles DMA slack from 4 to 8 pixels, free |
| 150 MHz, not 240 MHz | Constraint 3; and the divider is exact at both (§7) |
| Explicit `sm_config_set_in_pins(base)` | The SDK defaults it correctly on RP2350B, but stating it makes the `wait ... pin N` numbering in the PIO source self-evident |
| Error returns instead of `printf`-and-continue | A display that fails to start must be reported as such, not left silently dead |
| PIO0 left entirely free | The microSD is on GPIO10–15, outside the display's forced GPIO window, so only PIO0 can ever drive it |

### Fallback plan

| If physical validation shows… | Then |
|---|---|
| B works and meets ≥10 FPS | Proceed to M1 with B. |
| B works but misses 20 FPS while exceeding 10 | Proceed with B; optimise the blitter (32-bit paired writes, run-length skipping). The decoupling means render rate can be improved without touching scanout. |
| B works but falls below 10 FPS | Profile first. If the limit is memory bandwidth rather than instruction count, Architecture C's smaller working set may genuinely help; otherwise reduce scene complexity. New sub-milestone. |
| Tearing is objectionable | Implement beam-following rendering using `scanout_estimated_line()`. If that is insufficient, Architecture C with a double-buffered 240×240 indexed buffer (115 KiB total) becomes attractive, since it allows true page flipping. |
| SRAM is insufficient for M1 simulation | Architecture C. §9 shows this is not expected. |
| Scanout does not work at all at 150 MHz | Investigate before anything else: is it the clock, the porches, or the init sequence? Try the vendor's prebuilt `lcd_image.uf2` to separate hardware faults from ours. |

---

## 6. Why whole-frame DMA, and not the vendor's chunking

This is the most consequential change we make, so the arithmetic is given in
full.

Waveshare set `transfer_size = 480 × 240` (half a frame) with
`enabled_transfer = true`. The DMA completes **in the middle of an active
line**, and the interrupt handler must re-arm it before the PIO's TX FIFO
drains.

How long is that? The FIFO is 4 entries deep (8 if joined — the vendor does not
join it). The `rgb` program consumes one entry per pixel clock:

```
4 entries ÷ 16 MHz = 250 ns = 37 cycles at 150 MHz
```

Thirty-seven cycles, from which Cortex-M33 interrupt entry alone takes 12–16
before a single line of handler code runs. At Waveshare's 240 MHz it is 60
cycles. Either way it is marginal, and a missed deadline stalls the state machine
mid-line — a visible horizontal smear at the chunk boundary, i.e. across the
middle of the screen.

**This is a plausible explanation for why Waveshare overclock to 240 MHz**, and
it is a problem we can delete rather than mitigate.

Why does the vendor chunk at all? Because their PSRAM mode streams through
transfer buffers and needs the interrupt to copy the next chunk. With an SRAM
framebuffer there is nothing to copy.

Setting `transfer_size` to the whole frame (230,400 transfers) means the DMA
completes exactly when the last active pixel is consumed, which is the start of
the vertical front porch:

```
vblank = 29 lines × 31.906 µs = 925 µs
       = 138,750 cycles at 150 MHz
```

**925 µs versus 500 ns: about 1,800× more slack.** And the `rgb` program's
`wait 1 pin 4` (wait for DE) at the top of every line means the pixel stream
re-synchronises to the active window regardless, so even a late re-arm cannot
shift the image — it would only blank the first pixels of the first line.

Both numbers are asserted at compile time in `firmware/hal/display_timing.h`.

### 6.1 The 925 µs figure, stated precisely

**Reviewed and confirmed: 925 µs is the real re-arm window, with no caveat.**

An earlier revision of this document implied the ~500 ns FIFO depth was a
constraint on the re-arm. It is not, and the distinction matters:

- The completion interrupt fires when the DMA's **transfer count** reaches zero,
  i.e. when all 230,400 words have been *written into the FIFO*. At that moment
  up to 8 words are still queued in the FIFO, so the last 8 pixels of the frame
  have not yet been displayed — the interrupt therefore **leads** the true end
  of active video by up to 500 ns.
- Those 8 pixels are already in the FIFO. The state machine **cannot stall
  waiting for them**, so a late re-arm has no effect on the frame that just
  ended.
- After its last line the `rgb` program wraps to `wait 1 pin 4` and **parks
  until DE rises again**, which does not happen until the first active line of
  the next frame — 29 blanking lines later.

So the deadline is: re-arm before the next frame's first DE. That is the **full
vertical blanking interval, 925 µs (~138,750 cycles at 150 MHz)**. The 500 ns is
a measurement-lead, not a deadline.

### 6.2 Transfer-count reload — confirmed from the datasheet

The re-arm is `dma_channel_set_read_addr(chan, framebuffer, true)`, which writes
`READ_ADDR_TRIG` (alias 3) and does **not** rewrite the transfer count. That is
correct, per RP2350 datasheet §12.6.2:

> "Each time the channel starts a new transfer sequence, the most recent value
> written to TRANS_COUNT is copied to the live [counter]... If the channel is
> triggered multiple times without intervening writes to TRANS_COUNT, it
> performs the same number of transfers."

Units confirmed too: TRANS_COUNT counts **transfers, not bytes** — "the total
number of bytes transferred is TRANS_COUNT × [transfer size]". With
`DMA_SIZE_16`, 230,400 transfers = 460,800 bytes = one frame. And 230,400 =
`0x38400`, whose top four bits are zero, so the `MODE` field in the upper nibble
of TRANS_COUNT is left at 0 (normal decrementing behaviour) rather than being
set accidentally.

### 6.3 Can the DMA progressively lose synchronisation? No — and here is why

Per frame, the `rgb` state machine consumes **exactly** 480 words per DE
assertion, and `rgb_de` asserts DE **exactly** 480 times (its active loop is a
`jmp y--` over `height - 1`). So 230,400 words are consumed per frame and
230,400 are delivered per DMA transaction. The two are locked by construction,
not by timing.

More importantly there is a **positive resynchronisation mechanism**: `rgb_de`
begins every frame with

```
wait 0 pin 5    ; wait for VSYNC to go low
wait 1 pin 5    ; wait for it to come back high
```

so it re-locks to the trailing edge of the VSYNC pulse **once per frame**,
independently of anything the DMA or the CPU did. Drift cannot accumulate across
frames: at worst one frame is misaligned and the next is correct.

**Known consequence at startup**, documented rather than fixed: when the state
machines are enabled, the VSYNC pin is still low, so `rgb_de`'s
`wait 0`/`wait 1` pair is satisfied immediately by the vsync program's first
`pull block side 1`. `rgb_de` therefore begins counting its 18-line back porch
while the vsync program is actually in its *front* porch, leaving the **first
frame misaligned by 11 lines**. From the second frame the VSYNC resync corrects
it. This is also the vendor driver's behaviour. It is invisible in practice —
one 16 ms frame during panel bring-up, before the backlight is enabled.

### 6.4 Bus-error recovery — a material defect was found here

RP2350 datasheet §12.6.7.1:

> "the DMA **refuses to restart the offending channel until its error status is
> cleared** by writing 1 to the relevant error flag."

The original implementation counted DMA errors but **never cleared them**. The
consequence was not a cosmetic counting issue: after a single bus error the
channel would have been permanently unrestartable, the re-arm in the interrupt
handler would have silently done nothing, and **the display would have stayed
frozen for good while the firmware carried on reporting healthy frame counts.**

The handler now follows the documented recovery procedure from §12.6.7.2
exactly:

1. poll for `BUSY` low, so in-flight transfers have drained (bounded spin — an
   unbounded wait inside an interrupt handler would be worse than a dropped
   frame);
2. clear the error flags by writing 1 to **each** set flag, because read and
   write errors can be set simultaneously and "You must clear both";
3. only then restart the channel.

§12.6.7.1 also guarantees "bus errors always cause the channel's interrupt
request to be asserted", so the handler is reached on an error and this path can
run at all.

**Second-line defence.** If recovery in the handler ever fails, no further
interrupt is raised and the display is dead with no report.
`hal::scanout_health_check()`, called from the main loop, detects a frame counter
that has not advanced for ~15 frame times, applies the same documented recovery,
and restarts the channel. Recoveries are counted and reported by `status` and
`report`; a non-zero count is a finding worth investigating even if the display
looks fine afterwards. For an ornament intended to run unattended for weeks, a
failure mode with no recovery and no report was not acceptable.

### 6.5 FIFO joining, reviewed against the program

`PIO_FIFO_JOIN_TX` is applied to all four state machines. Checked against what
each program actually does: **none of them uses `in`, `push`, or the RX FIFO**.
`rgb` uses only `pull`; the other three are primed once with a single word via
`pio_sm_put_blocking` and reuse it with `mov x, osr`. Joining is therefore safe,
and on `rgb` it doubles the queue the DMA is filling from 4 to 8 words.

The benefit is modest given §6.1 — the deadline is the blanking interval, not the
FIFO depth — but it costs nothing and gives more tolerance to bus contention
during active lines, which is where the DMA has to keep up with a 16 MHz
consumer.

### 6.6 Startup ordering

`rgb` and `rgb_de` are enabled as a pair with `pio_enable_sm_mask_in_sync`
**before** the `hsync`/`vsync` pair, so `rgb_de` is already parked waiting on
VSYNC when the first VSYNC edge arrives. The DMA is started last, after all four
state machines are running and all four have been primed with their dimensions.
The panel's own initialisation (`0x11` Sleep Out, `0x29` Display On) completes
before any of this, because the ST7701S ignores RGB data until it has been
brought out of sleep.

---

## 7. Why Waveshare overclock, and why we do not

Every Waveshare example calls `set_sys_clock_khz(240000, true)` — a 60%
overclock of a part rated at 150 MHz. Constraint 3 forbids it. The question is
whether the display *needs* it.

**It does not, for timing.** The pixel clock is derived by a PIO fractional
divider, which is 16.8 fixed point and therefore exact only when the fractional
part is a multiple of 1/256:

| System clock | Required SM clock | Divider | Exact? |
|---|---|---|---|
| 150 MHz | 32 MHz | 4.6875 = 4 + **176**/256 | **Yes** |
| 240 MHz | 32 MHz | 7.5 = 7 + 128/256 | Yes |

Both are exact, so neither has long-term pixel-clock drift. 150 MHz gives a
coarser *instantaneous* jitter (±6.67 ns against a 62.5 ns pixel period) because
the divider's non-integer part produces a non-uniform clock-enable pattern — but
the `rgb` and `rgb_de` state machines synchronise to the PCLK pin itself
(`wait 0 pin 7` / `wait 1 pin 7`), so data and DE stay aligned to whatever edges
PCLK actually produces. The panel samples on PCLK too.

So why do they overclock? Two likely reasons, both avoidable:

1. **LVGL CPU headroom.** Their factory demo runs a full widget toolkit with a
   10-line partial draw buffer, compositing in software. That is CPU-bound, and
   60% more clock is 60% more frames.
2. **The mid-frame DMA re-arm deadline** (§6). At 150 MHz, 37 cycles is not
   comfortable. At 240 MHz, 60 cycles is. We removed the deadline instead.

Neither applies to Architecture B at 150 MHz.

**[UNVERIFIED]:** that the panel locks at 150 MHz. This is the single most
important thing physical validation establishes. The compile-time assertions
prove the *divider* is exact; only the board can prove the *panel* is happy. If
it is not, the fallback is to investigate whether the cause is clock-related at
all before even considering a constraint change — and a constraint change is the
owner's decision, not ours.

---

## 8. Architecture C, in enough detail to implement if needed

Recorded now because the reasoning is fresh and because the fallback plan
depends on it being credible rather than hand-waved.

**Memory:** 240×240 indexed buffer = 57,600 B. Two native line buffers, padded
to 1,024 B each for the DMA ring trick = 2,048 B. Total ≈ 58 KiB, freeing
~390 KiB.

**CPU:** one logical row serves two physical rows, so the expansion runs 240
times per frame, not 480. Each produces 480 RGB565 pixels from 240 indices.
Written as 32-bit stores of duplicated pixel pairs, ~2 cycles per output pixel:

```
240 rows × 480 px × 2 cycles = 230,400 cycles/frame
                             = 1.54 ms at 150 MHz
                             = 9.5% CPU at 61.57 Hz
```

Affordable on average. The problem is not the average.

**The DMA structure is the hard part.** With `transfer_size = 480` the
completion interrupt fires 29,760 times per second with the same ~500 ns
deadline as §6 — unusable. The CPU must be out of the re-arm path entirely:

- Two channels, A and B, each transferring 480 half-words, chained A→B→A.
- Chaining does **not** reset the read address, so either a third control-block
  channel rewrites `read_addr` from a table, or both channels use
  `channel_config_set_ring` with the two line buffers inside one 2,048-byte
  aligned region (which is why they are padded to 1,024 B).
- The CPU then only has to fill the *inactive* line buffer within 31.9 µs,
  signalled by the chain's interrupt.

**Why this is a real risk, not a theoretical one.** The 31.9 µs deadline must be
met on every line of every frame, indefinitely. Things that can blow it:

- A flash XIP cache miss on the expansion code (mitigable:
  `__not_in_flash_func`).
- A USB interrupt arriving at the wrong moment.
- Any `printf` from the diagnostic console.
- Interrupt priority inversion with the chain's own interrupt.

And the failure mode is bad: a missed line is a visible defect on that line of
every subsequent frame until the phase drifts. Architecture B's equivalent
failure — a late vblank re-arm — blanks a few pixels of one line of one frame.

**Conclusion:** C is the right answer *if* memory forces it. It is the wrong
answer when 48 KiB is free.

---

## 9. Does the budget support the planned simulation?

The brief requires this question be answered honestly, and that a negative
answer be reported rather than concealed.

Measured free SRAM after the M0 firmware: **49,344 B**. Required safety margin:
16,384 B. **Uncommitted: 32,960 B.**

Estimated M1–M5 simulation state:

| Item | Estimate | Basis |
|---|---|---|
| 10 inhabitants × (position, velocity, occupation, schedule, needs, pathfinding state, animation) | 10 × 128 B = 1,280 B | `Villager` in `engine/scene.h` is 24 B today; 128 B allows 5× growth for routines and needs |
| Village tilemap, 3 layers × 15×15 | 675 B | measured: 225 B per layer today |
| Dirty-rectangle list, 64 entries | 1,024 B | 16 B per `Rect` |
| Weather particles, 64 | 1,024 B | 16 B per particle; 48 today |
| Travellers and wildlife, 8 entities | 1,024 B | same shape as inhabitants |
| World clock, calendar, season, event state | 256 B | |
| Persistence staging buffer | 4,096 B | one flash sector |
| Palette sets for lighting, 8 × 64 B | 512 B | |
| Asset decode scratch | 2,048 B | if compressed assets are introduced |
| Pathfinding working set | 2,048 B | 15×15 grid A* with a small open list |
| **Subtotal** | **≈ 14,000 B** | |
| Contingency, 50% | 7,000 B | |
| **Total projected** | **≈ 21,000 B** | |

Against 32,960 B uncommitted: **the budget supports the planned simulation with
roughly 12 KiB to spare**, on top of the 16 KiB safety margin.

Caveats, stated rather than buried:

- These are estimates from a design that does not exist yet. The 50% contingency
  is a guess, not a measurement.
- Runtime heap use and stack high-water marks are **[UNVERIFIED]** until P09
  reports them from the board.
- The M0 firmware is not the M1 firmware. It carries a 1,048-byte benchmark
  histogram and a console it will not need; M1 will carry a renderer it does not
  have. The net direction is not obviously either way.

**If P09 shows materially less free SRAM than the link-time figure**, that is a
signal to re-plan, and Architecture C is the prepared response.

---

## 10. What remains unproven

No part of §2's reading of the vendor driver, and no part of §6's or §7's
arithmetic, establishes that **this** code drives **that** panel. Specifically
unproven until physical validation:

| Claim | Test |
|---|---|
| The panel locks to a 16 MHz pixel clock with these porches | P03–P07 |
| 150 MHz is sufficient | P03–P08 |
| The init sequence brings this panel up | P03 |
| The RGB565 bit order is right | P04 |
| The full 480×480 area is addressed | P05 |
| 2× scaling is exact on hardware | P06 |
| Tearing is acceptable | P07 |
| The representative scene reaches ≥10 FPS | P08 |
| Runtime memory matches the link-time budget | P09 |
| It runs for 30 minutes without a reset | P17 |

**A production architecture cannot be approved until P03–P09 and P17 have
produced results.** Architecture B is the recommendation; approval is Gate B.
