#pragma once

#include <stdint.h>

#include "OutputDriver.h"
#include "Types.h"

namespace colight {
namespace hw {

// The DIYMROE board's inputs and relays, behind a 74HC165 and a 74HC595 that
// share clock and latch lines. One transfer reads all 8 inputs and rewrites
// all 8 relays. This is the only class that knows the board's wiring; the
// lighting logic sees EngineInputs and LampOutputs.
//
// begin() runs a pin self-test before driving anything. If a pin the firmware
// would drive is already being driven by something else (wrong pin map), the
// board is left untouched: every pin stays an input and no relay is driven.
class BoardIo : public OutputDriver {
 public:
  enum class Health : uint8_t { NotStarted, Ok, PinFault };

  void begin() override;
  void apply(const LampOutputs& outputs) override;
  void allOff() override;
  bool channelState(uint8_t channel) const override;

  // Refresh inputs (and re-assert relays) at most once per millisecond.
  void poll(uint32_t now);

  EngineInputs readInputs() const;
  uint8_t rawInputs() const { return rawIn_; }
  uint8_t rawOutputs() const { return outByte_; }
  Health health() const { return health_; }
  const char* healthDetail() const { return detail_; }

 private:
  void transfer();
  void shiftOutByte(uint8_t value);
  void pulseLatch();

  Health health_ = Health::NotStarted;
  char detail_[160] = "not started";
  uint8_t outByte_ = 0xFF;
  uint8_t rawIn_ = 0xFF;
  bool state_[kChannelCount] = {};
  uint32_t lastPollMs_ = 0;
};

}  // namespace hw
}  // namespace colight
