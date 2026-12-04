#pragma once
#include "remote_scales.h"
#include "remote_scales_plugin_registry.h"
#include "scale_packets.h"
#include <Arduino.h>
#include <NimBLEDevice.h>
#include <NimBLEUtils.h>
#include <NimBLEScan.h>
#include <vector>
#include <memory>

class EurekaScales : public RemoteScales {

public:
  EurekaScales(const DiscoveredDevice& device);
  void update() override;
  bool connect() override;
  void disconnect() override;
  bool isConnected() override;
  bool tare() override;

  // Timer reset (0x35) before each brew. The scale ignores a start command (0x33), so the user starts the
  // timer with the scale's button if wanted. stopTimer() keeps the default no-op: 0x34 would also zero the
  // timer and erase that shot time when the brew ends.
  bool hasTimerControl() const override { return true; }
  bool resetsTimerOnBrewStart() const override { return true; }
  void resetTimer() override;

private:
  bool markedForReconnection = false;
  bool loggedIgnoredPacket = false; // log only the first unparsable notification per connection

  NimBLERemoteService* service;
  NimBLERemoteCharacteristic* weightCharacteristic;
  NimBLERemoteCharacteristic* commandCharacteristic;

  bool performConnectionHandshake();
  void subscribeToNotifications();

  void sendMessage(const uint8_t* payload, size_t length, bool waitResponse = false);
  void sendHeartbeat();
  void sendId();
  void notifyCallback(NimBLERemoteCharacteristic* pBLERemoteCharacteristic, uint8_t* pData, size_t length, bool isNotify);
};

class EurekaScalesPlugin {
public:
  static void apply() {
    RemoteScalesPlugin plugin = RemoteScalesPlugin{
      .id = "plugin-eureka",
      .handles = [](const DiscoveredDevice& device) { return EurekaScalesPlugin::handles(device); },
      .initialise = [](const DiscoveredDevice& device) -> std::unique_ptr<RemoteScales> { return std::make_unique<EurekaScales>(device); },
    };
    RemoteScalesPluginRegistry::getInstance()->registerPlugin(plugin);
  }
private:
  static bool handles(const DiscoveredDevice& device) {
    const std::string& deviceName = device.getName();
    if (scale_packets::isEurekaName(deviceName)) {
      return true;
    }
    const std::string& deviceData = device.getManufacturerData();
    char *pHex = NimBLEUtils::buildHexData(nullptr, (uint8_t*) deviceData.c_str(), deviceData.length());
    if (pHex == nullptr) {
      return false;
    }
    std::string md(pHex);
    free(pHex); // buildHexData(target=nullptr,...) malloc's and transfers ownership; must free or it leaks per advertisement
    return !md.empty() && deviceName.empty() && (md.find("a6bc") != std::string::npos || md.find("042") == 0);
  }
};
