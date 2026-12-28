#pragma once

#include "OutputDriver.h"

namespace colight {
namespace hw {

// Drives the onboard mechanical relays. On/off only: brightnessPercent is
// ignored, because PWM through a mechanical relay would destroy it.
// Unassigned pins (Pins.h) are skipped entirely.
class RelayOutputDriver : public OutputDriver {
 public:
  void begin() override;
  void apply(const LampOutputs& outputs) override;
  void allOff() override;
  bool channelState(uint8_t channel) const override;

 private:
  void write(uint8_t pinIndex, bool on);

  bool state_[kChannelCount] = {};
};

}  // namespace hw
}  // namespace colight
