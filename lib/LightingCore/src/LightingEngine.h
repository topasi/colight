#pragma once

#include <stdint.h>

#include "AppCommand.h"
#include "ButtonDetector.h"
#include "Debouncer.h"
#include "FlasherController.h"
#include "HornController.h"
#include "LightingConfig.h"
#include "ModeControllers.h"
#include "StartupAnimation.h"
#include "TurnSignalTracker.h"
#include "Types.h"

namespace colight {

// Snapshot for diagnostics (serial today, BLE later).
struct EngineStatus {
  bool ignitionOn = false;
  HaloMode haloMode = HaloMode::Off;
  BeamMode beamMode = BeamMode::Off;
  FlasherMode flasherMode = FlasherMode::Off;
  uint8_t brightnessPercent = 100;
  uint8_t brightnessLevel = 0;  // 0 = ignition default or set by the app
  bool turnActive[kSideCount] = {false, false};
  bool turnLevel[kSideCount] = {false, false};
  bool hazard = false;
  bool passingActive = false;
  bool hornPressed = false;
  bool hornEffectRunning = false;
  bool startupRunning = false;
  bool buttonPressed[kButtonCount] = {false, false, false, false};
  bool buttonStuck[kButtonCount] = {false, false, false, false};
  PressEvent events[kButtonCount] = {};  // produced by the latest update()
};

// Owns every lighting state machine and arbitrates outputs.
//
// Halo priority (per side):  turn signal/hazard > manual halo mode > startup animation
// Beam priority:             passing > horn effect > manual flasher > manual beam mode
//
// Halo and beam outputs are arbitrated independently, so a turn signal and the
// passing light can be active at the same time. Overrides never modify the
// saved manual modes; when they end, outputs fall back to the latest manual state.
class LightingEngine {
 public:
  explicit LightingEngine(const LightingConfig& cfg);

  // Call once at boot. playStartup=false after an unexpected reset (brownout,
  // watchdog) so a crank-induced reset doesn't replay the welcome effect.
  void begin(const EngineInputs& in, uint32_t now, bool playStartup);

  // Call every loop with a fresh raw sample. Never blocks.
  LampOutputs update(const EngineInputs& in, uint32_t now);

  // Apply a request from the phone app. It changes the same saved manual modes as
  // the buttons, so turn signals and the passing light still take priority.
  // Returns false (nothing changed) while the ignition is off.
  bool apply(const AppCommand& cmd, uint32_t now);

  const EngineStatus& status() const { return status_; }

 private:
  void startIgnitionCycle(const EngineInputs& in, uint32_t now, bool playStartup);
  void applyButtonEvents(const PressEvent events[kButtonCount], uint32_t now);
  LampOutputs arbitrate(uint32_t now) const;
  void refreshStatus(const PressEvent events[kButtonCount]);

  const LightingConfig& cfg_;
  bool ignitionOn_ = false;

  ButtonDetector buttons_[kButtonCount];
  TurnSignalTracker turn_[kSideCount];
  Debouncer passing_;
  HornController horn_;

  HaloController halo_;
  BeamController beam_;
  FlasherController flasher_;
  DimmingController dimmer_;
  StartupAnimation startup_;

  EngineStatus status_;
};

// True when any stock motorcycle control is in use (used to block bench tests).
inline bool hasStockActivity(const EngineStatus& s) {
  return s.turnLevel[0] || s.turnLevel[1] || s.turnActive[0] || s.turnActive[1] || s.passingActive ||
         s.hornPressed;
}

}  // namespace colight
