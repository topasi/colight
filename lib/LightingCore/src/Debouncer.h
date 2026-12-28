#pragma once

#include <stdint.h>

#include "Timing.h"

namespace colight {

// Accepts a new level only after it has been stable for debounceMs.
class Debouncer {
 public:
  void reset(bool level, uint32_t now) {
    stable_ = level;
    candidate_ = level;
    candidateSinceMs_ = now;
  }

  // Returns true when the stable level changed on this call.
  bool update(bool raw, uint32_t now, uint16_t debounceMs) {
    if (raw != candidate_) {
      candidate_ = raw;
      candidateSinceMs_ = now;
    }
    if (candidate_ != stable_ && hasElapsed(now, candidateSinceMs_, debounceMs)) {
      stable_ = candidate_;
      return true;
    }
    return false;
  }

  bool state() const { return stable_; }

 private:
  bool stable_ = false;
  bool candidate_ = false;
  uint32_t candidateSinceMs_ = 0;
};

}  // namespace colight
