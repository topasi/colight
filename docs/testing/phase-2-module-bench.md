# Phase 2: Module bench testing

Goal: prove the board behaves as traced in Phase 1, with **no lamps and no bike connected**. Prerequisite: Phase 1
record sheet complete, factory firmware backed up, and you have confirmed the first flash.

## 2.1 USB communication

1. `pio device list`: note the CH340 COM port.
2. `pio device monitor -b 115200`: with factory firmware, note anything it prints (helps confirm the backup is sane).

## 2.2 First flash: diagnostic firmware, pins still unassigned

1. We remove the upload guard together (owner confirms) and set the verified `board` / flash settings.
2. Flash the `esp32` env with **all pins still unassigned**. Expected console output: banner, reset reason,
   "pin map UNVERIFIED" warning, and `status` working. No relay should click.
3. Press EN/RESET a few times and check the reset reason changes to "external pin".

## 2.3 Reset and boot behaviour of the relays (unloaded)

Film this with your phone. Board on the bench supply at 12 V, nothing on the relay contacts.

1. Power off → on. Do any relays click or LEDs flash during boot?
2. Hold EN/RESET for 2 s, release.
3. During a firmware upload (the next flash): do relays chatter?

Any relay that changes state during reset/boot/upload means its lamp could flash at power-up. Record which ones.
This feeds the output hardware decision (D-013) and a rule that lamps are never connected during flashing.

## 2.4 Inputs one at a time

We assign **inputs only** in `Pins.h` (outputs stay unassigned), reflash, and run `watch on`.

How we drive an input depends on the Phase 1 input style:

- **Voltage-input style:** bench supply 12.0 V, current limit 50 mA, through a 1 A fuse, + to INx, − to the input
  common. Then try 1.9 V (must read OFF, like the turn-signal idle level), 5 V, 9 V and 14.4 V (charging voltage).
- **Contact-to-GND style:** short INx to the board's input ground with a jumper.

For each input record: logical state OFF/ON at each voltage, input current at 12 V (meter in series), and whether the
`raw` and logical values in `status` match the expected polarity. Then fix `activeWhenGpioHigh` if needed.

## 2.5 Relays one at a time (unloaded)

Assign outputs, reflash, `bench arm BENCH`, then `out 1 on`, `out 1 off`, … for each channel.

For each relay: confirm the click, and with the meter in continuity mode confirm **COM–NO closes when ON** and
**COM–NC closes when OFF**. Confirm `activeHigh` is right (relay off after boot with the default state).
Check the 60 s idle auto-exit works.

## 2.6 Low-power test loads

Only after 2.5 passes. One channel at a time:

1. Wire a fused (1 A) 12 V feed from the bench supply to COM, and a 12 V 5 W bulb (or 1 kΩ + LED) from NO to ground.
2. `out n on`: bulb lights, supply current ≈ 0.4 A for a 5 W bulb.
3. Leave on 5 minutes. Feel the relay, terminal and PCB trace area for warmth.
4. Measure total board current with all 8 relays on, one at a time added (the board's own coil current).

## Record sheet

| Input | OFF @1.9 V | @5 V | @9 V | @12 V | @14.4 V | mA @12 V | Polarity OK |
|---|---|---|---|---|---|---|---|
| IN1 | | | | | | | |
| IN2 | | | | | | | |
| IN3 | | | | | | | |
| IN4 | | | | | | | |
| IN5 | | | | | | | |
| IN6 | | | | | | | |
| IN7 | | | | | | | |
| IN8 | | | | | | | |

| Relay | Clicks | COM–NO on | COM–NC off | Changes at boot/reset/upload? | 5 W load OK | Board mA added |
|---|---|---|---|---|---|---|
| CH1 | | | | | | |
| CH2 | | | | | | |
| CH3 | | | | | | |
| CH4 | | | | | | |
| CH5 | | | | | | |
| CH6 | | | | | | |
| CH7 | | | | | | |
| CH8 | | | | | | |
