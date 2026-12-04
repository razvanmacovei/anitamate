#pragma once
#include "remote_scales.h"
#include "remote_scales_plugin_registry.h"
#include "scale_packets.h"
#include <Arduino.h>
#include <NimBLEDevice.h>
#include <memory>

// Shared driver for scales whose protocol is one weight packet per notification plus fixed command
// bytes, with no framing, session handshake or heartbeat. Each scale below only supplies a Profile
// (UUIDs, parser, commands). Protocol facts come from the Crema app's drivers (src/scales/drivers.ts);
// these scales have not been tested on AnitaMate hardware yet.
class GenericScales : public RemoteScales {

public:
  struct Command {
    const uint8_t* bytes;
    size_t length;
  };

  struct Profile {
    const char* serviceUuid;
    const char* weightUuid;
    const char* commandUuid; // nullptr for weight-only scales
    bool writeWithResponse;
    bool (*parse)(const uint8_t* data, size_t length, float& grams);
    Command tare;            // { nullptr, 0 }: no tare command, zero in software instead
    const Command* init;     // packets sent once after subscribing, 150 ms apart
    size_t initCount;
  };

  template <size_t N>
  static constexpr Command command(const uint8_t (&bytes)[N]) { return Command{ bytes, N }; }

  void update() override {}
  bool connect() override;
  void disconnect() override;
  bool isConnected() override;
  bool tare() override;

protected:
  GenericScales(const DiscoveredDevice& device, const Profile& profile);
  bool sendCommand(const Command& command);

private:
  const Profile& profile;
  NimBLERemoteCharacteristic* weightCharacteristic = nullptr;
  NimBLERemoteCharacteristic* commandCharacteristic = nullptr;

  // Software tare for weight-only scales: the reported weight is the parsed weight minus the offset.
  float lastRawWeight = 0.f;
  float tareOffset = 0.f;

  bool performConnectionHandshake();
  void notifyCallback(NimBLERemoteCharacteristic* pBLERemoteCharacteristic, uint8_t* pData, size_t length, bool isNotify);
};

// Hiroia Jimmy: weight and tare.
class HiroiaJimmyScales : public GenericScales {
public:
  explicit HiroiaJimmyScales(const DiscoveredDevice& device);
};

// Atomax Skale 2: weight and tare.
class SkaleScales : public GenericScales {
public:
  explicit SkaleScales(const DiscoveredDevice& device);
};

// WeighMaster / MantaBrew: weight, tare and timer start/stop/reset.
class WeighMasterScales : public GenericScales {
public:
  explicit WeighMasterScales(const DiscoveredDevice& device);
  bool hasTimerControl() const override { return true; }
  bool resetsTimerOnBrewStart() const override { return true; }
  void startTimer() override;
  void stopTimer() override;
  void resetTimer() override;
};

// Futula (LFSmart / Lefu kitchen scale): weight and tare.
class FutulaScales : public GenericScales {
public:
  explicit FutulaScales(const DiscoveredDevice& device);
};

// Smartchef: weight only, tare in software.
class SmartchefScales : public GenericScales {
public:
  explicit SmartchefScales(const DiscoveredDevice& device);
};

class HiroiaJimmyScalesPlugin {
public:
  static void apply() {
    RemoteScalesPlugin plugin = RemoteScalesPlugin{
      .id = "plugin-hiroia-jimmy",
      .handles = [](const DiscoveredDevice& device) { return scale_packets::isJimmyName(device.getName()); },
      .initialise = [](const DiscoveredDevice& device) -> std::unique_ptr<RemoteScales> { return std::make_unique<HiroiaJimmyScales>(device); },
    };
    RemoteScalesPluginRegistry::getInstance()->registerPlugin(plugin);
  }
};

class SkaleScalesPlugin {
public:
  static void apply() {
    RemoteScalesPlugin plugin = RemoteScalesPlugin{
      .id = "plugin-skale",
      .handles = [](const DiscoveredDevice& device) { return scale_packets::isSkaleName(device.getName()); },
      .initialise = [](const DiscoveredDevice& device) -> std::unique_ptr<RemoteScales> { return std::make_unique<SkaleScales>(device); },
    };
    RemoteScalesPluginRegistry::getInstance()->registerPlugin(plugin);
  }
};

class WeighMasterScalesPlugin {
public:
  static void apply() {
    RemoteScalesPlugin plugin = RemoteScalesPlugin{
      .id = "plugin-weighmaster",
      .handles = [](const DiscoveredDevice& device) { return scale_packets::isWeighMasterName(device.getName()); },
      .initialise = [](const DiscoveredDevice& device) -> std::unique_ptr<RemoteScales> { return std::make_unique<WeighMasterScales>(device); },
    };
    RemoteScalesPluginRegistry::getInstance()->registerPlugin(plugin);
  }
};

class FutulaScalesPlugin {
public:
  static void apply() {
    RemoteScalesPlugin plugin = RemoteScalesPlugin{
      .id = "plugin-futula",
      .handles = [](const DiscoveredDevice& device) { return scale_packets::isFutulaName(device.getName()); },
      .initialise = [](const DiscoveredDevice& device) -> std::unique_ptr<RemoteScales> { return std::make_unique<FutulaScales>(device); },
    };
    RemoteScalesPluginRegistry::getInstance()->registerPlugin(plugin);
  }
};

class SmartchefScalesPlugin {
public:
  static void apply() {
    RemoteScalesPlugin plugin = RemoteScalesPlugin{
      .id = "plugin-smartchef",
      .handles = [](const DiscoveredDevice& device) { return scale_packets::isSmartchefName(device.getName()); },
      .initialise = [](const DiscoveredDevice& device) -> std::unique_ptr<RemoteScales> { return std::make_unique<SmartchefScales>(device); },
    };
    RemoteScalesPluginRegistry::getInstance()->registerPlugin(plugin);
  }
};
