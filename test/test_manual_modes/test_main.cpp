#include <unity.h>

#include <initializer_list>

#include "../support/EngineHarness.h"
#include "FlasherController.h"
#include "ModeControllers.h"

using namespace colight;
using colight::testing::EngineHarness;

void setUp() {}
void tearDown() {}

// ---------------------------------------------------------------- halo

void test_halo_cycle() {
  HaloController halo;
  TEST_ASSERT_EQUAL(HaloMode::Off, halo.mode());
  halo.onEvent(PressEvent::Short);
  TEST_ASSERT_EQUAL(HaloMode::White, halo.mode());
  halo.onEvent(PressEvent::Short);
  TEST_ASSERT_EQUAL(HaloMode::Amber, halo.mode());
  halo.onEvent(PressEvent::Short);
  TEST_ASSERT_EQUAL(HaloMode::White, halo.mode());
  halo.onEvent(PressEvent::Short);
  TEST_ASSERT_EQUAL(HaloMode::Amber, halo.mode());
  halo.onEvent(PressEvent::Long);
  TEST_ASSERT_EQUAL(HaloMode::Off, halo.mode());
  halo.onEvent(PressEvent::Long);
  TEST_ASSERT_EQUAL(HaloMode::Off, halo.mode());
}

void test_halo_outputs() {
  EngineHarness h;
  h.begin();
  h.shortPress(Button::Halo);  // WHITE: 4.5" whites on, all amber off
  TEST_ASSERT_TRUE(h.on(Channel::WhiteLeft));
  TEST_ASSERT_TRUE(h.on(Channel::WhiteRight));
  TEST_ASSERT_FALSE(h.on(Channel::AmberLeft));
  TEST_ASSERT_FALSE(h.on(Channel::AmberRight));
  h.shortPress(Button::Halo);  // AMBER: whites off, all amber on
  TEST_ASSERT_FALSE(h.on(Channel::WhiteLeft));
  TEST_ASSERT_FALSE(h.on(Channel::WhiteRight));
  TEST_ASSERT_TRUE(h.on(Channel::AmberLeft));
  TEST_ASSERT_TRUE(h.on(Channel::AmberRight));
  h.longPress(Button::Halo);
  for (uint8_t c = 0; c < 4; ++c) TEST_ASSERT_FALSE(h.out.channels[c]);
}

void test_long_press_does_not_also_short_press() {
  EngineHarness h;
  h.begin();
  h.shortPress(Button::Halo);  // WHITE
  h.longPress(Button::Halo);   // OFF, and the release must not move it to WHITE
  TEST_ASSERT_EQUAL(HaloMode::Off, h.status().haloMode);
}

// ---------------------------------------------------------------- beams

void test_beam_cycle_and_outputs() {
  EngineHarness h;
  h.begin();
  TEST_ASSERT_EQUAL(BeamMode::Off, h.status().beamMode);

  h.shortPress(Button::MainBeam);
  TEST_ASSERT_EQUAL(BeamMode::Low, h.status().beamMode);
  TEST_ASSERT_TRUE(h.on(Channel::LowLeft));
  TEST_ASSERT_TRUE(h.on(Channel::LowRight));
  TEST_ASSERT_FALSE(h.on(Channel::HighLeft));
  TEST_ASSERT_FALSE(h.on(Channel::HighRight));

  h.shortPress(Button::MainBeam);
  TEST_ASSERT_EQUAL(BeamMode::Combined, h.status().beamMode);
  TEST_ASSERT_TRUE(h.on(Channel::LowLeft));
  TEST_ASSERT_TRUE(h.on(Channel::HighLeft));
  TEST_ASSERT_TRUE(h.on(Channel::LowRight));
  TEST_ASSERT_TRUE(h.on(Channel::HighRight));

  h.shortPress(Button::MainBeam);
  TEST_ASSERT_EQUAL(BeamMode::Low, h.status().beamMode);

  h.longPress(Button::MainBeam);
  TEST_ASSERT_EQUAL(BeamMode::Off, h.status().beamMode);
  for (uint8_t c = 4; c < 8; ++c) TEST_ASSERT_FALSE(h.out.channels[c]);
}

// ---------------------------------------------------------------- flasher

void test_alternating_pattern_timing() {
  LightingConfig cfg;  // alternating = 100 on / 100 off x3, 200 gap -> 800 ms per side
  FlasherController f;
  f.onEvent(PressEvent::Short, 1000);
  TEST_ASSERT_EQUAL(FlasherMode::Alternating, f.mode());

  TEST_ASSERT_TRUE(f.sideLit(Side::Left, 1000, cfg));
  TEST_ASSERT_FALSE(f.sideLit(Side::Right, 1000, cfg));
  TEST_ASSERT_FALSE(f.sideLit(Side::Left, 1100, cfg));  // off phase
  TEST_ASSERT_TRUE(f.sideLit(Side::Left, 1200, cfg));   // 2nd pulse
  TEST_ASSERT_TRUE(f.sideLit(Side::Left, 1400, cfg));   // 3rd pulse
  TEST_ASSERT_FALSE(f.sideLit(Side::Left, 1650, cfg));  // gap
  TEST_ASSERT_FALSE(f.sideLit(Side::Right, 1650, cfg));
  TEST_ASSERT_TRUE(f.sideLit(Side::Right, 1800, cfg));  // right burst starts
  TEST_ASSERT_FALSE(f.sideLit(Side::Left, 1800, cfg));
  TEST_ASSERT_TRUE(f.sideLit(Side::Left, 2600, cfg));  // back to left
}

void test_simultaneous_pattern_timing() {
  LightingConfig cfg;  // simultaneous = 100/100 x3, 400 gap -> 1000 ms cycle
  FlasherController f;
  f.onEvent(PressEvent::Short, 0);
  f.onEvent(PressEvent::Short, 5000);
  TEST_ASSERT_EQUAL(FlasherMode::Simultaneous, f.mode());
  for (uint32_t t : {5000u, 5200u, 5400u, 6000u}) {
    TEST_ASSERT_TRUE(f.sideLit(Side::Left, t, cfg));
    TEST_ASSERT_TRUE(f.sideLit(Side::Right, t, cfg));
  }
  for (uint32_t t : {5100u, 5700u, 5999u}) {
    TEST_ASSERT_FALSE(f.sideLit(Side::Left, t, cfg));
    TEST_ASSERT_FALSE(f.sideLit(Side::Right, t, cfg));
  }
}

void test_flasher_cycle_and_restores_beam_mode() {
  EngineHarness h;
  h.begin();
  h.shortPress(Button::MainBeam);  // LOW
  h.shortPress(Button::Flasher);
  TEST_ASSERT_EQUAL(FlasherMode::Alternating, h.status().flasherMode);
  h.shortPress(Button::Flasher);
  TEST_ASSERT_EQUAL(FlasherMode::Simultaneous, h.status().flasherMode);
  h.shortPress(Button::Flasher);
  TEST_ASSERT_EQUAL(FlasherMode::Alternating, h.status().flasherMode);

  h.longPress(Button::Flasher);
  TEST_ASSERT_EQUAL(FlasherMode::Off, h.status().flasherMode);
  TEST_ASSERT_EQUAL(BeamMode::Low, h.status().beamMode);
  TEST_ASSERT_TRUE(h.on(Channel::LowLeft));
  TEST_ASSERT_TRUE(h.on(Channel::LowRight));
  TEST_ASSERT_FALSE(h.on(Channel::HighLeft));
}

void test_flasher_drives_both_lamps_of_a_side_together() {
  EngineHarness h;
  h.begin();
  h.shortPress(Button::Flasher);  // ALTERNATING
  bool sawLeftOnly = false;
  bool sawRightOnly = false;
  for (int ms = 0; ms < 2000; ++ms) {
    h.advance(1);
    const bool l = h.on(Channel::LowLeft);
    const bool r = h.on(Channel::LowRight);
    TEST_ASSERT_EQUAL(l, h.on(Channel::HighLeft));
    TEST_ASSERT_EQUAL(r, h.on(Channel::HighRight));
    TEST_ASSERT_FALSE(l && r);  // alternating never lights both sides at once
    sawLeftOnly |= l && !r;
    sawRightOnly |= r && !l;
  }
  TEST_ASSERT_TRUE(sawLeftOnly);
  TEST_ASSERT_TRUE(sawRightOnly);
}

void test_beam_press_during_flasher_updates_saved_mode() {
  EngineHarness h;
  h.begin();
  h.shortPress(Button::Flasher);
  h.shortPress(Button::MainBeam);  // saved LOW (flasher still owns the beams)
  h.shortPress(Button::MainBeam);  // saved COMBINED
  TEST_ASSERT_EQUAL(FlasherMode::Alternating, h.status().flasherMode);
  h.longPress(Button::Flasher);
  TEST_ASSERT_TRUE(h.on(Channel::LowLeft));
  TEST_ASSERT_TRUE(h.on(Channel::HighLeft));
}

// ---------------------------------------------------------------- dimming

void test_dimming_sequence_and_reset() {
  LightingConfig cfg;
  DimmingController d;
  d.reset();
  TEST_ASSERT_EQUAL_UINT8(100, d.percent(cfg));
  const uint8_t expected[] = {40, 70, 100, 40, 70};
  for (uint8_t p : expected) {
    d.onEvent(PressEvent::Short);
    TEST_ASSERT_EQUAL_UINT8(p, d.percent(cfg));
  }
  d.onEvent(PressEvent::Long);
  TEST_ASSERT_EQUAL_UINT8(100, d.percent(cfg));
}

void test_dimming_never_reaches_zero() {
  LightingConfig cfg;
  cfg.brightnessLevels[0] = 0;
  cfg.minBrightnessPercent = 0;
  sanitize(cfg);
  DimmingController d;
  d.onEvent(PressEvent::Short);
  TEST_ASSERT_TRUE(d.percent(cfg) > 0);
}

void test_brightness_resets_on_ignition_cycle() {
  EngineHarness h;
  h.begin();
  h.shortPress(Button::Dimmer);
  TEST_ASSERT_EQUAL_UINT8(40, h.status().brightnessPercent);
  h.in.ignitionOn = false;
  h.advance(100);
  h.in.ignitionOn = true;
  h.advance(10);
  TEST_ASSERT_EQUAL_UINT8(100, h.status().brightnessPercent);
  TEST_ASSERT_EQUAL_UINT8(100, h.out.brightnessPercent);
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_halo_cycle);
  RUN_TEST(test_halo_outputs);
  RUN_TEST(test_long_press_does_not_also_short_press);
  RUN_TEST(test_beam_cycle_and_outputs);
  RUN_TEST(test_alternating_pattern_timing);
  RUN_TEST(test_simultaneous_pattern_timing);
  RUN_TEST(test_flasher_cycle_and_restores_beam_mode);
  RUN_TEST(test_flasher_drives_both_lamps_of_a_side_together);
  RUN_TEST(test_beam_press_during_flasher_updates_saved_mode);
  RUN_TEST(test_dimming_sequence_and_reset);
  RUN_TEST(test_dimming_never_reaches_zero);
  RUN_TEST(test_brightness_resets_on_ignition_cycle);
  return UNITY_END();
}
