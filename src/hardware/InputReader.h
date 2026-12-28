#pragma once

#include <stdint.h>

#include "Pins.h"
#include "Types.h"

namespace colight {
namespace hw {

// Reads the optocoupler inputs and turns raw GPIO levels into logical inputs
// using the polarity table in Pins.h. This is the only place that knows how a
// physical switch is wired: moving from the CoLight switch to Spirit Beast L2
// switches means editing the Pins.h table. If Phase 3 finds the CoLight switch
// is encoded (resistor ladder, serial), add a decoder here that fills the same
// EngineInputs::buttons[] array; the lighting logic stays untouched.
class InputReader {
 public:
  void begin();
  EngineInputs read() const;

  // Raw GPIO level for diagnostics: 1/0, or -1 when the pin is unassigned.
  int8_t rawLevel(uint8_t inputIndex) const;
};

}  // namespace hw
}  // namespace colight
