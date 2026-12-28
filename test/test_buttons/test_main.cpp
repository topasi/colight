#include <unity.h>

#include "ButtonDetector.h"
#include "Debouncer.h"
#include "LightingConfig.h"

using namespace colight;

namespace {

LightingConfig cfg;

LightingConfig noDebounce() {
  LightingConfig c;
  c.buttonDebounceMs = 0;
  c.longPressMs = 1500;
  c.stuckButtonMs = 10000;
  return c;
}

// Holds the raw level from `from` to `to` (inclusive) in 1 ms steps and
// returns the first non-None event seen.
PressEvent hold(ButtonDetector& b, bool level, uint32_t from, uint32_t to, const LightingConfig& c,
                uint32_t* at = nullptr) {
  PressEvent first = PressEvent::None;
  for (uint32_t t = from;; ++t) {
    const PressEvent e = b.update(level, t, c);
    if (e != PressEvent::None && first == PressEvent::None) {
      first = e;
      if (at) *at = t;
    }
    if (t == to) break;
  }
  return first;
}

}  // namespace

void setUp() { cfg = LightingConfig{}; }
void tearDown() {}

void test_short_press_fires_on_release_only() {
  const LightingConfig c = noDebounce();
  ButtonDetector b;
  b.begin(false, 0);
  TEST_ASSERT_EQUAL(PressEvent::None, hold(b, true, 1, 300, c));
  TEST_ASSERT_EQUAL(PressEvent::Short, b.update(false, 301, c));
}

void test_long_press_fires_at_threshold_and_no_short_on_release() {
  const LightingConfig c = noDebounce();
  ButtonDetector b;
  b.begin(false, 0);
  uint32_t at = 0;
  TEST_ASSERT_EQUAL(PressEvent::Long, hold(b, true, 100, 2000, c, &at));
  TEST_ASSERT_EQUAL_UINT32(100 + 1500, at);
  TEST_ASSERT_EQUAL(PressEvent::None, hold(b, false, 2001, 2100, c));
}

void test_press_just_under_long_threshold_is_short() {
  const LightingConfig c = noDebounce();
  ButtonDetector b;
  b.begin(false, 0);
  TEST_ASSERT_EQUAL(PressEvent::None, hold(b, true, 100, 100 + 1499 - 1, c));
  TEST_ASSERT_EQUAL(PressEvent::Short, b.update(false, 100 + 1499, c));
}

void test_bounce_shorter_than_debounce_is_ignored() {
  ButtonDetector b;
  b.begin(false, 0);
  // 10 ms spike with a 30 ms debounce.
  TEST_ASSERT_EQUAL(PressEvent::None, hold(b, true, 1, 10, cfg));
  TEST_ASSERT_EQUAL(PressEvent::None, hold(b, false, 11, 200, cfg));
  TEST_ASSERT_FALSE(b.pressed());
}

void test_chattering_contact_gives_one_short_press() {
  ButtonDetector b;
  b.begin(false, 0);
  int shorts = 0;
  uint32_t t = 1;
  // Contact chatter: alternating 3 ms high/low for 30 ms.
  for (int i = 0; i < 5; ++i) {
    for (int k = 0; k < 3; ++k, ++t) shorts += b.update(true, t, cfg) == PressEvent::Short;
    for (int k = 0; k < 3; ++k, ++t) shorts += b.update(false, t, cfg) == PressEvent::Short;
  }
  for (; t < 400; ++t) shorts += b.update(true, t, cfg) == PressEvent::Short;
  for (; t < 500; ++t) shorts += b.update(false, t, cfg) == PressEvent::Short;
  TEST_ASSERT_EQUAL_INT(1, shorts);
}

void test_button_held_at_boot_is_ignored_until_released() {
  const LightingConfig c = noDebounce();
  ButtonDetector b;
  b.begin(true, 0);
  TEST_ASSERT_EQUAL(PressEvent::None, hold(b, true, 1, 5000, c));
  TEST_ASSERT_EQUAL(PressEvent::None, b.update(false, 5001, c));
  // A fresh press afterwards works normally.
  TEST_ASSERT_EQUAL(PressEvent::None, hold(b, true, 5100, 5300, c));
  TEST_ASSERT_EQUAL(PressEvent::Short, b.update(false, 5301, c));
}

void test_stuck_button_is_flagged_and_recovers() {
  const LightingConfig c = noDebounce();
  ButtonDetector b;
  b.begin(false, 0);
  TEST_ASSERT_EQUAL(PressEvent::Long, hold(b, true, 1, 12000, c));
  TEST_ASSERT_TRUE(b.stuck());
  TEST_ASSERT_EQUAL(PressEvent::None, b.update(false, 12001, c));
  TEST_ASSERT_FALSE(b.stuck());
}

void test_long_press_across_millis_rollover() {
  const LightingConfig c = noDebounce();
  ButtonDetector b;
  const uint32_t start = 0xFFFFFF00u;  // 256 ms before the wrap
  b.begin(false, start - 1);
  uint32_t at = 0;
  TEST_ASSERT_EQUAL(PressEvent::Long, hold(b, true, start, start + 2000u, c, &at));
  TEST_ASSERT_EQUAL_UINT32(start + 1500u, at);
}

void test_short_press_across_millis_rollover() {
  const LightingConfig c = noDebounce();
  ButtonDetector b;
  const uint32_t start = 0xFFFFFFF0u;
  b.begin(false, start - 1);
  TEST_ASSERT_EQUAL(PressEvent::None, hold(b, true, start, start + 200u, c));
  TEST_ASSERT_EQUAL(PressEvent::Short, b.update(false, start + 201u, c));
}

void test_sanitize_keeps_values_consistent() {
  LightingConfig c;
  c.longPressMs = 10;
  c.alternating.pulseOnMs = 0;
  c.alternating.pulsesPerBurst = 0;
  c.brightnessLevels[0] = 0;
  c.minBrightnessPercent = 0;
  TEST_ASSERT_TRUE(sanitize(c));
  TEST_ASSERT_TRUE(c.longPressMs >= 300);
  TEST_ASSERT_TRUE(c.stuckButtonMs > c.longPressMs);
  TEST_ASSERT_TRUE(c.alternating.pulseOnMs >= 40);
  TEST_ASSERT_EQUAL_UINT8(1, c.alternating.pulsesPerBurst);
  TEST_ASSERT_TRUE(c.brightnessLevels[0] >= 1);

  LightingConfig defaults;
  TEST_ASSERT_FALSE(sanitize(defaults));
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_short_press_fires_on_release_only);
  RUN_TEST(test_long_press_fires_at_threshold_and_no_short_on_release);
  RUN_TEST(test_press_just_under_long_threshold_is_short);
  RUN_TEST(test_bounce_shorter_than_debounce_is_ignored);
  RUN_TEST(test_chattering_contact_gives_one_short_press);
  RUN_TEST(test_button_held_at_boot_is_ignored_until_released);
  RUN_TEST(test_stuck_button_is_flagged_and_recovers);
  RUN_TEST(test_long_press_across_millis_rollover);
  RUN_TEST(test_short_press_across_millis_rollover);
  RUN_TEST(test_sanitize_keeps_values_consistent);
  return UNITY_END();
}
