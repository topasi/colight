#pragma once

// =============================================================================
//  CANDIDATE HARDWARE MAP: NOT CONFIRMED BY CONTINUITY TESTING
//
//  Board: DIYMROE 8-channel ESP32 relay module (ESP32-D0WD-V3, 4 MB). Relays are
//  driven through a 74HC595 and inputs read through a 74HC165, sharing the
//  clock and latch lines. The GPIO numbers come from a published map for the
//  near-identical LCTech "ESP32 Relay Board x8 Modbus" (docs/hardware.md U3).
//  The owner chose to skip the continuity check (docs/decisions.md D-015); the
//  firmware runs a pin self-test at boot and refuses to drive any pin that is
//  already being driven by something else.
//
//  Every input starts as connected = false, so nothing reaches the lighting
//  logic until a terminal is actually wired and verified.
// =============================================================================

#include <stdint.h>

#include "BoardMapping.h"
#include "Types.h"

namespace colight {
namespace pins {

// Shift-register bus.
constexpr int8_t kOutputEnableGpio = 13;  // 74HC595 OE (pin 13), LOW = relay outputs enabled
constexpr int8_t kLatchGpio = 25;         // 74HC595 RCLK (pin 12) + 74HC165 SH/LD (pin 1), shared
constexpr int8_t kClockGpio = 26;         // 74HC595 SRCLK (pin 11) + 74HC165 CLK (pin 2), shared
constexpr int8_t kDataOutGpio = 33;       // 74HC595 SER (pin 14)
constexpr int8_t kDataInGpio = 27;        // 74HC165 QH (pin 9), read only

constexpr bool kRelaysActiveLow = true;  // a 0 bit energizes the relay (0xFF = all off)
constexpr bool kInputsActiveLow = true;  // a 0 bit = voltage present on the terminal

// Bit order from the candidate map. Functions are the provisional plan (docs/wiring.md).
// activeWhenVoltagePresent: the passing light is active-low on the bike (12 V = released).
// Horn and button polarity are unknown until Phases 3-4.
constexpr InputTerminal kInputs[] = {
    {"IN1", InputFunction::LeftTurn, 4, true, false},
    {"IN2", InputFunction::RightTurn, 3, true, false},
    {"IN3", InputFunction::Passing, 5, false, false},
    {"IN4", InputFunction::Horn, 2, true, false},
    {"IN5", InputFunction::ButtonMainBeam, 6, true, false},
    {"IN6", InputFunction::ButtonFlasher, 1, true, false},
    {"IN7", InputFunction::ButtonHalo, 7, true, false},
    {"IN8", InputFunction::ButtonDimmer, 0, true, false},
};
constexpr uint8_t kInputCount = sizeof(kInputs) / sizeof(kInputs[0]);

// Relay N = bit N-1. Channel functions are PROVISIONAL (hardware.md U1).
constexpr OutputTerminal kOutputs[] = {
    {"CH1", Channel::AmberLeft, 0}, {"CH2", Channel::AmberRight, 1}, {"CH3", Channel::WhiteLeft, 2},
    {"CH4", Channel::WhiteRight, 3}, {"CH5", Channel::LowLeft, 4},   {"CH6", Channel::LowRight, 5},
    {"CH7", Channel::HighLeft, 6},  {"CH8", Channel::HighRight, 7},
};
constexpr uint8_t kOutputCount = sizeof(kOutputs) / sizeof(kOutputs[0]);

}  // namespace pins
}  // namespace colight
