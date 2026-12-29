#include "BluetoothLink.h"

#include <Arduino.h>
#include <NimBLEDevice.h>
#include <Preferences.h>
#include <esp_random.h>
#include <string.h>

#include "PairingCode.h"
#include "Timing.h"

namespace colight {
namespace ble {

namespace {

constexpr const char* kDeviceName = "CoLight";
constexpr const char* kServiceUuid = "050af1f1-2ac3-491e-a553-3e3ab4ab04b3";
constexpr const char* kCommandUuid = "35c7888c-7c13-4f99-a83d-52bfa662f6f4";
constexpr const char* kStateUuid = "b22cd54c-4375-42c7-82d4-8af79ea998e2";

constexpr uint8_t kCommandQueueLength = 16;
// Only one phone fits, so one that never pairs must not block the owner's.
constexpr uint32_t kPairingTimeoutMs = 60000;

constexpr const char* kStorageName = "colight";
constexpr const char* kPairingCodeKey = "pairCode";

bool savePairingCode(uint32_t code) {
  Preferences storage;
  if (!storage.begin(kStorageName, false)) return false;
  const bool saved = storage.putUInt(kPairingCodeKey, code) == sizeof(code);
  storage.end();
  return saved;
}

// Truly random only while the radio is on, so call it after NimBLEDevice::init().
uint32_t randomPairingCode() { return esp_random() % kPairingCodeCount; }

}  // namespace

class ServerEvents : public NimBLEServerCallbacks {
 public:
  explicit ServerEvents(BluetoothLink& link) : link_(link) {}

  void onConnect(NimBLEServer*, NimBLEConnInfo& info) override {
    link_.paired_ = false;
    link_.connection_ = info.getConnHandle();
    Serial.println("[bt] phone connected, waiting for pairing");
    NimBLEDevice::startSecurity(info.getConnHandle());
  }

  void onDisconnect(NimBLEServer*, NimBLEConnInfo&, int) override {
    link_.paired_ = false;
    link_.connection_ = BluetoothLink::kNoConnection;
    Serial.println("[bt] phone disconnected");
  }

  uint32_t onPassKeyDisplay() override {
    const uint32_t code = link_.pairingCode_;
    Serial.printf("[bt] PAIRING CODE: %06lu (type it on the phone)\n", static_cast<unsigned long>(code));
    return code;
  }

  void onAuthenticationComplete(NimBLEConnInfo& info) override {
    if (!info.isEncrypted() || !info.isAuthenticated()) {
      Serial.println("[bt] pairing failed, disconnecting");
      NimBLEDevice::getServer()->disconnect(info.getConnHandle());
      return;
    }
    link_.paired_ = true;
    link_.resendState_ = true;
    Serial.println("[bt] phone paired and connected");
  }

 private:
  BluetoothLink& link_;
};

class CommandEvents : public NimBLECharacteristicCallbacks {
 public:
  explicit CommandEvents(BluetoothLink& link) : link_(link) {}

  void onWrite(NimBLECharacteristic* characteristic, NimBLEConnInfo& info) override {
    if (!info.isAuthenticated()) return;  // WRITE_AUTHEN already blocks this; second check

    const NimBLEAttValue value = characteristic->getValue();
    AppCommand command;
    if (!decodeAppCommand(value.data(), value.size(), command) ||
        xQueueSend(link_.commands_, &command, 0) != pdTRUE) {
      link_.resendState_ = true;  // ignored: show the app what is really set
    }
  }

 private:
  BluetoothLink& link_;
};

void BluetoothLink::begin() {
  static ServerEvents serverEvents(*this);
  static CommandEvents commandEvents(*this);

  commands_ = xQueueCreate(kCommandQueueLength, sizeof(AppCommand));
  if (!commands_ || !NimBLEDevice::init(kDeviceName)) {
    Serial.println("[bt] failed to start; lighting works without the app");
    return;
  }

  loadPairingCode();

  // Bonding + passkey (blocks strangers and man-in-the-middle) + secure connections.
  NimBLEDevice::setSecurityAuth(true, true, true);
  NimBLEDevice::setSecurityIOCap(BLE_HS_IO_DISPLAY_ONLY);

  NimBLEServer* server = NimBLEDevice::createServer();
  server->setCallbacks(&serverEvents, false);
  server->advertiseOnDisconnect(true);

  NimBLEService* service = server->createService(kServiceUuid);
  NimBLECharacteristic* command = service->createCharacteristic(
      kCommandUuid, NIMBLE_PROPERTY::WRITE | NIMBLE_PROPERTY::WRITE_ENC | NIMBLE_PROPERTY::WRITE_AUTHEN,
      kAppCommandSize);
  command->setCallbacks(&commandEvents);
  state_ = service->createCharacteristic(kStateUuid,
                                         NIMBLE_PROPERTY::READ | NIMBLE_PROPERTY::READ_ENC |
                                             NIMBLE_PROPERTY::READ_AUTHEN | NIMBLE_PROPERTY::NOTIFY,
                                         kAppStateSize);

  NimBLEAdvertising* advertising = NimBLEDevice::getAdvertising();
  advertising->enableScanResponse(true);
  advertising->addServiceUUID(kServiceUuid);
  advertising->setName(kDeviceName);
  running_ = advertising->start();
  Serial.println(running_ ? "[bt] ready, advertising as CoLight" : "[bt] could not advertise");
}

// A module without a saved code gets its own random one on first start.
void BluetoothLink::loadPairingCode() {
  Preferences storage;
  uint32_t code = kPairingCodeCount;
  if (storage.begin(kStorageName, true)) {
    code = storage.getUInt(kPairingCodeKey, kPairingCodeCount);
    storage.end();
  }
  if (isPairingCode(code)) {
    pairingCode_ = code;
    return;
  }
  setRandomPairingCode();
}

void BluetoothLink::setPairingCode(uint32_t code) {
  if (!isPairingCode(code)) return;
  pairingCode_ = code;
  if (!savePairingCode(code)) Serial.println("[bt] could not save the pairing code; it is lost at power off");
  printPairingCode();
}

void BluetoothLink::setRandomPairingCode() {
  if (!NimBLEDevice::isInitialized()) {
    Serial.println("[bt] not running");
    return;
  }
  setPairingCode(randomPairingCode());
}

void BluetoothLink::printPairingCode() const {
  Serial.printf("[bt] this module's pairing code: %06lu\n", static_cast<unsigned long>(pairingCode_.load()));
}

void BluetoothLink::poll(LightingEngine& engine, bool outputsEnabled, uint32_t now) {
  if (!running_) return;
  dropUnpairedPhone(now);
  applyCommands(engine, now);
  reportState(engine.status(), outputsEnabled);
}

void BluetoothLink::dropUnpairedPhone(uint32_t now) {
  const uint16_t connection = connection_;
  if (connection != timedConnection_) {
    timedConnection_ = connection;
    connectedAtMs_ = now;
  }
  if (connection == kNoConnection || paired_ || !hasElapsed(now, connectedAtMs_, kPairingTimeoutMs)) return;

  Serial.println("[bt] phone did not pair in time, disconnecting");
  connectedAtMs_ = now;
  NimBLEDevice::getServer()->disconnect(connection);
}

void BluetoothLink::applyCommands(LightingEngine& engine, uint32_t now) {
  AppCommand command;
  while (xQueueReceive(commands_, &command, 0) == pdTRUE) {
    if (!engine.apply(command, now)) resendState_ = true;
  }
}

void BluetoothLink::reportState(const EngineStatus& status, bool outputsEnabled) {
  uint8_t packet[kAppStateSize];
  encodeAppState(status, outputsEnabled, packet);

  const bool resend = resendState_.exchange(false);
  if (!resend && memcmp(packet, lastState_, sizeof(packet)) == 0) return;

  memcpy(lastState_, packet, sizeof(packet));
  state_->setValue(packet, sizeof(packet));
  const uint16_t connection = connection_;
  if (paired_ && connection != kNoConnection) state_->notify(packet, sizeof(packet), connection);
}

void BluetoothLink::forgetPhones() {
  if (!running_) {
    Serial.println("[bt] not running");
    return;
  }
  // NimBLE refuses to delete a phone while advertising, so pause it, also for a
  // disconnect that happens meanwhile.
  NimBLEServer* server = NimBLEDevice::getServer();
  server->advertiseOnDisconnect(false);
  NimBLEDevice::stopAdvertising();

  const bool forgotten = NimBLEDevice::deleteAllBonds();
  const uint16_t connection = connection_;
  if (connection != kNoConnection) server->disconnect(connection);

  server->advertiseOnDisconnect(true);
  if (server->getConnectedCount() == 0) NimBLEDevice::startAdvertising();
  Serial.println(forgotten ? "[bt] all paired phones forgotten" : "[bt] could not forget phones");
}

void BluetoothLink::printStatus() const {
  if (!running_) {
    Serial.println("bluetooth: not running");
    return;
  }
  const char* link = connection_ == kNoConnection ? "no phone" : paired_ ? "phone connected" : "phone pairing";
  Serial.printf("bluetooth: %s, %d paired phone(s) saved\n", link, NimBLEDevice::getNumBonds());
}

}  // namespace ble
}  // namespace colight
