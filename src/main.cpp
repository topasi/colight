// CoLight ESP32 motorcycle lighting controller: firmware entry point.
//
// Thin glue only: read inputs -> LightingEngine (hardware-independent, unit
// tested in lib/LightingCore) -> output driver. No blocking delays anywhere.
//
// Pin map is a CANDIDATE (include/Pins.h). BoardIo self-tests the pins at
// boot and drives nothing if they look wrong.

#include <Arduino.h>
#include <esp_idf_version.h>
#include <esp_system.h>
#include <esp_task_wdt.h>

#include "BenchTestSession.h"
#include "LightingConfig.h"
#include "LightingEngine.h"
#include "Version.h"
#include "bluetooth/BluetoothLink.h"
#include "diagnostics/SerialConsole.h"
#include "hardware/BoardIo.h"

#ifndef COLIGHT_BENCH_TEST
#define COLIGHT_BENCH_TEST 0
#endif

namespace {

constexpr uint32_t kWatchdogTimeoutMs = 3000;
constexpr uint32_t kSerialBaud = 115200;

colight::LightingConfig gConfig;
colight::LightingEngine gEngine(gConfig);
colight::hw::BoardIo gIo;
colight::ble::BluetoothLink gBluetooth;

#if COLIGHT_BENCH_TEST
colight::BenchTestSession gBench;
colight::BenchTestSession* const gBenchPtr = &gBench;
#else
colight::BenchTestSession* const gBenchPtr = nullptr;
#endif

colight::diag::SerialConsole gConsole(gConfig, gEngine, gIo, gBluetooth, gBenchPtr);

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
  // 1. Pin self-test, then relays to a known OFF state, before anything else can fail.
  gIo.begin();

  Serial.begin(kSerialBaud);
  colight::sanitize(gConfig);

  const esp_reset_reason_t reason = esp_reset_reason();
  // Only a true power-on (ignition on, since we run from ACC) plays the welcome
  // effect. A brownout during cranking or a watchdog reset restarts quietly.
  const bool coldStart = reason == ESP_RST_POWERON;

  initWatchdog();

  gEngine.begin(gIo.readInputs(), millis(), coldStart);
  gConsole.begin(resetReasonName(reason), coldStart);

  // Last: lighting must be ready first and must not depend on Bluetooth.
  gBluetooth.begin();
}

void loop() {
  esp_task_wdt_reset();
  const uint32_t now = millis();

  gIo.poll(now);
  gBluetooth.poll(gEngine, COLIGHT_LIGHTING_OUTPUTS && gIo.health() == colight::hw::BoardIo::Health::Ok, now);
  colight::LampOutputs out = gEngine.update(gIo.readInputs(), now);
#if !COLIGHT_LIGHTING_OUTPUTS
  out = colight::LampOutputs{};  // diagnostic build: relays only via bench commands
#endif

#if COLIGHT_BENCH_TEST
  gBench.update(now, colight::hasStockActivity(gEngine.status()), gConfig);
#endif
  gConsole.poll(now);
#if COLIGHT_BENCH_TEST
  if (gBench.active()) out = gBench.outputs();
#endif

  gIo.apply(out);
}
