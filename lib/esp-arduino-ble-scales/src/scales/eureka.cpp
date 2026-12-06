#include "eureka.h"
#include "remote_scales_plugin_registry.h"

const NimBLEUUID serviceUUID("FFF0");
const NimBLEUUID weightCharacteristicUUID("FFF1");
const NimBLEUUID commandCharacteristicUUID("FFF2");

// Command bytes (tare, timer reset) live in scale_packets.h with the parser.

const uint16_t CMD_UNIT_BASE = 0x0336;
const uint8_t CMD_UNIT_GRAM = 0x00;
const uint8_t CMD_UNIT_OUNCE = 0x01;
const uint8_t CMD_UNIT_ML = 0x02;

//-----------------------------------------------------------------------------------/
//---------------------------        PUBLIC       -----------------------------------/
//-----------------------------------------------------------------------------------/
EurekaScales::EurekaScales(const DiscoveredDevice& device) : RemoteScales(device) {}

bool EurekaScales::connect() {
  if (RemoteScales::clientIsConnected()) {
    RemoteScales::log("Already connected\n");
    return true;
  }

  RemoteScales::log("Connecting to %s[%s]\n", RemoteScales::getDeviceName().c_str(), RemoteScales::getDeviceAddress().c_str());
  bool result = RemoteScales::clientConnect();
  if (!result) {
    RemoteScales::clientCleanup();
    return false;
  }

  if (!performConnectionHandshake()) {
    return false;
  }
  loggedIgnoredPacket = false;
  subscribeToNotifications();
  RemoteScales::setWeight(0.f);
  return true;
}

void EurekaScales::disconnect() {
  RemoteScales::clientCleanup();
}

bool EurekaScales::isConnected() {
  return RemoteScales::clientIsConnected();
}

void EurekaScales::update() {
  if (markedForReconnection) {
    RemoteScales::log("Marked for disconnection. Will attempt to reconnect.\n");
    RemoteScales::clientCleanup();
    connect();
    markedForReconnection = false;
  }
  else {
    sendHeartbeat();
    RemoteScales::log("Heartbeat sent.\n");
  }
}

bool EurekaScales::tare() {
  if (!isConnected()) return false;
  RemoteScales::log("Tare sent\n");
  // Exactly 4 bytes, as live-tested on Precisa firmware 4.0.6 (the old 6-byte form padded two zeros).
  sendMessage(scale_packets::EUREKA_TARE, sizeof(scale_packets::EUREKA_TARE));

  return true;
};

void EurekaScales::resetTimer() {
  if (!isConnected()) return;
  RemoteScales::log("ResetTimer sent\n");
  sendMessage(scale_packets::EUREKA_RESET_TIMER, sizeof(scale_packets::EUREKA_RESET_TIMER));
}

//-----------------------------------------------------------------------------------/
//---------------------------       PRIVATE       -----------------------------------/
//-----------------------------------------------------------------------------------/
void EurekaScales::notifyCallback(
  NimBLERemoteCharacteristic* pBLERemoteCharacteristic,
  uint8_t* pData,
  size_t length,
  bool isNotify
) {
  // Each notification is one complete packet; a packet too short to hold the weight is ignored.
  float grams = 0.f;
  if (scale_packets::parseEureka(pData, length, grams)) {
    RemoteScales::setWeight(grams);
  }
  else if (!loggedIgnoredPacket) {
    // Once per connection: this runs in the BLE host task, possibly for every packet.
    loggedIgnoredPacket = true;
    RemoteScales::log("Ignored packet: %s\n", RemoteScales::byteArrayToHexString(pData, length).c_str());
  }
}

bool EurekaScales::performConnectionHandshake() {
  RemoteScales::log("Performing handshake\n");

  service = RemoteScales::clientGetService(serviceUUID);
  if (service != nullptr) {
    RemoteScales::log("Got Service\n");
  }
  else {
    clientCleanup();
    return false;
  }

  weightCharacteristic = service->getCharacteristic(weightCharacteristicUUID);
  commandCharacteristic = service->getCharacteristic(commandCharacteristicUUID);
  if (weightCharacteristic == nullptr || commandCharacteristic == nullptr) {
    clientCleanup();
    return false;
  }
  RemoteScales::log("Got weightCharacteristic and commandCharacteristic\n");

  return true;
}

void EurekaScales::sendHeartbeat() {
  if (!isConnected()) {
    return;
  }

  // No heartbeat necessary
}

void EurekaScales::subscribeToNotifications() {
  RemoteScales::log("subscribeToNotifications\n");

  auto callback = [this](NimBLERemoteCharacteristic* characteristic, uint8_t* data, size_t length, bool isNotify) {
    notifyCallback(characteristic, data, length, isNotify);
    };

  // Only FFF1 carries weight. FFF2 is the command characteristic; its notifications are not weight packets.
  if (weightCharacteristic->canNotify()) {
    RemoteScales::log("Registering callback for weight characteristic\n");
    weightCharacteristic->subscribe(true, callback);
  }
}

void EurekaScales::sendMessage(const uint8_t* payload, size_t length, bool waitResponse) {
  auto bytes = std::make_unique<uint8_t[]>(length);
  memcpy(bytes.get(), payload, length);
  commandCharacteristic->writeValue(bytes.get(), length, waitResponse);
}
