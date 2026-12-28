#include "RelayOutputDriver.h"

#include <Arduino.h>

#include "Pins.h"

namespace colight {
namespace hw {

namespace {

uint8_t levelFor(const pins::OutputPin& p, bool on) { return (on == p.activeHigh) ? HIGH : LOW; }

}  // namespace

void RelayOutputDriver::begin() {
  for (uint8_t i = 0; i < pins::kOutputPinCount; ++i) {
    const pins::OutputPin& p = pins::kOutputPins[i];
    state_[idx(p.channel)] = false;
    if (p.gpio == pins::kUnassigned) continue;
    // Latch the OFF level before switching the pin to output so it never
    // glitches ON. What the relay does *during reset*, before this runs, is a
    // hardware property that Phase 2 must measure.
    digitalWrite(p.gpio, levelFor(p, false));
    pinMode(p.gpio, OUTPUT);
    digitalWrite(p.gpio, levelFor(p, false));
  }
}

void RelayOutputDriver::apply(const LampOutputs& outputs) {
  for (uint8_t i = 0; i < pins::kOutputPinCount; ++i) {
    const bool on = outputs.get(pins::kOutputPins[i].channel);
    if (on != state_[idx(pins::kOutputPins[i].channel)]) write(i, on);
  }
}

void RelayOutputDriver::allOff() {
  for (uint8_t i = 0; i < pins::kOutputPinCount; ++i) write(i, false);
}

bool RelayOutputDriver::channelState(uint8_t channel) const {
  return channel < kChannelCount ? state_[channel] : false;
}

void RelayOutputDriver::write(uint8_t pinIndex, bool on) {
  const pins::OutputPin& p = pins::kOutputPins[pinIndex];
  state_[idx(p.channel)] = on;
  if (p.gpio == pins::kUnassigned) return;
  digitalWrite(p.gpio, levelFor(p, on));
}

}  // namespace hw
}  // namespace colight
