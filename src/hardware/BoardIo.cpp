#include "BoardIo.h"

#include <Arduino.h>
#include <stdio.h>

#include "BoardMapping.h"
#include "Pins.h"
#include "Timing.h"

namespace colight {
namespace hw {

namespace {

enum class PinProbe : uint8_t { FollowsPulls, StuckHigh, StuckLow };

// Lets the pin float with the internal pull-up, then the pull-down. A pin
// wired to a chip input (high impedance) follows both. A pin that some other
// output is already driving (or a strong external resistor holds) does not.
// Nothing is driven during this test. Microsecond waits are setup-only.
PinProbe probe(int8_t gpio) {
  pinMode(gpio, INPUT_PULLUP);
  delayMicroseconds(200);
  const bool withPullUp = digitalRead(gpio) == HIGH;
  pinMode(gpio, INPUT_PULLDOWN);
  delayMicroseconds(200);
  const bool withPullDown = digitalRead(gpio) == HIGH;
  pinMode(gpio, INPUT);
  if (withPullUp && !withPullDown) return PinProbe::FollowsPulls;
  return withPullUp ? PinProbe::StuckHigh : PinProbe::StuckLow;
}

const char* probeName(PinProbe p) {
  switch (p) {
    case PinProbe::FollowsPulls: return "floats";
    case PinProbe::StuckHigh: return "held HIGH";
    default: return "held LOW";
  }
}

constexpr uint32_t kPollPeriodMs = 1;

}  // namespace

void BoardIo::begin() {
  // OE is probed last so the relay outputs stay in their power-up state while
  // the other lines are wiggled by the pulls (each probe lasts well under 1 ms,
  // far shorter than the ~10 ms a relay needs to close).
  const PinProbe latch = probe(pins::kLatchGpio);
  const PinProbe clock = probe(pins::kClockGpio);
  const PinProbe dataOut = probe(pins::kDataOutGpio);
  const PinProbe dataIn = probe(pins::kDataInGpio);
  const PinProbe oe = probe(pins::kOutputEnableGpio);

  // OE may be held HIGH by a pull-up (that keeps relays off at power-up), which
  // is fine because we only ever drive it HIGH first. Held LOW would mean
  // something else owns it. Latch/clock/data-out must be plain chip inputs.
  const bool safe = oe != PinProbe::StuckLow && latch == PinProbe::FollowsPulls &&
                    clock == PinProbe::FollowsPulls && dataOut == PinProbe::FollowsPulls;

  snprintf(detail_, sizeof(detail_), "OE(%d) %s, latch(%d) %s, clock(%d) %s, data-out(%d) %s, data-in(%d) %s%s",
           pins::kOutputEnableGpio, probeName(oe), pins::kLatchGpio, probeName(latch), pins::kClockGpio,
           probeName(clock), pins::kDataOutGpio, probeName(dataOut), pins::kDataInGpio, probeName(dataIn),
           dataIn == PinProbe::FollowsPulls ? " [data-in not driven: input chip may be elsewhere]" : "");

  if (!safe) {
    health_ = Health::PinFault;
    return;  // leave every pin as an input; nothing gets driven
  }

  // Relay outputs off (high impedance) before any line moves.
  digitalWrite(pins::kOutputEnableGpio, HIGH);
  pinMode(pins::kOutputEnableGpio, OUTPUT);
  digitalWrite(pins::kOutputEnableGpio, HIGH);

  digitalWrite(pins::kClockGpio, LOW);
  pinMode(pins::kClockGpio, OUTPUT);
  digitalWrite(pins::kLatchGpio, HIGH);
  pinMode(pins::kLatchGpio, OUTPUT);
  digitalWrite(pins::kDataOutGpio, HIGH);
  pinMode(pins::kDataOutGpio, OUTPUT);
  pinMode(pins::kDataInGpio, INPUT);

  // Load "all off", latch it, and only then enable the outputs.
  outByte_ = encodeOutputs(LampOutputs{}, pins::kRelaysActiveLow, pins::kOutputs, pins::kOutputCount);
  shiftOutByte(outByte_);
  pulseLatch();
  digitalWrite(pins::kOutputEnableGpio, LOW);

  health_ = Health::Ok;
  transfer();  // first input read
}

void BoardIo::apply(const LampOutputs& outputs) {
  for (uint8_t i = 0; i < pins::kOutputCount; ++i) {
    state_[idx(pins::kOutputs[i].channel)] = outputs.get(pins::kOutputs[i].channel);
  }
  const uint8_t next = encodeOutputs(outputs, pins::kRelaysActiveLow, pins::kOutputs, pins::kOutputCount);
  if (next != outByte_) {
    outByte_ = next;
    transfer();
  }
}

void BoardIo::allOff() { apply(LampOutputs{}); }

bool BoardIo::channelState(uint8_t channel) const { return channel < kChannelCount ? state_[channel] : false; }

void BoardIo::poll(uint32_t now) {
  if (!hasElapsed(now, lastPollMs_, kPollPeriodMs)) return;
  lastPollMs_ = now;
  transfer();
}

EngineInputs BoardIo::readInputs() const {
  if (health_ != Health::Ok) return EngineInputs{};
  return decodeInputs(rawIn_, pins::kInputsActiveLow, pins::kInputs, pins::kInputCount);
}

void BoardIo::transfer() {
  if (health_ != Health::Ok) return;

  // 1. Latch LOW loads the 74HC165 with the input levels. The shared rising
  //    edge also re-latches the 74HC595 with the byte still in its shift
  //    register, which is the current relay byte, so the relays don't change.
  pulseLatch();

  // 2. Read 8 input bits, MSB first. These clocks also shift junk into the
  //    74HC595's shift register (not its outputs).
  uint8_t in = 0;
  for (uint8_t i = 0; i < 8; ++i) {
    in = static_cast<uint8_t>((in << 1) | (digitalRead(pins::kDataInGpio) == HIGH ? 1 : 0));
    digitalWrite(pins::kClockGpio, HIGH);
    delayMicroseconds(1);
    digitalWrite(pins::kClockGpio, LOW);
    delayMicroseconds(1);
  }
  rawIn_ = in;

  // 3. Put the relay byte back and latch it.
  shiftOutByte(outByte_);
  pulseLatch();
}

void BoardIo::shiftOutByte(uint8_t value) {
  for (int8_t bit = 7; bit >= 0; --bit) {
    digitalWrite(pins::kDataOutGpio, ((value >> bit) & 1u) ? HIGH : LOW);
    delayMicroseconds(1);
    digitalWrite(pins::kClockGpio, HIGH);
    delayMicroseconds(1);
    digitalWrite(pins::kClockGpio, LOW);
  }
}

void BoardIo::pulseLatch() {
  digitalWrite(pins::kLatchGpio, LOW);
  delayMicroseconds(2);
  digitalWrite(pins::kLatchGpio, HIGH);
  delayMicroseconds(1);
}

}  // namespace hw
}  // namespace colight
