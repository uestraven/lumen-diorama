# System Architecture

Project LUMEN, as of M0. Companion documents:
`DISPLAY_ARCHITECTURE.md` (the scanout decision) and `MEMORY_BUDGET.md`.

---

## 1. Shape of the system

```
                   ┌──────────────────────────────────────┐
                   │   engine/   platform-independent     │
                   │                                      │
                   │  colour · geometry · raster · font    │
                   │  calendar · RTC codec · commands      │
                   │  statistics · checksum · storage      │
                   │  policy · scene · patterns · assets   │
                   │                                      │
                   │  NO Pico SDK. NO hardware. Testable. │
                   └───────────────┬──────────────────────┘
                                   │ depends on
              ┌────────────────────┴────────────────────┐
              │                                         │
   ┌──────────▼──────────┐                 ┌───────────▼───────────┐
   │   tests/            │                 │   firmware/           │
   │   328 host tests    │                 │   RP2350, Cortex-M33  │
   │   gcc-16, ASan/UBSan│                 │   arm-none-eabi-gcc   │
   └─────────────────────┘                 └───────────┬───────────┘
                                                        │
                                           ┌────────────▼────────────┐
                                           │ hal/  board pins,       │
                                           │       display timing,   │
                                           │       PIO+DMA scanout,  │
                                           │       ST7701, RTC, I2C, │
                                           │       backlight, sysinfo│
                                           │ renderer/  framebuffer, │
                                           │            staging band │
                                           │ diagnostics/ runner,    │
                                           │       bench, console    │
                                           │ storage/   microSD      │
                                           └─────────────────────────┘
```

The dependency arrow points one way only. `engine/` does not know `firmware/`
exists.

---

## 2. The two-tier rule

**`engine/` must not include a single Pico SDK header.**

This is the most important structural decision in the project, and it is
load-bearing rather than stylistic. The consequence is that 328 host tests and
16.1 million assertions exercise the *same binary logic* that runs on the board:

| Pure logic, host-tested | Hardware-only, physically tested |
|---|---|
| RGB565 packing and the panel bit order | Whether those bits reach the right pins |
| 2× integer scaling | Whether 2× looks right on glass |
| Rectangle clipping | — |
| Dirty-region merging, and that merged regions are disjoint | — |
| That a staged region update is atomic: every intermediate state shows only old or new pixels | Whether the panel looks stable |
| That a localized update run equals a full compose, byte for byte | — |
| That each static test pattern is the pattern it claims to be | Whether the panel shimmers on it |
| Sprite transparency and animation indexing | — |
| Tilemap bounds | — |
| Calendar validation, leap years, ISO 8601 | — |
| PCF85063A register packing and the OS flag | Whether the chip answers on I2C |
| Serial command parsing, bounded input | Whether USB CDC enumerates |
| Benchmark percentile arithmetic | What the actual frame times are |
| CRC-32 | Whether the SD card reads back |
| microSD safety policy (never overwrite, never format) | — |
| Scene state: bounds, determinism, particle caps | Whether it renders fast enough |
| Diagnostic sequencer transitions | — |

The right-hand column is short because the rule pushed everything it could into
the left-hand one. When adding functionality, ask first: *can this be pure
logic?*

### What this costs

Two things, both accepted deliberately:

- The engine cannot use SDK conveniences (`__not_in_flash_func`, `hard_assert`,
  SDK types). Firmware wrappers add them where needed.
- `Surface` carries a pointer, width, height and stride rather than being the
  framebuffer. The indirection costs a few instructions per call in exchange for
  being testable against malloc'd buffers under AddressSanitizer — which is how
  every clipping bug in this code was found before it could reach hardware.

---

## 3. Coordinate systems

Two, with a fixed relationship:

| Space | Size | Purpose |
|---|---|---|
| **Logical** | 240 × 240 | What artwork is authored at |
| **Physical** | 480 × 480 | What the panel scans out |

Scale factor is a compile-time constant 2, so the expansion is shifts, and so
that D04 can assert the defining property exactly: **one logical pixel is
exactly four physical pixels at even-aligned coordinates**.

```
logical (lx, ly)  →  physical (2lx, 2ly), (2lx+1, 2ly),
                                (2lx, 2ly+1), (2lx+1, 2ly+1)
```

`tests/test_raster.cpp::scaling.full_logical_sweep_covers_every_physical_pixel_once`
fills the whole logical plane and verifies every one of the 230,400 physical
pixels was written exactly once with the right value.

Why 240 × 240? Pixel art needs chunky pixels to read as pixel art — a 16×16 tile
at native resolution on a 53 mm panel would be 1.8 mm across and invisible. 2×
also makes the expansion free of interpolation decisions: nearest-neighbour at an
integer factor is the *only* correct answer, so there is no filtering to get
wrong.

---

## 4. Rendering pipeline

```
flash (.rodata)            SRAM                           panel
───────────────            ────                           ─────

8-bit indexed    ┐
tiles, sprites   ├──→ composite ──→ 480×480 RGB565 ──→ DMA ──→ PIO ──→ ST7701S
                 │     at 2×          framebuffer       16-bit   4 SMs
32-entry palette ┘                    (450 KiB)         per px
    (lighting-scaled per frame)
```

- Assets stay in flash. Indexed 8 bpp plus a palette is 2 bytes saved per pixel
  versus RGB565, and the palette indirection is what makes the day/night
  lighting transition free: scale 32 palette entries, not 57,600 pixels.
- Composition expands 2× directly into the native framebuffer. There is no
  intermediate logical framebuffer — it would cost 112.5 KiB (RGB565) or
  57.6 KiB (indexed) that the budget would rather keep.
- Scanout is continuous and independent. The CPU's rate and the panel's rate are
  unrelated.

### The decoupling, stated explicitly

The scanout DMA moves 230,400 pixels per frame at 61.57 Hz whatever the CPU is
doing. If the CPU renders 10 frames per second, the panel still refreshes 61.57
times per second — it just shows the same content six times. **The display never
flickers, blanks or tears due to a slow renderer.** A dropped frame is invisible.

This is why the firmware reports *two* rates and never conflates them, and why
`lcd refresh rate` and `scene update rate` appear in separate blocks of
`bench report`.

---

## 5. Firmware layers

### `hal/` — hardware abstraction

| File | Owns |
|---|---|
| `board_pins.h` | Every pin and peripheral assignment, each traceable to a source |
| `display_timing.h` | Porches, pixel clock, divider exactness, refresh rate, bandwidth — all derived at compile time with static assertions |
| `rgb_scanout.{h,cpp,pio}` | 4 PIO state machines, 1 DMA channel, the vblank interrupt |
| `st7701.{h,cpp}` | The configuration sequence over bit-banged 3-wire 9-bit SPI |
| `backlight.{h,cpp}` | PWM brightness |
| `i2c_bus.{h,cpp}` | I2C1 with bounded timeouts and a bus scanner |
| `rtc.{h,cpp}` | PCF85063A, a thin shim over the host-tested codec |
| `sysinfo.{h,cpp}` | Memory, stack painting, clocks, board ID, uptime |

Design rule: a HAL function either succeeds or returns a named error. Nothing
panics, and nothing prints and continues in a broken state — the vendor driver's
`printf("Error: Framebuffer1 is NULL"); return;` is the pattern this avoids.

### `renderer/` — the framebuffer

`framebuffer.cpp` holds the static 450 KiB array and hands out a `Surface`. All
drawing is the engine's clipped primitives, so no firmware code indexes the
framebuffer directly.

`staging.cpp` holds an 11,520-byte band — 480 x 12 physical pixels — and the
commit path that uses it. A dirty region is composed **into the band**, off
screen, and the finished band is copied into the framebuffer in one pass. This
exists because the scanout DMA reads the framebuffer continuously: anything
composed directly into it is visible in every intermediate state it passes
through, including the state where a sprite has been erased and not yet redrawn.
That was M0-F's defect A. `docs/milestones/M0F_BLINK_INVESTIGATION.md`.

The band's geometry and its copy live in the engine (`staged_update.h`) so the
arithmetic the panel depends on is host-tested; the firmware adds only the
timing and the scanout position.

### `diagnostics/`

| File | Owns |
|---|---|
| `runner.{h,cpp}` | Maps the engine's sequencer state to pattern draws |
| `bench.{h,cpp}` | D06 workload timing; render rate vs refresh rate; percentiles |
| `console.{h,cpp}` | Non-blocking USB serial command interface and reports |
| `visual.{h,cpp}` | V01–V07 controlled visual modes: manual selection, localized updates, fixed backlight and pacing |

### `storage/`

| File | Owns |
|---|---|
| `sd_card.{h,cpp}` | SPI-mode SD identification and block reads. **Read-only.** |
| `sd_backend.{h,cpp}` | Implements `storage::Backend`; write paths return `kUnsupported` |

---

## 6. Concurrency

**Single core. Core 1 is not started in M0.**

| Context | Runs |
|---|---|
| Core 0, main loop | Sequencer, rendering, console polling |
| Core 0, `DMA_IRQ_1` | Scanout re-arm, frame counting, vblank callback |
| Core 1 | Nothing |

The DMA interrupt handler is `__no_inline_not_in_flash_func` — RAM-resident, so
it cannot stall on a flash XIP cache miss while the pixel FIFO is draining. It
does the minimum: acknowledge, check error flags, re-arm, increment, timestamp,
call the callback.

Core 1 is available and unclaimed. The obvious M1 use is to run the simulation
there while core 0 renders, but that introduces shared-state synchronisation for
a problem that does not exist yet — the measured render rate will say whether it
is needed. Starting it now would halve core 0's stack — `SCRATCH_X` currently
holds no stack section, so core 0's 8 KiB spans both banks — and buy nothing.

---

## 7. Error handling

No exceptions (`-fno-exceptions`), no RTTI, no `assert` in release.

| Kind of failure | Response |
|---|---|
| Scanout fails to start | Named `ScanoutError`, reported over serial; all non-display diagnostics continue |
| RTC absent | Reported as a distinct state; the display loop is unaffected |
| RTC oscillator stopped | Reported as its own state with a warning — **not** folded into "valid" |
| No microSD card | A normal outcome, not a failure (P13 requires this) |
| Malformed serial command | Specific error naming what was wrong and what was expected |
| Overlong serial input | Line **discarded**, not truncated — truncation could turn a typo into a different valid command |
| Out-of-range drawing | Clipped by the engine primitives; never an out-of-bounds write |
| Corrupt asset index | Resolves to palette entry 0, which is glaring magenta, not plausible black |

The through-line: **a subsystem failure must never take down the display.** The
display is the product.

---

## 8. Build system

| Preset | Target | Toolchain |
|---|---|---|
| `host` | `lumen_engine` + `lumen_tests` | native, `-Werror` |
| `host-asan` | same, instrumented | native, ASan + UBSan + LSan |
| `firmware` | `lumen_m0_diagnostics` | arm-none-eabi, Release |
| `firmware-debug` | same | arm-none-eabi, `-O0 -g` |

### Warnings

Three profiles, because one size does not fit:

| Profile | Applied to | Notable |
|---|---|---|
| `lumen_apply_warnings` | `lumen_engine` | Full strict set including `-Wconversion`, `-Wsign-conversion`, `-Wold-style-cast`, `-Wswitch-enum` |
| `lumen_apply_firmware_warnings` | firmware, **per source file** | Same strict set, but applied to our files only |
| `lumen_apply_test_warnings` | `lumen_tests` | `-Wall -Wextra -Wpedantic -Werror`; conversion diagnostics dropped because tests deliberately probe narrowing |

The per-source trick exists because **the Pico SDK ships its sources as
INTERFACE libraries**, so SDK and TinyUSB `.c` files compile with *our* target's
flags. With `-Werror` on the target, TinyUSB's `switch` on USB descriptor types
fails the build and there is no source we can fix. The alternatives were to drop
`-Werror` for firmware, or to drop every diagnostic the SDK happens to trip —
which would have cost `-Wsign-conversion` and `-Wswitch-enum`, two of the most
useful warnings in embedded code. Applying the strict set per file keeps both.

`-Wuseless-cast` is deliberately off: the engine compiles for a 64-bit host and
a 32-bit target, where `size_t` and `uint32_t` differ, so a cast that is
necessary on one is "useless" on the other.

### Reproducibility

No `__DATE__`, no `__TIME__`, no build timestamp in the binary. The commit hash
identifies the source; `dist/BUILD_METADATA.txt` records when the artifact was
packaged. `scripts/verify_reproducible.sh` does two clean builds and compares,
so the published SHA-256 identifies the source rather than the build run.

---

## 9. Decisions and their rationale

| Decision | Rationale |
|---|---|
| Architecture B: single native framebuffer in SRAM | `DISPLAY_ARCHITECTURE.md` §5. Only option with hardware precedent; budget closes with 32 KiB spare. |
| Whole-frame DMA, not vendor chunking | 925 µs re-arm slack instead of ~500 ns. `DISPLAY_ARCHITECTURE.md` §6. |
| **Production baseline: 15 MHz pixel clock, divider 5** | The fractional divider 4.6875 made the PCLK low phase alternate between 4 and 5 system cycles, compressing the data setup window. An integer divider removes the shorter one. Owner-validated as eliminating the shimmer; mechanism not independently proven. `M0F_TIMING_INVESTIGATION.md` |
| **Production baseline selected at boot, not by command** | M0 closure requires autonomous operation. The diagnostics are displaced, not removed. `firmware/main.cpp` |
| Localized dirty-region updates, not full-frame redraw | A full frame takes ~54 ms against a 16.24 ms scanout period, so sprites are absent from the framebuffer for part of every cycle. `M0F_VISUAL_INVESTIGATION.md` §3. |
| `Surface` carries a clip rectangle | Makes a region compose provably identical to the same region of a full compose — the property localized updates depend on, and the one `test_still_scene.cpp` asserts. |
| 150 MHz, not Waveshare's 240 MHz | Constraint 3. The PIO divider is exact at 150 MHz. §7. |
| Static framebuffer, not `malloc` | Cannot fail at run time; visible in the map; makes free SRAM a compile-time quantity. |
| Engine must not include SDK headers | Enables 328 host tests over the same code the board runs. §2. |
| 240×240 logical with compile-time 2× | Integer scaling has one correct answer; lets D04 assert exactness. §3. |
| Indexed assets in flash, not SRAM | Assets cost zero SRAM; palette indirection makes lighting a 32-entry operation. §4. |
| ST7701 init sequence verbatim | Panel-module-specific gamma and charge-pump values, not derivable, not testable without hardware. |
| PIO0 entirely unused | microSD is on GPIO10–15, outside the display's forced GPIO window; only PIO0 can reach it. |
| `DMA_IRQ_1` for scanout | Leaves `DMA_IRQ_0`, the SDK default, free for a future SD driver. |
| `PIO_FIFO_JOIN_TX` on the data SM | Doubles DMA slack, costs nothing — the program never uses `in`. |
| Core 1 not started | No shared state, no synchronisation, and core 0's stack keeps both scratch banks (8 KiB). Revisit when measurements justify it. |
| Core 0 stack left spanning both scratch banks | 8 KiB, in memory nothing else can use; the `report` path nests `printf` deeply. `MEMORY_BUDGET.md` derives the figure from the linker symbols. |
| Histogram percentiles, not sample buffers | 36,000 samples would cost 144 KB. Constant memory; percentiles are upper bounds so they never understate. |
| microSD write deferred to M0-F | An untested from-scratch FAT32 writer risks the owner's data for an optional diagnostic. `firmware/storage/sd_card.h`. |
| Per-source strict warnings | SDK INTERFACE sources inherit our flags. §8. |
| Custom test harness, ~150 lines | No network at build time; vendoring GoogleTest for this would be disproportionate. |
| No build timestamp | Reproducibility. §8. |

---

## 10. What M1 will add, and where

Recorded so the structure is visibly ready, without implementing anything.

| Component | Lands in | Notes |
|---|---|---|
| Dirty-rectangle tracker | `engine/` | Pure logic; host-testable |
| Tile and sprite blitter, optimised | `engine/` | 32-bit paired writes; same `Surface` interface |
| Willowbrook tilemap and art | `assets/` | 8-bit indexed, converted by `tools/` |
| Asset converter | `tools/` | PNG → indexed + palette, emitting `.rodata` tables |
| Inhabitant simulation | `engine/` | Deterministic, seeded, host-testable |
| World clock (UTC → local, DST) | `engine/` | Deliberately above the RTC driver, so the RTC always holds UTC |
| Weather and seasons | `engine/` | |
| State persistence | `firmware/storage/` | Flash sector, not microSD |
| Desktop preview | `simulator/` | Links `lumen_engine` against SDL; the two-tier rule makes this nearly free |
| Enclosure | `enclosure/` | Blocked on physical measurement — no published dimensions |

The pattern: almost everything goes in `engine/`. That is the rule working.
