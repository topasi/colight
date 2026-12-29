#pragma once

#include <stdint.h>

#include "BenchTestSession.h"
#include "LightingConfig.h"
#include "LightingEngine.h"
#include "bluetooth/BluetoothLink.h"
#include "hardware/BoardIo.h"

namespace colight {
namespace diag {

// Line-based serial console at 115200 baud. Never blocks: poll() reads only
// what has already arrived.
//
//   help | status | config | version | watch on|off | reboot
//   bt forget
//   bench arm BENCH | bench off | out <1-8> on|off | alloff   (bench builds only)
//
// Raw input changes, button events and override changes are logged as they happen.
class SerialConsole {
 public:
  SerialConsole(const LightingConfig& cfg, const LightingEngine& engine, const hw::BoardIo& io,
                ble::BluetoothLink& bluetooth, BenchTestSession* bench);

  void begin(const char* resetReason, bool coldStart);
  void poll(uint32_t now);

 private:
  void handleLine(char* line, uint32_t now);
  void handleBluetooth(char* args);
  void handleBench(char* args, uint32_t now);
  void handleOut(char* args, uint32_t now);
  void logChanges();
  void printHelp() const;
  void printStatus() const;
  void printConfig() const;

  const LightingConfig& cfg_;
  const LightingEngine& engine_;
  const hw::BoardIo& io_;
  ble::BluetoothLink& bluetooth_;
  BenchTestSession* bench_;

  char line_[64] = {};
  uint8_t lineLen_ = 0;
  bool watch_ = false;
  uint32_t lastWatchMs_ = 0;
  EngineStatus prev_;
  uint8_t prevRawIn_ = 0xFF;
  bool benchWasActive_ = false;
};

}  // namespace diag
}  // namespace colight
