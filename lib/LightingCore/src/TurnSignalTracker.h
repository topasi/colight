#pragma once

#include <stdint.h>

#include "Debouncer.h"
#include "LightingConfig.h"

namespace colight {

// Follows one stock turn-signal line.
//  active():  the override window. Starts on the first pulse and stays on
//             through the dark gaps; ends turnSignalTimeoutMs after the line
//             was last seen high (retriggerable, non-blocking timeout).
//  lampOn():  the amber halo level while active: mirrors the stock pulse.
// Hazards need no special case: both trackers go active and each mirrors its
// own stock line, which the motorcycle already keeps in sync.
class TurnSignalTracker {
 public:
  void begin(bool rawLevel, uint32_t now) {
    debouncer_.reset(rawLevel, now);
    active_ = rawLevel;
    lastHighMs_ = now;
  }

  void update(bool rawLevel, uint32_t now, const LightingConfig& cfg) {
    debouncer_.update(rawLevel, now, cfg.stockDebounceMs);
    if (debouncer_.state()) {
      active_ = true;
      lastHighMs_ = now;
    } else if (active_ && hasElapsed(now, lastHighMs_, cfg.turnSignalTimeoutMs)) {
      active_ = false;
    }
  }

  bool active() const { return active_; }
  bool level() const { return debouncer_.state(); }
  bool lampOn() const { return active_ && debouncer_.state(); }

 private:
  Debouncer debouncer_;
  bool active_ = false;
  uint32_t lastHighMs_ = 0;
};

}  // namespace colight
