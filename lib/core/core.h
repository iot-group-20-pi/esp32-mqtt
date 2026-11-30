// Hardware-independent logic (unit-testable on host).
#pragma once
#include <stddef.h>

#define DIST_MIN_CM 2.0f
#define DIST_MAX_CM 400.0f

// Echo pulse width (us) -> cm. Returns -1 if timeout (0) or out of range.
float core_distance_cm(unsigned long echo_us);

// Median of n values (n>0). Does not modify input.
float core_median(const float *v, size_t n);

// Build JSON payload. Returns chars written (like snprintf), 0 on failure.
size_t core_build_payload(char *buf, size_t len, const char *iso_ts, float cm);

// Parse interval command ("1500"). Returns ms, or 0 if invalid/out of 100..60000.
unsigned long core_parse_interval(const char *payload, size_t len);
