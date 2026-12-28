#pragma once

// Simulated motorcycle + switch for host tests: drives LightingEngine with a
// virtual 1 ms clock so timing behaviour is deterministic.

#include <stdint.h>

#include "LightingConfig.h"
#include "LightingEngine.h"
#include "Types.h"

namespace colight {
namespace testing {

struct EngineHarness {
  LightingConfig cfg;
  LightingEngine engine{cfg};
  EngineInputs in;
  LampOutputs out;
  uint32_t now;

  explicit EngineHarness(uint32_t startMs = 1000) : now(startMs) {}

  void begin(bool playStartup = false) {
    sanitize(cfg);
    engine.begin(in, now, playStartup);
    out = engine.update(in, now);
  }

  void advance(uint32_t ms) {
    for (uint32_t i = 0; i < ms; ++i) {
      ++now;
      out = engine.update(in, now);
    }
  }

  void press(Button b, uint32_t holdMs) {
    in.buttons[idx(b)] = true;
    advance(holdMs);
    in.buttons[idx(b)] = false;
    advance(cfg.buttonDebounceMs + 5u);
  }

  void shortPress(Button b) { press(b, 200); }
  void longPress(Button b) { press(b, cfg.longPressMs + 100u); }

  // One stock blink: line high for onMs, then low for offMs.
  void blink(bool left, bool right, uint32_t onMs = 350, uint32_t offMs = 350) {
    in.stock.leftTurn = left;
    in.stock.rightTurn = right;
    advance(onMs);
    in.stock.leftTurn = false;
    in.stock.rightTurn = false;
    advance(offMs);
  }

  bool on(Channel c) const { return out.get(c); }
  const EngineStatus& status() const { return engine.status(); }
};

}  // namespace testing
}  // namespace colight
