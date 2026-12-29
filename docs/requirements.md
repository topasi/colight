# Requirements

Confirmed functional requirements. Electrical facts are **not** here; they live in [hardware.md](hardware.md) with
their verification status. Ids are stable: reference them from code reviews, tests and decisions.

Status: **C** = confirmed by owner · **P** = provisional value, to be tuned from measurements.

## General

| Id | Requirement | Status |
|---|---|---|
| REQ-G1 | One ESP32 controller replaces both original CoLight controllers and drives all four lamps. | C |
| REQ-G2 | Factory motorcycle functions (turn signals, hazards, horn, passing, headlight) keep working if the ESP32 fails, is unpowered or is removed. | C |
| REQ-G3 | The physical switch and stock controls work without any phone app. | C |
| REQ-G4 | Minimise extra hardware: under-seat space is limited. | C |
| REQ-G5 | Every manual mode starts OFF at each ignition-on. Brightness starts at 100%. | C |
| REQ-G6 | Temporary overrides never change the saved manual modes; when they end, outputs return to the latest manual state. | C |
| REQ-G7 | Stale events are never queued (no horn or animation firing after its cause has passed). | C |

## Buttons (V1: original CoLight 3-button switch; later: 2 × Spirit Beast L2)

| Id | Requirement | Status |
|---|---|---|
| REQ-B1 | Logical buttons: Main beam, Flasher, Halo, Dimmer (Dimmer has no physical button in V1). | C |
| REQ-B2 | Short and long press. Long press = held 1500 ms; fires once while held. A long press never also produces a short press. | C (1500 ms) |
| REQ-B3 | Debounced inputs. | C, debounce value P (30 ms) |
| REQ-B4 | Switch wiring is isolated behind an input abstraction so changing switches does not touch lighting logic. | C |
| REQ-B5 | A button held at power-up, or held abnormally long (stuck / water ingress), is ignored until released. | C (added safety behaviour) |

## Halo (REQ-H)

| Id | Requirement | Status |
|---|---|---|
| REQ-H1 | Cycle OFF → WHITE → AMBER → WHITE → AMBER … on short press. | C |
| REQ-H2 | WHITE: both 4.5" white halos on, all amber off. AMBER: whites off, all four amber halos on. | C |
| REQ-H3 | Long press from any mode → OFF. | C |

## Main beam (REQ-M)

| Id | Requirement | Status |
|---|---|---|
| REQ-M1 | Cycle OFF → LOW → COMBINED (low+high) → LOW → COMBINED … on short press, on both lamp pairs. | C |
| REQ-M2 | Long press → OFF. | C |
| REQ-M3 | Independent low/high control must be verified electrically before lamps are connected to the controller. | C |

## Flasher (REQ-F)

| Id | Requirement | Status |
|---|---|---|
| REQ-F1 | Cycle OFF → ALTERNATING → SIMULTANEOUS → ALTERNATING … on short press. | C |
| REQ-F2 | Alternating: left 4.5" + left 3.5" flash together, stop; then right pair, stop; repeat. Simultaneous: all four together. | C |
| REQ-F3 | Long press stops the flasher and restores the saved manual beam mode. | C |
| REQ-F4 | Flash speed, pulse duration, pulse count and gaps configurable. Both sides synchronised. | C, values P |
| REQ-F5 | Pressing Main beam while the flasher runs changes the saved beam mode, which shows when the flasher stops. | Decision D-005 |
| REQ-F6 | Rapid flashing is for private areas and bench testing only. | C |

## Passing light override (REQ-P)

| Id | Requirement | Status |
|---|---|---|
| REQ-P1 | Stock passing input is active-low (0 V = pressed, 12 V = released); firmware sees it as logical "pressed". | C (to be confirmed by measurement) |
| REQ-P2 | While pressed: low+high on all four lamps, overriding horn effect, flasher and manual beam. | C |
| REQ-P3 | On release: restore the underlying state (flasher if running, else manual beam). | C |
| REQ-P4 | Passing cancels a running horn effect; horn presses during passing are dropped, not queued. | Decision D-006 |

## Horn override (REQ-N)

| Id | Requirement | Status |
|---|---|---|
| REQ-N1 | Horn press → low+high of all four lamps flash simultaneously (never high only, never alternating). | C |
| REQ-N2 | Default: two short synchronised pulses. Timing, pulse count, retrigger behaviour configurable. | C, values P |
| REQ-N3 | Holding the horn does not retrigger. Cooldown after each effect. | C |
| REQ-N4 | Disabled by default (`hornFlashEnabled = false`); private-area/bench feature. | C |
| REQ-N5 | Horn input is detection only. The factory horn keeps working independently. | C |

## Turn signals and hazards (REQ-T), critical

| Id | Requirement | Status |
|---|---|---|
| REQ-T1 | Left signal active: left 4.5" white OFF, left 4.5" and left 3.5" amber follow the stock pulses; right side keeps the manual halo mode. Right signal: mirror image. | C |
| REQ-T2 | Hazard: both whites OFF, all four ambers blink in sync with the stock hazards. | C |
| REQ-T3 | In the dark gaps between pulses, that side's white and amber stay OFF; the manual mode is not restored between pulses. | C |
| REQ-T4 | Restore the manual halo mode only after a retriggerable, non-blocking timeout after the last pulse. | C, 1500 ms P |
| REQ-T5 | Works whatever the manual halo mode is (WHITE, AMBER or OFF). | C |

## Ignition welcome effect (REQ-S)

| Id | Requirement | Status |
|---|---|---|
| REQ-S1 | Short, configurable white-halo effect at ignition-on, then halos return to the manual state (OFF). | C |
| REQ-S2 | Never flashes the beams; never imitates emergency lighting. | C |
| REQ-S3 | V1 default: synchronised white on both 4.5" lamps, then off. Alternative: left-to-right. Fade only if future dimming hardware allows. | C |
| REQ-S4 | Stock overrides (turn/hazard) take priority immediately. A halo button press cancels the effect. | C |
| REQ-S5 | Can be disabled. Does not replay after an unexpected reset (brownout/watchdog). | Decision D-007 |
| REQ-S6 | Circular animation only if Phase 5 proves the lamp generates it internally. | C |

## Dimming, future (REQ-D)

| Id | Requirement | Status |
|---|---|---|
| REQ-D1 | Levels 40% / 70% / 100%. Dimmer short press: L1 → L2 → L3 → L1 … starting from 100% at ignition. | C |
| REQ-D2 | Never fully off. Resets to 100% at every ignition-on. | C |
| REQ-D3 | Not implemented electrically in V1. No PWM through mechanical relays. | C |
| REQ-D4 | Requires verification that both lamp models accept compatible dimming. | C |

## Priority (REQ-PR)

| Id | Requirement | Status |
|---|---|---|
| REQ-PR1 | Halo (per side): turn signal/hazard > manual halo > welcome effect. | C |
| REQ-PR2 | Beams: passing > horn effect > manual flasher > manual beam. | C |
| REQ-PR3 | Halo and beam arbitration are independent: passing and a turn signal can be active together. | C |

## Firmware quality (REQ-Q)

Non-blocking loop; finite state machines; rollover-safe timing; centralised config and pin map; configurable input
and output polarity; hardware watchdog; safe startup (outputs OFF first); brownout reporting; serial diagnostics;
host-testable logic; output abstraction ready for MOSFET drivers; guarded bench test mode that is compiled out of
road firmware and refuses to run while stock controls are active.

## Future (not V1)

The BLE link for modes and brightness exists ([bluetooth.md](bluetooth.md)). Still future: app access to timings, live I/O, firmware version, authorised
output testing, restore defaults; authenticated OTA updates. The firmware keeps `LightingConfig` and `EngineStatus` as
the data the app will read and write.
