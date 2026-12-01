# assets/ — placeholder

**Empty by design. Nothing here until M2.**

Planned: original SNES-inspired pixel art for Willowbrook at 240×240 logical
resolution — terrain, water, paths, cottages, the mill, the well, the market,
trees, villagers, weather overlays.

Format: 8-bit indexed PNG with a constrained shared palette, converted by a tool
in `tools/` into flash-resident C++ tables. Assets must stay in flash: there is
no SRAM for them (the framebuffer uses 450 KiB of 512 KiB), and flash is 0.45%
used, so there is room for roughly two hundred times the current content.

The palette discipline matters more than it sounds. A constrained shared palette
is what makes pixel art read as a single coherent world rather than a collection
of unrelated sprites — and it is what makes the day/night lighting transition a
32-entry operation instead of a 57,600-pixel one.

**M0's diagnostic assets are not here.** They are procedurally generated at
compile time in `engine/include/lumen/diag_assets.h` and are deliberately crude
geometric placeholders, not artwork.

See `docs/PROJECT_PLAN.md` (M2).
