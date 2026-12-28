#include <unity.h>

#include "../support/EngineHarness.h"
#include "BenchTestSession.h"

using namespace colight;
using colight::testing::EngineHarness;

void setUp() {}
void tearDown() {}

namespace {

bool allBeams(const EngineHarness& h, bool on) {
  return h.on(Channel::LowLeft) == on && h.on(Channel::LowRight) == on && h.on(Channel::HighLeft) == on &&
         h.on(Channel::HighRight) == on;
}

bool lowOnly(const EngineHarness& h) {
  return h.on(Channel::LowLeft) && h.on(Channel::LowRight) && !h.on(Channel::HighLeft) && !h.on(Channel::HighRight);
}

}  // namespace

// ---------------------------------------------------------------- passing

void test_passing_overrides_and_restores_manual_beam() {
  EngineHarness h;
  h.begin();
  h.shortPress(Button::MainBeam);  // LOW
  h.in.stock.passing = true;
  h.advance(50);
  TEST_ASSERT_TRUE(allBeams(h, true));
  h.in.stock.passing = false;
  h.advance(50);
  TEST_ASSERT_TRUE(lowOnly(h));
  TEST_ASSERT_EQUAL(BeamMode::Low, h.status().beamMode);
}

void test_passing_overrides_flasher_which_resumes() {
  EngineHarness h;
  h.begin();
  h.shortPress(Button::Flasher);
  h.in.stock.passing = true;
  for (int ms = 0; ms < 1000; ms += 10) {
    h.advance(10);
    if (ms >= 30) TEST_ASSERT_TRUE(allBeams(h, true));
  }
  h.in.stock.passing = false;
  h.advance(50);
  TEST_ASSERT_EQUAL(FlasherMode::Alternating, h.status().flasherMode);
  bool sawDark = false;
  for (int ms = 0; ms < 1600; ++ms) {
    h.advance(1);
    sawDark |= !h.on(Channel::LowLeft);
  }
  TEST_ASSERT_TRUE(sawDark);  // flashing again, not stuck on
}

// ---------------------------------------------------------------- horn

void test_horn_flash_disabled_by_default() {
  EngineHarness h;
  h.begin();
  h.shortPress(Button::MainBeam);
  h.in.stock.horn = true;
  for (int ms = 0; ms < 600; ++ms) {
    h.advance(1);
    TEST_ASSERT_TRUE(lowOnly(h));
  }
  TEST_ASSERT_FALSE(h.status().hornEffectRunning);
}

void test_horn_gives_two_synchronized_pulses_then_restores() {
  EngineHarness h;
  h.cfg.hornFlashEnabled = true;  // pattern 120 on / 120 off x2 = 480 ms
  h.begin();
  h.shortPress(Button::MainBeam);  // LOW

  h.in.stock.horn = true;
  h.advance(21);  // 20 ms debounce -> effect starts on this tick
  TEST_ASSERT_TRUE(h.status().hornEffectRunning);
  int risingEdges = 0;
  bool prev = false;
  for (int ms = 0; ms < 470; ++ms) {
    h.advance(1);
    const bool lit = h.on(Channel::LowLeft);
    TEST_ASSERT_TRUE(allBeams(h, lit));  // low+high, all four lamps, together
    if (lit && !prev) ++risingEdges;
    prev = lit;
  }
  h.advance(20);
  TEST_ASSERT_FALSE(h.status().hornEffectRunning);
  TEST_ASSERT_EQUAL_INT(2, risingEdges);
  TEST_ASSERT_TRUE(lowOnly(h));
}

void test_holding_horn_does_not_retrigger() {
  EngineHarness h;
  h.cfg.hornFlashEnabled = true;
  h.begin();
  h.shortPress(Button::MainBeam);
  h.in.stock.horn = true;
  h.advance(600);
  TEST_ASSERT_FALSE(h.status().hornEffectRunning);
  for (int ms = 0; ms < 3000; ++ms) {
    h.advance(1);
    TEST_ASSERT_TRUE(lowOnly(h));
  }
}

void test_horn_press_during_effect_is_ignored_and_cooldown_applies() {
  EngineHarness h;
  h.cfg.hornFlashEnabled = true;
  h.cfg.hornCooldownMs = 1000;
  h.begin();

  h.in.stock.horn = true;
  h.advance(100);
  h.in.stock.horn = false;
  h.advance(100);
  h.in.stock.horn = true;  // re-press while running: dropped
  h.advance(100);
  h.in.stock.horn = false;
  h.advance(300);  // effect over (started at ~20 ms, lasts 480 ms)
  TEST_ASSERT_FALSE(h.status().hornEffectRunning);

  h.in.stock.horn = true;  // inside cooldown: dropped
  h.advance(100);
  TEST_ASSERT_FALSE(h.status().hornEffectRunning);
  h.in.stock.horn = false;
  h.advance(1000);

  h.in.stock.horn = true;  // after cooldown: works
  h.advance(30);
  TEST_ASSERT_TRUE(h.status().hornEffectRunning);
}

void test_passing_cancels_horn_effect_without_resuming() {
  EngineHarness h;
  h.cfg.hornFlashEnabled = true;
  h.begin();
  h.shortPress(Button::MainBeam);
  h.in.stock.horn = true;
  h.advance(50);
  TEST_ASSERT_TRUE(h.status().hornEffectRunning);
  h.in.stock.passing = true;
  h.advance(30);
  TEST_ASSERT_FALSE(h.status().hornEffectRunning);
  TEST_ASSERT_TRUE(allBeams(h, true));
  h.in.stock.passing = false;
  h.advance(30);
  TEST_ASSERT_FALSE(h.status().hornEffectRunning);
  TEST_ASSERT_TRUE(lowOnly(h));
}

void test_horn_pressed_during_passing_is_not_queued() {
  EngineHarness h;
  h.cfg.hornFlashEnabled = true;
  h.begin();
  h.in.stock.passing = true;
  h.advance(30);
  h.in.stock.horn = true;
  h.advance(100);
  h.in.stock.passing = false;
  for (int ms = 0; ms < 600; ++ms) {
    h.advance(1);
    TEST_ASSERT_FALSE(h.status().hornEffectRunning);
  }
}

void test_horn_overrides_flasher_and_flasher_resumes() {
  EngineHarness h;
  h.cfg.hornFlashEnabled = true;
  h.begin();
  h.shortPress(Button::Flasher);  // ALTERNATING
  h.in.stock.horn = true;
  h.advance(25);
  TEST_ASSERT_TRUE(allBeams(h, true));  // horn pulses are simultaneous, never alternating
  h.advance(600);
  TEST_ASSERT_EQUAL(FlasherMode::Alternating, h.status().flasherMode);
}

// ---------------------------------------------------------------- startup animation

void test_startup_sync_white_then_off() {
  EngineHarness h;
  h.begin(true);  // default: SyncWhite, 1500 ms
  h.advance(100);
  TEST_ASSERT_TRUE(h.status().startupRunning);
  TEST_ASSERT_TRUE(h.on(Channel::WhiteLeft));
  TEST_ASSERT_TRUE(h.on(Channel::WhiteRight));
  TEST_ASSERT_FALSE(h.on(Channel::AmberLeft));
  TEST_ASSERT_TRUE(allBeams(h, false));  // never flashes the beams
  h.advance(1500);
  TEST_ASSERT_FALSE(h.status().startupRunning);
  for (uint8_t c = 0; c < kChannelCount; ++c) TEST_ASSERT_FALSE(h.out.channels[c]);
}

void test_startup_left_to_right() {
  EngineHarness h;
  h.cfg.startupType = StartupAnimationType::LeftToRight;
  h.begin(true);
  h.advance(100);
  TEST_ASSERT_TRUE(h.on(Channel::WhiteLeft));
  TEST_ASSERT_FALSE(h.on(Channel::WhiteRight));
  h.advance(300);
  TEST_ASSERT_TRUE(h.on(Channel::WhiteLeft));
  TEST_ASSERT_TRUE(h.on(Channel::WhiteRight));
}

void test_startup_disabled() {
  EngineHarness h;
  h.cfg.startupEnabled = false;
  h.begin(true);
  h.advance(100);
  TEST_ASSERT_FALSE(h.status().startupRunning);
  TEST_ASSERT_FALSE(h.on(Channel::WhiteLeft));
}

void test_halo_button_cancels_startup() {
  EngineHarness h;
  h.begin(true);
  h.longPress(Button::Halo);  // long press: OFF, and kills the welcome effect
  TEST_ASSERT_FALSE(h.status().startupRunning);
  TEST_ASSERT_FALSE(h.on(Channel::WhiteLeft));
  TEST_ASSERT_FALSE(h.on(Channel::WhiteRight));
}

void test_turn_signal_overrides_startup_on_its_side() {
  EngineHarness h;
  h.begin(true);
  h.in.stock.rightTurn = true;
  h.advance(50);
  TEST_ASSERT_TRUE(h.on(Channel::WhiteLeft));
  TEST_ASSERT_FALSE(h.on(Channel::WhiteRight));
  TEST_ASSERT_TRUE(h.on(Channel::AmberRight));
}

void test_hazard_during_startup() {
  EngineHarness h;
  h.begin(true);
  h.in.stock.leftTurn = true;
  h.in.stock.rightTurn = true;
  h.advance(50);
  TEST_ASSERT_FALSE(h.on(Channel::WhiteLeft));
  TEST_ASSERT_FALSE(h.on(Channel::WhiteRight));
  TEST_ASSERT_TRUE(h.on(Channel::AmberLeft));
  TEST_ASSERT_TRUE(h.on(Channel::AmberRight));
}

void test_warm_reset_skips_startup() {
  EngineHarness h;
  h.begin(false);
  h.advance(100);
  TEST_ASSERT_FALSE(h.status().startupRunning);
}

// ---------------------------------------------------------------- ignition

void test_ignition_off_turns_everything_off_and_resets_modes() {
  EngineHarness h;
  h.begin();
  h.shortPress(Button::Halo);
  h.shortPress(Button::MainBeam);
  h.shortPress(Button::Flasher);
  h.in.ignitionOn = false;
  h.advance(10);
  for (uint8_t c = 0; c < kChannelCount; ++c) TEST_ASSERT_FALSE(h.out.channels[c]);

  h.in.ignitionOn = true;
  h.advance(10);
  TEST_ASSERT_EQUAL(HaloMode::Off, h.status().haloMode);
  TEST_ASSERT_EQUAL(BeamMode::Off, h.status().beamMode);
  TEST_ASSERT_EQUAL(FlasherMode::Off, h.status().flasherMode);
  TEST_ASSERT_TRUE(h.status().startupRunning);  // welcome effect replays on a real ignition cycle
}

// ---------------------------------------------------------------- bench test session

void test_bench_session_guards() {
  LightingConfig cfg;
  BenchTestSession bench;
  TEST_ASSERT_FALSE(bench.arm(0, true));  // refused while stock controls are active
  TEST_ASSERT_FALSE(bench.setChannel(0, true, 0, cfg));

  TEST_ASSERT_TRUE(bench.arm(0, false));
  TEST_ASSERT_TRUE(bench.setChannel(0, true, 10, cfg));
  TEST_ASSERT_TRUE(bench.setChannel(3, true, 20, cfg));
  TEST_ASSERT_FALSE(bench.outputs().channels[0]);  // single-channel by default
  TEST_ASSERT_TRUE(bench.outputs().channels[3]);
  TEST_ASSERT_FALSE(bench.setChannel(8, true, 30, cfg));

  bench.update(30, true, cfg);  // stock activity -> exit
  TEST_ASSERT_FALSE(bench.active());
  TEST_ASSERT_EQUAL(BenchTestSession::ExitReason::StockActivity, bench.lastExitReason());
  TEST_ASSERT_FALSE(bench.outputs().channels[3]);
}

void test_bench_session_times_out() {
  LightingConfig cfg;
  BenchTestSession bench;
  bench.arm(1000, false);
  bench.setChannel(2, true, 2000, cfg);
  bench.update(2000 + cfg.benchTestTimeoutMs - 1, false, cfg);
  TEST_ASSERT_TRUE(bench.active());
  bench.update(2000 + cfg.benchTestTimeoutMs, false, cfg);
  TEST_ASSERT_FALSE(bench.active());
  TEST_ASSERT_EQUAL(BenchTestSession::ExitReason::Timeout, bench.lastExitReason());
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_passing_overrides_and_restores_manual_beam);
  RUN_TEST(test_passing_overrides_flasher_which_resumes);
  RUN_TEST(test_horn_flash_disabled_by_default);
  RUN_TEST(test_horn_gives_two_synchronized_pulses_then_restores);
  RUN_TEST(test_holding_horn_does_not_retrigger);
  RUN_TEST(test_horn_press_during_effect_is_ignored_and_cooldown_applies);
  RUN_TEST(test_passing_cancels_horn_effect_without_resuming);
  RUN_TEST(test_horn_pressed_during_passing_is_not_queued);
  RUN_TEST(test_horn_overrides_flasher_and_flasher_resumes);
  RUN_TEST(test_startup_sync_white_then_off);
  RUN_TEST(test_startup_left_to_right);
  RUN_TEST(test_startup_disabled);
  RUN_TEST(test_halo_button_cancels_startup);
  RUN_TEST(test_turn_signal_overrides_startup_on_its_side);
  RUN_TEST(test_hazard_during_startup);
  RUN_TEST(test_warm_reset_skips_startup);
  RUN_TEST(test_ignition_off_turns_everything_off_and_resets_modes);
  RUN_TEST(test_bench_session_guards);
  RUN_TEST(test_bench_session_times_out);
  return UNITY_END();
}
