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

**Status 2026-12-29:** candidate map adopted in `include/Pins.h` without continuity tracing (decisions.md D-015). Boot self-test passed and all 8 relays confirmed (outputs VERIFIED). Input bit order still UNVERIFIED.

- Exact ESP32 module (WROOM-32/32E/32UE, S3, …), revision, flash size (4 MB assumed in `platformio.ini`), PSRAM.
- Relay → GPIO map, opto input → GPIO map, RS485 pins, any status LEDs or buttons.
- Relay driver polarity (active-high or active-low), and **what relays do during reset, boot and flashing**.
  If a relay sits on an ESP32 strapping pin (GPIO 0, 2, 5, 12, 15) it may click during boot. GPIO 12 pulled high at
  boot can stop the ESP32 from booting at all.
- Inputs on GPIO 34–39 are input-only and have no internal pull-ups.
- Schematic availability. Many listings have none, so we may need to trace it with a continuity meter.

**Resolved by:** Phase 1 (visual and `esptool` identification, continuity tracing) and Phase 2 (behaviour during reset).

**Phase 1.1 findings (2026-12-29, photos in `captures/phase-1/`):** the relays and inputs are **not on individual
GPIOs**. The board carries a **74HC595** (serial-in, parallel-out shift register; drives the 8 relay transistors) and a
second 16-pin chip that is very likely a **74HC165** (parallel-in, serial-out; reads the 8 opto inputs). So the ESP32
talks to all relays over ~3–4 wires and to all inputs over ~3–4 wires. Consequences:

- `include/Pins.h` needs shift-register pins (data, clock, latch, output-enable) instead of one GPIO per channel, and the
  hardware layer needs a `ShiftRegisterOutputDriver` and a shift-register input reader. `LightingCore` is unaffected.
- **Power-up glitch risk:** a 74HC595's outputs are random at power-up until the firmware shifts in zeros, unless its
  output-enable pin (OE, pin 13) is held high by a pull-up until then. If OE is tied to ground, relays may click at
  power-up. Trace OE (1.3) and film power-up (Phase 2.3).
- **Candidate pin map (UNVERIFIED, from a published page for a near-identical board, the LCTech "ESP32 Relay Board x8
  Modbus": WROOM-32E, P785 optos, 74HC595 + 74HC165 sharing clock and latch):**
  GPIO13 = 595 OE (active low) · GPIO25 = latch, shared (595 pin 12, 165 pin 1) · GPIO26 = clock, shared (595 pin 11,
  165 pin 2) · GPIO33 = data to 595 (pin 14) · GPIO27 = data from 165 (pin 9). On that board relays are **active-low**
  (the byte is inverted before shifting; 0xFF = all off), inputs read **0 = active**, input bits are scrambled
  (IN1 = bit 4, IN2 = 3, IN3 = 5, IN4 = 2, IN5 = 6, IN6 = 1, IN7 = 7, IN8 = 0, reading MSB first), and input resistors
  are 4.7 kΩ (`472`), about 2.3 mA at 12 V. Confirm with a 5-point continuity check before any firmware drives these pins.
- **Input threshold concern:** with 4.7 kΩ and a PC817-class opto, the rear turn signal's ~1.86 V idle level may pass
  enough current to read as ON. Phase 2.4 tests 1.9 V explicitly; a series Zener per bike input may be needed.
- Spare GPIOs broken out on headers: **G5, G21, G22, G23** and **5V, GND, TX2, RX2**. Useful later for MOSFET drivers or
  an encoded main-beam signal (any ESP32 GPIO can do PWM). None of them is ADC-capable. GPIO 5 is a strapping pin.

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
| 2026-12-29 | ESP32 module marked `ESP32-32E N4` (DOIT), FCC ID `2A877-ESP32-32X`: ESP32-WROOM-32E class, 4 MB flash (N4). To confirm with `esptool flash_id` | Photo of module shield | Owner (photo) |
| 2026-12-29 | Relays: 8 × Songle `SRD-05VDC-SL-C` (5 V coil), contacts 10 A 30 VDC / 10 A 28 VDC / 10 A 250 VAC, terminals NO / COM / NC | Photo of relay tops | Owner (photo) |
| 2026-12-29 | Each relay driven by a small SOT-23 transistor with a glass flyback diode and resistors | Photo | Owner (photo) |
| 2026-12-29 | Relay outputs driven through a `74HC595D` shift register; second 16-pin logic chip (likely `74HC165`) beside it | Photo of chip marking | Owner (photo) |
| 2026-12-29 | 16 optocouplers marked `P785 GB` (TLP785 / PC817-class). Listing says "input and output isolation", so likely 8 for inputs and 8 between the 74HC595 and the relay transistors (to confirm) | Photo + listing | Owner (photo) |
| 2026-12-29 | Input terminals in pairs: `IN1 GND` … `IN8 GND` | Photo of silkscreen | Owner (photo) |
| 2026-12-29 | Power input 2-pin terminal labelled `9-24V`; buck converter (10 µH inductor `100`, SOIC-8 controller, diodes) then `AMS1117-3.3` linear regulator for the ESP32 | Photo | Owner (photo) |
| 2026-12-29 | USB-C with CH340-family USB-serial chip, `BOOT` and `RST` buttons, `PWR` / `RX` / `TX` LEDs | Photo | Owner (photo) |
| 2026-12-29 | Headers: `G5 G23 G21 G22` and `5V GND TX2 RX2` | Photo of silkscreen | Owner (photo) |
| 2026-12-29 | Second logic chip marked `74HC165D` (parallel-in shift register for the inputs); first chip `74HC595D` | Close-up photo (`captures/phase-1/7.jpg`, `8.jpg`) | Owner (photo) |
| 2026-12-29 | USB side: `SS34` Schottky diode (likely isolates USB 5 V from the board's 5 V rail), `AMS1117-3.3`, 10-pin USB-serial chip (CH340K-style), separate `PWR` / `RX` / `TX` LEDs | Close-up photo | Owner (photo) |
| 2026-12-29 | Power side: series diode right at the `9-24V` terminal (marking unreadable; possibly reverse-polarity protection), then buck converter (SOIC-8 controller, Schottky, 10 µH). No obvious TVS surge diode | Close-up photo (`9.jpg`) | Owner (photo) |
| 2026-12-29 | RS485: SOIC-8 transceiver + SOT-23 transistor beside the `A` / `B` terminal | Close-up photo | Owner (photo) |
| 2026-12-29 | Chip ESP32-D0WD-V3 rev v3.1, 4 MB flash (DIO, 3.3 V), MAC a8:fd:07:75:b8:98. USB-serial is CH340 (VID:PID 1A86:7523), seen as COM3 | `esptool flash_id` | Claude via USB |
| 2026-12-29 | Factory firmware backed up: 4 MB read twice, identical, SHA-256 `55f6f703…f9a3e4`, in `backups/` (git-ignored) | `esptool read_flash` | Claude via USB |
| 2026-12-29 | Factory flash layout = standard Arduino default: bootloader 0x1000, partition table 0x8000, otadata 0xE000, app0 0x10000 (1.25 MB), app1 0x150000, spiffs 0x290000, coredump 0x3F0000. Factory app is an Arduino Modbus-slave demo; prints `Modbus Slave Initialization Completed` at 115200 baud | Partition table parsed from the backup; serial capture after reset | Claude via USB |
| 2026-12-29 | On USB power the red `PWR` LED lights. No relay clicked during ~5 chip resets (EN via RTS) with the factory firmware. Note: an EN reset does not power-cycle the 74HC595, so this does not yet test its random power-up state | Owner observation | Owner |
| 2026-12-29 | Power-up test: USB unplugged/replugged 5 times, no relay clicks heard. Suggests the outputs stay off at power-up (OE likely held off by a pull-up, to confirm with continuity check 4). Repeat with 12 V power and a film in Phase 2.3 | Owner observation | Owner |
| 2026-12-29 | Diagnostic firmware flashed (esptool, upload guard left in place). Boot pin self-test: GPIO13 (OE) held HIGH by an external pull-up (explains the quiet power-up), GPIO25/26/33 float (plain chip inputs, nothing else drives them), GPIO27 held HIGH (driven by the 74HC165). Raw input byte 0xFF with nothing connected = active-low inputs as expected. Consistent with the candidate map; relays and input bit order still to confirm on the bench | Firmware self-test over serial | Claude via USB |
| 2026-12-29 | Relay click test (bench mode, no load): CH1..CH8 = bits 0..7, all eight confirmed one at a time (each relay clicks on/off and only its own red LED lights). Output side of the candidate map VERIFIED Relay outputs are active-low as mapped | Owner observation | Owner |
| 2026-12-29 | Pressing EN/RST (or an RTS reset) reports `rst:0x1 POWERON_RESET` on this chip, so the firmware cannot tell a button reset from a real power-on | Serial boot log | Claude via USB |
| 2026-12-29 | Seller listing: "DIYMROE DC 9-24V 4-Channel/8-Channel Esp32 Rs485 Modbus Wifi Bluetooth Relay Optocoupler Isolation Module Type C" (Shopee PH). Power DC 9-24 V **or** USB-C. Diagram labels: power terminal `9-24V` / `GND`, RS485 terminal `A` / `B`, relay terminals `NC` / `COM` / `NO`, headers "Serial Port 2" and "Output I/O". No schematic or pin table | Listing text and images (`captures/phase-1/4.png`–`6.webp`) | Owner |
| 2026-12-29 | Diagnostic firmware 1.0.0 with Bluetooth flashed (esptool, upload guard left in place). Boots cleanly, pin self-test OK, all outputs off, advertises as `CoLight` and is visible on the owner's phone. The PC's Bluetooth scan did not find it | Serial log; owner's phone | Claude via USB; owner |
