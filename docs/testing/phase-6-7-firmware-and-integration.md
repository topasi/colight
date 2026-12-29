# Phases 6–7: Firmware bring-up and integration testing

Prerequisites: Phases 1–5 done, `Pins.h` verified, output hardware decided. All tests on the **bench** with test loads
first (bulbs or LED + resistor per channel), then with real lamps on a fused supply. Bike signals are simulated with
the bench supply (through the verified input circuits) or a small switch box until Phase 8.

Use `pio device monitor` with `watch on`: every button event, mode change and override start/end is logged.

## Phase 6: one feature at a time

Implement/enable and verify in this order. Don't move on until the current step passes.

| # | Feature | How to test | Pass when |
|---|---|---|---|
| 1 | Button handling | Press each button short and long; hold one through boot; hold one 10 s | Console shows one `short` per tap, one `long` at ~1.5 s with no `short` after it; held-at-boot ignored; 10 s hold reports STUCK |
| 2 | Manual halo modes | Halo short ×4, long | OFF→WHITE→AMBER→WHITE→AMBER, long → OFF; correct channels lit |
| 3 | Turn signal priority | Feed a 1.5 Hz 50% square wave (or the real flasher relay) into the left input | Left white off, left ambers follow pulses, dark in gaps, right unchanged; restore 1.5 s after the last pulse |
| 4 | Hazard sync | Both inputs from the same source | Both whites off, all ambers in sync; restores after |
| 5 | Main beam modes | Main beam short ×3, long | OFF→LOW→COMBINED→LOW, long → OFF |
| 6 | Passing override | Pull the passing input to its "pressed" state | All beams low+high while held, previous state after |
| 7 | Manual flasher | Flasher short ×3, long | Alternating ↔ simultaneous; long restores beam mode; timing matches Phase 4 measurements |
| 8 | Horn override | Set `hornFlashEnabled = true` in a bench build; tap and hold the horn input | Two synchronized low+high pulses; holding does not retrigger; cooldown works |
| 9 | Startup animation | Power-cycle; then a software or watchdog reset | Welcome effect on power-cycle only; skipped after software/watchdog/brownout reset. Note: on the classic ESP32 the EN/RST button reports as a power-on reset, so it **does** replay the effect |
| 10 | State restoration | Combine overrides, see Phase 7 | Manual modes never changed by overrides |
| 11 | Diagnostics | `status`, `config`, bench mode guards | All fields correct; bench refuses while a stock input is active; auto-exits after 60 s |

## Phase 7: integration and fault cases

| Case | Expected |
|---|---|
| WHITE halo + left signal / right signal | Signal side: white off, ambers follow; other side white |
| AMBER halo + signal | Signal side ambers follow pulses (dark in gaps); other side steady amber |
| Halo OFF + signal | Only the signal side's ambers blink |
| Signal gaps | Never restores the manual halo between pulses |
| Signal cancelled | Manual halo returns ~1.5 s after the last pulse |
| Hazard while WHITE | All whites off, all ambers in sync |
| Hazard during ignition animation | Hazard wins immediately on both sides |
| Passing during flasher | Steady low+high while held; flasher resumes after |
| Horn during manual beam | Two pulses, then back to the beam mode |
| Horn + passing together | Passing wins; no horn burst after passing is released |
| Ignition off/on during active lighting | Everything off; on again: modes OFF, brightness 100%, welcome effect plays |
| Stuck button | One long-press action at most, then STUCK, ignored until released |
| Short/long boundary | 1.4 s hold = short, 1.6 s hold = long |
| Unexpected ESP32 reset (watchdog, software, brownout) | Outputs go off, restart quietly, no welcome effect |
| Loss of controller power | Lamps off; **bike's own turn signals, horn, passing, headlight all still work** |
| Controller disconnected from bike signals | Bike functions unaffected |
| Output driver failure (relay stuck / driver open) | Note the failure mode; decide if detection is needed (smart high-side switches report faults; relays can't) |
| Supply sag to 9 V, 8 V, 7 V, 6 V (bench supply) | Note the voltage at which it resets; feeds Phase 8 power design |
