# Memory Budget

**Derived from build output, not estimated.** Regenerate with:

```bash
scripts/check_memory.py          # human-readable
scripts/check_memory.py --json   # machine-readable
scripts/report_size.sh           # sections + budget + checksums
```

Figures below are from the M0 diagnostic firmware,
`lumen_m0_diagnostics`, Release build, Pico SDK 2.3.1, arm-none-eabi-gcc
14.2.1, commit recorded in `dist/BUILD_METADATA.txt`.

Every number is labelled:
**[STATIC]** from the linked image · **[RESERVED]** linker-reserved region ·
**[RUNTIME]** measurable only on hardware · **[ESTIMATE]** projection.

---

## 1. The hardware

**[FACT]** RP2350 datasheet §2.2.

| Region | Address | Size | Notes |
|---|---|---|---|
| SRAM0–3 | `0x20000000` | 256 KiB | word-striped across 4 banks |
| SRAM4–7 | `0x20040000` | 256 KiB | word-striped across 4 banks |
| SRAM8 | `0x20080000` | 4 KiB | not striped → `SCRATCH_X` → core 1 stack |
| SRAM9 | `0x20081000` | 4 KiB | not striped → `SCRATCH_Y` → core 0 stack |
| **Total** | | **520 KiB** | |

The SDK's linker script presents SRAM0–7 as one 512 KiB `RAM` region. The
framebuffer must live there. **The two 4 KiB banks hold the stacks and therefore
do not compete with it** — a useful 8 KiB that is easy to overlook.

Flash: 16 MB external QSPI, XIP at `0x10000000`.

---

## 2. Flash

**[STATIC]**

| Section | Bytes | KiB |
|---|---|---|
| `.text` | 56,960 | 55.6 |
| `.rodata` | 19,056 | 18.6 |
| `.binary_info` | 32 | 0.0 |
| `.ARM.exidx` | 8 | 0.0 |
| **Total** | **78,148** | **74.4** |

**Utilisation: 0.47% of 16 MB. 15.93 MiB free.**

Flash is not a constraint and will not become one. For scale, the entire
projected Willowbrook asset set — tilesets, all character sprites at four
frames, buildings, weather overlays — would be a few hundred kilobytes as 8-bit
indexed data. There is room for roughly two hundred times the current image.

Assets already in flash, costing **zero SRAM**:

| Asset | Bytes | Where |
|---|---|---|
| Diagnostic tiles, 8 types × 16×16 × 8 bpp | 2,048 | `.rodata`, `assets::kTiles` |
| Diagnostic sprites, 4 variants × 4 frames × 16×24 × 8 bpp | 6,144 | `.rodata`, `assets::kSprites` |
| Palette, 32 × RGB565 | 64 | `.rodata`, `assets::kPalette` |
| 5×7 font, 43 glyphs | ~301 | `.rodata`, `font.cpp` |

This is the Architecture B asset model working as designed: `constexpr`
generation materialises the pixel data at compile time into `.rodata`, which
stays in flash and is read directly by the blitter.

---

## 3. SRAM: static allocations

**[STATIC]** — main striped region, 512 KiB at `0x20000000`.

| Section | Bytes | KiB |
|---|---|---|
| `.bss` | 464,920 | 454.0 |
| `.data` | 7,704 | 7.5 |
| `.heap` (reserved minimum) | 2,048 | 2.0 |
| `.ram_vector_table` | 272 | 0.3 |
| **Total static** | **474,944** | **463.8** |
| **Free** | **49,344** | **48.2** |

**Utilisation: 90.59%.**

### Largest statically allocated objects

| Bytes | Symbol | What |
|---|---|---|
| 460,800 | `lumen::fb::g_lumen_framebuffer` | The framebuffer |
| 1,048 | `lumen::diag::g_render_stats` | 256-bucket frame-time histogram |
| 1,024 | `hw_endpoints` | TinyUSB endpoint state |
| 384 | `default_alarm_pool_entries` | SDK timer pool |
| 312 | `__sf` | newlib stdio FILE structures |
| 272 | `ram_vector_table` | relocated interrupt vectors |
| 200 | `_cdcd_itf` | TinyUSB CDC interface state |
| 192 | `_usbd_qdef_buf` | TinyUSB descriptor buffer |
| 128 | `_cdcd_epbuf` | TinyUSB CDC endpoint buffer |
| 104 | `lumen::diag::g_reader` | Serial line buffer (96 B + state) |
| 84 | `_usbd_dev` | TinyUSB device state |
| 64 | `_ctrl_epbuf` | TinyUSB control endpoint buffer |

### Breakdown by owner

| Owner | Bytes | KiB |
|---|---|---|
| Framebuffer | 460,800 | 450.0 |
| USB stack (TinyUSB + stdio_usb) | ≈ 1,700 | 1.7 |
| Benchmark histogram | 1,048 | 1.0 |
| newlib stdio | ≈ 400 | 0.4 |
| SDK (timers, vectors, spinlocks) | ≈ 700 | 0.7 |
| LUMEN diagnostics (scene, sequencer, console, SD state) | ≈ 400 | 0.4 |
| Reserved minimum heap | 2,048 | 2.0 |
| `.data` initialised, incl. newlib tables | 7,704 | 7.5 |
| **Total** | **474,944** | **463.8** |

**Everything other than the framebuffer is 14,144 bytes (13.8 KiB).** The
framebuffer is 97.0% of static SRAM use, which is the expected shape for
Architecture B and is the single fact the whole architecture turns on.

---

## 4. SRAM: stacks

**[RESERVED]** — non-striped banks, outside the 512 KiB above.

| Stack | Region | Address | Reserved | Measured high water |
|---|---|---|---|---|
| Core 0 | `SCRATCH_Y` | `0x20081000` | 4,096 B | **[RUNTIME]** `memory` command |
| Core 1 | `SCRATCH_X` | `0x20080000` | 4,096 B | **UNAVAILABLE** — core 1 not started in M0 |

The SDK default is `PICO_STACK_SIZE = 0x800` (2 KiB). LUMEN raises it to
**4 KiB** to fill the whole `SCRATCH_Y` bank. That bank cannot be used for
anything else and does not compete with the framebuffer, so leaving half of it
idle buys nothing — while the deepest path in the firmware (the consolidated
`report` command, which nests newlib `printf` under several report functions) is
exactly the kind of call chain that makes 2 KiB uncomfortable. Rationale is
recorded at the definition in `firmware/CMakeLists.txt`.

### How the high-water mark is measured

`hal::stack_paint()` runs as the first statement of `main()` and fills the unused
part of the stack with `0xC0FFEE5A`. `hal::core0_stack_used_bytes()` scans
upward for the first word that no longer matches.

**This is a lower bound, and the firmware says so.** A routine that happened to
write exactly the paint value would be invisible. The pattern is chosen to make
that implausible: not a valid pointer, not a small integer, not a repeated byte.

Core 1 usage is reported as **UNAVAILABLE** rather than 0, because core 1 is
never started — "0 bytes used" would imply we had measured it.

---

## 5. SRAM: runtime heap

**[RUNTIME]** — reported by the `memory` serial command.

The heap occupies the gap between the end of `.bss` and the top of RAM, so its
*maximum* extent is the 49,344 free bytes above. The `.heap` section reserves a
2,048-byte minimum; growth beyond that is via `sbrk`.

| Metric | Source | Perturbing? |
|---|---|---|
| Heap region size | `__HeapLimit − __end__`, linker symbols | No |
| Heap used | `sbrk(0) − __end__` | No |
| Heap free | region − used | No |
| Largest allocatable block | binary search on `malloc`, **`memory probe` only** | **Yes — see below** |

### The largest-allocatable-block measurement perturbs the heap

**A defect found in the pre-validation review.** The probe binary-searches with
`malloc`/`free`, and **newlib's `free()` does not return address space to the
system — `sbrk` never retreats.** Probing therefore advances the heap break
permanently to roughly the largest size that succeeded, so every later
`heap used`/`heap free` reading reflects it.

The original implementation called the probe from the routine `memory` and
`report` output. The consequence would have been severe for exactly the
measurement physical test P09 asks for: running `memory` once would have made
the heap look nearly exhausted from then on, and the before/after comparison
over the 30-minute soak would have shown what looked like a catastrophic leak
that was entirely an artifact of measuring.

**Fixed.** The probe is now reachable only through an explicit `memory probe`
command, which prints a warning and reports the heap break before and after so
the perturbation is visible rather than silent. The routine `memory` report says
`not probed` for that field. The validation guide instructs the owner to run
`memory probe`, if at all, only after recording the P09 figures and finishing
the soak test.

This is why "if safely measurable" is the right qualifier for this metric: it is
measurable, but not for free, and not without saying so.

**Expected consumers:** newlib's stdio buffers on first `printf`, and the
4 KiB storage-test scratch *if* the microSD read/write test is ever run (it is
deferred in M0, and the allocation is transient).

LUMEN does not allocate dynamically after initialisation. The framebuffer is
static precisely so that the one allocation that must not fail cannot.

`largest_free_block_bytes()` is deliberately not called from the benchmark loop:
it allocates and frees repeatedly, which would perturb the measurement it sits
next to.

---

## 6. Budget summary and the safety margin

| | Bytes | KiB |
|---|---|---|
| Main striped SRAM | 524,288 | 512.0 |
| Static allocations **[STATIC]** | 474,944 | 463.8 |
| **Free** | **49,344** | **48.2** |
| Required safety margin | 16,384 | 16.0 |
| **Uncommitted after the margin** | **32,960** | **32.2** |

Plus, outside this region: 4 KiB core 0 stack and 4 KiB core 1 stack reserved in
their own banks.

**The provisional 16 KiB minimum uncommitted SRAM requirement is satisfied with
32.2 KiB to spare.** `scripts/check_memory.py` enforces it and exits non-zero if
a future change breaks it, so this fails at build time rather than at flash
time.

---

## 7. Theoretical versus observed

The brief asks that these be distinguished, and the difference is instructive.

| Quantity | Theoretical | Observed | Difference |
|---|---|---|---|
| Total SRAM | 520 KiB | 520 KiB | — |
| Usable for the framebuffer | 520 − 70 = 450 KiB "remaining 70 KiB" | 512 KiB region, 62 KiB left after the framebuffer | The brief's 70 KiB counts all 520 KiB; the framebuffer can only use the 512 KiB striped region, so the real figure is **62 KiB**, with 8 KiB available only as stacks |
| Framebuffer | 460,800 B | 460,800 B | exact |
| Everything else | unknown in advance | 14,144 B | — |
| Free | ~70 KiB optimistic | 49,344 B | 8 KiB of the difference is the scratch banks; the rest is `.data`, the USB stack and the reserved heap |

The 8 KiB point is the one worth remembering: **70 KiB was never available as
one block.** 62 KiB is, of which 48.2 KiB survives the firmware.

---

## 8. Projection for M1 and beyond

**[ESTIMATE]** — a design projection, not a measurement.

| Item | Estimate |
|---|---|
| 10 inhabitants × 128 B (routines, needs, pathfinding, animation) | 1,280 B |
| Tilemap, 3 layers × 15×15 | 675 B |
| Dirty-rectangle list, 64 × 16 B | 1,024 B |
| Weather particles, 64 × 16 B | 1,024 B |
| Travellers and wildlife, 8 entities | 1,024 B |
| World clock, calendar, season, event state | 256 B |
| Persistence staging (one flash sector) | 4,096 B |
| Lighting palette sets, 8 × 64 B | 512 B |
| Asset decode scratch | 2,048 B |
| Pathfinding working set (15×15 A*) | 2,048 B |
| **Subtotal** | **≈ 14,000 B** |
| Contingency, 50% | 7,000 B |
| **Projected total** | **≈ 21,000 B** |

Against 32,960 B uncommitted: **≈ 12 KiB spare on top of the 16 KiB margin.**

**Conclusion: the projected memory budget supports the planned simulation.**

What would change that answer:
- A second framebuffer (impossible — 900 KiB).
- Caching decompressed assets in SRAM rather than reading indexed data from
  flash (avoidable by design).
- A pathfinding or AI approach with a working set measured in tens of kilobytes.
- `.data`/`.bss` growth from libraries added later.

What to do if it happens: Architecture C, which frees ~390 KiB at the cost of a
hard-real-time per-line deadline. Fully analysed in
`DISPLAY_ARCHITECTURE.md` §8 so that the fallback is a plan rather than a hope.

---

## 9. Pending measurements

Until the owner runs physical validation, these are unknown:

| Measurement | How | Test |
|---|---|---|
| Runtime heap high water | `memory` command | **P09** |
| Core 0 stack high water | `memory` command | **P09** |
| Largest allocatable block | `memory` command | **P09** |
| Heap growth over 30 minutes | `memory` before and after the soak | **P17** |
| Core 1 stack use | n/a — not started in M0 | — |

**If the runtime figures differ materially from §3's link-time figures**, §3 is
wrong about something and the architecture decision must be revisited before M1.
That is what P09 is for.
