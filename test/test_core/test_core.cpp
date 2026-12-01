#include <string.h>
#include <unity.h>
#include "core.h"

void setUp() {}
void tearDown() {}

void test_distance_conversion() {
  // 1000 us -> 17.15 cm
  TEST_ASSERT_FLOAT_WITHIN(0.05f, 17.15f, core_distance_cm(1000));
  TEST_ASSERT_FLOAT_WITHIN(0.05f, 100.0f, core_distance_cm(5831));
}
void test_distance_invalid() {
  TEST_ASSERT_EQUAL_FLOAT(-1.0f, core_distance_cm(0));      // timeout
  TEST_ASSERT_EQUAL_FLOAT(-1.0f, core_distance_cm(50));     // < 2 cm
  TEST_ASSERT_EQUAL_FLOAT(-1.0f, core_distance_cm(30000));  // > 400 cm
}
void test_median_odd_even() {
  float a[] = {5, 1, 3};
  TEST_ASSERT_EQUAL_FLOAT(3, core_median(a, 3));
  float b[] = {4, 1, 3, 2};
  TEST_ASSERT_EQUAL_FLOAT(2.5f, core_median(b, 4));
  TEST_ASSERT_EQUAL_FLOAT(5, a[0]);  // input untouched
}
void test_median_rejects_outlier() {
  float a[] = {20.0f, 20.2f, 399.0f, 19.9f, 20.1f};
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 20.1f, core_median(a, 5));
}
void test_median_empty() { TEST_ASSERT_EQUAL_FLOAT(-1.0f, core_median(NULL, 0)); }
void test_detect_hysteresis() {
  TEST_ASSERT_FALSE(core_detect(false, -1.0f, 30, 40));  // nothing in range
  TEST_ASSERT_FALSE(core_detect(false, 35.0f, 30, 40));  // not close enough yet
  TEST_ASSERT_TRUE(core_detect(false, 20.0f, 30, 40));   // train arrives
  TEST_ASSERT_TRUE(core_detect(true, 35.0f, 30, 40));    // stays in band
  TEST_ASSERT_FALSE(core_detect(true, 45.0f, 30, 40));   // gone
  TEST_ASSERT_FALSE(core_detect(true, -1.0f, 30, 40));   // no echo -> clear
}
void test_train_payload() {
  char buf[96];
  size_t n = core_build_train_payload(buf, sizeof(buf), "esp32-1", true,
                                      1709572232123456789ULL);
  TEST_ASSERT_GREATER_THAN(0, n);
  TEST_ASSERT_EQUAL_STRING(
      "{\"device\":\"esp32-1\",\"detected\":true,\"timestamp\":1709572232123456789}", buf);
  core_build_train_payload(buf, sizeof(buf), "esp32-1", false, 1);
  TEST_ASSERT_EQUAL_STRING("{\"device\":\"esp32-1\",\"detected\":false,\"timestamp\":1}", buf);
}
void test_train_payload_too_small() {
  char buf[8];
  TEST_ASSERT_EQUAL(0, core_build_train_payload(buf, sizeof(buf), "x", true, 1));
}
void test_interval_parse() {
  TEST_ASSERT_EQUAL(1500, core_parse_interval("1500", 4));
  TEST_ASSERT_EQUAL(0, core_parse_interval("99", 2));
  TEST_ASSERT_EQUAL(0, core_parse_interval("60001", 5));
  TEST_ASSERT_EQUAL(0, core_parse_interval("abc", 3));
  TEST_ASSERT_EQUAL(0, core_parse_interval("", 0));
  TEST_ASSERT_EQUAL(0, core_parse_interval("1e3", 3));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_distance_conversion);
  RUN_TEST(test_distance_invalid);
  RUN_TEST(test_median_odd_even);
  RUN_TEST(test_median_rejects_outlier);
  RUN_TEST(test_median_empty);
  RUN_TEST(test_detect_hysteresis);
  RUN_TEST(test_train_payload);
  RUN_TEST(test_train_payload_too_small);
  RUN_TEST(test_interval_parse);
  return UNITY_END();
}
