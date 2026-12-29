#pragma once

#define COLIGHT_FIRMWARE_VERSION "0.1.0-dev"
#define COLIGHT_HARDWARE_VERIFIED 0  // set to 1 only after the Pins.h map is confirmed on the board
#define COLIGHT_PIN_MAP "candidate (LCTech x8 Modbus map, unconfirmed)"

// 0 = diagnostic build: the lighting logic runs but never drives relays; only
// bench commands do. Set per environment in platformio.ini.
#ifndef COLIGHT_LIGHTING_OUTPUTS
#define COLIGHT_LIGHTING_OUTPUTS 1
#endif
