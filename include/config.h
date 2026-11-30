#pragma once

#define PIN_TRIG 5
#define PIN_ECHO 18  // via 1k/2k divider!

#define PUBLISH_INTERVAL_MS 1000
#define SAMPLES_PER_READING 5
#define SAMPLE_GAP_MS 60
#define ECHO_TIMEOUT_US 30000UL  // ~5 m

#define TOPIC_DISTANCE "esp32/hcsr04/distance"
#define TOPIC_STATUS "esp32/hcsr04/status"
#define TOPIC_CMD "esp32/hcsr04/cmd"  // payload: interval in ms (100..60000)

#define NTP_SERVER "pool.ntp.org"
