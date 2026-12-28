#pragma once

// =============================================================================
//  UNVERIFIED HARDWARE MAP: DO NOT TRUST UNTIL PHASE 1 IS COMPLETE
//
//  Every GPIO below is kUnassigned (-1). The firmware never reads or drives an
//  unassigned pin, so this build is electrically inert on real hardware.
//  Fill values in only from verified measurements and record each one, with
//  how it was verified, in docs/hardware.md.
//
//  Terminal labels (IN1..IN8, CH1..CH8) and their functions are the PROVISIONAL
//  logical plan from docs/wiring.md. The output plan in particular may change:
//  the lamps may not have separate low/high beam inputs at all.
// =============================================================================

#include <stdint.h>

#include "Types.h"

namespace colight {
namespace pins {

constexpr int8_t kUnassigned = -1;

enum class Pull : uint8_t { None, Up, Down };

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

struct InputPin {
  const char* label;        // board terminal
  InputFunction function;   // logical meaning
  int8_t gpio;              // ESP32 GPIO number, or kUnassigned
  bool activeWhenGpioHigh;  // which GPIO level means "function active"
  Pull pull;                // internal pull (GPIO 34-39 have none)
};

// Polarity is a guess. Optocoupler inputs usually INVERT: voltage at the
// terminal lights the opto LED, its transistor pulls the GPIO LOW. So "12 V
// present" typically reads LOW at the GPIO (activeWhenGpioHigh = false).
// The passing light is active-LOW on the motorcycle (0 V = pressed), so with
// an inverting opto it may read HIGH when pressed (activeWhenGpioHigh = true).
// Button entries depend on how the CoLight switch turns out to work (Phase 3).
constexpr InputPin kInputPins[] = {
    {"IN1", InputFunction::LeftTurn, kUnassigned, false, Pull::None},
    {"IN2", InputFunction::RightTurn, kUnassigned, false, Pull::None},
    {"IN3", InputFunction::Passing, kUnassigned, true, Pull::None},
    {"IN4", InputFunction::Horn, kUnassigned, false, Pull::None},
    {"IN5", InputFunction::ButtonMainBeam, kUnassigned, false, Pull::None},
    {"IN6", InputFunction::ButtonFlasher, kUnassigned, false, Pull::None},
    {"IN7", InputFunction::ButtonHalo, kUnassigned, false, Pull::None},
    {"IN8", InputFunction::ButtonDimmer, kUnassigned, false, Pull::None},
};
constexpr uint8_t kInputPinCount = sizeof(kInputPins) / sizeof(kInputPins[0]);

struct OutputPin {
  const char* label;  // board terminal / relay
  Channel channel;    // logical lamp function
  int8_t gpio;        // ESP32 GPIO driving the relay/driver, or kUnassigned
  bool activeHigh;    // GPIO HIGH energizes the output? (many relay boards are active-LOW)
};

constexpr OutputPin kOutputPins[] = {
    {"CH1", Channel::AmberLeft, kUnassigned, true},
    {"CH2", Channel::AmberRight, kUnassigned, true},
    {"CH3", Channel::WhiteLeft, kUnassigned, true},
    {"CH4", Channel::WhiteRight, kUnassigned, true},
    {"CH5", Channel::LowLeft, kUnassigned, true},
    {"CH6", Channel::LowRight, kUnassigned, true},
    {"CH7", Channel::HighLeft, kUnassigned, true},
    {"CH8", Channel::HighRight, kUnassigned, true},
};
constexpr uint8_t kOutputPinCount = sizeof(kOutputPins) / sizeof(kOutputPins[0]);

}  // namespace pins
}  // namespace colight
