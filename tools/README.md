# tools/ — placeholder

**Empty by design. Nothing here until M1.**

Planned: the asset pipeline.

- **Image converter** — indexed PNG → 8-bit index data plus an RGB565 palette,
  emitted as C++ tables destined for `.rodata`. Must verify that every index is
  within the palette and that transparency uses index 0, since both are
  invariants the blitter relies on (and that `tests/test_scene.cpp` already
  asserts for the diagnostic assets).
- **Palette tool** — build and validate the shared palette; report any image
  that needs a colour the palette lacks.
- **Tilemap editor or importer** — probably Tiled's JSON export.
- **Asset budget reporter** — flash cost per asset, so art decisions can be made
  with the numbers visible.

Build-time tools, not runtime dependencies. Python 3 is already a required
dependency (`scripts/check_memory.py`), so these will be Python unless there is
a reason otherwise.

See `docs/PROJECT_PLAN.md` (M1, M2) and `docs/TOOLCHAIN.md` §8 on adding
dependencies.
