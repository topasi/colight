#pragma once

#include <stdint.h>

#include "LightingConfig.h"
#include "Timing.h"
#include "Types.h"

namespace colight {

// Ignition welcome effect. Whole white halo rings only: the lamps expose one
// white wire each, so individual LED segments cannot be assumed controllable.
// If testing shows the lamp plays its own circular animation when the white
// wire is energized, SyncWhite with a long enough duration triggers it.
// Never touches the beams.
class StartupAnimation {
 public:
  void start(uint32_t now, const LightingConfig& cfg) {
    running_ = cfg.startupEnabled && cfg.startupType != StartupAnimationType::None && cfg.startupDurationMs > 0;
    startMs_ = now;
  }

  void cancel() { running_ = false; }

  void update(uint32_t now, const LightingConfig& cfg) {
    if (running_ && hasElapsed(now, startMs_, cfg.startupDurationMs)) running_ = false;
  }

  bool running() const { return running_; }

  bool whiteOn(Side side, uint32_t now, const LightingConfig& cfg) const {
    if (!running_) return false;
    switch (cfg.startupType) {
      case StartupAnimationType::SyncWhite:
        return true;
      case StartupAnimationType::LeftToRight:
        return side == Side::Left || hasElapsed(now, startMs_, cfg.startupStepMs);
      default:
        return false;
    }
  }

 private:
  bool running_ = false;
  uint32_t startMs_ = 0;
};

}  // namespace colight
