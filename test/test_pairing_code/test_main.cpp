#include <unity.h>

#include "PairingCode.h"

using namespace colight;

void setUp() {}
void tearDown() {}

void test_reads_six_digits() {
  uint32_t code = 0;
  TEST_ASSERT_TRUE(parsePairingCode("628546", code));
  TEST_ASSERT_EQUAL_UINT32(628546, code);
  TEST_ASSERT_TRUE(parsePairingCode("999999", code));
  TEST_ASSERT_EQUAL_UINT32(999999, code);
}

void test_keeps_leading_zeros_valid() {
  uint32_t code = 1;
  TEST_ASSERT_TRUE(parsePairingCode("000042", code));
  TEST_ASSERT_EQUAL_UINT32(42, code);
}

void test_rejects_anything_else() {
  uint32_t code = 7;
  const char* bad[] = {nullptr, "", "12345", "1234567", "12a456", "-12345", " 12345", "12345 "};
  for (const char* text : bad) TEST_ASSERT_FALSE(parsePairingCode(text, code));
  TEST_ASSERT_EQUAL_UINT32(7, code);
}

void test_range() {
  TEST_ASSERT_TRUE(isPairingCode(0));
  TEST_ASSERT_TRUE(isPairingCode(999999));
  TEST_ASSERT_FALSE(isPairingCode(1000000));
  TEST_ASSERT_FALSE(isPairingCode(UINT32_MAX));
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_reads_six_digits);
  RUN_TEST(test_keeps_leading_zeros_valid);
  RUN_TEST(test_rejects_anything_else);
  RUN_TEST(test_range);
  return UNITY_END();
}
