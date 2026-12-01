#include "core.h"
#include <stdio.h>
#include <stdlib.h>

float core_distance_cm(unsigned long echo_us) {
  if (echo_us == 0) return -1.0f;
  float cm = (float)echo_us * 0.0343f / 2.0f;
  if (cm < DIST_MIN_CM || cm > DIST_MAX_CM) return -1.0f;
  return cm;
}

float core_median(const float *v, size_t n) {
  float t[32];
  if (n == 0) return -1.0f;
  if (n > 32) n = 32;
  for (size_t i = 0; i < n; i++) t[i] = v[i];
  for (size_t i = 1; i < n; i++) {  // insertion sort
    float x = t[i];
    size_t j = i;
    while (j > 0 && t[j - 1] > x) { t[j] = t[j - 1]; j--; }
    t[j] = x;
  }
  return (n % 2) ? t[n / 2] : (t[n / 2 - 1] + t[n / 2]) / 2.0f;
}

bool core_detect(bool prev, float cm, float on_cm, float off_cm) {
  if (cm < 0) return false;
  if (prev) return cm <= off_cm;
  return cm < on_cm;
}

size_t core_build_train_payload(char *buf, size_t len, const char *device,
                                bool detected, uint64_t ts_ns) {
  int n = snprintf(buf, len, "{\"device\":\"%s\",\"detected\":%s,\"timestamp\":%llu}",
                   device, detected ? "true" : "false", (unsigned long long)ts_ns);
  return (n > 0 && (size_t)n < len) ? (size_t)n : 0;
}

unsigned long core_parse_interval(const char *payload, size_t len) {
  char b[12];
  if (len == 0 || len >= sizeof(b)) return 0;
  for (size_t i = 0; i < len; i++) {
    if (payload[i] < '0' || payload[i] > '9') return 0;
    b[i] = payload[i];
  }
  b[len] = 0;
  unsigned long v = strtoul(b, NULL, 10);
  return (v >= 100 && v <= 60000) ? v : 0;
}
