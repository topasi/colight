<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/images/colight-logo-dark.svg" />
  <img src="docs/images/colight-logo-light.svg" alt="CoLight" width="220" />
</picture>

# CoLight Controller

Custom controller for four CoLight Apex auxiliary lamps on a Honda CB500 Hornet 2024. It replaces both original
CoLight controllers with a single ESP32 relay module and adds stock-switch integration: turn signal and hazard priority,
passing-light and horn overrides, configurable flasher patterns, an ignition welcome effect, and room for dimming,
a phone app and OTA updates later.

> **Status: pre-hardware.** The DIYMORE ESP32 module and test gear have not arrived. Lighting logic and host tests
> are written. **Every GPIO, polarity and wire function is unverified**, and uploading is disabled in
> `platformio.ini` on purpose. See [docs/plan.md](docs/plan.md).

## Layout

```text
platformio.ini            envs: native (host tests), esp32 (bench), esp32_release
include/Pins.h            UNVERIFIED pin map, all pins unassigned
include/Version.h
lib/LightingCore/src/     hardware-independent logic (state machines + priority arbitration)
  AppProtocol.*           byte format spoken with the phone app
  LightingEngine.*        owns all controllers, arbitrates halo and beam outputs
  LightingConfig.*        every tunable value (PROVISIONAL ones marked)
  ButtonDetector.*        debounce, short/long press, stuck-button handling
  TurnSignalTracker.h     retriggerable turn-signal window
  ModeControllers.h       halo / beam / dimming mode machines
  FlasherController.h     alternating + simultaneous patterns
  HornController.h        edge-triggered horn burst, cooldown, no queuing
  StartupAnimation.h      ignition welcome effect (whole rings only)
  BenchTestSession.h      guarded output test mode
src/main.cpp              setup/loop, watchdog, reset reason
src/hardware/             InputReader, OutputDriver interface, RelayOutputDriver
src/bluetooth/            BluetoothLink: phone app connection (docs/bluetooth.md)
src/diagnostics/          SerialConsole (status, events, bench test commands)
test/                     Unity host tests (committed, run in CI)
docs/                     requirements, hardware, wiring, decisions, plan, testing/
```

## Toolchain (Windows, no IDE)

1. PlatformIO Core: `pip install --user platformio` (or the official installer script), then check `pio --version`.
2. Host tests need a C/C++ compiler on `PATH`. On Windows install MinGW-w64, for example
   `winget install BrechtSanders.WinLibs.POSIX.UCRT`, then open a new terminal and check `g++ --version`.
3. CH340 USB-serial driver: only needed when the board arrives (Phase 2).

## Commands

```powershell
pio test -e native          # host unit tests of the lighting logic
pio run -e esp32            # bench firmware (serial test mode compiled in)
pio run -e esp32_release    # road firmware (no test mode)
pio device monitor          # serial console at 115200 (after the board is verified)
```

`pio run -t upload` deliberately fails until Phase 1 is complete.

## Behaviour summary

| Output group | Priority (highest first) |
|---|---|
| Halos, per side | stock turn signal / hazard → manual halo mode → ignition welcome effect |
| Beams | stock passing → horn effect (off by default) → manual flasher → manual beam mode |

Temporary overrides never change the saved manual modes. Full details: [docs/requirements.md](docs/requirements.md).

## Phone app

The [CoLight app](https://github.com/topasi/colight-app) connects over Bluetooth LE. Pairing needs the module's own
6-digit code (`bt code` on the USB serial console shows it). Format and pairing steps: [docs/bluetooth.md](docs/bluetooth.md).

## Safety

Bench work uses a current-limited supply and test loads. Do not ride with untested firmware, and do not use
flasher or horn-strobe functions where they could dazzle or confuse other road users. Check Philippine LTO rules on
auxiliary lighting before road use.
