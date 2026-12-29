#include "LightingEngine.h"

namespace colight {

LightingEngine::LightingEngine(const LightingConfig& cfg) : cfg_(cfg) {}

void LightingEngine::begin(const EngineInputs& in, uint32_t now, bool playStartup) {
  ignitionOn_ = in.ignitionOn;
  startIgnitionCycle(in, now, playStartup && in.ignitionOn);
  const PressEvent none[kButtonCount] = {};
  refreshStatus(none);
}

void LightingEngine::startIgnitionCycle(const EngineInputs& in, uint32_t now, bool playStartup) {
  for (uint8_t i = 0; i < kButtonCount; ++i) buttons_[i].begin(in.buttons[i], now);
  turn_[0].begin(in.stock.leftTurn, now);
  turn_[1].begin(in.stock.rightTurn, now);
  passing_.reset(in.stock.passing, now);
  horn_.begin(in.stock.horn, now);

  // Every ignition cycle starts from OFF with 100% brightness.
  halo_.reset();
  beam_.reset();
  flasher_.reset();
  dimmer_.reset();

  startup_.cancel();
  if (playStartup) startup_.start(now, cfg_);
}

LampOutputs LightingEngine::update(const EngineInputs& in, uint32_t now) {
  PressEvent events[kButtonCount] = {};

  if (!in.ignitionOn) {
    ignitionOn_ = false;
    startup_.cancel();
    refreshStatus(events);
    return LampOutputs{};
  }
  if (!ignitionOn_) {
    ignitionOn_ = true;
    startIgnitionCycle(in, now, true);
  }

  turn_[0].update(in.stock.leftTurn, now, cfg_);
  turn_[1].update(in.stock.rightTurn, now, cfg_);
  passing_.update(in.stock.passing, now, cfg_.stockDebounceMs);

  for (uint8_t i = 0; i < kButtonCount; ++i) events[i] = buttons_[i].update(in.buttons[i], now, cfg_);
  applyButtonEvents(events, now);

  horn_.update(in.stock.horn, passing_.state(), now, cfg_);
  startup_.update(now, cfg_);

  refreshStatus(events);
  return arbitrate(now);
}

void LightingEngine::applyButtonEvents(const PressEvent events[kButtonCount], uint32_t now) {
  const PressEvent halo = events[idx(Button::Halo)];
  if (halo != PressEvent::None) {
    startup_.cancel();  // the rider's choice replaces the welcome effect
    halo_.onEvent(halo);
  }
  // While the flasher runs, beam presses still update the saved beam mode;
  // it becomes visible when the flasher stops.
  beam_.onEvent(events[idx(Button::MainBeam)]);
  flasher_.onEvent(events[idx(Button::Flasher)], now);
  dimmer_.onEvent(events[idx(Button::Dimmer)]);
}

bool LightingEngine::apply(const AppCommand& cmd, uint32_t now) {
  if (!ignitionOn_) return false;

  switch (cmd.type) {
    case AppCommandType::SetHalo:
      startup_.cancel();  // same as a halo button press
      halo_.set(cmd.halo);
      break;
    case AppCommandType::SetBeam:
      beam_.set(cmd.beam);
      break;
    case AppCommandType::SetFlasher:
      flasher_.set(cmd.flasher, now);
      break;
    case AppCommandType::SetBrightness:
      dimmer_.set(cmd.brightnessPercent);
      break;
    case AppCommandType::AllOff:  // brightness is kept
      startup_.cancel();
      halo_.reset();
      beam_.reset();
      flasher_.reset();
      break;
  }
  return true;
}

LampOutputs LightingEngine::arbitrate(uint32_t now) const {
  LampOutputs out;
  out.brightnessPercent = dimmer_.percent(cfg_);

  const bool passing = passing_.state();
  const bool hornRunning = horn_.running();
  const bool hornLit = horn_.lampsOn(now, cfg_);
  const bool flasherOn = flasher_.mode() != FlasherMode::Off;
  const BeamMode beam = beam_.mode();
  const HaloMode halo = halo_.mode();

  for (uint8_t s = 0; s < kSideCount; ++s) {
    const Side side = static_cast<Side>(s);

    // Halo: turn signal > manual mode > startup animation.
    bool white = false;
    bool amber = false;
    if (turn_[s].active()) {
      amber = turn_[s].lampOn();  // follows the stock pulse; dark in the gaps
    } else if (halo == HaloMode::White) {
      white = true;
    } else if (halo == HaloMode::Amber) {
      amber = true;
    } else {
      white = startup_.whiteOn(side, now, cfg_);
    }

    // Beams: passing > horn > flasher > manual beam mode.
    bool low = false;
    bool high = false;
    if (passing) {
      low = high = true;
    } else if (hornRunning) {
      low = high = hornLit;
    } else if (flasherOn) {
      const bool lit = flasher_.sideLit(side, now, cfg_);
      low = lit && cfg_.flasherUsesLow;
      high = lit && cfg_.flasherUsesHigh;
    } else {
      low = beam != BeamMode::Off;
      high = beam == BeamMode::Combined;
    }

    out.set(amberChannel(side), amber);
    out.set(whiteChannel(side), white);
    out.set(lowChannel(side), low);
    out.set(highChannel(side), high);
  }
  return out;
}

void LightingEngine::refreshStatus(const PressEvent events[kButtonCount]) {
  status_.ignitionOn = ignitionOn_;
  status_.haloMode = halo_.mode();
  status_.beamMode = beam_.mode();
  status_.flasherMode = flasher_.mode();
  status_.brightnessPercent = dimmer_.percent(cfg_);
  status_.brightnessLevel = dimmer_.levelNumber();
  for (uint8_t s = 0; s < kSideCount; ++s) {
    status_.turnActive[s] = turn_[s].active();
    status_.turnLevel[s] = turn_[s].level();
  }
  status_.hazard = status_.turnActive[0] && status_.turnActive[1];
  status_.passingActive = passing_.state();
  status_.hornPressed = horn_.hornPressed();
  status_.hornEffectRunning = horn_.running();
  status_.startupRunning = startup_.running();
  for (uint8_t i = 0; i < kButtonCount; ++i) {
    status_.buttonPressed[i] = buttons_[i].pressed();
    status_.buttonStuck[i] = buttons_[i].stuck();
    status_.events[i] = events[i];
  }
}

}  // namespace colight
