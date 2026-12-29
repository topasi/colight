# Decisions

Short records of choices and why. Newest last. Status: **Accepted**, **Provisional** (revisit after hardware), **Open**.

### D-001 Hardware-independent core library (Accepted)

All lighting logic lives in `lib/LightingCore` with no Arduino or GPIO includes. `src/` is thin glue. This lets the
state machines be unit-tested on the PC before any hardware exists, and keeps them unchanged when the hardware
changes. It also simplifies the suggested layout: one `LightingEngine` owns the controllers and does priority
arbitration, instead of separate `StateManager`/`PriorityManager` classes.

### D-002 Logical channels, not relays (Accepted)

The engine outputs eight logical lamp functions (`Channel`: amber/white/low/high × left/right). An `OutputDriver`
maps them to hardware. Migrating from relays to MOSFETs, or to an encoded main-beam signal (hardware.md U1), means a
new driver, not new lighting logic.

### D-003 Logical inputs with per-pin polarity (Accepted)

`include/Pins.h` maps each terminal to a function with `activeWhenGpioHigh` and pull configuration. The engine only
sees "function active". Swapping the CoLight switch for Spirit Beast L2 buttons is a table edit; an encoded switch
gets a decoder in `InputReader`.

### D-004 Unassigned pins are inert (Accepted)

Every GPIO is `kUnassigned` (-1) until verified. The firmware never reads or drives an unassigned pin, and
`platformio.ini` replaces the upload command with one that fails. This prevents accidentally running an assumed pin
map on real hardware.

### D-005 Main beam press during the flasher (Provisional)

The flasher has priority over the manual beam mode (REQ-PR2). A Main beam press while flashing updates the saved beam
mode; it becomes visible when the flasher is stopped. Alternative considered: Main beam press cancels the flasher.
Revisit after riding feedback.

### D-006 Passing cancels the horn effect; nothing is queued (Accepted)

Passing wins over horn (REQ-P2). A running horn effect is cancelled, not paused, and horn presses during passing are
dropped. After passing is released the beams return to the flasher or manual mode, never to a late horn burst
(REQ-G7).

### D-007 No welcome replay after an unexpected reset (Accepted)

The controller runs from ACC, so ignition-on is a power-on reset. A brownout (e.g. during cranking) or watchdog reset
restarts with all modes OFF and **without** the welcome effect, so the lamps don't put on a show mid-start. Reset
reason is printed on the serial console. Persisting manual modes across a warm reset (RTC memory) is a possible later
improvement.

### D-008 Turn-signal override uses the rear signals and a retriggerable window (Provisional)

Each side has a `TurnSignalTracker`: it goes active on the first debounced pulse, mirrors the stock level on the amber
halo, keeps the white off through gaps, and ends 1500 ms after the line was last high. Hazards need no special case
because both sides go active and each mirrors its own stock line, which the bike keeps in sync. The rear signal wires
are the intended source because the fronts double as running lights. Timeout and source to be confirmed by
measurement.

### D-009 Button safety behaviours (Accepted)

A long press fires once at 1500 ms while held (immediate feedback), and the release produces nothing. A button held at
boot is ignored until released. A button held for 10 s is flagged stuck and ignored until released (a stuck button
first produces one long press, which only turns things OFF).

### D-010 Tests and AI instruction files are committed (Accepted)

Exception to the owner's global "test files stay out of git" rule, chosen by the owner for this project. `test/` is
tracked so GitHub Actions runs the host unit tests on every push. `AGENTS.md`, `CLAUDE.md` and any `.claude/` project
files are tracked as well. Only build output, editor folders, firmware dumps and captures are ignored.

### D-011 Bench test mode guards (Accepted)

The serial output test mode is compiled only into the `esp32` (bench) environment, must be armed with an explicit
phrase, is refused while any stock control is active, exits on stock activity or after 60 s idle, and by default
allows one output at a time. There is no reliable way for the controller to know the bike is moving, so the
requirement for a USB serial connection plus these guards is the protection.

### D-012 Horn flashing off by default (Accepted)

`hornFlashEnabled = false`. Horn-triggered strobing is a private-area/bench feature (REQ-N4).

### D-013 Output hardware: relays vs solid-state (Open)

Waiting on Phase 4 (lamp interface) and load measurements. Leaning towards solid-state drivers for the final install
because of relay endurance under flashing, inrush, size and vibration (hardware.md U2).

### D-014 PlatformIO platform pin (Provisional)

`espressif32@^6.9.0` (Arduino core 2.0.x / ESP-IDF 4.4). The watchdog code also compiles for core 3.x / IDF 5.
Board `esp32dev` is a placeholder until the module is identified.

### D-015 Adopt the candidate pin map without continuity tracing (Accepted, owner's call)

The owner chose to skip the five meter checks and use the published LCTech "ESP32 Relay Board x8 Modbus" map
(hardware.md U3) directly. Mitigations instead of tracing:
- `BoardIo` self-tests every bus pin with the internal pull-up/pull-down before driving it. A pin that is
  already driven by something else (wrong map) aborts: nothing is driven and the console prints `PIN FAULT`.
- Output enable is driven HIGH (relays off) first, "all off" is shifted and latched, and only then enabled.
- The `esp32` diagnostic build never lets the lighting logic drive relays (`COLIGHT_LIGHTING_OUTPUTS=0`);
  only bench commands do, one channel at a time, with nothing on the terminals.
- All inputs start `connected = false`, so nothing reaches the lighting logic until a terminal is wired and checked.
If the self-test fails or a relay/input does not match its label, go back to the continuity checks.
`COLIGHT_HARDWARE_VERIFIED` stays 0 until bench tests confirm every relay and input.

### D-016 Bluetooth LE link to the phone app (Accepted)

NimBLE-Arduino, pinned to 2.6.1, one phone at a time. The app sends mode requests into the same state machines as the
buttons, so arbitration (turn signals, passing) is unchanged. NimBLE callbacks only queue commands; the main loop applies
them. Losing the connection changes nothing: the last modes stay and the buttons keep working. Spec: `docs/bluetooth.md`.

### D-017 Pairing code on the USB console (Replaced by D-018)

Commands need a paired, encrypted link. Each pairing uses a new random 6-digit code printed on the serial console, so
only someone with physical access can pair a phone. Paired phones reconnect without a code. Trade-off: pairing a new
phone needs a USB cable, which will be awkward once the controller is mounted. Revisit before Phase 8.

### D-018 Fixed pairing code per module (Provisional)

Each module keeps its own 6-digit code in its flash storage (NVS), so it can be printed on a card and pairing needs no USB
cable. It is random on first start and can be changed with `bt code`. It is never in the firmware or this repo. Trade-off:
a fixed code is weaker than a new one per pairing. Each failed attempt lets a nearby attacker learn part of it, so repeated
attempts can reveal it. Before selling: limit wrong attempts, allow new phones only shortly after ignition on, and give
the owner a way to forget phones without USB.
