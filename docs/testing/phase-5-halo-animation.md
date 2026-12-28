# Phase 5: White halo startup animation tests

Goal: find out whether the circular white-halo animation is generated **inside the 4.5" lamp** (so energizing the white
wire triggers it) or by the **original controller** (so it's a signal on the white wire we would have to reproduce).
Each lamp has one white wire and one amber wire, so individual LED segments are **not** assumed to be controllable.

## Test A: Observe the original animation

Setup: original controller connected, bench supply or battery as in Phase 4 (fused), lamps aimed at a wall.

1. Keep the original CoLight controller connected to both 4.5" lamps.
2. Power the system.
3. Select white halo mode with the original switch.
4. Does an animation start by itself? Describe it (circular sweep, direction, duration).
5. Film it in slow motion, both lamps in frame.
6. Switch white halo OFF, wait 5 s, ON again. Does it replay? Try again with a 1 s gap and a 30 s gap.
7. Switch the whole system off and on (simulated ignition): does it play at power-up, or only when white is selected?
8. Do both lamps animate identically and in sync? Same direction, or mirrored?

## Test B: Measure the controller's white-halo output

Setup as Test A. Back-probe the **white** wire at the lamp connector from behind, reference the lamp's verified black
(ground) wire. Insulate the other back-probe pins so they can't touch.

Probing safely:

- Use thin back-probe pins inserted alongside the wire seal from the rear, never into the front of a socket.
- Put the meter on DC V **before** connecting it; never in Ω or A mode on a live circuit.
- Clip the black lead first, then touch the red lead.
- Keep fingers and metal tools away from neighbouring pins; a slip between red (12 V) and a signal wire could damage the lamp's input.

Measure the white wire during each state:

| State | Multimeter DC V | Multimeter AC V / Hz / duty | Scope observation |
|---|---|---|---|
| Halo OFF | | | |
| Animation starting | | | |
| Animation in progress | | | |
| Steady white | | | |
| Halo switched OFF again | | | |

What the results mean:

- **Same steady DC (≈ supply voltage) from the first instant, animation still plays** → the lamp makes the animation itself.
- **Voltage ramps, steps or flickers during the animation, then settles** → the controller shapes it.
- **Fractional voltage, AC reading or Hz shown** → PWM or pulses; the multimeter only shows an average, so it can't
  tell you the waveform. Scope it.

A multimeter averages fast signals, so a steady reading does **not** prove a steady signal. If you have the scope:
ground on lamp black, probe on white, 5 V/div, 100 ms/div, single-shot trigger on the rising edge, then switch white
halo on. Capture the first 2–3 seconds. Zoom into any part that isn't flat.

## Test C: Independently test one 4.5" lamp

**Only proceed** after Phase 4 and Test B have confirmed, for this lamp: which wire is power and which is ground, the
voltage the white wire receives when steady (and that it's plain DC), the polarity, and the lamp's current in white
halo mode.

1. Disconnect the lamp from the original controller so nothing can backfeed it.
2. Bench supply, output off: set **voltage to the measured supply voltage (≈12.5–13 V)** and **current limit to
   ~1.5× the measured white-halo current** (for example if it measured 0.3 A, set 0.45 A). Inline fuse in the + lead.
3. Connect the verified power (+) and ground (−). Leave green and yellow **unconnected and insulated** (tape the ends
   separately).
4. Switch the supply on. The lamp should stay dark (or do whatever Phase 4 showed for "powered, no inputs"). Note
   current.
5. Apply the verified white activation: a jumper from the + supply line to the white wire **only if Test B showed the
   white wire receives plain DC at supply voltage**. If Test B showed anything else, stop here and report.
6. Film it. Does the circular animation play by itself?
7. Remove the white jumper, wait 10 s, apply again. Repeat 3 times to confirm it's reproducible. Also try a 1 s gap.

**Stop immediately** if the supply goes into current limit (CC light), the lamp or wires get warm, it flickers
abnormally, or anything smells.

## Conclusions and what the firmware does

| Result | Firmware choice |
|---|---|
| Lamp plays the circular animation itself when white is energized | `StartupAnimationType::SyncWhite` with `startupDurationMs` long enough for the animation; the ESP32 simply turns both white outputs on together |
| Controller generates it with a reproducible, verified signal | Investigate reproducing that signal with a suitable driver (not a relay). Decide after seeing the waveform |
| No circular animation possible | Whole-ring alternatives (preference order): 1. synchronized white on then off (`SyncWhite`); 2. left-to-right (`LeftToRight`); 3. fade in/out only if future dimming hardware supports it |

The welcome effect never touches the beams and is overridden immediately by turn signals and hazards.

## Record

- Animation self-starts with original controller: ☐ yes ☐ no · replays on OFF→ON: ☐ yes ☐ no · min gap for replay: ____ s
- Both lamps identical/in sync: ☐ yes ☐ no · direction: ________ · duration: ____ ms
- White wire signal: ☐ steady DC ☐ ramp/steps ☐ PWM/pulses ☐ data · notes: ________
- Test C animation plays with plain DC: ☐ yes ☐ no · reproducible: ____ / 3 · white-halo current: ____ A
