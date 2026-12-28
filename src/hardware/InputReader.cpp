#include "InputReader.h"

#include <Arduino.h>

namespace colight {
namespace hw {

namespace {

bool isActive(const pins::InputPin& p) {
  if (p.gpio == pins::kUnassigned) return false;
  const bool high = digitalRead(p.gpio) == HIGH;
  return high == p.activeWhenGpioHigh;
}

}  // namespace

void InputReader::begin() {
  for (const pins::InputPin& p : pins::kInputPins) {
    if (p.gpio == pins::kUnassigned) continue;
    switch (p.pull) {
      case pins::Pull::Up: pinMode(p.gpio, INPUT_PULLUP); break;
      case pins::Pull::Down: pinMode(p.gpio, INPUT_PULLDOWN); break;
      default: pinMode(p.gpio, INPUT); break;
    }
  }
}

EngineInputs InputReader::read() const {
  EngineInputs in;
  in.ignitionOn = true;  // V1: powered from ACC, so running means ignition on

  for (const pins::InputPin& p : pins::kInputPins) {
    const bool active = isActive(p);
    switch (p.function) {
      case pins::InputFunction::LeftTurn: in.stock.leftTurn = active; break;
      case pins::InputFunction::RightTurn: in.stock.rightTurn = active; break;
      case pins::InputFunction::Passing: in.stock.passing = active; break;
      case pins::InputFunction::Horn: in.stock.horn = active; break;
      case pins::InputFunction::ButtonMainBeam: in.buttons[idx(Button::MainBeam)] = active; break;
      case pins::InputFunction::ButtonFlasher: in.buttons[idx(Button::Flasher)] = active; break;
      case pins::InputFunction::ButtonHalo: in.buttons[idx(Button::Halo)] = active; break;
      case pins::InputFunction::ButtonDimmer: in.buttons[idx(Button::Dimmer)] = active; break;
    }
  }
  return in;
}

int8_t InputReader::rawLevel(uint8_t inputIndex) const {
  if (inputIndex >= pins::kInputPinCount) return -1;
  const pins::InputPin& p = pins::kInputPins[inputIndex];
  if (p.gpio == pins::kUnassigned) return -1;
  return digitalRead(p.gpio) == HIGH ? 1 : 0;
}

}  // namespace hw
}  // namespace colight
