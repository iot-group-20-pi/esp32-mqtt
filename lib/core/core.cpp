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

float core_consistent_median(const float *v, size_t n, size_t min_count, float max_dev) {
  if (n < min_count || n == 0) return -1.0f;
  float m = core_median(v, n);
  size_t close = 0;
  for (size_t i = 0; i < n; i++) {
    float d = v[i] - m;
    if (d < 0) d = -d;
    if (d <= max_dev) close++;
  }
  return close >= min_count ? m : -1.0f;
}

bool core_detect(bool prev, float cm, float on_cm, float off_cm) {
  if (cm < 0) return false;
  if (prev) return cm <= off_cm;
  return cm < on_cm;
}

static void debounce_reset(core_debounce_t *d) {
  d->on_count = d->off_count = d->miss_count = 0;
}

bool core_debounce_update(core_debounce_t *d, const core_debounce_cfg_t *cfg, float cm) {
  if (cm < 0) {  // no echo: unknown, not "gone"
    d->on_count = 0;  // breaks a streak toward detected
    if (d->state && ++d->miss_count >= cfg->miss_n) {
      d->state = false;
      debounce_reset(d);
    }
    return d->state;
  }
  d->miss_count = 0;
  bool raw = core_detect(d->state, cm, cfg->on_cm, cfg->off_cm);
  if (raw == d->state) {  // agrees with current state: drop any pending change
    d->on_count = d->off_count = 0;
    return d->state;
  }
  if (raw) {
    d->off_count = 0;
    if (++d->on_count >= cfg->on_n) { d->state = true; debounce_reset(d); }
  } else {
    d->on_count = 0;
    if (++d->off_count >= cfg->off_n) { d->state = false; debounce_reset(d); }
  }
  return d->state;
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
