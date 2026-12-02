#include <Arduino.h>
#include <sys/time.h>
#include "config.h"
#include "core.h"
#include "mqtt.h"
#include "sensor.h"

static unsigned long interval = PUBLISH_INTERVAL_MS;
static unsigned long last = 0;
static bool detected = false;
static core_debounce_t debounce = {};
static const core_debounce_cfg_t DEBOUNCE_CFG = {
    DETECT_ON_CM, DETECT_OFF_CM, DETECT_ON_READINGS, DETECT_OFF_READINGS, DETECT_MISS_READINGS};
static bool published = false;  // state on broker matches `detected`
static unsigned long lastPublish = 0;

// Current UTC time in unix nanoseconds, or 0 if the clock is not synced.
static uint64_t now_ns() {
  struct timeval tv;
  gettimeofday(&tv, nullptr);
  if (tv.tv_sec < 1700000000) return 0;
  return (uint64_t)tv.tv_sec * 1000000000ULL + (uint64_t)tv.tv_usec * 1000ULL;
}

void setup() {
  Serial.begin(115200);
  delay(500);
  sensor_begin();
  mqtt_begin();
}

void loop() {
  bool ok = mqtt_loop();
  if (mqtt_take_reconnected()) published = false;  // resend state after reconnect
  unsigned long v = mqtt_take_interval();
  if (v) interval = v;

  if (millis() - last < interval) return;
  last = millis();

  float cm = sensor_read_cm();  // blocks ~SAMPLES*GAP ms; -1 = nothing in range
  bool d = core_debounce_update(&debounce, &DEBOUNCE_CFG, cm);
  if (d != detected) {
    detected = d;
    published = false;
  }
  Serial.printf("distance %.1f cm, detected=%d\n", cm, detected);

  if (published && millis() - lastPublish < TRAIN_REFRESH_MS) return;
  if (!ok) return;
  uint64_t ts = now_ns();
  if (!ts) {
    Serial.println("clock not synced, skip publish");
    return;
  }

  char payload[96];
  if (core_build_train_payload(payload, sizeof(payload), DEVICE_ID, detected, ts) &&
      mqtt_publish(TOPIC_TRAIN, payload)) {
    Serial.printf("-> %s %s\n", TOPIC_TRAIN, payload);
    published = true;
    lastPublish = millis();
  }
}
