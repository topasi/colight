# Phase 1: DIYMORE module identification and firmware backup

Goal: know exactly what the board is, how it is wired internally and what it needs, and save its factory firmware,
before we flash anything. Nothing in this phase writes to the board.

## 1.1 Visual inspection (board unpowered)

1. Photograph both sides of the PCB in good light, straight on, plus close-ups of every chip.
2. Read and record the markings on:
   - the ESP32 module's metal can (e.g. `ESP32-WROOM-32E`, `ESP32-S3-WROOM-1`, FCC ID). This tells us the chip family and often the flash size (`N4` = 4 MB, `N8` = 8 MB, `N16`…);
   - the board name and revision printed on the PCB;
   - the voltage regulator(s) near the power terminal (part number tells us whether it is a buck converter or a linear regulator, and its real input range);
   - the relays (printed rating, e.g. `SRD-05VDC-SL-C 10A 250VAC 10A 30VDC`);
   - the optocouplers (e.g. `PC817`, `EL357`) and the resistor codes next to each input terminal;
   - any diode or TVS near the power input (reverse-polarity / surge protection, or none);
   - the RS485 transceiver chip;
   - every terminal label (IN1…, COM, GND, V+, A/B, etc.).
3. Note whether input terminals have a shared "COM" for the inputs, and how it is labelled. This decides whether the
   inputs want **voltage applied** or **contact closure to ground** (hardware.md U4).
4. Look for buttons (BOOT/EN/RESET) and status LEDs.

**Report:** the photos' readable markings and the terminal list.

## 1.2 Find documentation

Search the seller listing, the board name and the chip markings for a schematic or pin table. Treat any table found
online as a hint to verify, not a fact.

## 1.3 Trace the GPIO map (unpowered, continuity mode)

The ESP32 module's castellated pads are labelled in its datasheet (I'll give you the pad diagram once we know the
module). With the meter in continuity mode:

1. **Relays:** each relay coil is driven by a transistor (or a driver IC such as ULN2003). Follow from the transistor's
   base resistor (or driver input) back to an ESP32 pad. Record relay → GPIO.
2. **Inputs:** each optocoupler's output side (transistor collector) connects to an ESP32 pad, usually with a pull-up
   resistor to 3.3 V. Record IN → GPIO and whether there's a pull-up.
3. **RS485, LEDs, buttons:** record for completeness.
4. Flag any relay on GPIO 0, 2, 5, 12 or 15 (boot strapping pins) and any input on GPIO 34–39 (no internal pull-up).

Do not probe the ESP32's own flash pins (GPIO 6–11); they are never used by us.

## 1.4 Power input facts

1. From the regulator part and silkscreen, note the input range and polarity marking.
2. With the meter in diode mode, check for a series diode or reverse-polarity MOSFET at the input.
3. **First power-up** (only after 1.1–1.3): bench supply at **12.0 V, current limit 300 mA**, fused 1 A, correct
   polarity double-checked. Nothing connected to inputs or relay contacts. Record idle current, and whether the
   factory firmware clicks relays on its own.

**Stop if:** current goes to the limit, anything gets warm within a minute, or the regulator gets hot to the touch.

## 1.5 Identify the chip and flash over USB (read-only)

1. Install the CH340 driver if Windows doesn't show a new COM port in Device Manager when you plug in USB-C.
2. With the board on USB only (no 12 V needed for this), run (read-only commands):

```powershell
pio pkg exec -p tool-esptoolpy -- esptool.py --port COM5 chip_id
```

```powershell
pio pkg exec -p tool-esptoolpy -- esptool.py --port COM5 flash_id
```

Replace `COM5` with your port. Record chip type, revision, MAC, flash manufacturer/device and **detected flash size**.
If it can't connect, hold BOOT, tap EN/RESET, release BOOT, and retry.

## 1.6 Back up the factory firmware (read-only)

Using the flash size from 1.5 (example for 4 MB = `0x400000`):

```powershell
pio pkg exec -p tool-esptoolpy -- esptool.py --port COM5 --baud 460800 read_flash 0 0x400000 backups/factory-1.bin
```

Run it twice (`factory-2.bin`) and confirm the two files are identical:

```powershell
Get-FileHash backups/factory-1.bin, backups/factory-2.bin
```

Keep a copy outside the repo as well. **We do not erase or write flash in this phase.**

## 1.7 Close out

When 1.1–1.6 are recorded, I will propose `include/Pins.h` values, the board setting in `platformio.ini`, and the
flashing layout/offsets. **You confirm before any of it is applied**, and before the upload guard is removed.

## Record sheet

| Item | Value | Evidence |
|---|---|---|
| ESP32 module marking | `ESP32-32E N4` (DOIT), FCC ID 2A877-ESP32-32X | Photo |
| Chip / revision (esptool) | ESP32-D0WD-V3, revision v3.1, dual core 240 MHz, 40 MHz crystal | `esptool flash_id`, 2026-12-29 |
| Flash size (esptool) | 4 MB (manufacturer 0xC4, device 0x6016), DIO mode, flash voltage 3.3 V | `esptool flash_id` |
| Board name / revision | DIYMROE 8-channel ESP32 RS485 relay module (same design as LCTech "ESP32 Relay x8 Modbus", pin map unconfirmed) | Listing + photos |
| Regulator part / input range | | |
| Reverse-polarity / TVS present? | | |
| Relay part / rating | | |
| Opto part / input resistor | | |
| Input style (voltage vs contact-to-GND) | | |
| Idle current @12 V | | |
| Factory backup SHA-256 | `55f6f70375811029a06b1b0d2cb7e8784dc69a8f7e92344ad0c33a6d35f9a3e4` (two identical reads, `backups/factory-1.bin`, `-2.bin`) | `esptool read_flash 0 0x400000` |

| Terminal | GPIO | Pull-up? | Notes (strapping/input-only) |
|---|---|---|---|
| IN1 | | | |
| IN2 | | | |
| IN3 | | | |
| IN4 | | | |
| IN5 | | | |
| IN6 | | | |
| IN7 | | | |
| IN8 | | | |
| CH1 | | n/a | |
| CH2 | | n/a | |
| CH3 | | n/a | |
| CH4 | | n/a | |
| CH5 | | n/a | |
| CH6 | | n/a | |
| CH7 | | n/a | |
| CH8 | | n/a | |
