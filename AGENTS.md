# CoLight controller: project instructions

ESP32 firmware that replaces both original CoLight controllers on a Honda CB500 Hornet 2024 and drives four
CoLight Apex auxiliary lamps (2 × 4.5", 2 × 3.5"). The owner is an experienced software engineer who is new to
electronics: explain electrical reasoning in plain terms and go one hardware step at a time.

## Where things live

- `docs/requirements.md`: confirmed functional requirements (source of truth, REQ-ids).
- `docs/hardware.md`: hardware facts and every open uncertainty, each marked VERIFIED or UNVERIFIED.
- `docs/wiring.md`: provisional logical wiring. Nothing in it is final.
- `docs/decisions.md`: design decisions (D-ids). Add one when a choice is made.
- `docs/plan.md`: phase plan and status. Update status as phases progress.
- `docs/testing/`: step-by-step hardware test procedures with blank record sheets.
- `lib/LightingCore/`: hardware-independent lighting logic. No Arduino headers, no GPIO, so it builds on the host.
- `src/`: Arduino glue only (pins, relays, serial console, watchdog).
- `include/Pins.h`: the only place GPIO numbers and polarities live. All are `kUnassigned` until verified.
- `test/`: Unity tests for `lib/LightingCore`, run on the host. Committed (project exception to the global rule, D-010).
- `AGENTS.md`, `CLAUDE.md` and any `.claude/` project files are committed too.

## Hardware safety rules (non-negotiable)

- Never invent GPIO numbers, polarities, voltages or wire functions. Use only values the owner has measured,
  and record them in `docs/hardware.md` with how they were verified before changing `include/Pins.h`.
- Never upload, erase or flash a board without the owner's explicit confirmation for that specific action.
  The `upload_command` guard in `platformio.ini` stays until Phase 1 is complete and the owner says to remove it.
- Back up the factory firmware (`esptool read_flash`) before the first flash.
- Before any electrical step, state what could go wrong and how the owner should protect against it
  (fuse, current limit, test load, disconnecting the lamp). Wait for the owner's measurements before making any
  electrical decision that depends on them.
- Never suggest applying 12 V to an unidentified wire, or connecting 12 V directly to an ESP32 GPIO.
- Stock motorcycle circuits (turn signals, horn, passing, headlight) must keep working if the ESP32 fails.
  Taps must be high-impedance and must not load the stock signal.
- Mechanical relays are on/off only. Never PWM them.

## Firmware rules

- C++17, Arduino framework on ESP32, PlatformIO Core CLI. No VS Code or Arduino IDE.
- Non-blocking: no `delay()` in firmware logic. Every timing uses `hasElapsed()` from `Timing.h` (rollover-safe).
- All tunables live in `LightingConfig` (`lib/LightingCore/src/LightingConfig.h`); mark unmeasured ones PROVISIONAL.
- Lighting decisions belong in `LightingEngine`; physical switching belongs in an `OutputDriver`. Keep that split
  so relays can be swapped for MOSFET drivers without touching state machines.
- New lighting behaviour gets a host test in `test/` first. Run: `pio test -e native`.
- Builds: `pio run -e esp32` (bench firmware with serial test mode), `pio run -e esp32_release` (no test mode).
- Horn-triggered flashing stays disabled by default (`hornFlashEnabled = false`).
