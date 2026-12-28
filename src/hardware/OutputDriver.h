#pragma once

#include <stdint.h>

#include "Types.h"

namespace colight {
namespace hw {

// Boundary between lighting decisions and physical switching. The lighting
// engine produces LampOutputs; a driver turns them into relay coils today and
// into MOSFET/high-side switch gates (with PWM brightness) later, without the
// state machines changing.
class OutputDriver {
 public:
  virtual ~OutputDriver() = default;

  // Put every output into its OFF state. Must be the first thing setup() does.
  virtual void begin() = 0;
  virtual void apply(const LampOutputs& outputs) = 0;
  virtual void allOff() = 0;

  // Last commanded state of a logical channel (for diagnostics).
  virtual bool channelState(uint8_t channel) const = 0;
};

}  // namespace hw
}  // namespace colight
