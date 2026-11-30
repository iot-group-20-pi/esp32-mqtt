# ESP32 + HC-SR04 → MQTT (Raspberry Pi broker)

Publishes ultrasonic distance to the Mosquitto broker described in `../raspberry/` (TLS + username/password, port 8883; no client certificates).

## Wiring
| HC-SR04 | ESP32 |
|---|---|
| VCC | 5V / VIN |
| GND | GND |
| TRIG | GPIO 5 |
| ECHO | GPIO 18 **through divider**: ECHO—1kΩ—GPIO18—2kΩ—GND |

## Setup
1. On the Pi, add a Mosquitto user: `sudo mosquitto_passwd /etc/mosquitto/passwd esp32` (adapt to your broker config). Check the actual broker settings in the current docs, as `../raspberry/mosquitto/README.md` is outdated.
2. `cp include/secrets.example.h include/secrets.h`; fill Wi-Fi, broker host, credentials.
3. Server verification: set `MQTT_VERIFY_SERVER 1` and paste the PEM of the root CA that signed the broker cert into `CA_CERT` (host must match the cert CN/SAN). Use `0` only for testing (encrypted but unverified).
4. Pins/intervals/topics: `include/config.h`.

## Build / flash / monitor
```sh
pio run -t upload && pio device monitor
```

## Topics
| Topic | Dir | Payload |
|---|---|---|
| `esp32/hcsr04/distance` | ESP→broker | `{"ts":"2025-01-01T00:00:00Z","distance_cm":42.3}` |
| `esp32/hcsr04/status` | ESP→broker (retained, LWT) | `online` / `offline` |
| `esp32/hcsr04/cmd` | broker→ESP | interval in ms, `100`–`60000` |

## Tests
1. **Unit (host, no hardware):** `pio test -e native`
2. **Broker sanity:** `mosquitto_sub -h <host> -p 8883 -t 'esp32/#' -u esp32 -P <pw> [--cafile ca.pem]`
3. **End-to-end (ESP32 running):** see env vars in `tools/e2e_test.py`, then `python tools/e2e_test.py`.
4. **Manual failure tests:** turn off Wi-Fi / stop mosquitto → serial shows backoff and reconnect; power off ESP → `status` becomes `offline` (LWT); block the sensor (<2 cm) or point at open air → "no valid reading", no publish.

## Troubleshooting
- `rc=-2` / TLS error text in serial: wrong host vs cert CN/SAN, expired cert, or clock not synced.
- `rc=5`: bad user/password / ACL.
- Distances always ~0/-1: ECHO divider or 5V supply missing.
- Server cert renewed with a different root/CA: update `CA_CERT`.
