#pragma once

#include <stdint.h>

#include "LightingConfig.h"
#include "Timing.h"
#include "Types.h"

namespace colight {

// Controlled output test mode for the bench, with safe test loads only.
// Guards:
//  - must be armed explicitly, and arming is refused while any stock control is active
//  - exits on its own after benchTestTimeoutMs without a command
//  - exits immediately when a stock control (turn, passing, horn) becomes active
//  - by default only one channel may be on at a time
// It is also compiled out of release firmware (COLIGHT_BENCH_TEST).
class BenchTestSession {
 public:
  enum class ExitReason : uint8_t { None, Manual, Timeout, StockActivity };

  bool arm(uint32_t now, bool stockActivity) {
    if (stockActivity) return false;
    active_ = true;
    lastCommandMs_ = now;
    clear();
    exitReason_ = ExitReason::None;
    return true;
  }

  void disarm() { stop(ExitReason::Manual); }

  void update(uint32_t now, bool stockActivity, const LightingConfig& cfg) {
    if (!active_) return;
    if (stockActivity) {
      stop(ExitReason::StockActivity);
    } else if (hasElapsed(now, lastCommandMs_, cfg.benchTestTimeoutMs)) {
      stop(ExitReason::Timeout);
    }
  }

  bool setChannel(uint8_t channel, bool on, uint32_t now, const LightingConfig& cfg) {
    if (!active_ || channel >= kChannelCount) return false;
    if (on && cfg.benchTestSingleChannel) clear();
    outputs_.channels[channel] = on;
    lastCommandMs_ = now;
    return true;
  }

  void allOff(uint32_t now) {
    clear();
    lastCommandMs_ = now;
  }

  bool active() const { return active_; }
  const LampOutputs& outputs() const { return outputs_; }
  ExitReason lastExitReason() const { return exitReason_; }

 private:
  void clear() {
    for (uint8_t i = 0; i < kChannelCount; ++i) outputs_.channels[i] = false;
  }
  void stop(ExitReason reason) {
    if (!active_) return;
    active_ = false;
    clear();
    exitReason_ = reason;
  }

  bool active_ = false;
  uint32_t lastCommandMs_ = 0;
  LampOutputs outputs_;
  ExitReason exitReason_ = ExitReason::None;
};

}  // namespace colight
