#pragma once

#define PIN_TRIG 5
#define PIN_ECHO 18  // via 1k/2k divider!

#define PUBLISH_INTERVAL_MS 250  // one reading every 250 ms
#define SAMPLES_PER_READING 5
#define SAMPLE_GAP_MS 40  // 5 pings ~200 ms; keep >= ~30 so old echoes die out
#define ECHO_TIMEOUT_US 30000UL  // ~5 m

#define DEVICE_ID "esp32-1"

// Train detection (cm). Detected when distance < ON, cleared when > OFF.
#define DETECT_ON_CM 10.0f
#define DETECT_OFF_CM 15.0f
// Debounce, counted in readings (one reading per PUBLISH_INTERVAL_MS).
#define DETECT_ON_READINGS 3    // near this many times in a row -> detected
#define DETECT_OFF_READINGS 3   // far this many times in a row -> cleared
#define DETECT_MISS_READINGS 5  // no echo this many times in a row -> cleared
// A reading needs at least this many valid pings (of SAMPLES_PER_READING).
#define MIN_VALID_SAMPLES 3
// ...and those pings must agree within this many cm (noise pulses are random).
#define MAX_SAMPLE_SPREAD_CM 3.0f
// Re-publish current state at least this often even without a change.
#define TRAIN_REFRESH_MS 60000UL

#define TOPIC_TRAIN "train"  // schema: docs/schema/train.md
#define TOPIC_STATUS "esp32/hcsr04/status"
#define TOPIC_CMD "esp32/hcsr04/cmd"  // payload: interval in ms (100..60000)

#define NTP_SERVER "pool.ntp.org"
