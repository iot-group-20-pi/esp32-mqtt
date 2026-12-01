#pragma once

#define PIN_TRIG 5
#define PIN_ECHO 18  // via 1k/2k divider!

#define PUBLISH_INTERVAL_MS 1000
#define SAMPLES_PER_READING 5
#define SAMPLE_GAP_MS 60
#define ECHO_TIMEOUT_US 30000UL  // ~5 m

#define DEVICE_ID "esp32-1"

// Train detection (cm). Detected when distance < ON, cleared when > OFF.
#define DETECT_ON_CM 30.0f
#define DETECT_OFF_CM 40.0f
// Re-publish current state at least this often even without a change.
#define TRAIN_REFRESH_MS 60000UL

#define TOPIC_TRAIN "train"  // schema: docs/schema/train.md
#define TOPIC_STATUS "esp32/hcsr04/status"
#define TOPIC_CMD "esp32/hcsr04/cmd"  // payload: interval in ms (100..60000)

#define NTP_SERVER "pool.ntp.org"
