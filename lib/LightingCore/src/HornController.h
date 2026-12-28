#pragma once

#include <stdint.h>

#include "Debouncer.h"
#include "FlashPattern.h"
#include "LightingConfig.h"

namespace colight {

// Horn lighting override: one short burst of synchronized low+high pulses per
// horn press. Edge-triggered, so holding the horn never retriggers it. Events
// are never queued: a press while suppressed (passing light active), disabled
// or cooling down is simply dropped.
class HornController {
 public:
  void begin(bool rawHorn, uint32_t now) {
    debouncer_.reset(rawHorn, now);  // horn already held at startup is not an edge
    running_ = false;
    coolingDown_ = false;
  }

  void update(bool rawHorn, bool suppressed, uint32_t now, const LightingConfig& cfg) {
    const bool pressedEdge = debouncer_.update(rawHorn, now, cfg.stockDebounceMs) && debouncer_.state();

    if (running_ && hasElapsed(now, startMs_, burstActiveMs(cfg.hornPattern))) finish(now);
    if (coolingDown_ && hasElapsed(now, endMs_, cfg.hornCooldownMs)) coolingDown_ = false;

    if (!cfg.hornFlashEnabled) {
      running_ = false;
      return;
    }
    if (suppressed) {
      if (running_) finish(now);  // passing light wins; the effect does not resume later
      return;
    }
    if (!pressedEdge) return;

    if (running_) {
      if (cfg.hornRetrigger == HornRetrigger::RestartOnNewPress) startMs_ = now;
      return;
    }
    if (coolingDown_) return;

    running_ = true;
    startMs_ = now;
  }

  bool hornPressed() const { return debouncer_.state(); }
  bool running() const { return running_; }
  bool lampsOn(uint32_t now, const LightingConfig& cfg) const {
    return running_ && burstLit(elapsedMs(now, startMs_), cfg.hornPattern);
  }

 private:
  void finish(uint32_t now) {
    running_ = false;
    coolingDown_ = true;
    endMs_ = now;
  }

  Debouncer debouncer_;
  bool running_ = false;
  bool coolingDown_ = false;
  uint32_t startMs_ = 0;
  uint32_t endMs_ = 0;
};

}  // namespace colight
