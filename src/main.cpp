#include <Arduino.h>
#include <time.h>
#include "config.h"
#include "core.h"
#include "mqtt.h"
#include "sensor.h"

static unsigned long interval = PUBLISH_INTERVAL_MS;
static unsigned long last = 0;

void setup() {
  Serial.begin(115200);
  delay(500);
  sensor_begin();
  mqtt_begin();
}

void loop() {
  bool ok = mqtt_loop();
  unsigned long v = mqtt_take_interval();
  if (v) interval = v;

  if (millis() - last < interval) return;
  last = millis();

  float cm = sensor_read_cm();  // blocks ~SAMPLES*GAP ms
  if (cm < 0) {
    Serial.println("no valid reading");
    return;
  }
  Serial.printf("distance %.1f cm\n", cm);
  if (!ok) return;

  char ts[32];
  time_t now = time(nullptr);
  struct tm tm;
  gmtime_r(&now, &tm);
  strftime(ts, sizeof(ts), "%Y-%m-%dT%H:%M:%SZ", &tm);

  char payload[96];
  if (core_build_payload(payload, sizeof(payload), ts, cm))
    mqtt_publish(TOPIC_DISTANCE, payload);
}
