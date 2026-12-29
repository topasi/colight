#pragma once

#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <stdint.h>

#include <atomic>

#include "AppProtocol.h"
#include "LightingEngine.h"

class NimBLECharacteristic;

namespace colight {
namespace ble {

// Bluetooth LE link to the phone app. Spec: docs/bluetooth.md.
//
// NimBLE runs its callbacks in its own task. They only queue decoded commands
// and set flags; poll() applies everything from the main loop, so the lighting
// logic is never touched from two tasks. If Bluetooth fails, lighting continues.
class BluetoothLink {
 public:
  // Call last in setup(), after the outputs are in a known state.
  void begin();

  // Call every loop. Applies queued commands and reports state changes.
  void poll(LightingEngine& engine, bool outputsEnabled, uint32_t now);

  // Removes every paired phone and drops the current connection.
  void forgetPhones();

  // This module's own pairing code. It is saved on the module, not in the firmware.
  void printPairingCode() const;
  void setPairingCode(uint32_t code);
  void setRandomPairingCode();

  void printStatus() const;

 private:
  friend class ServerEvents;
  friend class CommandEvents;

  static constexpr uint16_t kNoConnection = 0xFFFF;

  void loadPairingCode();
  void dropUnpairedPhone(uint32_t now);
  void applyCommands(LightingEngine& engine, uint32_t now);
  void reportState(const EngineStatus& status, bool outputsEnabled);

  QueueHandle_t commands_ = nullptr;
  NimBLECharacteristic* state_ = nullptr;
  bool running_ = false;

  // Written by the main loop, read by the NimBLE task.
  std::atomic<uint32_t> pairingCode_{0};

  // Written by the NimBLE task, read by the main loop.
  std::atomic<uint16_t> connection_{kNoConnection};
  std::atomic<bool> paired_{false};
  std::atomic<bool> resendState_{false};

  // Main loop only.
  uint16_t timedConnection_ = kNoConnection;
  uint32_t connectedAtMs_ = 0;
  uint8_t lastState_[kAppStateSize] = {};
};

}  // namespace ble
}  // namespace colight
