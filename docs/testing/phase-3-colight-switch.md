# Phase 3: CoLight 3-button switch identification

Goal: find out what each of the five wires does and how the switch signals a press, **without applying 12 V** until
its requirements are known. Buttons: Main beam, Flasher, Halo.

The working hypothesis (power + ground + three button lines) is only one possibility. Others:

| Possibility | What we'd see unpowered |
|---|---|
| A. One common + 3 independent contacts (+ 1 spare/backlight wire) | One wire reads ~0 Ω to a different wire for each button; open otherwise |
| B. Independent contacts + LED backlight pair | As A, plus one pair shows an LED in diode mode |
| C. Resistor ladder (all buttons share 2 wires) | One pair changes to a **different, non-zero** resistance per button |
| D. Electronics inside (encoder/MCU) | No clean 0 Ω changes; diode-like readings; needs power to work |

## 3.0 Prepare

1. Disconnect the switch from the original controller. Nothing else attached.
2. Photograph the connector face, note the pin numbering moulded on it (if any), and the wire colours.
3. Label each wire with tape: W1…W5, with colour, e.g. "W1 red".
4. Do **not** open a sealed switch housing: its rain resistance is why we're using it. If it has screws and a gasket
   and you want to look inside, photograph first and reassemble carefully.

## 3.1 Resistance matrix, no button pressed

Meter on Ω (auto range). Probe at the connector with back-probe pins. Measure all 10 pairs:

W1–W2, W1–W3, W1–W4, W1–W5, W2–W3, W2–W4, W2–W5, W3–W4, W3–W5, W4–W5.

Expected for possibilities A/B: all "OL" (open). Any fixed resistance with nothing pressed hints at C or D, or an LED
circuit with a resistor.

## 3.2 Resistance matrix with each button held

Repeat all 10 pairs while holding **Main beam**, then **Flasher**, then **Halo** (a helper or a clothes-peg on the
button makes this easier). That is 30 readings.

How to read the result:

- **A/B:** for each button exactly one pair drops to near 0 Ω (under ~5 Ω), and one wire appears in all three pairs.
  That wire is the **common**.
- **C:** the same pair shows a different resistance per button (e.g. 1 kΩ / 2.2 kΩ / 4.7 kΩ).
- **D:** readings unstable, or nothing changes. Stop and report; that needs a powered test (3.5).

## 3.3 Momentary and normally-open check

For each button: unpressed = OL (normally open), pressed = ~0 Ω, released = OL again immediately (momentary, not
latching). Press each 20 times quickly while watching the continuity beep: it should beep every time with no dropouts.
Dropouts mean worn contacts.

## 3.4 Diode test for a backlight LED

Meter on diode mode. Test every pair in **both** directions (swap probes). An LED shows ~1.6–3.2 V in one direction and
OL in the other, and may glow faintly. Record which wire is anode (red probe) and cathode (black probe). That pair is a
backlight: it's not a button signal, and must not be connected to 12 V without knowing the series resistor.

## 3.5 Observe the original system (only if 3.1–3.4 are unclear, or to confirm voltages)

This tells us the switch's working voltage from the original controller itself, so we never have to guess it.

1. Reconnect the switch to the original controller, controller powered as normal (bench supply 12–13 V, fused, current
   limit ~2 A, lamps optional).
2. Back-probe each switch wire **at the connector, from behind**, meter black on controller ground.
3. Record the voltage on W1…W5 idle and with each button held.
4. Interpretation:
   - A line that sits at e.g. 5 V or 3.3 V and drops to 0 V when its button is pressed → contact to ground, with the
     controller providing a pull-up. Safe, simple, just like a GPIO input.
   - Fractional steps per button (e.g. 3.1 V / 2.2 V / 1.4 V) → resistor ladder (C).
   - A wire that reads an odd steady value with no press, or flickers → possible digital data line (D): scope it.
   - The highest steady voltage present is the **switch supply voltage**.

## 3.6 Powered test without the original controller (only if needed)

If the switch seems to need power (D or a lit backlight):

- Bench supply at the voltage measured in 3.5 (or 3.3–5 V if unknown), **current limit 20 mA**, through a 1 kΩ series
  resistor. Never 12 V unless 3.5 showed the controller supplies 12 V to the switch.

## 3.7 Decide the connection to the module

Depends on the result and on the module's input style from Phase 1:

| Switch type | Likely connection |
|---|---|
| A/B with common | Common to ground; each button to an input configured as "closed to ground = pressed" (contact-style input, or GPIO with pull-up through a protective series resistor if wiring directly). Long cable runs to the handlebar need filtering/ESD protection: to be designed with the measured values |
| C ladder | One ADC-capable GPIO with a divider that keeps it ≤ 3.3 V; a small decoder in `InputReader` maps voltage bands to buttons |
| D digital | Re-evaluate; possibly keep using its native interface, or move straight to Spirit Beast L2 switches |
| Backlight | Optional; powered only once its voltage and resistor are known |

I'll propose the exact circuit after you report the readings.

## Record sheet

Wire labels:

| Label | Colour | Connector pin |
|---|---|---|
| W1 | | |
| W2 | | |
| W3 | | |
| W4 | | |
| W5 | | |

Resistance (Ω, OL = open):

| Pair | None | Main beam | Flasher | Halo |
|---|---|---|---|---|
| W1–W2 | | | | |
| W1–W3 | | | | |
| W1–W4 | | | | |
| W1–W5 | | | | |
| W2–W3 | | | | |
| W2–W4 | | | | |
| W2–W5 | | | | |
| W3–W4 | | | | |
| W3–W5 | | | | |
| W4–W5 | | | | |

Diode test (V, red→black):

| Pair | Forward | Reverse | Glows? |
|---|---|---|---|
| | | | |

Voltages with original controller (3.5), V vs controller ground:

| Wire | Idle | Main beam held | Flasher held | Halo held |
|---|---|---|---|---|
| W1 | | | | |
| W2 | | | | |
| W3 | | | | |
| W4 | | | | |
| W5 | | | | |
