# Phase 4: Original CoLight controller reverse engineering

Goal: learn exactly what the original controllers put on each lamp wire in every mode, and how much current each
lamp draws. This answers the biggest open question (hardware.md U1): **how low, high, combined, flash and brightness
are selected on a lamp that has only one "main beam" wire.**

Keep both original controllers working and unmodified throughout.

## 4.0 Setup

- Power: a **12–13 V supply that can deliver the lamps' current**. A bench supply limited to 5 A may not run a lamp
  on high beam; a charged battery through a **fuse sized ~1.5× the expected current** (start at 10 A) works. Use a
  supply with current limit for the first power-up of each lamp.
- One controller, one lamp pair at a time, on the bench, lamps aimed away from eyes (they are very bright; cover the
  lenses with a cloth or point them at a wall).
- Back-probe the lamp connector **from behind** with the lamp connected (we measure what the lamp receives).
- Reference: the lamp's black wire (verify with continuity that it is ground/negative at the controller).

## 4.1 Multimeter survey: each wire, each mode

For each mode below, read DC voltage on red, green, white and yellow vs black. If your meter has AC volts, Hz and duty,
record those too. A non-zero AC reading or a Hz value on a "DC" wire means pulses/PWM.

Modes: OFF · Low · High · Combined · White halo · Amber halo · Flasher 1 · Flasher 2 · each dimmer level (4.5" only).
Also note what happens at each transition: does the lamp briefly go dark (power-cycle counting)?

## 4.2 Oscilloscope capture of the green wire (and white/yellow)

1. Scope ground on lamp black; probe on green; 5 V/div, 1 ms/div, auto.
2. Capture steady states: Low, High, Combined, each dimmer level.
3. Capture transitions with single-shot triggering: Low→Combined, Combined→Low, OFF→Low, each dimmer step.
4. Look for: steady DC (simple on/off), PWM (record frequency and duty per mode), short pulse trains at mode changes
   (count them), dropouts (power-cycle counting), or a serial-looking burst (record bit timing).
5. Repeat on white and yellow briefly to confirm they are plain DC on/off (or not).
6. Repeat the key captures on the **3.5"** lamp; it may differ.

## 4.3 Is the controller switching power or a signal?

1. In OFF, is red still at battery voltage? (Constant red + switched signal wires → the colored wires are control inputs.)
2. Measure current **in the green wire** (meter in series, start on the 10 A range) in Low and Combined. Milliamps =
   signal input. Amps = the green wire carries LED power.
3. Same for white and yellow.

## 4.4 Lamp current and inrush

1. Meter in series with the lamp's red wire (10 A range, fused): record current in every mode, per lamp.
2. Inrush: if you have a scope, put a 0.1 Ω power resistor in the ground return and watch the voltage across it at
   switch-on (I = V / 0.1 Ω). Otherwise note whether the supply's current limit trips at switch-on.

## 4.5 Flasher pattern timing

Film each flasher pattern in slow motion (and/or scope the green wires of left and right lamps on two channels).
Record pulse on/off times, pulses per burst, gap, and how left/right alternate. These become the defaults in
`LightingConfig`.

## 4.6 Close out

From the results I'll propose: the output hardware (relay / transistor / smart high-side switch per channel), whether
the 8-channel map holds, a new `OutputDriver` if the main beam needs an encoded signal, and fuse/wire sizing inputs for
Phase 8.

## Record sheet (copy per lamp model)

Lamp: ☐ 4.5" ☐ 3.5" · Supply voltage: ____ V

| Mode | Red V | Green V (DC/AC/Hz/duty) | White V | Yellow V | Lamp A | Dark blink at transition? |
|---|---|---|---|---|---|---|
| OFF | | | | | | |
| Low | | | | | | |
| High | | | | | | |
| Combined | | | | | | |
| White halo | | | | | | |
| Amber halo | | | | | | |
| Flasher 1 | | | | | | |
| Flasher 2 | | | | | | |
| Dim level 1 | | | | | | |
| Dim level 2 | | | | | | |
| Dim level 3 | | | | | | |

| Wire | Current in Low/Combined | Signal or power? |
|---|---|---|
| Green | | |
| White | | |
| Yellow | | |

Flasher timing: on ____ ms, off ____ ms, pulses/burst ____, gap ____ ms, alternation ________.
Inrush peak: ____ A for ____ ms.
