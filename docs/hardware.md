# Hardware

Every fact carries a status:

- **VERIFIED**: measured or observed by the owner, with the method noted.
- **UNVERIFIED**: advertised, previously noted, or assumed. Do not design wiring around it yet.

Nothing in this file is VERIFIED yet. Update entries as the [test phases](testing/README.md) produce results.

## 1. Inventory

| Item | Notes | Status |
|---|---|---|
| Honda CB500 Hornet 2024 | 12 V system, LED lighting, factory turn signals, hazards, horn, passing | n/a |
| ACC feed (red wire) | Already wired to the fuse box by the owner | UNVERIFIED: ignition-switched? fuse rating? wire gauge? |
| 2 × CoLight Apex 4.5" | White halo, amber halo, low, high, combined, 2 flasher patterns, brightness, possible white startup animation | Features: owner-observed with original controller |
| 2 × CoLight Apex 3.5" | Amber halo, low, high, combined, 2 flasher patterns, no dimmer button | Features: owner-observed with original controller |
| 2 × original CoLight controllers | Keep working and untouched until Phase 4 succeeds | n/a |
| CoLight 3-button switch (5 wires) | Main beam, Flasher, Halo. Reliable in rain/washing | Pinout UNVERIFIED |
| DIYMORE ESP32 8-relay module | Advertised: 8 relays (COM/NO/NC), 8 opto inputs, DC 9–24 V, Wi-Fi/BT, USB-C via CH340, RS485/Modbus, ~152 × 87 mm | All UNVERIFIED |
| Future: 2 × Spirit Beast Double Reset L2 | 2 momentary buttons each → 4 buttons incl. Dimmer | Not purchased |

## 2. Major uncertainties (ranked by how much they can change the design)

### U1. How the lamps select low, high, combined, flash and brightness. Highest impact.

The 4.5" lamp has **five wires: red (power), black (ground), green ("main beam"), white (white halo), yellow (amber
halo)**. There is **no separate high-beam wire**. Yet the original controller produces low, high, combined, two
flasher patterns and brightness levels. So the mode must be carried by something other than separate wires, most
likely one of:

1. **Encoded on the green wire**: PWM duty or frequency, a pulse train, or a serial protocol into a driver inside the lamp.
2. **Power-cycle counting**: the lamp steps through modes each time its supply or green wire is briefly interrupted
   (common in cheap aux lamps).
3. **Analog level** on the green wire (different voltages = different modes).
4. **Switched supply**: red is constant, green carries the main LED current (then green is a *power* wire, not a signal).

Consequences:

- The provisional **8-channel map (separate low and high per side) may be impossible**. It assumes four independent
  beam inputs that the 4.5" lamp may not have.
- If the mode is encoded (options 1–3), a mechanical relay **cannot** produce it. The ESP32 would need a fast
  transistor or MOSFET stage driving the green wire, and the encoding has to be reverse-engineered with an
  oscilloscope (Phase 4).
- If brightness is set by the controller through the same wire, dimming is a signal question, not a PWM-power
  question. That is good news for compactness.
- The 3.5" lamp (4-pin connector, amber identified) may use a **different** scheme. Do not assume they match.

**Resolved by:** Phase 4 (measure lamp-side signals from the original controller in every mode) and Phase 5.

### U2. Whether the onboard mechanical relays are suitable at all

Even if the lamp interface turns out to be simple on/off lines:

- **Endurance.** Typical relays on these boards (often SRD-05VDC-SL-C class) are rated around 100,000 electrical
  operations. The default alternating flasher toggles each beam relay about 4 times a second, which is roughly 14,000
  operations per hour of flashing. The flasher alone could wear relays out in tens of hours. Following turn signals
  (about 1.5 Hz) also costs contact life on the amber channels.
- **Inrush.** LED lamps with internal drivers have input capacitors that draw a large surge at switch-on. This can
  weld relay contacts that are only rated for resistive loads.
- **Dry switching.** If the colored wires are milliamp-level signal inputs, silver relay contacts can become
  unreliable at very low currents (they need a minimum "wetting" current).
- **No PWM**, ever, through a relay.
- **Size and vibration.** About 152 × 87 mm of PCB with tall relays is large for under-seat mounting, and relays are
  vibration-sensitive.

**Likely direction:** keep the DIYMORE board for Phase 2 learning and bench work, but plan outputs on solid-state
drivers: automotive high-side smart switches (e.g. Infineon PROFET or ST VNx families) for lamp power, or small
logic-level MOSFET/transistor stages if the lamp inputs are signal-level. The firmware's `OutputDriver` abstraction
already allows this. Decide after U1 and the load measurements.

### U3. DIYMORE board identity and GPIO map

- Exact ESP32 module (WROOM-32/32E/32UE, S3, …), revision, flash size (4 MB assumed in `platformio.ini`), PSRAM.
- Relay → GPIO map, opto input → GPIO map, RS485 pins, any status LEDs or buttons.
- Relay driver polarity (active-high or active-low), and **what relays do during reset, boot and flashing**.
  If a relay sits on an ESP32 strapping pin (GPIO 0, 2, 5, 12, 15) it may click during boot. GPIO 12 pulled high at
  boot can stop the ESP32 from booting at all.
- Inputs on GPIO 34–39 are input-only and have no internal pull-ups.
- Schematic availability. Many listings have none, so we may need to trace it with a continuity meter.

**Resolved by:** Phase 1 (visual and `esptool` identification, continuity tracing) and Phase 2 (behaviour during reset).

### U4. Optocoupler input type and thresholds

Two very different input styles are sold under the same description:

- **Voltage-input** (e.g. "12–24 V active"): apply voltage to INx with respect to a common. The opto LED lights and
  the GPIO reads LOW (inverted).
- **Dry-contact / NPN-style** ("short INx to GND to trigger"): the board supplies the voltage and you pull the input
  to ground. A 12 V signal cannot drive this kind directly; it needs an interface transistor.

We also need the series resistor value (input current), the minimum on-voltage and the maximum off-voltage:

- The rear turn signal idles at **~1.86 V**. That must read as OFF, with margin.
- The horn line was seen at **~2.9 V and sometimes higher**. We need to know what that is before trusting any threshold.
- **Loading.** An opto LED draws several mA. If the passing or horn line is a weak pull-up into the bike's
  electronics, that current could pull it to a false state or disturb the factory circuit. We must measure source
  strength before connecting.

**Resolved by:** Phase 1/2 (board inputs) and Phase 3/4 bench measurements of the bike signals.

### U5. Power supply robustness

- Advertised 9–24 V input. **During engine cranking the system voltage can sag well below 9 V.** If the board
  browns out, the ESP32 resets. The firmware then restarts quietly (no welcome replay, modes OFF, see D-007), but
  lamps would blink off.
- Automotive transients: load dump and inductive spikes (ISO 7637-2 style), reverse polarity on a wrong connection.
  The board is **not** assumed to have a TVS diode, reverse-polarity protection or adequate filtering. Plan for an
  external fuse, a TVS (e.g. SMBJ/SMCJ class chosen for 12 V systems) and reverse-polarity protection.
- Board quiescent and all-relays-on current draw (each relay coil is typically 70–90 mA at 5 V).
- Whether ACC can carry the controller current. **Lamp power must come from the battery** through its own fuse and a
  relay or switch that ACC enables, never through the ACC tap.

### U6. Stock motorcycle signals

| Signal | Known so far | Unknowns |
|---|---|---|
| Left turn (yellow) | Rear: ~1.86 V idle, ~9–12 V blinking | Front doubles as running/position light, so steady or PWM when not signalling, which makes it unsuitable as a source. Pulse timing (on/off ms) and edge cleanliness need a scope. Is the 1.86 V idle from LED leakage or a bulb-check pull-up? |
| Right turn (blue) | Same as left | Do not confuse with the passing wire (also blue) |
| Passing (blue) | 12 V = off, 0 V = on (active-low) | Source impedance: a strong 12 V, or a weak pull-up into the ECU/meter? Can it tolerate a few mA of load? |
| Horn (green) | ~2.9 V seen, sometimes higher | Honda horn buttons usually switch the horn's **ground** side, so the horn-to-switch wire may sit near 12 V at rest (through the horn coil) and drop to ~0 V when pressed, i.e. active-low. 2.9 V suggests the measurement point or reference needs checking. Must re-measure. Detection only. |
| ACC (red) | Fuse box tap | Ignition-switched? Fuse rating? Behaviour during cranking? |

**Recommended turn-signal source: rear signal wires**, because the fronts also act as running lights.
Confirm with a scope in Phase 4/7.

### U7. The CoLight 3-button switch interface

Five wires, three buttons. Possibilities include: a common plus three button lines plus a backlight LED pair; or power,
ground and three lines; a resistor ladder (encoded on fewer wires); or a small digital interface. Phase 3 identifies it
**unpowered first** (continuity, resistance, diode test), then with a current-limited low voltage.

### U8. White halo startup animation

Whether the circular animation is generated **inside the lamp** (triggered by simply energizing the white wire) or by
the **controller** (a signal pattern on the white wire). Each lamp has only one white wire, so segment-level control
cannot be assumed. Phase 5 decides.

## 3. Verified facts log

Add a row for every verified fact. Copy the method so it can be repeated.

| Date | Fact | Method / instrument | By |
|---|---|---|---|
| | | | |
