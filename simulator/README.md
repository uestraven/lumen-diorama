# simulator/ — placeholder

**Empty by design. Nothing here until M1.**

Planned: a desktop preview that links `lumen_engine` against SDL and renders the
same scenes the board does, pixel-identically.

This is nearly free to build because of the two-tier source rule: `engine/`
contains no Pico SDK headers, so the entire rendering and simulation stack
already compiles for a host — the host tests do exactly that. The simulator only
needs to supply a window and a 480×480 `Surface`.

It will pay for itself immediately in art iteration speed: editing a tile and
seeing the result should not require a 30-second flash cycle.

See `docs/PROJECT_PLAN.md` (M1) and `docs/architecture/ARCHITECTURE.md` §10.
