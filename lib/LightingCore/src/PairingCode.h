#pragma once

#include <stdint.h>

namespace colight {

// Bluetooth pairing codes are exactly six digits: 000000 to 999999.
constexpr uint8_t kPairingCodeDigits = 6;
constexpr uint32_t kPairingCodeCount = 1000000;

constexpr bool isPairingCode(uint32_t code) { return code < kPairingCodeCount; }

// Reads exactly six digits. Leaves `out` untouched when the text is not a code.
inline bool parsePairingCode(const char* text, uint32_t& out) {
  if (!text) return false;
  uint32_t code = 0;
  for (uint8_t i = 0; i < kPairingCodeDigits; ++i) {
    if (text[i] < '0' || text[i] > '9') return false;  // also stops at the end of a short text
    code = code * 10 + static_cast<uint32_t>(text[i] - '0');
  }
  if (text[kPairingCodeDigits] != '\0') return false;
  out = code;
  return true;
}

}  // namespace colight
