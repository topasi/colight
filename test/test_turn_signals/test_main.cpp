#include <unity.h>

#include <initializer_list>

#include "../support/EngineHarness.h"

using namespace colight;
using colight::testing::EngineHarness;

void setUp() {}
void tearDown() {}

namespace {

void selectHalo(EngineHarness& h, HaloMode target) {
  for (int i = 0; i < 3 && h.status().haloMode != target; ++i) h.shortPress(Button::Halo);
  TEST_ASSERT_EQUAL(target, h.status().haloMode);
}

}  // namespace

void test_left_signal_with_white_halo() {
  EngineHarness h;
  h.begin();
  selectHalo(h, HaloMode::White);
  TEST_ASSERT_TRUE(h.on(Channel::WhiteLeft));

  // Mid-pulse: left white off, left amber on; right side untouched.
  h.in.stock.leftTurn = true;
  h.advance(100);
  TEST_ASSERT_FALSE(h.on(Channel::WhiteLeft));
  TEST_ASSERT_TRUE(h.on(Channel::AmberLeft));
  TEST_ASSERT_TRUE(h.on(Channel::WhiteRight));
  TEST_ASSERT_FALSE(h.on(Channel::AmberRight));

  // Gap between pulses: left stays dark, manual mode not restored.
  h.in.stock.leftTurn = false;
  h.advance(200);
  TEST_ASSERT_FALSE(h.on(Channel::WhiteLeft));
  TEST_ASSERT_FALSE(h.on(Channel::AmberLeft));
  TEST_ASSERT_TRUE(h.on(Channel::WhiteRight));
  TEST_ASSERT_TRUE(h.status().turnActive[0]);
}

void test_signal_gaps_never_restore_halo() {
  EngineHarness h;
  h.begin();
  selectHalo(h, HaloMode::White);
  for (int i = 0; i < 10; ++i) {
    h.in.stock.leftTurn = true;
    h.advance(350);
    TEST_ASSERT_TRUE(h.on(Channel::AmberLeft));
    h.in.stock.leftTurn = false;
    for (int ms = 0; ms < 350; ms += 10) {
      h.advance(10);
      TEST_ASSERT_FALSE(h.on(Channel::WhiteLeft));
    }
  }
}

void test_halo_restored_after_timeout() {
  EngineHarness h;
  h.begin();
  selectHalo(h, HaloMode::White);
  h.blink(true, false);
  h.blink(true, false, 350, 0);  // ends on the falling edge

  h.advance(1400);  // still inside the 1500 ms window
  TEST_ASSERT_FALSE(h.on(Channel::WhiteLeft));
  h.advance(200);  // past it
  TEST_ASSERT_TRUE(h.on(Channel::WhiteLeft));
  TEST_ASSERT_FALSE(h.on(Channel::AmberLeft));
  TEST_ASSERT_FALSE(h.status().turnActive[0]);
}

void test_timeout_is_configurable() {
  EngineHarness h;
  h.cfg.turnSignalTimeoutMs = 800;
  h.begin();
  selectHalo(h, HaloMode::White);
  h.blink(true, false, 350, 0);
  h.advance(700);
  TEST_ASSERT_FALSE(h.on(Channel::WhiteLeft));
  h.advance(200);
  TEST_ASSERT_TRUE(h.on(Channel::WhiteLeft));
}

void test_right_signal_with_amber_halo() {
  EngineHarness h;
  h.begin();
  selectHalo(h, HaloMode::Amber);
  TEST_ASSERT_TRUE(h.on(Channel::AmberLeft));
  TEST_ASSERT_TRUE(h.on(Channel::AmberRight));

  h.in.stock.rightTurn = true;
  h.advance(100);
  TEST_ASSERT_TRUE(h.on(Channel::AmberRight));
  h.in.stock.rightTurn = false;
  h.advance(100);
  TEST_ASSERT_FALSE(h.on(Channel::AmberRight));  // follows the stock pulse, dark in the gap
  TEST_ASSERT_TRUE(h.on(Channel::AmberLeft));    // left keeps the manual amber
  TEST_ASSERT_FALSE(h.on(Channel::WhiteLeft));
  TEST_ASSERT_FALSE(h.on(Channel::WhiteRight));

  h.advance(1600);
  TEST_ASSERT_TRUE(h.on(Channel::AmberRight));  // manual amber restored
}

void test_signal_with_halo_off() {
  EngineHarness h;
  h.begin();
  TEST_ASSERT_EQUAL(HaloMode::Off, h.status().haloMode);
  h.in.stock.leftTurn = true;
  h.advance(100);
  TEST_ASSERT_TRUE(h.on(Channel::AmberLeft));
  TEST_ASSERT_FALSE(h.on(Channel::AmberRight));
  TEST_ASSERT_FALSE(h.on(Channel::WhiteLeft));
  TEST_ASSERT_FALSE(h.on(Channel::WhiteRight));
  h.in.stock.leftTurn = false;
  h.advance(2000);
  for (uint8_t c = 0; c < 4; ++c) TEST_ASSERT_FALSE(h.out.channels[c]);
}

void test_hazard_blinks_all_amber_in_sync() {
  EngineHarness h;
  h.begin();
  selectHalo(h, HaloMode::White);
  for (int i = 0; i < 4; ++i) {
    h.in.stock.leftTurn = true;
    h.in.stock.rightTurn = true;
    h.advance(100);
    TEST_ASSERT_TRUE(h.status().hazard);
    TEST_ASSERT_TRUE(h.on(Channel::AmberLeft));
    TEST_ASSERT_TRUE(h.on(Channel::AmberRight));
    TEST_ASSERT_FALSE(h.on(Channel::WhiteLeft));
    TEST_ASSERT_FALSE(h.on(Channel::WhiteRight));
    h.advance(250);
    h.in.stock.leftTurn = false;
    h.in.stock.rightTurn = false;
    h.advance(100);
    TEST_ASSERT_FALSE(h.on(Channel::AmberLeft));
    TEST_ASSERT_FALSE(h.on(Channel::AmberRight));
    TEST_ASSERT_FALSE(h.on(Channel::WhiteLeft));
    TEST_ASSERT_FALSE(h.on(Channel::WhiteRight));
    h.advance(250);
  }
  h.advance(1600);
  TEST_ASSERT_TRUE(h.on(Channel::WhiteLeft));
  TEST_ASSERT_TRUE(h.on(Channel::WhiteRight));
  TEST_ASSERT_FALSE(h.status().hazard);
}

void test_glitch_on_signal_line_is_ignored() {
  EngineHarness h;
  h.begin();
  selectHalo(h, HaloMode::White);
  h.in.stock.leftTurn = true;
  h.advance(5);  // shorter than the 20 ms stock debounce
  h.in.stock.leftTurn = false;
  h.advance(50);
  TEST_ASSERT_FALSE(h.status().turnActive[0]);
  TEST_ASSERT_TRUE(h.on(Channel::WhiteLeft));
}

void test_halo_change_during_signal_is_kept_for_restore() {
  EngineHarness h;
  h.begin();
  selectHalo(h, HaloMode::White);
  h.in.stock.leftTurn = true;
  h.advance(100);
  h.in.stock.leftTurn = false;
  h.shortPress(Button::Halo);  // WHITE -> AMBER while the left signal runs
  TEST_ASSERT_EQUAL(HaloMode::Amber, h.status().haloMode);
  TEST_ASSERT_TRUE(h.on(Channel::AmberRight));
  TEST_ASSERT_FALSE(h.on(Channel::WhiteRight));
  TEST_ASSERT_FALSE(h.on(Channel::AmberLeft));  // left still owned by the signal (gap)

  h.advance(1600);
  TEST_ASSERT_TRUE(h.on(Channel::AmberLeft));
  TEST_ASSERT_FALSE(h.on(Channel::WhiteLeft));
}

void test_turn_signal_and_passing_together() {
  EngineHarness h;
  h.begin();
  selectHalo(h, HaloMode::White);
  h.in.stock.passing = true;
  h.in.stock.leftTurn = true;
  h.advance(100);
  TEST_ASSERT_TRUE(h.on(Channel::AmberLeft));
  TEST_ASSERT_FALSE(h.on(Channel::WhiteLeft));
  TEST_ASSERT_TRUE(h.on(Channel::WhiteRight));
  for (Side s : {Side::Left, Side::Right}) {
    TEST_ASSERT_TRUE(h.on(lowChannel(s)));
    TEST_ASSERT_TRUE(h.on(highChannel(s)));
  }
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_left_signal_with_white_halo);
  RUN_TEST(test_signal_gaps_never_restore_halo);
  RUN_TEST(test_halo_restored_after_timeout);
  RUN_TEST(test_timeout_is_configurable);
  RUN_TEST(test_right_signal_with_amber_halo);
  RUN_TEST(test_signal_with_halo_off);
  RUN_TEST(test_hazard_blinks_all_amber_in_sync);
  RUN_TEST(test_glitch_on_signal_line_is_ignored);
  RUN_TEST(test_halo_change_during_signal_is_kept_for_restore);
  RUN_TEST(test_turn_signal_and_passing_together);
  return UNITY_END();
}
