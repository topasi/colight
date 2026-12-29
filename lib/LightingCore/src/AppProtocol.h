#pragma once

// Byte format spoken with the phone app over Bluetooth. Spec: docs/bluetooth.md.
// Hardware-independent, so it is tested on the host.

#include <stddef.h>
#include <stdint.h>

#include "AppCommand.h"
#include "LightingEngine.h"

namespace colight {

constexpr uint8_t kAppProtocolVersion = 1;
constexpr size_t kAppCommandSize = 3;
constexpr size_t kAppStateSize = 6;
constexpr uint8_t kAppMinBrightnessPercent = 10;

// Bits of the state packet's flags byte.
namespace app_flag {
constexpr uint8_t kLeftTurn = 1 << 0;
constexpr uint8_t kRightTurn = 1 << 1;
constexpr uint8_t kPassing = 1 << 2;
constexpr uint8_t kHornEffect = 1 << 3;
constexpr uint8_t kStartup = 1 << 4;
constexpr uint8_t kOutputsDisabled = 1 << 5;  // diagnostic build: modes change, lamps do not
}  // namespace app_flag

// Strict: any wrong length, version, type or value returns false and leaves `out` untouched.
bool decodeAppCommand(const uint8_t* data, size_t length, AppCommand& out);

void encodeAppState(const EngineStatus& status, bool outputsEnabled, uint8_t (&out)[kAppStateSize]);

}  // namespace colight
