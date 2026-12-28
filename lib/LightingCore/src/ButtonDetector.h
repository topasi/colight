#pragma once

#include <stdint.h>

#include "Debouncer.h"
#include "LightingConfig.h"
#include "Types.h"

namespace colight {

// Debounced short/long press detection for one logical button.
//  - Short fires on release when the hold was shorter than longPressMs.
//  - Long fires once, while still held, as soon as longPressMs is reached;
//    the following release fires nothing (a long press never also gives a short).
//  - A button held at startup, or for stuckButtonMs, is ignored until released.
class ButtonDetector {
 public:
  void begin(bool rawPressed, uint32_t now);
  PressEvent update(bool rawPressed, uint32_t now, const LightingConfig& cfg);

  bool pressed() const { return debouncer_.state(); }
  bool stuck() const { return state_ == State::Stuck; }

 private:
  enum class State : uint8_t { Idle, Pressed, LongFired, Stuck, WaitRelease };

  Debouncer debouncer_;
  State state_ = State::Idle;
  uint32_t pressStartMs_ = 0;
};

}  // namespace colight
