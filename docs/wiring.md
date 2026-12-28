# Wiring (PROVISIONAL)

> **Nothing here is final.** This is the logical plan the firmware is written against. Physical wiring is designed
> only after Phases 1–5 have verified the board, the switch, the lamp interface and the bike signals.
> Never wire a lamp or bike signal to the module based on this page alone.

## Logical inputs

| Terminal | Function | Bike-side behaviour (unverified) | Firmware sees |
|---|---|---|---|
| IN1 | Left turn signal | Pulses ~9–12 V, ~1.86 V idle (rear) | `stock.leftTurn` |
| IN2 | Right turn signal | Same | `stock.rightTurn` |
| IN3 | Passing light | Active-low: 0 V = pressed | `stock.passing` (inverted in `Pins.h`) |
| IN4 | Horn | Unknown, possibly active-low | `stock.horn` |
| IN5 | CoLight Main beam button | Unknown interface (Phase 3) | `buttons[MainBeam]` |
| IN6 | CoLight Flasher button | Unknown | `buttons[Flasher]` |
| IN7 | CoLight Halo button | Unknown | `buttons[Halo]` |
| IN8 | Reserved: future Dimmer | n/a | `buttons[Dimmer]` |

If Phase 3 finds the CoLight switch is encoded (resistor ladder or digital), the three buttons will not use IN5–IN7.
They would go through an ADC pin or a different interface instead, and only `src/hardware/InputReader` changes.

### Signal conditioning concepts (to decide after measurement)

- **Never connect bike voltage straight to a GPIO.** ESP32 pins tolerate 3.3 V maximum.
- Each bike signal needs isolation or level shifting, current limiting and protection. Typical approach: an
  optocoupler with a series resistor, plus a Zener or resistor divider that sets a **threshold** (for example "off
  below ~4 V, on above ~8 V") so the 1.86 V idle level on the turn signal reads OFF.
- Taps must be **high-impedance** so the factory circuit is unaffected (REQ-G2). Measure each signal's source
  strength before choosing the input current.
- Ground reference: bike signals are referenced to chassis ground. The controller ground must share it (or the opto
  input must be referenced correctly).
- Polarity double-inversion: the passing light is active-low on the bike, and an opto input typically inverts again.
  `Pins.h` holds `activeWhenGpioHigh` per input for this reason.

## Logical outputs

The ideal assignment in the brief, **valid only if each lamp has independent low and high inputs**, which the 4.5"
lamp's five-wire harness makes doubtful (see [hardware.md U1](hardware.md#u1-how-the-lamps-select-low-high-combined-flash-and-brightness-highest-impact)):

| Channel | Function |
|---|---|
| CH1 | Left 4.5" + 3.5" amber halos |
| CH2 | Right 4.5" + 3.5" amber halos |
| CH3 | Left 4.5" white halo |
| CH4 | Right 4.5" white halo |
| CH5 | Both left low beams |
| CH6 | Both right low beams |
| CH7 | Both left high beams |
| CH8 | Both right high beams |

### Likely alternative if the green wire carries an encoded mode

Per side: amber (both lamps), white (4.5"), **main-beam signal 4.5"**, **main-beam signal 3.5"**. That is 4 per side,
8 total, but the two main-beam channels per side would be driven by fast transistor/MOSFET stages that generate the
lamp's mode signal, not by relays. The firmware's logical channels (low/high per side) would then be translated into
that signal by a new `OutputDriver`, and the lighting logic would not change.

## Power

- **Lamp power from the battery** through an inline fuse sized to the measured lamp current (plus inrush margin),
  switched by a relay or high-side switch that is enabled only with ignition (ACC).
- **Controller power** from ACC through its own small fuse, with TVS and reverse-polarity protection (see
  [hardware.md U5](hardware.md#u5-power-supply-robustness)).
- Fuse values, wire gauges and connector types: decided in Phase 8 from measured currents.

## Measured pinouts (fill in during testing)

### CoLight 3-button switch (5 wires)

| Wire color | Function | Evidence |
|---|---|---|
| | | |

### 4.5" lamp (5 wires)

| Wire | Previously noted | Verified function | Voltage/current | Evidence |
|---|---|---|---|---|
| Red | Power | | | |
| Black | Ground | | | |
| Green | Main beam | | | |
| White | White halo | | | |
| Yellow | Amber halo | | | |

### 3.5" lamp (4 pins)

| Pin/wire | Verified function | Voltage/current | Evidence |
|---|---|---|---|
| | Amber halo (identified, unverified) | | |
| | | | |
