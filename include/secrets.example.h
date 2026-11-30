// Copy to include/secrets.h (git-ignored) and fill in.
#pragma once

#define WIFI_SSID "your-ssid"
#define WIFI_PASSWORD "your-password"

// Must match the broker certificate CN/SAN when MQTT_VERIFY_SERVER=1.
#define MQTT_HOST "mqtt.server"
#define MQTT_PORT 8883
#define MQTT_USERNAME "esp32"
#define MQTT_PASSWORD "password"

// Server verification (no client certificate / mTLS).
//  1 = verify broker cert against CA_CERT below. Use the PEM of whichever root
//      signed the broker cert (e.g. ISRG Root X1 for Let's Encrypt, or your own CA).
//  0 = encrypt but DO NOT verify the server (testing only).
#define MQTT_VERIFY_SERVER 1

static const char CA_CERT[] = R"EOF(
-----BEGIN CERTIFICATE-----
...
-----END CERTIFICATE-----
)EOF";
