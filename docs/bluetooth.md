# Bluetooth protocol

How the [CoLight app](https://github.com/topasi/colight-app) talks to the controller. This file is the source of truth
for both repos. Code: `lib/LightingCore/src/AppProtocol.*` (format, host-tested) and `src/bluetooth/` (radio).

> **Status:** the packet format is host-tested. On 2026-12-29 the diagnostic build was flashed and a phone
> could see `CoLight`. Pairing and commands have not been tried yet.

## Service

Bluetooth LE. The controller advertises as `CoLight` with the service UUID and accepts one phone at a time.

| Item | UUID | Access |
|---|---|---|
| Service | `050af1f1-2ac3-491e-a553-3e3ab4ab04b3` | |
| Command | `35c7888c-7c13-4f99-a83d-52bfa662f6f4` | write with response |
| State | `b22cd54c-4375-42c7-82d4-8af79ea998e2` | read, notify |

Both characteristics need a paired, encrypted connection.

## Command: 3 bytes, app to controller

| Byte | Meaning |
|---|---|
| 0 | Protocol version, `1` |
| 1 | Type |
| 2 | Value |

| Type | Sets | Values |
|---|---|---|
| `1` | Halo | `0` off, `1` white, `2` amber |
| `2` | Main beam | `0` off, `1` low, `2` low + high |
| `3` | Flasher | `0` off, `1` alternating, `2` simultaneous |
| `4` | Brightness | `10` to `100` percent |
| `5` | All off (brightness kept) | `0` |

A successful write only means the packet arrived. Invalid packets are ignored. **The state packet is the truth**: the
app shows what the state says, not what it asked for.

## State: 6 bytes, controller to app

Sent after pairing, on every change (from the app, the buttons or the bike), and after an ignored command.

| Byte | Meaning |
|---|---|
| 0 | Protocol version, `1` |
| 1 | Halo, values as above |
| 2 | Main beam, values as above |
| 3 | Flasher, values as above |
| 4 | Brightness percent |
| 5 | Flags |

| Flag bit | Meaning |
|---|---|
| 0 | Left turn signal active |
| 1 | Right turn signal active |
| 2 | Passing light active |
| 3 | Horn effect running |
| 4 | Welcome effect running |
| 5 | Outputs disabled: modes change but no lamp does (diagnostic build or pin fault) |

Modes are the saved manual modes. While a flag shows an override, the lamps may differ from them.

## Behaviour

- Turn signals and the passing light always win over the app.
- If the phone disconnects, the current modes stay. The buttons keep working.
- Relays cannot dim: brightness is stored and reported but has no effect on relay outputs.
- An app that receives an unknown protocol version must stop sending commands and ask for an update.

## Pairing a phone

Every module has its own fixed 6-digit code. It is saved on the module, not in the firmware, so the same firmware works on
every module and updating it keeps the code. A module without a code makes a random one the first time it starts.

1. Get the module's code: type `bt code` on the USB serial console (`pio device monitor`). It is also printed on each
   pairing attempt.
2. Connect from the app and type the code on the phone. Later connections need no code.

| Console command | Does |
|---|---|
| `bt code` | Shows this module's code |
| `bt code 123456` | Sets a chosen code |
| `bt code new` | Sets a new random code |
| `bt forget` | Removes all paired phones, keeps the code |

Changing the code does not disconnect phones that are already paired.

A phone that does not pair within 60 seconds is disconnected. Up to 3 phones are remembered. `bt forget` on the console
removes them all; then also remove `CoLight` from the phone's Bluetooth settings.
