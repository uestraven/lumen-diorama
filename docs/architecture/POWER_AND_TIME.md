# Power and Date/Time Architecture

**Owner decision, recorded 2026-12-03. Nothing here is implemented during M0.**

This is the decision record for how LUMEN is powered and how it knows what time
it is. Both questions became live during M0-F: the RTC reported
`OSCILLATOR_STOPPED`, retention was then physically tested and failed, and the
project had to decide whether that is a hardware gap to close or a software
problem to solve.

The answer is: **mostly software, with battery operation evaluated later.**

---

## 1. The decisions

| # | Decision |
|---|---|
| 1 | **Continuous USB power is the primary development configuration.** |
| 2 | **Rechargeable battery operation will be evaluated during M7** — a new milestone. |
| 3 | **RTC backup hardware is optional**, provided a reliable date/time configuration mechanism exists. |
| 4 | **RTC retention across power loss failed physical validation and is explicitly deferred for M0.** It is deferred, not passed. |
| 5 | On startup the firmware **must determine whether the RTC holds trustworthy time.** |
| 6 | If the time is valid, **resume normal time-synchronised operation.** |
| 7 | If the time is invalid, **offer a date/time configuration mechanism.** |
| 8 | **Fallback daytime operation without real-world synchronisation** is allowed until valid time is supplied. |
| 9 | **Never present a flash-persisted timestamp as trustworthy current time** after an unknown power interruption. |
| 10 | **Store time internally in UTC.** |
| 11 | **Persist the local time-zone configuration and owner preferences.** |
| 12 | **Retain USB serial configuration for development.** |
| 13 | **Evaluate a desktop configuration utility and physical enclosure controls** for production. |
| 14 | **Do not assume touch-screen capability.** |
| 15 | **Verify battery, charging and power-path specifications** before selecting any additional hardware. |
| 16 | **Normal diorama operation stays free of menus and configuration overlays.** |

---

## 2. Power

### Now, and through M6: continuous USB-C

Unchanged from the original constraints. Every measurement, every soak and every
acceptance test assumes it. The product requirement that the owner's only
interaction is to supply power is satisfied by a cable.

### M7: evaluate rechargeable battery operation

A new milestone, after the enclosure, because an enclosure that has to house a
cell is a different enclosure. M7 is an **evaluation**, and its first output is a
decision about whether to proceed at all.

Before any hardware is selected, decision 15 requires verifying:

| To verify | Why it is not already known |
|---|---|
| Battery connector pinout and polarity | The schematic shows a connector; the mating cell is not specified |
| Charger part behaviour and charge current | `CS8501` is identified in the hardware audit, its programmed current is not |
| Power-path behaviour: does the board run from USB while charging, or from the cell? | Determines whether a brownout is possible at plug-in |
| Battery voltage monitoring | **Discrepancy D4 is unresolved**: the vendor BSP says the battery ADC is GPIO41, the schematic labels GPIO41 as `IMU_INT1`. One of them is wrong and nobody has measured which |
| Chemistry, capacity, physical size | Determines runtime and enclosure volume |
| Thermal behaviour under charge in an enclosed case | An ornament that gets warm in a sealed box is a different problem |
| Safety: protection circuit, charge termination, over-discharge | A lithium cell in a desk ornament that runs unattended for weeks |

**A conflict to resolve before M7 starts.** Constraint 6 says *do not modify
charging circuitry or battery configuration*. Evaluating battery operation means
engaging with exactly that circuit. Reading specifications, measuring voltages
and connecting a cell to the connector the board already provides are all
compatible with constraint 6; **modifying** the charging circuit is not. If M7
concludes that a modification is needed, that needs the owner to relax
constraint 6 explicitly — it is not a judgement call for whoever is implementing.

### What battery operation would incidentally fix

If the board runs from a cell, the 3V3 rail stays up when USB is unplugged, so
the RTC keeps counting. **"Power loss" then means "the battery went flat"**,
which is a rarer and more predictable event than unplugging a cable.

That does not make the time problem go away — a flat battery still loses the
clock — but it changes its frequency from *every time the owner moves the
ornament* to *every few weeks or months*. The software rules in §3 are required
either way, which is why they do not wait for M7.

---

## 3. Date and time

### The startup decision, stated as a tree

```
boot
 │
 ├── RTC absent or registers unreadable ────────────┐
 ├── RTC oscillator-stop flag set ─────────────────┤
 ├── RTC time outside a sane range ────────────────┤
 │                                                  │
 │                                          TIME IS NOT TRUSTWORTHY
 │                                                  │
 │                                      ┌───────────┴───────────┐
 │                                      │                       │
 │                           run the diorama in         make a configuration
 │                           FALLBACK DAYTIME           mechanism AVAILABLE
 │                           operation, with no         (serial now; see §4)
 │                           real-world sync            no menu, no overlay
 │                                      │                       │
 │                                      └───────────┬───────────┘
 │                                                  │
 │                                      owner supplies valid time
 │                                                  │
 └── RTC time valid ───────────────────→ NORMAL TIME-SYNCHRONISED OPERATION
                                                    ▲
                                                    └── (resumes immediately,
                                                        no restart required)
```

Three properties of that tree matter more than the tree itself:

**Nothing ever requires attention.** An invalid clock produces a *working
diorama in daytime*, not an error, not a prompt, not a blank screen. The product
rule — "nothing may ever require attention" — is preserved exactly. The owner
who never sets the clock gets a village that is always in the afternoon, which
is a limitation, not a fault.

**Trustworthiness is a firmware decision, not the owner's.** The firmware
already distinguishes `VALID`, `OSCILLATOR_STOPPED`, `INVALID_REGISTERS` and
`ABSENT`, and `rtc_set` verifies the oscillator-stop flag actually cleared. That
machinery exists and is host-tested; M1+ consumes it rather than re-deciding it.

**Valid time is adopted without a restart.** Setting the clock mid-run must
transition the diorama into synchronised operation, not require a power cycle.

### Decision 9, and why it overrules my earlier recommendation

The M0 closure candidate recommended **flash-persisted time** as the default
answer to a lost clock. **The owner has overruled that**, and the rule is now:
never present a flash-persisted timestamp as trustworthy current time after an
unknown power interruption.

The owner is right, and the reason is worth writing down. A persisted timestamp
records when the firmware last wrote it. After an interruption of *unknown
length* it is a **lower bound** on the current time and nothing more — the
outage could have been four seconds or four months. Presenting it as the current
time means the diorama confidently shows midnight at lunchtime, which is worse
than showing an unsynchronised afternoon, because the owner has no way to tell
that it is wrong.

**What a persisted timestamp may still legitimately be used for**, since the
rule forbids one specific use rather than the data:

| Permitted | Why it is sound |
|---|---|
| A monotonic floor, to reject a supplied time earlier than the last known one | Guards against a mistyped year |
| Ordering world-state events across a power cycle | "After the last save" is true regardless of the gap |
| Computing elapsed-time *lower bounds* for slow processes (season, growth) | Explicitly a minimum, never presented as a date |
| Diagnostics: "last seen running at ..." | Labelled as history, not as now |

Any use that answers "what time is it now?" is excluded.

### UTC internally, local at the edge

Decision 10 formalises what the RTC driver already assumes: **the RTC holds UTC
and nothing else.** Time-zone offset and DST are applied above the driver, at
the point where the diorama asks "what hour is it locally?".

This is not a style preference. A clock that stores local time breaks twice a
year, stores an ambiguous hour every autumn, and cannot be compared against
itself across a time-zone change. The existing `engine/` calendar and RTC codec
are already UTC-only and host-tested; this decision says they stay that way.

### Persisted configuration

Decision 11: the time-zone configuration and owner preferences persist across
power cycles. Note what this does and does not include:

| Persisted | Not persisted |
|---|---|
| Time-zone offset and DST rule | The current time (decision 9) |
| Owner preferences (brightness, pacing, whatever M4 exposes) | Anything that would make the diorama's behaviour unreproducible |

The storage is the flash sector already planned for M5 world state, not the
microSD card, which is not assumed to exist.

---

## 4. The configuration mechanism

### The tension, resolved

Decision 7 says offer a configuration mechanism. Decision 16 says normal
operation stays free of menus and overlays. Those are compatible, and the
resolution is the whole design:

> **"Offer" means available, not presented.** The diorama never draws a menu, an
> overlay, a prompt or a settings screen — not when the clock is unset, not
> ever. The configuration mechanism lives *beside* the diorama, and the owner
> reaches for it when they want it.

A diorama that shows a configuration screen has stopped being a world the owner
observes. That is the one thing this project is about.

### Mechanisms, by horizon

| Horizon | Mechanism | Status |
|---|---|---|
| Now, and permanently for development | **USB serial** — `rtc set YYYY-MM-DDTHH:MM:SSZ` | Implemented, host-tested, read-back verified. Decision 12 retains it. |
| Production candidate | **Desktop configuration utility** | To evaluate. A small host-side tool that finds the board on USB CDC and sets the clock, so the owner never meets a terminal. |
| Production candidate | **Physical enclosure controls** | To evaluate in M6/M7. A button or two on the case. Attractive because it needs no computer at all; costly because it means enclosure design, debouncing, and a way to express a date without a screen. |

**Decision 14: no touch.** The target is the non-touch board. Any mechanism that
assumes a touchscreen is excluded by hardware, not by preference.

### Revision to the project plan

`PROJECT_PLAN.md` previously listed "a configuration UI" under *what is not
planned*, with the reasoning that anything configurable is a decision we failed
to make. **That row is now wrong and has been revised.** The distinction it
missed: real-world time is not a decision the firmware can make — it is
information only the outside world has. Supplying it is not configuration in the
sense that row was rejecting.

What remains rejected: configuration of anything the firmware could decide for
itself, and any mechanism that intrudes on normal operation.

---

## 5. What this changes for M0

| | |
|---|---|
| RTC retention | **Explicitly deferred.** Physically tested, failed, deferred by owner decision. Not passed, not a blocker, not a firmware defect. |
| Everything else in M0 | Unchanged. The remaining acceptance items stand. |
| Implementation | **None.** No battery support, no configuration interface, no startup time-decision logic during M0. |

The firmware already does the part M0 needs: it distinguishes trustworthy time
from untrustworthy time and refuses to present the latter as valid. Decisions
5–9 describe what M1 and M4 build on top of that, and the audit in
`M0_CLOSURE_CANDIDATE.md` §6 confirms no firmware defect is involved.

---

## 6. Open questions

Recorded so they are not rediscovered later.

| # | Question | Owner |
|---|---|---|
| 1 | Does constraint 6 permit M7 to modify the charging circuit, or only to evaluate it? | Owner, before M7 starts |
| 2 | Is the battery ADC on GPIO41 or elsewhere? Discrepancy D4, unresolved since M0-B | M7 |
| 3 | Desktop utility, enclosure controls, or both? | M6/M7, after the enclosure exists |
| 4 | How is a date expressed through two buttons without a configuration screen? | M7, if enclosure controls are chosen |
| 5 | What does the diorama do during fallback daytime operation — a fixed hour, or a slow cycle with no claim about the real world? | M4 |
| 6 | Should a fitted cell on `BAT1` be treated as an accuracy upgrade or ignored entirely? | M4 |
| 7 | Is a backup cell on `BAT1` fed from the main battery when one is fitted? | M7, from the schematic |
