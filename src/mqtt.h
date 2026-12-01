#pragma once
#include <stddef.h>
void mqtt_begin();
// Call often; handles Wi-Fi/MQTT reconnect. Returns true if connected.
bool mqtt_loop();
bool mqtt_publish(const char *topic, const char *payload, bool retain = false);
// Interval set via cmd topic (0 = no change pending).
unsigned long mqtt_take_interval();
// True once after each successful (re)connect.
bool mqtt_take_reconnected();
