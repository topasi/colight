# Project plan

## Understanding (summary)

One ESP32 module replaces both CoLight controllers. It reads the stock turn signals, passing and horn lines plus the
CoLight 3-button switch, and drives the four lamps' halo and beam functions. It keeps the original behaviours
(halo white/amber, low/combined beams, two flasher patterns) and adds stock-switch priority, a welcome effect and
configurability. Dimming, a phone app and OTA come later. Safety and the bike's own functions come first:
nothing is wired from assumptions.

## What can be built now vs what needs hardware

| Can be done without hardware (done or in progress) | Needs electrical testing first |
|---|---|
| Halo / beam / flasher / dimming state machines | GPIO map, relay and input polarity (Phase 1–2) |
| Short/long press, debounce, stuck-button logic | CoLight switch pinout and interface type (Phase 3) |
| Turn-signal window, hazard handling | Lamp control mechanism: how low/high/flash/brightness are selected (Phase 4) |
| Passing / horn / flasher priority arbitration | Whether the white-halo animation is inside the lamp (Phase 5) |
| Welcome effect sequencing | Real timing values: stock blink rate, original flash patterns, debounce |
| Rollover-safe timing, config sanitising | Input thresholds and loading of bike signals |
| Diagnostics output format, bench test guards | Relay suitability, load and inrush currents, fuse sizes (Phase 2, 8) |
| Host unit tests of all of the above | Power robustness during cranking, transient protection (Phase 8) |
| PlatformIO project, CI build, docs | Factory firmware backup, flash layout and offsets (Phase 1) |

## Phases

| # | Phase | Procedure | Status |
|---|---|---|---|
| 0 | Preparation: requirements, architecture, host-tested logic, test procedures | this repo | **Done (awaiting toolchain install to run tests)** |
| 1 | DIYMORE module identification + firmware backup | [phase-1](testing/phase-1-module-identification.md) | **In progress** (board arrived 2026-12-29) |
| 2 | Module bench testing (USB, inputs, unloaded relays, reset behaviour, test loads) | [phase-2](testing/phase-2-module-bench.md) | Waiting |
| 3 | CoLight 3-button switch identification | [phase-3](testing/phase-3-colight-switch.md) | Waiting |
| 4 | Original controller reverse engineering (lamp-side signals) | [phase-4](testing/phase-4-controller-reverse-engineering.md) | Waiting |
| 5 | White halo animation tests A/B/C | [phase-5](testing/phase-5-halo-animation.md) | Waiting |
| 6 | Feature-by-feature firmware bring-up on the bench | [phase-6-7](testing/phase-6-7-firmware-and-integration.md) | Waiting |
| 7 | Integration and fault testing | [phase-6-7](testing/phase-6-7-firmware-and-integration.md) | Waiting |
| 8 | Motorcycle installation | [phase-8](testing/phase-8-installation.md) | Waiting |

Decision gates:

- **After Phase 1–2:** fill `include/Pins.h`, set `COLIGHT_HARDWARE_VERIFIED 1`, replace the upload guard. Only with owner confirmation.
- **After Phase 4:** decide the output hardware (D-013) and whether the 8-channel map holds (hardware.md U1).
- **After Phase 5:** choose the welcome effect (built-in circular vs SyncWhite vs LeftToRight).
- **Before Phase 8:** all Phase 7 cases pass on the bench, including ESP32-failure behaviour.

## Android / remote build workflow (to finalise after Phase 1)

- **CI:** `.github/workflows/firmware.yml` builds `esp32_release` and uploads `bootloader.bin`, `partitions.bin`,
  `firmware.bin` as an artifact (plus `boot_app0.bin` from the framework package).
- **Flashing from a phone:** download the artifact to Android, flash with an ESP32 flasher app over USB-OTG (CH340).
  Typical offsets for a classic ESP32 with the default Arduino partition table are `0x1000` bootloader, `0x8000`
  partitions, `0xE000` boot_app0, `0x10000` app. **These are not confirmed for this board**; Phase 1 confirms the chip
  and flash layout before anything is flashed.
- **SerialFlow Android IDE**: optional on-phone compile. Evaluate after the desktop workflow works.
- **OTA:** future, authenticated only, after the app/BLE layer exists.
