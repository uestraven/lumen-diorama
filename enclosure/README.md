# enclosure/ — placeholder

**Empty by design. Nothing here until M6, and M6 is blocked.**

## Why it is blocked

**The board's dimensions are not published in any usable form.** Waveshare
provide a dimensions *image* on the wiki; there is no DXF, no STEP, no
dimensioned drawing, and mounting-hole positions and board thickness are not
published at all.

A guessed dimension produces an enclosure that does not fit, and a 3D print is
only cheap if you print it once.

Tracked as risk **R7** in `docs/RISKS.md`.

## How to unblock it

Either:

1. **Physically measure the owner's board.** Callipers for the outline,
   thickness and hole positions; a photograph of the back on graph paper as a
   cross-check. Record the measurements here, with who measured and when.
2. **Ask Waveshare support for a mechanical drawing.** They respond within 1–2
   working days per their wiki.

The one dimension that *is* known: the display active area is 53.28 × 53.28 mm,
derived from the published pixel pitch (0.111 mm) times the resolution (480).
That agrees exactly, so it is reliable.

## Planned, once unblocked

- 3D-printable, no supports where avoidable.
- Houses the board, manages the USB-C cable exit, presents the panel at a
  sensible desk viewing angle.
- Ventilation **if** physical test P17 shows the board runs warm.
- A satisfying object in its own right. The product is an ornament, not a
  prototype in a box.

See `docs/PROJECT_PLAN.md` (M6).
