// Unit tests: Bluetooth scale name matchers, packet parsers and command bytes (vendored esp-arduino-ble-scales).
// Host-side, no ESP32/Arduino runtime: pio test -e native -f test_scale_packets.
//
// The Eureka vectors mirror the Crema app's drivers.test.ts. The other scales have no captured packets in
// Crema, so their vectors are built from the byte layouts in Crema's drivers.ts.

#include <unity.h>

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

// The vendored library is not on the native include path (its drivers need NimBLE); this header is pure.
#include "../../lib/esp-arduino-ble-scales/src/scales/scale_packets.h"

using namespace scale_packets;

using Parser = bool (*)(const uint8_t *, size_t, float &);

static bool parse(Parser parser, const std::vector<uint8_t> &bytes, float &grams) {
    return parser(bytes.data(), bytes.size(), grams);
}

static void expectWeight(Parser parser, const std::vector<uint8_t> &bytes, float expected) {
    float grams = 12345.f;
    TEST_ASSERT_TRUE_MESSAGE(parse(parser, bytes, grams), "packet rejected");
    TEST_ASSERT_FLOAT_WITHIN(0.0005f, expected, grams);
}

static void expectRejected(Parser parser, const std::vector<uint8_t> &bytes) {
    float grams = 12345.f;
    TEST_ASSERT_FALSE_MESSAGE(parse(parser, bytes, grams), "packet accepted");
    TEST_ASSERT_EQUAL_FLOAT_MESSAGE(12345.f, grams, "rejected packet wrote a weight");
}

template <size_t N> static void expectBytes(const std::vector<uint8_t> &expected, const uint8_t (&actual)[N]) {
    TEST_ASSERT_EQUAL_size_t(expected.size(), N);
    TEST_ASSERT_EQUAL_HEX8_ARRAY(expected.data(), actual, N);
}

// ---------------------------------------------------------------------------
// Eureka Precisa (Crema drivers.test.ts "Eureka Precisa")
// ---------------------------------------------------------------------------

static std::vector<uint8_t> eurekaPacket(int tenths, bool negative = false) {
    return {0xAA, 0x09, 0x41, 0, 0, 0, static_cast<uint8_t>(negative ? 1 : 0), static_cast<uint8_t>(tenths & 255),
            static_cast<uint8_t>(tenths >> 8), 0, 0};
}

void test_eureka_reads_tenths_little_endian_with_sign_byte() {
    expectWeight(parseEureka, eurekaPacket(0), 0.f);
    expectWeight(parseEureka, eurekaPacket(365), 36.5f);
    expectWeight(parseEureka, eurekaPacket(12345), 1234.5f);
    expectWeight(parseEureka, eurekaPacket(23, true), -2.3f);
}

void test_eureka_ignores_short_packets() {
    expectRejected(parseEureka, {0xAA, 0x09, 0x41});
    // Nine bytes is the minimum (sign at 6, weight at 7..8); eight is too short.
    std::vector<uint8_t> nine = eurekaPacket(365);
    nine.resize(9);
    expectWeight(parseEureka, nine, 36.5f);
    nine.resize(8);
    expectRejected(parseEureka, nine);
}

void test_eureka_does_not_check_header() {
    // Neither upstream nor Crema checks the first byte, so a different one still reads as weight.
    std::vector<uint8_t> packet = eurekaPacket(365);
    packet[0] = 0x55;
    expectWeight(parseEureka, packet, 36.5f);
    expectRejected(parseEureka, {});
}

void test_eureka_command_bytes() {
    expectBytes({0xAA, 0x02, 0x31, 0x31}, EUREKA_TARE);
    expectBytes({0xAA, 0x02, 0x35, 0x35}, EUREKA_RESET_TIMER);
}

void test_eureka_name_match_is_case_insensitive_prefix() {
    TEST_ASSERT_TRUE(isEurekaName("CFS-9002"));
    TEST_ASSERT_TRUE(isEurekaName("LSJ-001"));
    TEST_ASSERT_TRUE(isEurekaName("cfs-9002 A1B2"));
    TEST_ASSERT_TRUE(isEurekaName("lsj-001"));
    TEST_ASSERT_FALSE(isEurekaName("XCFS-9002"));
    TEST_ASSERT_FALSE(isEurekaName("CFS-900"));
    TEST_ASSERT_FALSE(isEurekaName(""));
}

// ---------------------------------------------------------------------------
// Hiroia Jimmy
// ---------------------------------------------------------------------------

void test_jimmy_parses_grams_ounces_and_sign() {
    expectWeight(parseJimmy, {0x00, 0, 0, 0, 0x6D, 0x01, 0x00}, 36.5f);
    // -15 tenths as an unsigned 16-bit value with the 0xFF sign byte.
    expectWeight(parseJimmy, {0x00, 0, 0, 0, 0xF1, 0xFF, 0xFF}, -1.5f);
    // Mode 9 reports ounces in thousandths: 1000 = 1 oz.
    expectWeight(parseJimmy, {0x09, 0, 0, 0, 0xE8, 0x03, 0x00}, 28.3495f);
    // Mode 8 is still grams.
    expectWeight(parseJimmy, {0x08, 0, 0, 0, 0x6D, 0x01, 0x00}, 36.5f);
    expectRejected(parseJimmy, {0x00, 0, 0, 0, 0x6D, 0x01});
}

void test_jimmy_commands_and_name() {
    expectBytes({0x07, 0x00}, JIMMY_TARE);
    TEST_ASSERT_TRUE(isJimmyName("HIROIA JIMMY"));
    TEST_ASSERT_TRUE(isJimmyName("hiroia-1234"));
    TEST_ASSERT_FALSE(isJimmyName("JIMMY"));
}

// ---------------------------------------------------------------------------
// Atomax Skale
// ---------------------------------------------------------------------------

void test_skale_parses_signed_tenths_little_endian() {
    expectWeight(parseSkale, {0xEF, 0x6D, 0x01}, 36.5f);
    expectWeight(parseSkale, {0xEF, 0xF1, 0xFF}, -1.5f);
    expectRejected(parseSkale, {0xEF, 0x6D});
}

void test_skale_commands_and_name() {
    expectBytes({0x10}, SKALE_TARE);
    expectBytes({0xED}, SKALE_INIT_1);
    expectBytes({0xEC}, SKALE_INIT_2);
    expectBytes({0x03}, SKALE_INIT_3);
    TEST_ASSERT_TRUE(isSkaleName("Skale"));
    TEST_ASSERT_TRUE(isSkaleName("SKALE2"));
    TEST_ASSERT_FALSE(isSkaleName("MySkale"));
}

// ---------------------------------------------------------------------------
// WeighMaster / MantaBrew
// ---------------------------------------------------------------------------

void test_weighmaster_parses_24_bit_tenths_with_sign_bit() {
    expectWeight(parseWeighMaster, {0x01, 0x02, 0x00, 0x00, 0x00, 0x01, 0x6D}, 36.5f);
    expectWeight(parseWeighMaster, {0x01, 0x02, 0x00, 0x10, 0x00, 0x00, 0x0F}, -1.5f);
    expectWeight(parseWeighMaster, {0x01, 0x02, 0x00, 0x00, 0x01, 0xE2, 0x40}, 12345.6f);
    // Only 01 02 packets carry weight.
    expectRejected(parseWeighMaster, {0x01, 0x03, 0x00, 0x00, 0x00, 0x01, 0x6D});
    expectRejected(parseWeighMaster, {0x02, 0x02, 0x00, 0x00, 0x00, 0x01, 0x6D});
    expectRejected(parseWeighMaster, {0x01, 0x02, 0x00, 0x00, 0x00, 0x01});
}

void test_weighmaster_commands_and_name() {
    expectBytes({0x02}, WEIGHMASTER_TARE);
    expectBytes({0x52, 0x0B, 0x01, 0, 0, 0, 0}, WEIGHMASTER_START_TIMER);
    expectBytes({0x52, 0x0B, 0x00, 0, 0, 0, 0}, WEIGHMASTER_STOP_TIMER);
    expectBytes({0x52, 0x0B, 0x02, 0, 0, 0, 0}, WEIGHMASTER_RESET_TIMER);
    TEST_ASSERT_TRUE(isWeighMasterName("WeighMaster 01"));
    TEST_ASSERT_TRUE(isWeighMasterName("mantabrew-x"));
    TEST_ASSERT_TRUE(isWeighMasterName("My WEIGHMASTER"));
    TEST_ASSERT_FALSE(isWeighMasterName("Weigh Master"));
}

// ---------------------------------------------------------------------------
// Futula (LFSmart / Lefu)
// ---------------------------------------------------------------------------

void test_futula_parses_tenths_little_endian_with_sign_byte() {
    expectWeight(parseFutula, {0, 0, 0, 0x6D, 0x01, 0x00, 0, 0, 0}, 36.5f);
    expectWeight(parseFutula, {0, 0, 0, 0x6D, 0x01, 0x01, 0, 0, 0}, -36.5f);
    expectRejected(parseFutula, {0, 0, 0, 0x6D, 0x01, 0x00, 0, 0});
}

void test_futula_commands_and_name() {
    expectBytes({0xFD, 0x00, 0x04, 0, 0, 0, 0, 0, 0, 0, 0xF9}, FUTULA_INIT);
    expectBytes({0xFD, 0x32, 0x00, 0, 0, 0, 0, 0, 0, 0, 0xCF}, FUTULA_TARE);
    TEST_ASSERT_TRUE(isFutulaName("LFSmart Scale"));
    TEST_ASSERT_TRUE(isFutulaName("lfsmart scale 2"));
    TEST_ASSERT_TRUE(isFutulaName("LEFU-123"));
    TEST_ASSERT_FALSE(isFutulaName("LFSmart"));
}

// ---------------------------------------------------------------------------
// Smartchef
// ---------------------------------------------------------------------------

void test_smartchef_parses_tenths_big_endian_with_sign_threshold() {
    expectWeight(parseSmartchef, {0, 0, 0, 0, 0, 0x01, 0x6D, 0, 0}, 36.5f);
    expectWeight(parseSmartchef, {0, 0, 0, 11, 0, 0x01, 0x6D, 0, 0}, -36.5f);
    // Byte 3 must be above 10 for a negative reading.
    expectWeight(parseSmartchef, {0, 0, 0, 10, 0, 0x01, 0x6D, 0, 0}, 36.5f);
    expectRejected(parseSmartchef, {0, 0, 0, 0, 0, 0x01, 0x6D, 0});
}

void test_smartchef_name() {
    TEST_ASSERT_TRUE(isSmartchefName("Smartchef"));
    TEST_ASSERT_TRUE(isSmartchefName("my SMARTCHEF scale"));
    TEST_ASSERT_FALSE(isSmartchefName("Smart chef"));
}

// ---------------------------------------------------------------------------
// The new matchers must not claim names the existing drivers already handle, or each other's.
// ---------------------------------------------------------------------------

void test_matchers_do_not_overlap() {
    using Matcher = bool (*)(const std::string &);
    const Matcher matchers[] = {isEurekaName, isJimmyName, isSkaleName, isWeighMasterName, isFutulaName, isSmartchefName};
    const struct {
        const char *name;
        int expected; // index into matchers, -1 for none
    } cases[] = {
        {"CFS-9002", 0},     {"HIROIA JIMMY", 1}, {"Skale", 2},          {"WeighMaster", 3},
        {"MantaBrew", 3},    {"LFSmart Scale", 4}, {"LEFU", 4},          {"Smartchef", 5},
        {"BOOKOO_SC 123", -1}, {"Decent Scale", -1}, {"FELICITA", -1},   {"Timemore Scale", -1},
        {"Varia AKU", -1},   {"LUNAR-1A2B", -1},  {"WeighMyBru", -1},    {"my_scale", -1},
    };
    for (const auto &c : cases) {
        for (int i = 0; i < static_cast<int>(sizeof(matchers) / sizeof(matchers[0])); i++) {
            TEST_ASSERT_EQUAL_MESSAGE(i == c.expected, matchers[i](c.name), c.name);
        }
    }
}

int main(int, char **) {
    UNITY_BEGIN();
    RUN_TEST(test_eureka_reads_tenths_little_endian_with_sign_byte);
    RUN_TEST(test_eureka_ignores_short_packets);
    RUN_TEST(test_eureka_does_not_check_header);
    RUN_TEST(test_eureka_command_bytes);
    RUN_TEST(test_eureka_name_match_is_case_insensitive_prefix);
    RUN_TEST(test_jimmy_parses_grams_ounces_and_sign);
    RUN_TEST(test_jimmy_commands_and_name);
    RUN_TEST(test_skale_parses_signed_tenths_little_endian);
    RUN_TEST(test_skale_commands_and_name);
    RUN_TEST(test_weighmaster_parses_24_bit_tenths_with_sign_bit);
    RUN_TEST(test_weighmaster_commands_and_name);
    RUN_TEST(test_futula_parses_tenths_little_endian_with_sign_byte);
    RUN_TEST(test_futula_commands_and_name);
    RUN_TEST(test_smartchef_parses_tenths_big_endian_with_sign_threshold);
    RUN_TEST(test_smartchef_name);
    RUN_TEST(test_matchers_do_not_overlap);
    return UNITY_END();
}
