#include <Arduino.h>
#include <PubSubClient.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include "config.h"
#include "core.h"
#include "mqtt.h"
#include "secrets.h"

static WiFiClientSecure net;
static PubSubClient client(net);
static String clientId;
static unsigned long newInterval = 0;
static bool reconnected = false;
static unsigned long lastAttempt = 0;
static unsigned long backoff = 1000;

static void on_message(char *topic, byte *payload, unsigned int len) {
  unsigned long v = core_parse_interval((const char *)payload, len);
  Serial.printf("cmd %s -> %lu\n", topic, v);
  if (v) newInterval = v;
}

static void wifi_connect() {
  if (WiFi.status() == WL_CONNECTED) return;
  Serial.printf("WiFi connecting to %s\n", WIFI_SSID);
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  unsigned long t = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - t < 20000) delay(250);
  if (WiFi.status() == WL_CONNECTED)
    Serial.printf("WiFi ok, IP %s\n", WiFi.localIP().toString().c_str());
}

static void sync_time() {
  configTime(0, 0, NTP_SERVER);
  struct tm tm;
  if (!getLocalTime(&tm, 10000)) Serial.println("NTP sync failed");
}

void mqtt_begin() {
  clientId = "esp32-hcsr04-" + WiFi.macAddress();
  clientId.replace(":", "");
#if MQTT_VERIFY_SERVER
  net.setCACert(CA_CERT);
#else
  net.setInsecure();
#endif
  client.setServer(MQTT_HOST, MQTT_PORT);
  client.setCallback(on_message);
  wifi_connect();
  sync_time();
}

bool mqtt_loop() {
  if (WiFi.status() != WL_CONNECTED) {
    wifi_connect();
    if (WiFi.status() != WL_CONNECTED) return false;
  }
  if (!client.connected()) {
    if (millis() - lastAttempt < backoff && lastAttempt != 0) return false;
    lastAttempt = millis();
    time_t now = time(nullptr);
    if (now < 1700000000) sync_time();
    Serial.printf("MQTT connecting to %s:%d\n", MQTT_HOST, MQTT_PORT);
    if (client.connect(clientId.c_str(), MQTT_USERNAME, MQTT_PASSWORD,
                       TOPIC_STATUS, 1, true, "offline")) {
      Serial.println("MQTT connected");
      backoff = 1000;
      client.publish(TOPIC_STATUS, "online", true);
      client.subscribe(TOPIC_CMD);
      reconnected = true;
    } else {
      char err[100];
      net.lastError(err, sizeof(err));
      Serial.printf("MQTT failed rc=%d tls='%s'\n", client.state(), err);
      backoff = min(backoff * 2, 60000UL);
      return false;
    }
  }
  client.loop();
  return true;
}

bool mqtt_publish(const char *topic, const char *payload, bool retain) {
  return client.connected() && client.publish(topic, payload, retain);
}

unsigned long mqtt_take_interval() {
  unsigned long v = newInterval;
  newInterval = 0;
  return v;
}

bool mqtt_take_reconnected() {
  bool v = reconnected;
  reconnected = false;
  return v;
}
