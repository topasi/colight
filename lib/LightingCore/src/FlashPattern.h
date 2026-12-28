#pragma once

#include <stdint.h>

#include "LightingConfig.h"

namespace colight {

// Lit portion of one burst: pulses x (on + off).
inline uint32_t burstActiveMs(const FlashPattern& p) {
  return static_cast<uint32_t>(p.pulsesPerBurst) * (static_cast<uint32_t>(p.pulseOnMs) + p.pulseOffMs);
}

// Full burst including the dark gap that follows it.
inline uint32_t burstCycleMs(const FlashPattern& p) { return burstActiveMs(p) + p.burstGapMs; }

// Is the lamp lit at time t, measured from the start of a burst?
inline bool burstLit(uint32_t t, const FlashPattern& p) {
  const uint32_t period = static_cast<uint32_t>(p.pulseOnMs) + p.pulseOffMs;
  if (period == 0 || t >= burstActiveMs(p)) return false;
  return (t % period) < p.pulseOnMs;
}

}  // namespace colight
