#include "generic.h"

//-----------------------------------------------------------------------------------/
//---------------------------        PROFILES       ---------------------------------/
//-----------------------------------------------------------------------------------/
// UUIDs, write modes and command bytes as in the Crema app's drivers.
namespace {

constexpr GenericScales::Command NO_COMMAND = { nullptr, 0 };

const GenericScales::Profile JIMMY_PROFILE = {
  .serviceUuid = "06c31822-8682-4744-9211-febc93e3bece",
  .weightUuid = "06c31824-8682-4744-9211-febc93e3bece",
  .commandUuid = "06c31823-8682-4744-9211-febc93e3bece",
  .writeWithResponse = true,
  .parse = scale_packets::parseJimmy,
  .tare = GenericScales::command(scale_packets::JIMMY_TARE),
  .init = nullptr,
  .initCount = 0,
};

const GenericScales::Command SKALE_INIT[] = {
  GenericScales::command(scale_packets::SKALE_INIT_1),
  GenericScales::command(scale_packets::SKALE_INIT_2),
  GenericScales::command(scale_packets::SKALE_INIT_3),
};

const GenericScales::Profile SKALE_PROFILE = {
  .serviceUuid = "FF08",
  .weightUuid = "EF81",
  .commandUuid = "EF80",
  .writeWithResponse = true,
  .parse = scale_packets::parseSkale,
  .tare = GenericScales::command(scale_packets::SKALE_TARE),
  .init = SKALE_INIT,
  .initCount = sizeof(SKALE_INIT) / sizeof(SKALE_INIT[0]),
};

const GenericScales::Profile WEIGHMASTER_PROFILE = {
  .serviceUuid = "FFF0",
  .weightUuid = "FFF4",
  .commandUuid = "FFF1",
  .writeWithResponse = false,
  .parse = scale_packets::parseWeighMaster,
  .tare = GenericScales::command(scale_packets::WEIGHMASTER_TARE),
  .init = nullptr,
  .initCount = 0,
};

const GenericScales::Command FUTULA_INIT[] = {
  GenericScales::command(scale_packets::FUTULA_INIT),
};

const GenericScales::Profile FUTULA_PROFILE = {
  .serviceUuid = "FFF0",
  .weightUuid = "FFF4",
  .commandUuid = "FFF1",
  .writeWithResponse = true,
  .parse = scale_packets::parseFutula,
  .tare = GenericScales::command(scale_packets::FUTULA_TARE),
  .init = FUTULA_INIT,
  .initCount = sizeof(FUTULA_INIT) / sizeof(FUTULA_INIT[0]),
};

const GenericScales::Profile SMARTCHEF_PROFILE = {
  .serviceUuid = "FFF0",
  .weightUuid = "FFF1",
  .commandUuid = nullptr,
  .writeWithResponse = false,
  .parse = scale_packets::parseSmartchef,
  .tare = NO_COMMAND,
  .init = nullptr,
  .initCount = 0,
};

} // namespace

//-----------------------------------------------------------------------------------/
//---------------------------        PUBLIC       -----------------------------------/
//-----------------------------------------------------------------------------------/
GenericScales::GenericScales(const DiscoveredDevice& device, const Profile& profile) : RemoteScales(device), profile(profile) {}

bool GenericScales::connect() {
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
  lastRawWeight = 0.f;
  tareOffset = 0.f;
  RemoteScales::setWeight(0.f);

  for (size_t i = 0; i < profile.initCount; i++) {
    sendCommand(profile.init[i]);
    delay(150);
  }
  return true;
}

void GenericScales::disconnect() {
  RemoteScales::clientCleanup();
  weightCharacteristic = nullptr;
  commandCharacteristic = nullptr;
}

bool GenericScales::isConnected() {
  return RemoteScales::clientIsConnected();
}

bool GenericScales::tare() {
  if (!isConnected()) return false;
  if (profile.tare.bytes == nullptr) {
    // Weight-only scale: zero in software, as the Crema app does.
    tareOffset = lastRawWeight;
    RemoteScales::log("Software tare at %.1f g\n", tareOffset);
    return true;
  }
  RemoteScales::log("Tare sent\n");
  return sendCommand(profile.tare);
}

//-----------------------------------------------------------------------------------/
//---------------------------       PROTECTED      ----------------------------------/
//-----------------------------------------------------------------------------------/
bool GenericScales::sendCommand(const Command& command) {
  if (!isConnected() || commandCharacteristic == nullptr || command.bytes == nullptr) return false;
  // A characteristic that only takes writes without response gets one, whatever the profile prefers.
  const bool withResponse = profile.writeWithResponse && commandCharacteristic->canWrite();
  return commandCharacteristic->writeValue(command.bytes, command.length, withResponse);
}

//-----------------------------------------------------------------------------------/
//---------------------------       PRIVATE       -----------------------------------/
//-----------------------------------------------------------------------------------/
bool GenericScales::performConnectionHandshake() {
  RemoteScales::log("Performing handshake\n");

  NimBLERemoteService* service = RemoteScales::clientGetService(NimBLEUUID(profile.serviceUuid));
  if (service == nullptr) {
    RemoteScales::log("Service not found\n");
    RemoteScales::clientCleanup();
    return false;
  }

  weightCharacteristic = service->getCharacteristic(NimBLEUUID(profile.weightUuid));
  if (profile.commandUuid != nullptr) {
    commandCharacteristic = service->getCharacteristic(NimBLEUUID(profile.commandUuid));
  }
  if (weightCharacteristic == nullptr || (profile.commandUuid != nullptr && commandCharacteristic == nullptr)) {
    RemoteScales::log("Characteristics not found\n");
    disconnect();
    return false;
  }

  // Subscribe with notifications when offered, else indications.
  const bool notifications = weightCharacteristic->canNotify();
  if (!notifications && !weightCharacteristic->canIndicate()) {
    RemoteScales::log("Weight characteristic cannot notify\n");
    disconnect();
    return false;
  }
  auto callback = [this](NimBLERemoteCharacteristic* characteristic, uint8_t* data, size_t length, bool isNotify) {
    notifyCallback(characteristic, data, length, isNotify);
  };
  if (!weightCharacteristic->subscribe(notifications, callback)) {
    RemoteScales::log("Subscribe failed\n");
    disconnect();
    return false;
  }
  RemoteScales::log("Subscribed to weight characteristic\n");
  return true;
}

void GenericScales::notifyCallback(
  NimBLERemoteCharacteristic* pBLERemoteCharacteristic,
  uint8_t* pData,
  size_t length,
  bool isNotify
) {
  float grams = 0.f;
  if (!profile.parse(pData, length, grams)) {
    return;
  }
  lastRawWeight = grams;
  RemoteScales::setWeight(grams - tareOffset);
}

//-----------------------------------------------------------------------------------/
//---------------------------         SCALES        ---------------------------------/
//-----------------------------------------------------------------------------------/
HiroiaJimmyScales::HiroiaJimmyScales(const DiscoveredDevice& device) : GenericScales(device, JIMMY_PROFILE) {}

SkaleScales::SkaleScales(const DiscoveredDevice& device) : GenericScales(device, SKALE_PROFILE) {}

FutulaScales::FutulaScales(const DiscoveredDevice& device) : GenericScales(device, FUTULA_PROFILE) {}

SmartchefScales::SmartchefScales(const DiscoveredDevice& device) : GenericScales(device, SMARTCHEF_PROFILE) {}

WeighMasterScales::WeighMasterScales(const DiscoveredDevice& device) : GenericScales(device, WEIGHMASTER_PROFILE) {}

void WeighMasterScales::startTimer() {
  RemoteScales::log("StartTimer sent\n");
  sendCommand(GenericScales::command(scale_packets::WEIGHMASTER_START_TIMER));
}

void WeighMasterScales::stopTimer() {
  RemoteScales::log("StopTimer sent\n");
  sendCommand(GenericScales::command(scale_packets::WEIGHMASTER_STOP_TIMER));
}

void WeighMasterScales::resetTimer() {
  RemoteScales::log("ResetTimer sent\n");
  sendCommand(GenericScales::command(scale_packets::WEIGHMASTER_RESET_TIMER));
}
