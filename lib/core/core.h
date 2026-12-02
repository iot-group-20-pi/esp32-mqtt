// Hardware-independent logic (unit-testable on host).
#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define DIST_MIN_CM 2.0f
#define DIST_MAX_CM 400.0f

// Echo pulse width (us) -> cm. Returns -1 if timeout (0) or out of range.
float core_distance_cm(unsigned long echo_us);

// Median of n values (n>0). Does not modify input.
float core_median(const float *v, size_t n);

// Median of n values, but only if at least min_count of them lie within
// max_dev cm of that median (a real object gives consistent pings; noise does not).
// Returns -1 otherwise.
float core_consistent_median(const float *v, size_t n, size_t min_count, float max_dev);

// Train detection with hysteresis: becomes true when 0 < cm < on_cm,
// false again when cm > off_cm or the reading is invalid (cm < 0, nothing in range).
bool core_detect(bool prev, float cm, float on_cm, float off_cm);

// Debounced detection: state only changes after several readings in a row agree.
typedef struct {
  float on_cm, off_cm;  // hysteresis thresholds (see core_detect)
  uint8_t on_n;         // consecutive "near" readings needed to set detected
  uint8_t off_n;        // consecutive "far" readings needed to clear detected
  uint8_t miss_n;       // consecutive invalid readings (cm < 0) needed to clear
} core_debounce_cfg_t;

typedef struct {
  bool state;
  uint8_t on_count, off_count, miss_count;
} core_debounce_t;  // zero-initialize: starts as not detected

// Feed one reading (cm < 0 = no valid echo). Returns the debounced state.
// An invalid reading never sets detection and only clears it after miss_n in a row.
bool core_debounce_update(core_debounce_t *d, const core_debounce_cfg_t *cfg, float cm);

// Build train JSON payload (docs schema/train.md, timestamp in unix ns).
// Returns chars written (like snprintf), 0 on failure.
size_t core_build_train_payload(char *buf, size_t len, const char *device,
                                bool detected, uint64_t ts_ns);

// Parse interval command ("1500"). Returns ms, or 0 if invalid/out of 100..60000.
unsigned long core_parse_interval(const char *payload, size_t len);
