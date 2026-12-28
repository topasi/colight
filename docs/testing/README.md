# Hardware testing guide

Work through the phases in order. Each phase file has numbered steps, what you should expect, when to stop, and a
blank record sheet. When a step asks you to report, paste the readings into the chat. Electrical decisions wait for
real numbers.

| Phase | File |
|---|---|
| 1 | [Module identification and firmware backup](phase-1-module-identification.md) |
| 2 | [Module bench testing](phase-2-module-bench.md) |
| 3 | [CoLight 3-button switch](phase-3-colight-switch.md) |
| 4 | [Original controller reverse engineering](phase-4-controller-reverse-engineering.md) |
| 5 | [White halo animation tests A/B/C](phase-5-halo-animation.md) |
| 6–7 | [Firmware bring-up and integration](phase-6-7-firmware-and-integration.md) |
| 8 | [Motorcycle installation](phase-8-installation.md) |

## Safety rules for every phase

1. **Fuse everything.** Every 12 V source you connect to anything under test goes through an inline fuse: 1 A for
   signal and switch tests, sized to the measured load for lamp tests. A car battery can deliver hundreds of amps into
   a short circuit, which is enough to melt wires and start fires.
2. **Current-limit first.** On the bench supply, set the voltage with the output off, then set the current limit
   low (start around 100–200 mA for signal tests). If the supply's CC (constant-current) light comes on unexpectedly,
   something is drawing more than expected: switch off and investigate.
3. **Never apply voltage to an unidentified wire.** Identify it unpowered (continuity, resistance, diode test) first.
4. **No 12 V on ESP32 pins.** GPIOs tolerate 3.3 V. Bike signals only reach the ESP32 through verified input circuits.
5. **One change at a time.** Then observe and record.
6. **Stop immediately** on heat, smell, smoke, unexpected current, a clicking supply, or a lamp behaving oddly.
   Disconnect power first, then think.
7. **Don't short neighbouring pins** when probing. Use back-probe pins or sharp probes with insulated tips.
   Never push a thick probe into a connector socket, because it spreads the terminal and causes intermittent contact later.
8. **Bike work:** bike on its stand, engine off unless a step says otherwise, key out when disconnecting things, and
   battery negative off before cutting into wiring.
9. **Keep the original controllers intact** until Phase 4 is complete.

## Recommended equipment

| Item | Why |
|---|---|
| Digital multimeter with continuity beep, diode test, DC/AC volts, DC amps (10 A), ideally Hz/duty and min/max | All identification work |
| Adjustable bench supply, 0–30 V, 0–5 A, with current limit (CV/CC) | Safe powered tests |
| Oscilloscope: a basic 2-channel handheld or USB scope (even 10–20 MHz) or at least a logic analyser | PWM, pulses, digital signals. A multimeter only shows averages |
| Back-probe pins, insulated alligator leads, test hooks | Probing connectors without damage |
| Inline blade fuse holders + 1 A, 3 A, 5 A, 10 A fuses | Rule 1 |
| Test loads: 12 V 5 W bulb (or 21 W), a 1 kΩ resistor + LED, 10 Ω / 10 W power resistor | Exercising outputs without risking lamps |
| Resistors (1 kΩ, 2.2 kΩ, 10 kΩ), jumper wires, small breadboard | Pull-ups, current limiting |
| Phone with slow-motion video | Animations, flash patterns, relay behaviour |
| Labels / masking tape and a marker | Mark every wire as you identify it |

## Multimeter quick reference

- **Voltage (V⎓):** black probe on the reference (usually ground), red on the point. Measures *difference*, so always
  note the reference. The meter draws almost no current, so it's safe on live circuits.
- **Resistance (Ω) and continuity (beep):** circuit **unpowered**. "OL" means open (no connection). Near 0 Ω means
  connected.
- **Diode test:** circuit unpowered. Shows the forward voltage of a diode/LED in one direction (~0.5–0.7 V silicon,
  ~1.6–3.2 V LED), "OL" in the other. Useful for finding LEDs and protection diodes.
- **Current (A):** the meter goes **in series** (the current flows through the meter). Move the red lead to the A
  socket first. Never put the meter in A mode across a supply: that is a short circuit (most meters have a fuse,
  some don't). Move the lead back afterwards.
- **What a multimeter can't tell you:** a PWM or pulsed signal shows as a steady average (e.g. 12 V at 50% duty reads
  ~6 V). If a reading is a fraction of supply, flickers, or the AC range shows something on a "DC" wire, use the
  oscilloscope.

## Oscilloscope quick reference

- **Ground clip goes to circuit ground** (battery negative / lamp black). On a mains-powered scope the ground clip is
  connected to mains earth. If your circuit is also earth-referenced elsewhere (e.g. a mains bench supply with an
  earthed negative), clipping ground to any other point creates a short. A battery-powered handheld scope avoids this.
- Start at 5 V/div, 1 ms/div, DC coupling, auto trigger, then adjust.
- Use the 10× probe setting for 12 V systems and set the scope's probe factor to match.

## Recording results

- Photograph every connector and wire before and after you label it.
- Fill in the record sheet in each phase file (or paste readings into the chat and I'll fill it in).
- Large files (videos, scope captures, firmware dumps) go in `captures/` or `backups/`. Both are git-ignored.
- Verified facts also go in [hardware.md §3](../hardware.md#3-verified-facts-log).
