#pragma once

// Every tunable value lives here. Values marked PROVISIONAL are guesses until
// they are measured on the motorcycle or observed on the original CoLight
// controllers (see docs/testing/). A future BLE/app layer will edit this
// struct and must call sanitize() before handing it to the engine.

#include <stdint.h>

namespace colight {

// One burst = pulsesPerBurst x (pulseOnMs lit + pulseOffMs dark), then
// burstGapMs dark before the next burst (or before the other side's burst).
struct FlashPattern {
  uint16_t pulseOnMs;
  uint16_t pulseOffMs;
  uint8_t pulsesPerBurst;
  uint16_t burstGapMs;
};

enum class StartupAnimationType : uint8_t {
  None,
  SyncWhite,    // both white halos on together, then off (V1 default)
  LeftToRight,  // left white halo first, right joins after startupStepMs
};

enum class HornRetrigger : uint8_t {
  IgnoreWhileRunning,  // a new horn press during the effect is dropped
  RestartOnNewPress,   // a new horn press (after a release) restarts the effect
};

constexpr uint8_t kBrightnessLevelCount = 3;

struct LightingConfig {
  // --- Buttons ---------------------------------------------------------
  uint16_t buttonDebounceMs = 30;    // PROVISIONAL: tune to the real switch
  uint16_t longPressMs = 1500;       // spec value
  uint32_t stuckButtonMs = 10000;    // held this long -> flagged stuck, ignored until released

  // --- Stock motorcycle inputs -------------------------------------------
  uint16_t stockDebounceMs = 20;       // PROVISIONAL: glitch filter for turn/passing/horn
  uint16_t turnSignalTimeoutMs = 1500; // PROVISIONAL: restore halo this long after the last pulse

  // --- Manual flasher (PROVISIONAL until the original patterns are observed)
  FlashPattern alternating{100, 100, 3, 200};
  FlashPattern simultaneous{100, 100, 3, 400};
  bool flasherUsesLow = true;
  bool flasherUsesHigh = true;

  // --- Horn override ------------------------------------------------------
  // Disabled by default: horn-triggered strobing is a private-area/bench feature.
  bool hornFlashEnabled = false;
  FlashPattern hornPattern{120, 120, 2, 0};  // burstGapMs unused: one burst per trigger
  HornRetrigger hornRetrigger = HornRetrigger::IgnoreWhileRunning;
  uint16_t hornCooldownMs = 1000;  // after an effect ends, ignore presses this long

  // --- Ignition startup animation ----------------------------------------
  bool startupEnabled = true;
  StartupAnimationType startupType = StartupAnimationType::SyncWhite;
  uint16_t startupDurationMs = 1500;
  uint16_t startupStepMs = 300;  // LeftToRight: delay before the right side joins

  // --- Future dimming (not applied by relay outputs) ----------------------
  uint8_t brightnessLevels[kBrightnessLevelCount] = {40, 70, 100};
  uint8_t minBrightnessPercent = 10;  // dimming must never turn lamps off

  // --- Bench test mode ----------------------------------------------------
  uint32_t benchTestTimeoutMs = 60000;  // auto-exit after this long without a command
  bool benchTestSingleChannel = true;   // only one output on at a time
};

// Clamp values into safe, self-consistent ranges. Returns true if anything changed.
bool sanitize(LightingConfig& cfg);

}  // namespace colight
