#pragma once

#include <stdint.h>

namespace colight {

// millis() wraps every ~49.7 days. Unsigned subtraction gives the correct
// elapsed time across the wrap as long as the interval itself is shorter than
// the wrap period, so never compare raw timestamps with < or >.
inline uint32_t elapsedMs(uint32_t now, uint32_t since) { return now - since; }

inline bool hasElapsed(uint32_t now, uint32_t since, uint32_t durationMs) {
  return elapsedMs(now, since) >= durationMs;
}

}  // namespace colight
