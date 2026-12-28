#include "LightingConfig.h"

namespace colight {

namespace {

// Shortest pulse we allow. Mechanical relays should never be driven faster than this.
constexpr uint16_t kMinPulseMs = 40;
constexpr uint16_t kMinLongPressMs = 300;
constexpr uint16_t kMinTurnTimeoutMs = 400;

template <typename T>
bool atLeast(T& value, T minimum) {
  if (value >= minimum) return false;
  value = minimum;
  return true;
}

template <typename T>
bool atMost(T& value, T maximum) {
  if (value <= maximum) return false;
  value = maximum;
  return true;
}

bool sanitizePattern(FlashPattern& p) {
  bool changed = false;
  changed |= atLeast<uint16_t>(p.pulseOnMs, kMinPulseMs);
  changed |= atLeast<uint16_t>(p.pulseOffMs, kMinPulseMs);
  changed |= atLeast<uint8_t>(p.pulsesPerBurst, 1);
  return changed;
}

}  // namespace

bool sanitize(LightingConfig& cfg) {
  bool changed = false;

  changed |= atLeast<uint16_t>(cfg.longPressMs, kMinLongPressMs);
  changed |= atLeast<uint16_t>(cfg.longPressMs, static_cast<uint16_t>(cfg.buttonDebounceMs + 100));
  changed |= atLeast<uint32_t>(cfg.stuckButtonMs, static_cast<uint32_t>(cfg.longPressMs) + 1000);

  changed |= atLeast<uint16_t>(cfg.turnSignalTimeoutMs, kMinTurnTimeoutMs);

  changed |= sanitizePattern(cfg.alternating);
  changed |= sanitizePattern(cfg.simultaneous);
  changed |= sanitizePattern(cfg.hornPattern);

  if (cfg.startupDurationMs > 0) {
    changed |= atMost<uint16_t>(cfg.startupStepMs, static_cast<uint16_t>(cfg.startupDurationMs - 1));
  }

  changed |= atLeast<uint8_t>(cfg.minBrightnessPercent, 1);
  changed |= atMost<uint8_t>(cfg.minBrightnessPercent, 100);
  for (uint8_t i = 0; i < kBrightnessLevelCount; ++i) {
    changed |= atLeast<uint8_t>(cfg.brightnessLevels[i], cfg.minBrightnessPercent);
    changed |= atMost<uint8_t>(cfg.brightnessLevels[i], 100);
  }

  changed |= atLeast<uint32_t>(cfg.benchTestTimeoutMs, 5000);

  return changed;
}

}  // namespace colight
