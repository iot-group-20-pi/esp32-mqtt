# Plan: ESP32 + HC-SR04 → Raspberry Pi MQTT broker

## Broker facts (from `../raspberry/`)
- Mosquitto, host `MQTT_HOSTNAME` (default `mqtt.server`), port **8883** (TLS 1.2).
- ~~mTLS~~ (outdated README): no client certificates; TLS server verification only (optional CA).
- Username/password auth (`MQTT_USERNAME`/`MQTT_PASSWORD`).
- Pi publishes to topic `detection`; `mqtt_subscribe.py` subscribes to `#`, so any ESP32 topic will be visible.
- Client uses MQTT v5; broker should also accept v3.1.1 (ESP-IDF default).

## Hardware
| HC-SR04 | ESP32 |
|---|---|
| VCC | 5V (VIN) |
| GND | GND |
| TRIG | GPIO 5 (3.3V output is OK) |
| ECHO | GPIO 18 **via voltage divider** (1kΩ + 2kΩ → ~3.3V). ECHO outputs 5V; ESP32 is not 5V tolerant |

(Alternative: HC-SR04P / 3.3V variant, no divider needed.)

## Steps
1. **Toolchain**: choose framework — Arduino (PlatformIO, `PubSubClient` or `esp-mqtt`) or ESP-IDF (`esp-mqtt`, native TLS). Recommended: PlatformIO + Arduino with `WiFiClientSecure` + `PubSubClient` (or ESP-IDF if MQTT v5 is required).
2. **Network prerequisites**: ESP32 and Pi on same network (or reachable via Tailscale/LAN); make sure `mqtt.server` resolves from ESP32 (use Pi IP / mDNS if no DNS). Check the broker cert SAN/CN matches the host used, or TLS verification fails.
3. **Credentials**: issue a **separate ESP32 client cert** with `openssl` (per `mosquitto/README.md`). Generate the key *without* a passphrase (`openssl genrsa -out esp32.key 2048`) since the ESP32 can't prompt; or strip it with `openssl rsa`. Note certs in the README expire after 15 days — use longer validity (e.g. 365) for the device. Create a dedicated Mosquitto user (`mosquitto_passwd`) for the ESP32.
4. **Config in firmware**: `secrets.h` (git-ignored) with Wi-Fi SSID/password, broker host, port 8883, user/pass, and CA/client cert/key as PEM strings. Add `secrets.h` to `.gitignore`; commit a `secrets.example.h`.
5. **Sensor driver**:
   - 10 µs pulse on TRIG, measure ECHO high time with `pulseIn(ECHO, HIGH, 30000)` (30 ms timeout ≈ 5 m).
   - `distance_cm = duration_us * 0.0343 / 2`.
   - Take median of ~5 samples, 60 ms apart; discard 0 (timeout) and out-of-range (<2 cm, >400 cm).
6. **MQTT client**:
   - `WiFiClientSecure.setCACert/setCertificate/setPrivateKey`; sync time via NTP (`configTime`) so cert validity checks pass.
   - Client ID unique (e.g. `esp32-hcsr04-<MAC>`).
   - Reconnect loop with backoff for Wi-Fi and MQTT; LWT on `esp32/hcsr04/status` = `offline` (retained), publish `online` on connect.
7. **Topics/payload** (matching Pi's plain string style but JSON for parsing):
   - `esp32/hcsr04/distance` → `{"ts":"<ISO8601>","distance_cm":42.3}` QoS 0/1, publish every 1 s (configurable).
   - Optional: subscribe `esp32/hcsr04/cmd` for interval changes.
8. **Bring-up & test**:
   1. Serial-print distances; verify against a ruler.
   2. Test broker from laptop with `mosquitto_pub/sub` using the new cert (commands in `../raspberry/mosquitto/README.md`).
   3. Flash MQTT firmware; on Pi run `uv run src/mqtt_subscribe.py` (or `mosquitto_sub -t 'esp32/#' ...`) and confirm messages.
   4. Failure tests: unplug Wi-Fi, stop broker, bad cert; verify reconnect and LWT.
9. **Integration (optional)**: have the Pi app subscribe to `esp32/hcsr04/distance` (add `on_message` handler) to combine with YOLO detections, e.g. trigger detection only when distance < threshold.
10. **Docs**: README in this repo with wiring, flashing, cert generation, and topic list.

## Risks / notes
- ECHO 5V → ESP32 damage without divider.
- TLS needs correct clock (NTP) and enough heap (~40 KB); TLS handshake takes a few seconds.
- Cert expiry (15 days in the example) will silently break the device; plan renewal.
- Pi's `mqtt_publish` payload is not JSON; keep topics separate to avoid consumers confusing formats.

## Proposed file layout
```
esp32-mqtt/
  platformio.ini
  src/main.cpp          # setup/loop, publish
  src/sensor.{h,cpp}    # HC-SR04 driver
  src/mqtt.{h,cpp}      # TLS + reconnect
  include/secrets.example.h
  .gitignore            # secrets.h, *.key
  README.md
```
