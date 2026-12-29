#include "SerialConsole.h"

#include <Arduino.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#include "BoardMapping.h"
#include "PairingCode.h"
#include "Pins.h"
#include "Version.h"

namespace colight {
namespace diag {

namespace {

constexpr uint32_t kWatchPeriodMs = 1000;
constexpr const char* kArmPhrase = "BENCH";

const char* onOff(bool v) { return v ? "ON " : "off"; }

const char* exitReasonName(BenchTestSession::ExitReason r) {
  switch (r) {
    case BenchTestSession::ExitReason::Manual: return "manual";
    case BenchTestSession::ExitReason::Timeout: return "timeout";
    case BenchTestSession::ExitReason::StockActivity: return "stock control activity";
    default: return "none";
  }
}

}  // namespace

SerialConsole::SerialConsole(const LightingConfig& cfg, const LightingEngine& engine, const hw::BoardIo& io,
                             ble::BluetoothLink& bluetooth, BenchTestSession* bench)
    : cfg_(cfg), engine_(engine), io_(io), bluetooth_(bluetooth), bench_(bench) {}

void SerialConsole::begin(const char* resetReason, bool coldStart) {
  Serial.printf("\n=== colight-controller %s ===\n", COLIGHT_FIRMWARE_VERSION);
  Serial.printf("reset reason: %s (%s)\n", resetReason, coldStart ? "cold start" : "warm reset, startup skipped");
  Serial.printf("pin map: %s\n", COLIGHT_PIN_MAP);
  Serial.printf("pin self-test: %s\n", io_.healthDetail());
  if (io_.health() != hw::BoardIo::Health::Ok) {
    Serial.println("PIN FAULT: a pin the firmware would drive is already driven by something else.");
    Serial.println("Nothing is being driven. The pin map is probably wrong for this board: stop and report.");
  }
#if !COLIGHT_LIGHTING_OUTPUTS
  Serial.println("diagnostic build: lighting logic does NOT drive relays; only bench commands do.");
#endif
  Serial.println(bench_ ? "bench test mode: available (type 'help')" : "bench test mode: not in this build");
  prev_ = engine_.status();
  prevRawIn_ = io_.rawInputs();
}

void SerialConsole::poll(uint32_t now) {
  while (Serial.available() > 0) {
    const int c = Serial.read();
    if (c == '\r') continue;
    if (c == '\n') {
      line_[lineLen_] = '\0';
      if (lineLen_ > 0) handleLine(line_, now);
      lineLen_ = 0;
    } else if (lineLen_ < sizeof(line_) - 1) {
      line_[lineLen_++] = static_cast<char>(c);
    }
  }

  logChanges();

  if (bench_ && benchWasActive_ && !bench_->active()) {
    Serial.printf("[bench] exited: %s. Outputs returned to normal control.\n",
                  exitReasonName(bench_->lastExitReason()));
  }
  benchWasActive_ = bench_ && bench_->active();

  if (watch_ && hasElapsed(now, lastWatchMs_, kWatchPeriodMs)) {
    lastWatchMs_ = now;
    printStatus();
  }
}

void SerialConsole::handleLine(char* line, uint32_t now) {
  char* cmd = strtok(line, " ");
  char* args = strtok(nullptr, "");
  if (!cmd) return;

  if (!strcasecmp(cmd, "help")) {
    printHelp();
  } else if (!strcasecmp(cmd, "status")) {
    printStatus();
  } else if (!strcasecmp(cmd, "config")) {
    printConfig();
  } else if (!strcasecmp(cmd, "version")) {
    Serial.printf("firmware %s, pin map %s\n", COLIGHT_FIRMWARE_VERSION,
                  COLIGHT_PIN_MAP);
  } else if (!strcasecmp(cmd, "watch")) {
    watch_ = args && !strcasecmp(args, "on");
    lastWatchMs_ = now;
    Serial.printf("watch %s\n", watch_ ? "on" : "off");
  } else if (!strcasecmp(cmd, "reboot")) {
    Serial.println("rebooting (software reset: the welcome effect will be skipped)");
    Serial.flush();
    ESP.restart();
  } else if (!strcasecmp(cmd, "bt")) {
    handleBluetooth(args);
  } else if (!strcasecmp(cmd, "bench")) {
    handleBench(args, now);
  } else if (!strcasecmp(cmd, "out")) {
    handleOut(args, now);
  } else if (!strcasecmp(cmd, "alloff")) {
    if (bench_ && bench_->active()) {
      bench_->allOff(now);
      Serial.println("[bench] all outputs off");
    } else {
      Serial.println("not in bench mode");
    }
  } else {
    Serial.printf("unknown command '%s' (type 'help')\n", cmd);
  }
}

void SerialConsole::handleBluetooth(char* args) {
  const char* action = args ? strtok(args, " ") : nullptr;
  const char* value = action ? strtok(nullptr, "") : nullptr;
  uint32_t code = 0;

  if (action && !strcasecmp(action, "forget") && !value) {
    bluetooth_.forgetPhones();
  } else if (action && !strcasecmp(action, "code") && !value) {
    bluetooth_.printPairingCode();
  } else if (action && !strcasecmp(action, "code") && !strcasecmp(value, "new")) {
    bluetooth_.setRandomPairingCode();
  } else if (action && !strcasecmp(action, "code") && parsePairingCode(value, code)) {
    bluetooth_.setPairingCode(code);
  } else {
    Serial.println("usage: bt code | bt code <6 digits> | bt code new | bt forget");
  }
}

void SerialConsole::handleBench(char* args, uint32_t now) {
  if (!bench_) {
    Serial.println("bench test mode is not compiled into this build");
    return;
  }
  char* sub = args ? strtok(args, " ") : nullptr;
  char* phrase = sub ? strtok(nullptr, " ") : nullptr;

  if (sub && !strcasecmp(sub, "off")) {
    bench_->disarm();
    return;  // exit message comes from poll()
  }
  if (!sub || strcasecmp(sub, "arm") != 0) {
    Serial.println("usage: bench arm BENCH | bench off");
    return;
  }
  if (!phrase || strcmp(phrase, kArmPhrase) != 0) {
    Serial.println("bench mode drives outputs directly. Only with safe test loads, never on a running bike.");
    Serial.printf("to confirm, type: bench arm %s\n", kArmPhrase);
    return;
  }
  if (!bench_->arm(now, hasStockActivity(engine_.status()))) {
    Serial.println("[bench] refused: a stock control (turn/passing/horn) is active");
    return;
  }
  benchWasActive_ = true;
  Serial.printf("[bench] ARMED. Auto-exit after %lus idle or on any stock control. 'out <1-8> on|off'\n",
                static_cast<unsigned long>(cfg_.benchTestTimeoutMs / 1000));
}

void SerialConsole::handleOut(char* args, uint32_t now) {
  if (!bench_ || !bench_->active()) {
    Serial.println("not in bench mode (bench arm BENCH)");
    return;
  }
  char* num = args ? strtok(args, " ") : nullptr;
  char* state = num ? strtok(nullptr, " ") : nullptr;
  const long n = num ? strtol(num, nullptr, 10) : 0;
  if (n < 1 || n > pins::kOutputCount || !state || (strcasecmp(state, "on") && strcasecmp(state, "off"))) {
    Serial.println("usage: out <1-8> on|off");
    return;
  }
  const OutputTerminal& p = pins::kOutputs[n - 1];
  const bool on = !strcasecmp(state, "on");
  bench_->setChannel(idx(p.channel), on, now, cfg_);
  Serial.printf("[bench] %s (%s, bit %u) -> %s%s\n", p.label, toString(p.channel), p.bit, on ? "ON" : "off",
                io_.health() == hw::BoardIo::Health::Ok ? "" : "  [PIN FAULT: nothing driven]");
}

void SerialConsole::logChanges() {
  const uint8_t raw = io_.rawInputs();
  if (raw != prevRawIn_) {
    for (uint8_t i = 0; i < pins::kInputCount; ++i) {
      const InputTerminal& p = pins::kInputs[i];
      const bool now = voltagePresent(raw, p.bit, pins::kInputsActiveLow);
      if (now != voltagePresent(prevRawIn_, p.bit, pins::kInputsActiveLow)) {
        Serial.printf("[in] %s voltage %s (raw 0x%02X)\n", p.label, now ? "ON" : "off", raw);
      }
    }
    prevRawIn_ = raw;
  }

  const EngineStatus& s = engine_.status();

  for (uint8_t i = 0; i < kButtonCount; ++i) {
    if (s.events[i] != PressEvent::None) {
      Serial.printf("[btn] %s %s\n", toString(static_cast<Button>(i)), toString(s.events[i]));
    }
    if (s.buttonStuck[i] && !prev_.buttonStuck[i]) {
      Serial.printf("[btn] %s STUCK: ignored until released\n", toString(static_cast<Button>(i)));
    }
  }
  if (s.haloMode != prev_.haloMode) Serial.printf("[mode] halo %s\n", toString(s.haloMode));
  if (s.beamMode != prev_.beamMode) Serial.printf("[mode] beam %s\n", toString(s.beamMode));
  if (s.flasherMode != prev_.flasherMode) Serial.printf("[mode] flasher %s\n", toString(s.flasherMode));
  if (s.brightnessPercent != prev_.brightnessPercent) Serial.printf("[mode] brightness %u%%\n", s.brightnessPercent);
  if (s.turnActive[0] != prev_.turnActive[0]) Serial.printf("[ovr] left turn %s\n", s.turnActive[0] ? "start" : "end");
  if (s.turnActive[1] != prev_.turnActive[1]) Serial.printf("[ovr] right turn %s\n", s.turnActive[1] ? "start" : "end");
  if (s.hazard != prev_.hazard) Serial.printf("[ovr] hazard %s\n", s.hazard ? "start" : "end");
  if (s.passingActive != prev_.passingActive) Serial.printf("[ovr] passing %s\n", s.passingActive ? "start" : "end");
  if (s.hornEffectRunning != prev_.hornEffectRunning) {
    Serial.printf("[ovr] horn effect %s\n", s.hornEffectRunning ? "start" : "end");
  }
  if (s.startupRunning != prev_.startupRunning) Serial.printf("[ovr] startup %s\n", s.startupRunning ? "start" : "end");
  if (s.ignitionOn != prev_.ignitionOn) Serial.printf("[ign] %s\n", s.ignitionOn ? "on" : "off");

  prev_ = s;
}

void SerialConsole::printHelp() const {
  Serial.println("commands:");
  Serial.println("  status           inputs, outputs, modes, overrides");
  Serial.println("  watch on|off     print status every second");
  Serial.println("  config           timing and feature settings");
  Serial.println("  version          firmware version");
  Serial.println("  reboot           software reset");
  Serial.println("  bt code          show this module's pairing code");
  Serial.println("  bt code <6 digits>|new  change it (paired phones stay paired)");
  Serial.println("  bt forget        remove all paired phones");
  if (bench_) {
    Serial.println("  bench arm BENCH  enter output test mode (safe test loads only)");
    Serial.println("  bench off        leave test mode");
    Serial.println("  out <1-8> on|off drive one output (test mode)");
    Serial.println("  alloff           all outputs off (test mode)");
  }
}

void SerialConsole::printStatus() const {
  const EngineStatus& s = engine_.status();
  Serial.printf("--- status @%lums  fw %s  ignition %s\n", static_cast<unsigned long>(millis()),
                COLIGHT_FIRMWARE_VERSION, s.ignitionOn ? "on" : "off");

  Serial.println("inputs (raw gpio -> logical):");
  const uint8_t raw = io_.rawInputs();
  Serial.printf("  raw 74HC165 byte 0x%02X, relay byte 0x%02X, self-test %s\n", raw, io_.rawOutputs(),
                io_.health() == hw::BoardIo::Health::Ok ? "OK" : "PIN FAULT");
  for (uint8_t i = 0; i < pins::kInputCount; ++i) {
    const InputTerminal& p = pins::kInputs[i];
    Serial.printf("  %s %-14s bit %u voltage %s%s\n", p.label, toString(p.function), p.bit,
                  voltagePresent(raw, p.bit, pins::kInputsActiveLow) ? "YES" : "no ",
                  p.connected ? "" : "  (not connected to lighting logic)");
  }
  Serial.printf("  stock: L-turn %s (lvl %d)  R-turn %s (lvl %d)  hazard %s  passing %s  horn %s\n",
                onOff(s.turnActive[0]), s.turnLevel[0], onOff(s.turnActive[1]), s.turnLevel[1], onOff(s.hazard),
                onOff(s.passingActive), onOff(s.hornPressed));
  Serial.print("  buttons:");
  for (uint8_t i = 0; i < kButtonCount; ++i) {
    Serial.printf(" %s=%s%s", toString(static_cast<Button>(i)), s.buttonPressed[i] ? "down" : "up",
                  s.buttonStuck[i] ? "(STUCK)" : "");
  }
  Serial.println();

  Serial.printf("modes: halo %s  beam %s  flasher %s  brightness %u%% (level %u)\n", toString(s.haloMode),
                toString(s.beamMode), toString(s.flasherMode), s.brightnessPercent, s.brightnessLevel);
  Serial.printf("overrides: startup %s  horn effect %s  bench %s\n", onOff(s.startupRunning),
                onOff(s.hornEffectRunning), onOff(bench_ && bench_->active()));
  bluetooth_.printStatus();

  Serial.println("outputs (commanded):");
  for (uint8_t i = 0; i < pins::kOutputCount; ++i) {
    const OutputTerminal& p = pins::kOutputs[i];
    Serial.printf("  %s %-10s bit %u %s\n", p.label, toString(p.channel), p.bit,
                  onOff(io_.channelState(idx(p.channel))));
  }
}

void SerialConsole::printConfig() const {
  Serial.println("config (PROVISIONAL values are marked in LightingConfig.h):");
  Serial.printf("  debounce button %u ms, stock %u ms; long press %u ms; stuck %lu ms\n", cfg_.buttonDebounceMs,
                cfg_.stockDebounceMs, cfg_.longPressMs, static_cast<unsigned long>(cfg_.stuckButtonMs));
  Serial.printf("  turn signal restore timeout %u ms\n", cfg_.turnSignalTimeoutMs);
  Serial.printf("  flasher alt %u/%u ms x%u gap %u; sim %u/%u ms x%u gap %u; low %d high %d\n",
                cfg_.alternating.pulseOnMs, cfg_.alternating.pulseOffMs, cfg_.alternating.pulsesPerBurst,
                cfg_.alternating.burstGapMs, cfg_.simultaneous.pulseOnMs, cfg_.simultaneous.pulseOffMs,
                cfg_.simultaneous.pulsesPerBurst, cfg_.simultaneous.burstGapMs, cfg_.flasherUsesLow,
                cfg_.flasherUsesHigh);
  Serial.printf("  horn flash %s: %u/%u ms x%u, cooldown %u ms, retrigger %s\n",
                cfg_.hornFlashEnabled ? "ENABLED" : "disabled", cfg_.hornPattern.pulseOnMs,
                cfg_.hornPattern.pulseOffMs, cfg_.hornPattern.pulsesPerBurst, cfg_.hornCooldownMs,
                cfg_.hornRetrigger == HornRetrigger::RestartOnNewPress ? "restart" : "ignore-while-running");
  Serial.printf("  startup %s type %u duration %u ms step %u ms\n", cfg_.startupEnabled ? "on" : "off",
                static_cast<unsigned>(cfg_.startupType), cfg_.startupDurationMs, cfg_.startupStepMs);
  Serial.printf("  brightness levels %u/%u/%u%% (min %u%%), not applied by relays\n", cfg_.brightnessLevels[0],
                cfg_.brightnessLevels[1], cfg_.brightnessLevels[2], cfg_.minBrightnessPercent);
}

}  // namespace diag
}  // namespace colight
