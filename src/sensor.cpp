#include <Arduino.h>
#include "config.h"
#include "core.h"
#include "sensor.h"

void sensor_begin() {
  pinMode(PIN_TRIG, OUTPUT);
  pinMode(PIN_ECHO, INPUT);
  digitalWrite(PIN_TRIG, LOW);
}

static unsigned long ping_us() {
  digitalWrite(PIN_TRIG, LOW);
  delayMicroseconds(2);
  digitalWrite(PIN_TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(PIN_TRIG, LOW);
  return pulseIn(PIN_ECHO, HIGH, ECHO_TIMEOUT_US);
}

float sensor_read_cm() {
  float v[SAMPLES_PER_READING];
  size_t n = 0;
  for (int i = 0; i < SAMPLES_PER_READING; i++) {
    float cm = core_distance_cm(ping_us());
    if (cm > 0) v[n++] = cm;
    delay(SAMPLE_GAP_MS);
  }
  float cm = core_consistent_median(v, n, MIN_VALID_SAMPLES, MAX_SAMPLE_SPREAD_CM);
  if (n > 0) {  // log raw pings so ghost readings are visible
    Serial.printf("pings(%u valid):", (unsigned)n);
    for (size_t i = 0; i < n; i++) Serial.printf(" %.1f", v[i]);
    Serial.printf(" -> %.1f\n", cm);
  }
  return cm;
}
