#pragma once

#include <stdint.h>

#include "FlashPattern.h"
#include "LightingConfig.h"
#include "Timing.h"
#include "Types.h"

namespace colight {

// Manual flasher: OFF -> ALTERNATING -> SIMULTANEOUS -> ALTERNATING ...
// Long press -> OFF, which hands the beams back to the saved manual beam mode.
//  Alternating:  left burst, gap, right burst, gap, repeat.
//  Simultaneous: both sides burst together, gap, repeat.
// The pattern is computed from the start time, so both sides stay in sync.
class FlasherController {
 public:
  void reset() { mode_ = FlasherMode::Off; }

  void onEvent(PressEvent e, uint32_t now) {
    if (e == PressEvent::Short) {
      mode_ = (mode_ == FlasherMode::Alternating) ? FlasherMode::Simultaneous : FlasherMode::Alternating;
      startMs_ = now;
    } else if (e == PressEvent::Long) {
      mode_ = FlasherMode::Off;
    }
  }

  // Re-sending the running mode does not restart its pattern.
  void set(FlasherMode m, uint32_t now) {
    if (m == mode_) return;
    mode_ = m;
    startMs_ = now;
  }

  FlasherMode mode() const { return mode_; }

  bool sideLit(Side side, uint32_t now, const LightingConfig& cfg) const {
    if (mode_ == FlasherMode::Off) return false;
    const uint32_t elapsed = elapsedMs(now, startMs_);

    if (mode_ == FlasherMode::Simultaneous) {
      const FlashPattern& p = cfg.simultaneous;
      const uint32_t cycle = burstCycleMs(p);
      return cycle > 0 && burstLit(elapsed % cycle, p);
    }

    const FlashPattern& p = cfg.alternating;
    const uint32_t cycle = burstCycleMs(p);
    if (cycle == 0) return false;
    const uint32_t t = elapsed % (2 * cycle);
    const Side burstSide = (t < cycle) ? Side::Left : Side::Right;
    return side == burstSide && burstLit(t % cycle, p);
  }

 private:
  FlasherMode mode_ = FlasherMode::Off;
  uint32_t startMs_ = 0;
};

}  // namespace colight
