#include "ButtonDetector.h"

namespace colight {

void ButtonDetector::begin(bool rawPressed, uint32_t now) {
  debouncer_.reset(rawPressed, now);
  // Held at power-up: could be a stuck or water-shorted switch. Don't act on it.
  state_ = rawPressed ? State::WaitRelease : State::Idle;
  pressStartMs_ = now;
}

PressEvent ButtonDetector::update(bool rawPressed, uint32_t now, const LightingConfig& cfg) {
  debouncer_.update(rawPressed, now, cfg.buttonDebounceMs);
  const bool down = debouncer_.state();

  switch (state_) {
    case State::Idle:
      if (down) {
        state_ = State::Pressed;
        pressStartMs_ = now;
      }
      return PressEvent::None;

    case State::Pressed:
      if (!down) {
        state_ = State::Idle;
        return PressEvent::Short;
      }
      if (hasElapsed(now, pressStartMs_, cfg.longPressMs)) {
        state_ = State::LongFired;
        return PressEvent::Long;
      }
      return PressEvent::None;

    case State::LongFired:
      if (!down) {
        state_ = State::Idle;
      } else if (hasElapsed(now, pressStartMs_, cfg.stuckButtonMs)) {
        state_ = State::Stuck;
      }
      return PressEvent::None;

    case State::Stuck:
    case State::WaitRelease:
      if (!down) state_ = State::Idle;
      return PressEvent::None;
  }
  return PressEvent::None;
}

}  // namespace colight
