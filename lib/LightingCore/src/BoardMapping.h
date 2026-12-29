#pragma once

// Pure translation between the board's shift-register bytes and the engine's
// logical inputs/outputs. No GPIO access, so it is unit-tested on the host.
// The actual tables live in include/Pins.h.

#include <stdint.h>

#include "Types.h"

namespace colight {

struct InputTerminal {
  const char* label;              // board terminal, e.g. "IN3"
  InputFunction function;         // what it is wired to
  uint8_t bit;                    // bit in the 74HC165 byte (read MSB first)
  bool activeWhenVoltagePresent;  // false for the passing light: 12 V there means "released"
  bool connected;                 // false: ignored by the lighting logic (an open input reads "no voltage")
};

struct OutputTerminal {
  const char* label;  // board terminal, e.g. "CH1"
  Channel channel;    // logical lamp function
  uint8_t bit;        // bit in the 74HC595 byte
};

// Optocoupler inputs usually read inverted: voltage on the terminal -> bit 0.
inline bool voltagePresent(uint8_t raw, uint8_t bit, bool inputsActiveLow) {
  const bool set = ((raw >> bit) & 1u) != 0;
  return inputsActiveLow ? !set : set;
}

inline EngineInputs decodeInputs(uint8_t raw, bool inputsActiveLow, const InputTerminal* table, uint8_t count) {
  EngineInputs in;
  for (uint8_t i = 0; i < count; ++i) {
    const InputTerminal& t = table[i];
    if (!t.connected) continue;
    const bool active = voltagePresent(raw, t.bit, inputsActiveLow) == t.activeWhenVoltagePresent;
    switch (t.function) {
      case InputFunction::LeftTurn: in.stock.leftTurn = active; break;
      case InputFunction::RightTurn: in.stock.rightTurn = active; break;
      case InputFunction::Passing: in.stock.passing = active; break;
      case InputFunction::Horn: in.stock.horn = active; break;
      case InputFunction::ButtonMainBeam: in.buttons[idx(Button::MainBeam)] = active; break;
      case InputFunction::ButtonFlasher: in.buttons[idx(Button::Flasher)] = active; break;
      case InputFunction::ButtonHalo: in.buttons[idx(Button::Halo)] = active; break;
      case InputFunction::ButtonDimmer: in.buttons[idx(Button::Dimmer)] = active; break;
    }
  }
  return in;
}

// Byte to shift into the 74HC595. Bits not in the table stay OFF.
inline uint8_t encodeOutputs(const LampOutputs& out, bool relaysActiveLow, const OutputTerminal* table,
                             uint8_t count) {
  uint8_t on = 0;
  for (uint8_t i = 0; i < count; ++i) {
    if (out.get(table[i].channel)) on = static_cast<uint8_t>(on | (1u << table[i].bit));
  }
  return relaysActiveLow ? static_cast<uint8_t>(~on) : on;
}

inline const char* toString(InputFunction f) {
  switch (f) {
    case InputFunction::LeftTurn: return "left turn";
    case InputFunction::RightTurn: return "right turn";
    case InputFunction::Passing: return "passing";
    case InputFunction::Horn: return "horn";
    case InputFunction::ButtonMainBeam: return "btn main beam";
    case InputFunction::ButtonFlasher: return "btn flasher";
    case InputFunction::ButtonHalo: return "btn halo";
    default: return "btn dimmer";
  }
}

}  // namespace colight
