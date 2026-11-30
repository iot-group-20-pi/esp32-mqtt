#pragma once
void sensor_begin();
// Median distance in cm, or -1 if no valid sample.
float sensor_read_cm();
