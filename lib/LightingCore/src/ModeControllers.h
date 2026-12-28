#pragma once

// The three small "what did the rider ask for" state machines. They only hold
// the saved manual mode; temporary overrides never write to them.

#include <stdint.h>

#include "LightingConfig.h"
#include "Types.h"

namespace colight {

// OFF -> WHITE -> AMBER -> WHITE -> AMBER ...   Long press from anywhere -> OFF.
class HaloController {
 public:
  void reset() { mode_ = HaloMode::Off; }
  void onEvent(PressEvent e) {
    if (e == PressEvent::Short) {
      mode_ = (mode_ == HaloMode::White) ? HaloMode::Amber : HaloMode::White;
    } else if (e == PressEvent::Long) {
      mode_ = HaloMode::Off;
    }
  }
  HaloMode mode() const { return mode_; }

 private:
  HaloMode mode_ = HaloMode::Off;
};

// OFF -> LOW -> COMBINED -> LOW -> COMBINED ...   Long press -> OFF.
class BeamController {
 public:
  void reset() { mode_ = BeamMode::Off; }
  void onEvent(PressEvent e) {
    if (e == PressEvent::Short) {
      mode_ = (mode_ == BeamMode::Low) ? BeamMode::Combined : BeamMode::Low;
    } else if (e == PressEvent::Long) {
      mode_ = BeamMode::Off;
    }
  }
  BeamMode mode() const { return mode_; }

 private:
  BeamMode mode_ = BeamMode::Off;
};

// Brightness: 100% after ignition, then Level 1 -> 2 -> 3 -> 1 ... per short
// press. Long press returns to 100%. Never reaches 0%.
class DimmingController {
 public:
  void reset() { level_ = kDefault; }
  void onEvent(PressEvent e) {
    if (e == PressEvent::Short) {
      level_ = (level_ == kDefault || level_ + 1 >= kBrightnessLevelCount) ? 0 : level_ + 1;
    } else if (e == PressEvent::Long) {
      reset();
    }
  }
  // 0 = ignition default (100%), otherwise 1..kBrightnessLevelCount.
  uint8_t levelNumber() const { return level_ == kDefault ? 0 : level_ + 1; }

  uint8_t percent(const LightingConfig& cfg) const {
    const uint8_t p = (level_ == kDefault) ? 100 : cfg.brightnessLevels[level_];
    return p < cfg.minBrightnessPercent ? cfg.minBrightnessPercent : p;
  }

 private:
  static constexpr uint8_t kDefault = 0xFF;
  uint8_t level_ = kDefault;
};

}  // namespace colight
