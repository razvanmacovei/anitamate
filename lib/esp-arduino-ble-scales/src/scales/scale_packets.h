#pragma once
// Pure name matchers, packet parsers and command bytes for the scales with a fixed notify/write layout
// (Eureka Precisa and the drivers in generic.h). No Arduino or NimBLE dependency on purpose: the host-side
// unit tests in AnitaMate (test/test_scale_packets) include this file directly.
//
// Protocol facts for the AnitaMate additions come from the Crema app's drivers (src/scales/drivers.ts),
// which in turn took them from Beanconqueror's device list. Each parser returns false when the packet
// carries no weight and leaves `grams` untouched.
#include <cctype>
#include <cstddef>
#include <cstdint>
#include <string>

namespace scale_packets {

// Case-insensitive match of a non-empty `needle` at `pos` in an advertised name. Runs for every
// advertisement during a scan, so it does not allocate.
inline bool nameMatchesAt(const std::string& name, size_t pos, const char* needle) {
  size_t i = 0;
  for (; needle[i] != '\0'; i++) {
    if (pos + i >= name.size() ||
        std::tolower(static_cast<unsigned char>(name[pos + i])) != std::tolower(static_cast<unsigned char>(needle[i]))) {
      return false;
    }
  }
  return i > 0;
}

inline bool nameStartsWith(const std::string& name, const char* prefix) { return nameMatchesAt(name, 0, prefix); }

inline bool nameContains(const std::string& name, const char* needle) {
  for (size_t pos = 0; pos < name.size(); pos++) {
    if (nameMatchesAt(name, pos, needle)) {
      return true;
    }
  }
  return false;
}

//-----------------------------------------------------------------------------------/
//---------------------------     Eureka Precisa     --------------------------------/
//-----------------------------------------------------------------------------------/
// Service FFF0, notify FFF1, commands FFF2 (write without response). Commands are 4 bytes; the
// owner's live test on Precisa firmware 4.0.6 confirmed tare and reset (0x35 zeroes the timer).
// Stop (0x34) also zeroes the timer, so it is not sent: the shot time the user started with the
// scale's button stays visible after the brew. Start (0x33) is ignored by the scale and 0x32 turns it off.
inline constexpr size_t EUREKA_MIN_LENGTH = 9;
inline constexpr uint8_t EUREKA_TARE[] = { 0xAA, 0x02, 0x31, 0x31 };
inline constexpr uint8_t EUREKA_RESET_TIMER[] = { 0xAA, 0x02, 0x35, 0x35 };

inline bool isEurekaName(const std::string& name) {
  return nameStartsWith(name, "CFS-9002") || nameStartsWith(name, "LSJ-001");
}

// [6] sign (non-zero = negative), [7..8] weight in tenths of a gram, little-endian. The first byte is not
// checked: neither upstream nor Crema (live-tested) does, and no hardware capture confirms it is always 0xAA.
inline bool parseEureka(const uint8_t* data, size_t length, float& grams) {
  if (data == nullptr || length < EUREKA_MIN_LENGTH) {
    return false;
  }
  const int32_t tenths = (static_cast<int32_t>(data[8]) << 8) | data[7];
  grams = (data[6] ? -tenths : tenths) / 10.0f;
  return true;
}

//-----------------------------------------------------------------------------------/
//---------------------------      Hiroia Jimmy      --------------------------------/
//-----------------------------------------------------------------------------------/
// Service 06c31822-..., notify ...24, commands ...23 (write with response).
inline constexpr uint8_t JIMMY_TARE[] = { 0x07, 0x00 };

inline bool isJimmyName(const std::string& name) { return nameStartsWith(name, "HIROIA"); }

// [0] mode, [4..5] weight little-endian, [6] 0xFF when negative. Modes above 8 report ounces in
// thousandths; the rest report grams in tenths.
inline bool parseJimmy(const uint8_t* data, size_t length, float& grams) {
  if (data == nullptr || length < 7) {
    return false;
  }
  int32_t raw = 256 * data[5] + data[4];
  if (data[6] == 0xFF) {
    raw -= 65536;
  }
  grams = data[0] > 8 ? raw / 1000.0f * 28.3495f : raw / 10.0f;
  return true;
}

//-----------------------------------------------------------------------------------/
//---------------------------      Atomax Skale      --------------------------------/
//-----------------------------------------------------------------------------------/
// Service FF08, notify EF81, commands EF80 (write with response). ED, EC and 03 are sent once after
// subscribing.
inline constexpr uint8_t SKALE_TARE[] = { 0x10 };
inline constexpr uint8_t SKALE_INIT_1[] = { 0xED };
inline constexpr uint8_t SKALE_INIT_2[] = { 0xEC };
inline constexpr uint8_t SKALE_INIT_3[] = { 0x03 };

inline bool isSkaleName(const std::string& name) { return nameStartsWith(name, "SKALE"); }

// [1..2] signed 16-bit weight in tenths of a gram, little-endian.
inline bool parseSkale(const uint8_t* data, size_t length, float& grams) {
  if (data == nullptr || length < 3) {
    return false;
  }
  const int16_t tenths = static_cast<int16_t>(static_cast<uint16_t>(data[1]) | (static_cast<uint16_t>(data[2]) << 8));
  grams = tenths / 10.0f;
  return true;
}

//-----------------------------------------------------------------------------------/
//------------------------   WeighMaster / MantaBrew   -----------------------------/
//-----------------------------------------------------------------------------------/
// Service FFF0, notify FFF4, commands FFF1 (write without response).
inline constexpr uint8_t WEIGHMASTER_TARE[] = { 0x02 };
inline constexpr uint8_t WEIGHMASTER_START_TIMER[] = { 0x52, 0x0B, 0x01, 0x00, 0x00, 0x00, 0x00 };
inline constexpr uint8_t WEIGHMASTER_STOP_TIMER[] = { 0x52, 0x0B, 0x00, 0x00, 0x00, 0x00, 0x00 };
inline constexpr uint8_t WEIGHMASTER_RESET_TIMER[] = { 0x52, 0x0B, 0x02, 0x00, 0x00, 0x00, 0x00 };

inline bool isWeighMasterName(const std::string& name) {
  return nameContains(name, "WEIGHMASTER") || nameContains(name, "MANTABREW");
}

// 01 02 .. [3] bit 0x10 = negative, [4..6] weight in tenths of a gram, big-endian.
inline bool parseWeighMaster(const uint8_t* data, size_t length, float& grams) {
  if (data == nullptr || length < 7 || data[0] != 0x01 || data[1] != 0x02) {
    return false;
  }
  const int32_t tenths = (static_cast<int32_t>(data[4]) << 16) | (static_cast<int32_t>(data[5]) << 8) | data[6];
  grams = ((data[3] & 0x10) ? -tenths : tenths) / 10.0f;
  return true;
}

//-----------------------------------------------------------------------------------/
//---------------------------   Futula (LFSmart)   ----------------------------------/
//-----------------------------------------------------------------------------------/
// Service FFF0, notify FFF4, commands FFF1 (write with response). The init packet is sent once after
// subscribing.
inline constexpr uint8_t FUTULA_INIT[] = { 0xFD, 0x00, 0x04, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xF9 };
inline constexpr uint8_t FUTULA_TARE[] = { 0xFD, 0x32, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xCF };

inline bool isFutulaName(const std::string& name) {
  return nameContains(name, "LFSMART SCALE") || nameContains(name, "LEFU");
}

// [3..4] weight in tenths of a gram, little-endian, [5] non-zero = negative.
inline bool parseFutula(const uint8_t* data, size_t length, float& grams) {
  if (data == nullptr || length < 9) {
    return false;
  }
  const int32_t tenths = (static_cast<int32_t>(data[4]) << 8) | data[3];
  grams = (data[5] > 0 ? -tenths : tenths) / 10.0f;
  return true;
}

//-----------------------------------------------------------------------------------/
//-----------------------------      Smartchef      ---------------------------------/
//-----------------------------------------------------------------------------------/
// Service FFF0, notify FFF1, no command characteristic: weight only, tare is done in software.
inline bool isSmartchefName(const std::string& name) { return nameContains(name, "SMARTCHEF"); }

// [3] above 10 = negative, [5..6] weight in tenths of a gram, big-endian.
inline bool parseSmartchef(const uint8_t* data, size_t length, float& grams) {
  if (data == nullptr || length <= 8) {
    return false;
  }
  const int32_t tenths = (static_cast<int32_t>(data[5]) << 8) | data[6];
  grams = (data[3] > 10 ? -tenths : tenths) / 10.0f;
  return true;
}

} // namespace scale_packets
