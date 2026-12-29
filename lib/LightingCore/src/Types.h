#pragma once

// Shared vocabulary for the lighting logic. Nothing in this library touches
// hardware: inputs arrive as logical booleans ("function active"), outputs
// leave as logical channels ("lamp element should be lit").

#include <stdint.h>

namespace colight {

enum class Side : uint8_t { Left = 0, Right = 1 };
constexpr uint8_t kSideCount = 2;

enum class HaloMode : uint8_t { Off, White, Amber };
enum class BeamMode : uint8_t { Off, Low, Combined };
enum class FlasherMode : uint8_t { Off, Alternating, Simultaneous };

// Logical buttons. Physical wiring (CoLight 3-button switch today, Spirit Beast
// L2 later) maps onto these in the hardware layer, never here.
enum class Button : uint8_t { MainBeam = 0, Flasher, Halo, Dimmer };
constexpr uint8_t kButtonCount = 4;

constexpr uint8_t idx(Button b) { return static_cast<uint8_t>(b); }

enum class PressEvent : uint8_t { None = 0, Short, Long };

// What a physical input terminal is wired to.
enum class InputFunction : uint8_t {
  LeftTurn,
  RightTurn,
  Passing,
  Horn,
  ButtonMainBeam,
  ButtonFlasher,
  ButtonHalo,
  ButtonDimmer,
};

// Logical output channels. These are lamp functions, not relay numbers or
// GPIOs; the hardware layer maps each one to a physical driver.
enum class Channel : uint8_t {
  AmberLeft = 0,
  AmberRight,
  WhiteLeft,
  WhiteRight,
  LowLeft,
  LowRight,
  HighLeft,
  HighRight,
};
constexpr uint8_t kChannelCount = 8;

constexpr uint8_t idx(Channel c) { return static_cast<uint8_t>(c); }

constexpr Channel amberChannel(Side s) { return s == Side::Left ? Channel::AmberLeft : Channel::AmberRight; }
constexpr Channel whiteChannel(Side s) { return s == Side::Left ? Channel::WhiteLeft : Channel::WhiteRight; }
constexpr Channel lowChannel(Side s) { return s == Side::Left ? Channel::LowLeft : Channel::LowRight; }
constexpr Channel highChannel(Side s) { return s == Side::Left ? Channel::HighLeft : Channel::HighRight; }

// Stock motorcycle signals after polarity correction: true = function active.
// (The passing light is active-low on the wire; the hardware layer inverts it.)
struct StockInputs {
  bool leftTurn = false;
  bool rightTurn = false;
  bool passing = false;
  bool horn = false;
};

// One raw input sample, before debouncing.
struct EngineInputs {
  // V1: the controller is powered from ACC, so "running" means ignition on.
  bool ignitionOn = true;
  StockInputs stock;
  bool buttons[kButtonCount] = {false, false, false, false};
};

// Desired lamp state. brightnessPercent is carried for future PWM drivers;
// relay outputs ignore it.
struct LampOutputs {
  bool channels[kChannelCount] = {};
  uint8_t brightnessPercent = 100;

  bool get(Channel c) const { return channels[idx(c)]; }
  void set(Channel c, bool on) { channels[idx(c)] = on; }
};

inline const char* toString(HaloMode m) {
  switch (m) {
    case HaloMode::White: return "WHITE";
    case HaloMode::Amber: return "AMBER";
    default: return "OFF";
  }
}

inline const char* toString(BeamMode m) {
  switch (m) {
    case BeamMode::Low: return "LOW";
    case BeamMode::Combined: return "COMBINED";
    default: return "OFF";
  }
}

inline const char* toString(FlasherMode m) {
  switch (m) {
    case FlasherMode::Alternating: return "ALTERNATING";
    case FlasherMode::Simultaneous: return "SIMULTANEOUS";
    default: return "OFF";
  }
}

inline const char* toString(Button b) {
  switch (b) {
    case Button::MainBeam: return "MainBeam";
    case Button::Flasher: return "Flasher";
    case Button::Halo: return "Halo";
    default: return "Dimmer";
  }
}

inline const char* toString(PressEvent e) {
  switch (e) {
    case PressEvent::Short: return "short";
    case PressEvent::Long: return "long";
    default: return "none";
  }
}

inline const char* toString(Channel c) {
  switch (c) {
    case Channel::AmberLeft: return "AmberLeft";
    case Channel::AmberRight: return "AmberRight";
    case Channel::WhiteLeft: return "WhiteLeft";
    case Channel::WhiteRight: return "WhiteRight";
    case Channel::LowLeft: return "LowLeft";
    case Channel::LowRight: return "LowRight";
    case Channel::HighLeft: return "HighLeft";
    default: return "HighRight";
  }
}

}  // namespace colight
