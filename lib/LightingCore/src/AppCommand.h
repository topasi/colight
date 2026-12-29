#pragma once

#include <stdint.h>

#include "Types.h"

namespace colight {

// Values are the wire values of docs/bluetooth.md: never renumber them.
enum class AppCommandType : uint8_t {
  SetHalo = 1,
  SetBeam = 2,
  SetFlasher = 3,
  SetBrightness = 4,
  AllOff = 5,
};

// One decoded request from the phone app. Only the field of `type` is used.
struct AppCommand {
  AppCommandType type = AppCommandType::AllOff;
  HaloMode halo = HaloMode::Off;
  BeamMode beam = BeamMode::Off;
  FlasherMode flasher = FlasherMode::Off;
  uint8_t brightnessPercent = 100;
};

}  // namespace colight
