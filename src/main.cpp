// CoLight ESP32 motorcycle lighting controller: firmware entry point.
//
// Thin glue only: read inputs -> LightingEngine (hardware-independent, unit
// tested in lib/LightingCore) -> output driver. No blocking delays anywhere.
//
// HARDWARE NOT VERIFIED: every pin in include/Pins.h is unassigned, so this
// firmware reads and drives nothing until Phase 1 fills in the map.

#include <Arduino.h>
#include <esp_idf_version.h>
#include <esp_system.h>
#include <esp_task_wdt.h>

#include "BenchTestSession.h"
#include "LightingConfig.h"
#include "LightingEngine.h"
#include "Version.h"
#include "diagnostics/SerialConsole.h"
#include "hardware/InputReader.h"
#include "hardware/RelayOutputDriver.h"

#ifndef COLIGHT_BENCH_TEST
#define COLIGHT_BENCH_TEST 0
#endif

namespace {

constexpr uint32_t kWatchdogTimeoutMs = 3000;
constexpr uint32_t kSerialBaud = 115200;

colight::LightingConfig gConfig;
colight::LightingEngine gEngine(gConfig);
colight::hw::InputReader gInputs;
colight::hw::RelayOutputDriver gOutputs;

#if COLIGHT_BENCH_TEST
colight::BenchTestSession gBench;
colight::BenchTestSession* const gBenchPtr = &gBench;
#else
colight::BenchTestSession* const gBenchPtr = nullptr;
#endif

colight::diag::SerialConsole gConsole(gConfig, gEngine, gInputs, gOutputs, gBenchPtr);

const char* resetReasonName(esp_reset_reason_t r) {
  switch (r) {
    case ESP_RST_POWERON: return "power-on";
    case ESP_RST_EXT: return "external pin";
    case ESP_RST_SW: return "software";
    case ESP_RST_PANIC: return "panic/exception";
    case ESP_RST_INT_WDT: return "interrupt watchdog";
    case ESP_RST_TASK_WDT: return "task watchdog";
    case ESP_RST_WDT: return "other watchdog";
    case ESP_RST_DEEPSLEEP: return "deep sleep";
    case ESP_RST_BROWNOUT: return "BROWNOUT (supply dipped)";
    case ESP_RST_SDIO: return "sdio";
    default: return "unknown";
  }
}

// A hung loop must reset the chip rather than leave lamps frozen in an
// arbitrary state. The ESP32 brownout detector is enabled by default and
// resets on low supply; the reason is reported at boot.
void initWatchdog() {
#if ESP_IDF_VERSION_MAJOR >= 5
  esp_task_wdt_config_t cfg = {};
  cfg.timeout_ms = kWatchdogTimeoutMs;
  cfg.idle_core_mask = 0;
  cfg.trigger_panic = true;
  if (esp_task_wdt_reconfigure(&cfg) != ESP_OK) esp_task_wdt_init(&cfg);
#else
  esp_task_wdt_init(kWatchdogTimeoutMs / 1000, true);
#endif
  esp_task_wdt_add(nullptr);  // watch the Arduino loop task
}

}  // namespace

void setup() {
  // 1. Outputs to a known OFF state before anything else can fail.
  gOutputs.begin();

  Serial.begin(kSerialBaud);
  colight::sanitize(gConfig);

  const esp_reset_reason_t reason = esp_reset_reason();
  // Only a true power-on (ignition on, since we run from ACC) plays the welcome
  // effect. A brownout during cranking or a watchdog reset restarts quietly.
  const bool coldStart = reason == ESP_RST_POWERON;

  gInputs.begin();
  initWatchdog();

  gEngine.begin(gInputs.read(), millis(), coldStart);
  gConsole.begin(resetReasonName(reason), coldStart);
}

void loop() {
  esp_task_wdt_reset();
  const uint32_t now = millis();

  colight::LampOutputs out = gEngine.update(gInputs.read(), now);

#if COLIGHT_BENCH_TEST
  gBench.update(now, colight::hasStockActivity(gEngine.status()), gConfig);
#endif
  gConsole.poll(now);
#if COLIGHT_BENCH_TEST
  if (gBench.active()) out = gBench.outputs();
#endif

  gOutputs.apply(out);
}
