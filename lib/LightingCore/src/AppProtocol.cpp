#include "AppProtocol.h"

namespace colight {

namespace {

// Explicit wire mappings: reordering an enum in Types.h must not change the protocol.
bool decodeHalo(uint8_t value, HaloMode& out) {
  switch (value) {
    case 0: out = HaloMode::Off; return true;
    case 1: out = HaloMode::White; return true;
    case 2: out = HaloMode::Amber; return true;
    default: return false;
  }
}

bool decodeBeam(uint8_t value, BeamMode& out) {
  switch (value) {
    case 0: out = BeamMode::Off; return true;
    case 1: out = BeamMode::Low; return true;
    case 2: out = BeamMode::Combined; return true;
    default: return false;
  }
}

bool decodeFlasher(uint8_t value, FlasherMode& out) {
  switch (value) {
    case 0: out = FlasherMode::Off; return true;
    case 1: out = FlasherMode::Alternating; return true;
    case 2: out = FlasherMode::Simultaneous; return true;
    default: return false;
  }
}

uint8_t encodeHalo(HaloMode m) { return m == HaloMode::White ? 1 : m == HaloMode::Amber ? 2 : 0; }
uint8_t encodeBeam(BeamMode m) { return m == BeamMode::Low ? 1 : m == BeamMode::Combined ? 2 : 0; }
uint8_t encodeFlasher(FlasherMode m) {
  return m == FlasherMode::Alternating ? 1 : m == FlasherMode::Simultaneous ? 2 : 0;
}

}  // namespace

bool decodeAppCommand(const uint8_t* data, size_t length, AppCommand& out) {
  if (!data || length != kAppCommandSize || data[0] != kAppProtocolVersion) return false;

  AppCommand cmd;
  cmd.type = static_cast<AppCommandType>(data[1]);
  const uint8_t value = data[2];
  bool valid = false;

  switch (cmd.type) {
    case AppCommandType::SetHalo: valid = decodeHalo(value, cmd.halo); break;
    case AppCommandType::SetBeam: valid = decodeBeam(value, cmd.beam); break;
    case AppCommandType::SetFlasher: valid = decodeFlasher(value, cmd.flasher); break;
    case AppCommandType::SetBrightness:
      valid = value >= kAppMinBrightnessPercent && value <= 100;
      cmd.brightnessPercent = value;
      break;
    case AppCommandType::AllOff: valid = value == 0; break;
  }

  if (valid) out = cmd;
  return valid;
}

void encodeAppState(const EngineStatus& status, bool outputsEnabled, uint8_t (&out)[kAppStateSize]) {
  uint8_t flags = 0;
  if (status.turnActive[0]) flags |= app_flag::kLeftTurn;
  if (status.turnActive[1]) flags |= app_flag::kRightTurn;
  if (status.passingActive) flags |= app_flag::kPassing;
  if (status.hornEffectRunning) flags |= app_flag::kHornEffect;
  if (status.startupRunning) flags |= app_flag::kStartup;
  if (!outputsEnabled) flags |= app_flag::kOutputsDisabled;

  out[0] = kAppProtocolVersion;
  out[1] = encodeHalo(status.haloMode);
  out[2] = encodeBeam(status.beamMode);
  out[3] = encodeFlasher(status.flasherMode);
  out[4] = status.brightnessPercent;
  out[5] = flags;
}

}  // namespace colight
