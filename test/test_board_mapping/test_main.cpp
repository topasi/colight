#include <unity.h>

#include <initializer_list>

#include "BoardMapping.h"

using namespace colight;

namespace {

// Same shape as include/Pins.h: scrambled input bits, active-low on both sides.
const InputTerminal kInputs[] = {
    {"IN1", InputFunction::LeftTurn, 4, true, true},
    {"IN2", InputFunction::RightTurn, 3, true, true},
    {"IN3", InputFunction::Passing, 5, false, true},
    {"IN4", InputFunction::Horn, 2, true, true},
    {"IN5", InputFunction::ButtonMainBeam, 6, true, true},
    {"IN6", InputFunction::ButtonFlasher, 1, true, true},
    {"IN7", InputFunction::ButtonHalo, 7, true, true},
    {"IN8", InputFunction::ButtonDimmer, 0, true, false},  // not connected
};
const OutputTerminal kOutputs[] = {
    {"CH1", Channel::AmberLeft, 0}, {"CH2", Channel::AmberRight, 1}, {"CH3", Channel::WhiteLeft, 2},
    {"CH4", Channel::WhiteRight, 3}, {"CH5", Channel::LowLeft, 4},   {"CH6", Channel::LowRight, 5},
    {"CH7", Channel::HighLeft, 6},  {"CH8", Channel::HighRight, 7},
};

uint8_t withVoltageOn(std::initializer_list<uint8_t> bits) {
  uint8_t raw = 0xFF;  // active-low: all ones = no voltage anywhere
  for (uint8_t b : bits) raw = static_cast<uint8_t>(raw & ~(1u << b));
  return raw;
}

}  // namespace

void setUp() {}
void tearDown() {}

void test_no_voltage_anywhere() {
  const EngineInputs in = decodeInputs(0xFF, true, kInputs, 8);
  TEST_ASSERT_FALSE(in.stock.leftTurn);
  TEST_ASSERT_FALSE(in.stock.rightTurn);
  TEST_ASSERT_TRUE(in.stock.passing);  // passing wire at 0 V = pressed
  TEST_ASSERT_FALSE(in.stock.horn);
  for (uint8_t b = 0; b < kButtonCount; ++b) TEST_ASSERT_FALSE(in.buttons[b]);
}

void test_scrambled_bits_map_to_the_right_function() {
  TEST_ASSERT_TRUE(decodeInputs(withVoltageOn({4, 5}), true, kInputs, 8).stock.leftTurn);
  TEST_ASSERT_TRUE(decodeInputs(withVoltageOn({3, 5}), true, kInputs, 8).stock.rightTurn);
  TEST_ASSERT_TRUE(decodeInputs(withVoltageOn({2, 5}), true, kInputs, 8).stock.horn);
  TEST_ASSERT_TRUE(decodeInputs(withVoltageOn({6, 5}), true, kInputs, 8).buttons[idx(Button::MainBeam)]);
  TEST_ASSERT_TRUE(decodeInputs(withVoltageOn({1, 5}), true, kInputs, 8).buttons[idx(Button::Flasher)]);
  TEST_ASSERT_TRUE(decodeInputs(withVoltageOn({7, 5}), true, kInputs, 8).buttons[idx(Button::Halo)]);
  const EngineInputs only = decodeInputs(withVoltageOn({4, 5}), true, kInputs, 8);
  TEST_ASSERT_FALSE(only.stock.rightTurn);
  TEST_ASSERT_FALSE(only.stock.passing);  // 12 V on the passing wire = released
}

void test_disconnected_input_is_ignored() {
  const EngineInputs in = decodeInputs(withVoltageOn({0, 5}), true, kInputs, 8);
  TEST_ASSERT_FALSE(in.buttons[idx(Button::Dimmer)]);
}

void test_voltage_present_helper() {
  TEST_ASSERT_TRUE(voltagePresent(0b11101111, 4, true));
  TEST_ASSERT_FALSE(voltagePresent(0b11111111, 4, true));
  TEST_ASSERT_TRUE(voltagePresent(0b00010000, 4, false));
}

void test_all_off_is_0xff_for_active_low_relays() {
  LampOutputs out;
  TEST_ASSERT_EQUAL_HEX8(0xFF, encodeOutputs(out, true, kOutputs, 8));
  TEST_ASSERT_EQUAL_HEX8(0x00, encodeOutputs(out, false, kOutputs, 8));
}

void test_each_channel_clears_only_its_bit() {
  for (uint8_t c = 0; c < kChannelCount; ++c) {
    LampOutputs out;
    out.channels[c] = true;
    TEST_ASSERT_EQUAL_HEX8(static_cast<uint8_t>(~(1u << c)), encodeOutputs(out, true, kOutputs, 8));
  }
}

void test_combined_beams() {
  LampOutputs out;
  out.set(Channel::LowLeft, true);
  out.set(Channel::LowRight, true);
  out.set(Channel::HighLeft, true);
  out.set(Channel::HighRight, true);
  TEST_ASSERT_EQUAL_HEX8(0x0F, encodeOutputs(out, true, kOutputs, 8));
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_no_voltage_anywhere);
  RUN_TEST(test_scrambled_bits_map_to_the_right_function);
  RUN_TEST(test_disconnected_input_is_ignored);
  RUN_TEST(test_voltage_present_helper);
  RUN_TEST(test_all_off_is_0xff_for_active_low_relays);
  RUN_TEST(test_each_channel_clears_only_its_bit);
  RUN_TEST(test_combined_beams);
  return UNITY_END();
}
