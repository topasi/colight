#include <unity.h>

#include "../support/EngineHarness.h"
#include "AppProtocol.h"

using namespace colight;
using colight::testing::EngineHarness;

void setUp() {}
void tearDown() {}

namespace {

// Decode and apply one packet, as the firmware does.
bool send(EngineHarness& h, uint8_t type, uint8_t value) {
  const uint8_t packet[] = {kAppProtocolVersion, type, value};
  AppCommand cmd;
  if (!decodeAppCommand(packet, sizeof(packet), cmd)) return false;
  const bool applied = h.engine.apply(cmd, h.now);
  h.advance(1);
  return applied;
}

bool decodes(uint8_t version, uint8_t type, uint8_t value) {
  const uint8_t packet[] = {version, type, value};
  AppCommand cmd;
  return decodeAppCommand(packet, sizeof(packet), cmd);
}

}  // namespace

// ---------------------------------------------------------------- protocol

void test_rejects_malformed_packets() {
  const uint8_t packet[] = {1, 1, 1, 0};
  AppCommand cmd;
  TEST_ASSERT_FALSE(decodeAppCommand(nullptr, 3, cmd));
  TEST_ASSERT_FALSE(decodeAppCommand(packet, 0, cmd));
  TEST_ASSERT_FALSE(decodeAppCommand(packet, 2, cmd));
  TEST_ASSERT_FALSE(decodeAppCommand(packet, 4, cmd));
  TEST_ASSERT_TRUE(decodeAppCommand(packet, 3, cmd));
  TEST_ASSERT_FALSE(decodes(0, 1, 1));
  TEST_ASSERT_FALSE(decodes(2, 1, 1));
}

void test_accepts_only_known_types_and_values() {
  for (int type = 0; type <= 255; ++type) {
    for (int value = 0; value <= 255; ++value) {
      const bool expected = (type >= 1 && type <= 3 && value <= 2) || (type == 4 && value >= 10 && value <= 100) ||
                            (type == 5 && value == 0);
      TEST_ASSERT_EQUAL(expected, decodes(1, static_cast<uint8_t>(type), static_cast<uint8_t>(value)));
    }
  }
}

void test_rejected_packet_leaves_command_untouched() {
  AppCommand cmd;
  cmd.type = AppCommandType::SetBrightness;
  cmd.brightnessPercent = 55;
  const uint8_t bad[] = {1, 4, 0};
  TEST_ASSERT_FALSE(decodeAppCommand(bad, sizeof(bad), cmd));
  TEST_ASSERT_EQUAL(AppCommandType::SetBrightness, cmd.type);
  TEST_ASSERT_EQUAL_UINT8(55, cmd.brightnessPercent);
}

void test_state_packet_bytes() {
  EngineStatus s;
  s.haloMode = HaloMode::Amber;
  s.beamMode = BeamMode::Low;
  s.flasherMode = FlasherMode::Simultaneous;
  s.brightnessPercent = 65;
  s.turnActive[1] = true;
  s.passingActive = true;
  uint8_t out[kAppStateSize];
  encodeAppState(s, false, out);
  const uint8_t expected[] = {1, 2, 1, 2, 65, 0x26};
  TEST_ASSERT_EQUAL_UINT8_ARRAY(expected, out, kAppStateSize);
  encodeAppState(EngineStatus{}, true, out);
  const uint8_t idle[] = {1, 0, 0, 0, 100, 0};
  TEST_ASSERT_EQUAL_UINT8_ARRAY(idle, out, kAppStateSize);
}

// ---------------------------------------------------------------- engine

void test_app_sets_modes_and_outputs() {
  EngineHarness h;
  h.begin();
  TEST_ASSERT_TRUE(send(h, 1, 2));
  TEST_ASSERT_TRUE(h.on(Channel::AmberLeft));
  TEST_ASSERT_FALSE(h.on(Channel::WhiteLeft));
  TEST_ASSERT_TRUE(send(h, 2, 2));
  TEST_ASSERT_TRUE(h.on(Channel::LowRight));
  TEST_ASSERT_TRUE(h.on(Channel::HighRight));
  TEST_ASSERT_TRUE(send(h, 4, 55));
  TEST_ASSERT_EQUAL_UINT8(55, h.out.brightnessPercent);
}

void test_buttons_continue_from_the_app_mode() {
  EngineHarness h;
  h.begin();
  send(h, 1, 1);
  h.shortPress(Button::Halo);
  TEST_ASSERT_EQUAL(HaloMode::Amber, h.status().haloMode);
  send(h, 4, 55);
  h.shortPress(Button::Dimmer);
  TEST_ASSERT_EQUAL_UINT8(40, h.status().brightnessPercent);
  send(h, 4, 55);
  h.longPress(Button::Dimmer);
  TEST_ASSERT_EQUAL_UINT8(100, h.status().brightnessPercent);
}

void test_all_off_keeps_brightness() {
  EngineHarness h;
  h.begin();
  send(h, 1, 1);
  send(h, 2, 1);
  send(h, 3, 1);
  send(h, 4, 30);
  TEST_ASSERT_TRUE(send(h, 5, 0));
  for (uint8_t c = 0; c < kChannelCount; ++c) TEST_ASSERT_FALSE(h.out.channels[c]);
  TEST_ASSERT_EQUAL_UINT8(30, h.status().brightnessPercent);
}

void test_turn_signal_and_passing_beat_the_app() {
  EngineHarness h;
  h.begin();
  h.in.stock.leftTurn = true;
  h.in.stock.passing = true;
  h.advance(100);
  send(h, 1, 1);
  send(h, 2, 0);
  TEST_ASSERT_TRUE(h.on(Channel::AmberLeft));
  TEST_ASSERT_FALSE(h.on(Channel::WhiteLeft));
  TEST_ASSERT_TRUE(h.on(Channel::WhiteRight));
  TEST_ASSERT_TRUE(h.on(Channel::HighLeft));
  send(h, 5, 0);
  TEST_ASSERT_TRUE(h.on(Channel::AmberLeft));
  TEST_ASSERT_TRUE(h.on(Channel::HighLeft));
}

void test_resending_flasher_mode_does_not_restart_pattern() {
  EngineHarness a;
  EngineHarness b;
  a.begin();
  b.begin();
  send(a, 3, 1);
  send(b, 3, 1);
  for (int i = 0; i < 40; ++i) {
    send(b, 3, 1);
    a.advance(1);
    a.advance(36);
    b.advance(36);
    TEST_ASSERT_EQUAL(a.on(Channel::LowLeft), b.on(Channel::LowLeft));
    TEST_ASSERT_EQUAL(a.on(Channel::LowRight), b.on(Channel::LowRight));
  }
}

void test_app_halo_cancels_startup() {
  EngineHarness h;
  h.begin(true);
  TEST_ASSERT_TRUE(h.status().startupRunning);
  send(h, 1, 0);
  TEST_ASSERT_FALSE(h.status().startupRunning);
}

void test_ignition_off_refuses_and_resets() {
  EngineHarness h;
  h.begin();
  send(h, 1, 1);
  send(h, 4, 30);
  h.in.ignitionOn = false;
  h.advance(10);
  TEST_ASSERT_FALSE(send(h, 1, 2));
  h.in.ignitionOn = true;
  h.advance(10);
  TEST_ASSERT_EQUAL(HaloMode::Off, h.status().haloMode);
  TEST_ASSERT_EQUAL_UINT8(100, h.status().brightnessPercent);
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_rejects_malformed_packets);
  RUN_TEST(test_accepts_only_known_types_and_values);
  RUN_TEST(test_rejected_packet_leaves_command_untouched);
  RUN_TEST(test_state_packet_bytes);
  RUN_TEST(test_app_sets_modes_and_outputs);
  RUN_TEST(test_buttons_continue_from_the_app_mode);
  RUN_TEST(test_all_off_keeps_brightness);
  RUN_TEST(test_turn_signal_and_passing_beat_the_app);
  RUN_TEST(test_resending_flasher_mode_does_not_restart_pattern);
  RUN_TEST(test_app_halo_cancels_startup);
  RUN_TEST(test_ignition_off_refuses_and_resets);
  return UNITY_END();
}
