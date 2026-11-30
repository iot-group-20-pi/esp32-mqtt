#!/usr/bin/env python3
"""End-to-end check: run with ESP32 powered on; verifies messages arrive.

  pip install paho-mqtt
  MQTT_HOSTNAME=mqtt.server MQTT_USERNAME=u MQTT_PASSWORD=p \
  [MQTT_CACERTS=path/to/ca.pem]   # omit to use system trust store
  python tools/e2e_test.py

Checks: status=online, >=3 distance messages with valid JSON/range,
and that the interval command (cmd topic) changes the publish rate.
Exit code 0 = pass.
"""
import json, os, sys, time
import paho.mqtt.client as mqtt

E = os.environ
TOP_D, TOP_S, TOP_C = "esp32/hcsr04/distance", "esp32/hcsr04/status", "esp32/hcsr04/cmd"

msgs, status = [], []

def on_connect(c, u, f, rc, p=None):
    if rc != 0:
        sys.exit(f"FAIL connect rc={rc}")
    c.subscribe([(TOP_D, 0), (TOP_S, 0)])

def on_message(c, u, m):
    if m.topic == TOP_S:
        status.append(m.payload.decode())
    else:
        msgs.append((time.time(), m.payload.decode()))

c = mqtt.Client(mqtt.CallbackAPIVersion.VERSION2, client_id="e2e-test")
c.tls_set(ca_certs=E.get("MQTT_CACERTS"))  # None -> system CAs
c.username_pw_set(E["MQTT_USERNAME"], E["MQTT_PASSWORD"])
c.on_connect, c.on_message = on_connect, on_message
c.connect(E["MQTT_HOSTNAME"], int(E.get("MQTT_PORT", 8883)))
c.loop_start()

fails = []
def check(name, ok, info=""):
    print(("PASS" if ok else "FAIL"), name, info)
    if not ok: fails.append(name)

time.sleep(8)
check("status online", "online" in status, str(status))
check(">=3 distance msgs", len(msgs) >= 3, f"got {len(msgs)}")
for _, p in msgs:
    try:
        d = json.loads(p)
        ok = 2 <= d["distance_cm"] <= 400 and d["ts"].endswith("Z")
    except Exception:
        ok = False
    if not ok:
        check("payload valid", False, p); break
else:
    check("payload valid", True)

# interval command: 3000 ms -> expect ~2s gap > default 1s (+ read time)
c.publish(TOP_C, "3000", qos=1).wait_for_publish()
time.sleep(3); msgs.clear(); time.sleep(10)
ts = [t for t, _ in msgs]
gaps = [b - a for a, b in zip(ts, ts[1:])]
check("interval cmd applied", bool(gaps) and min(gaps) > 2.5, f"gaps={gaps}")
c.publish(TOP_C, "1000", qos=1).wait_for_publish()  # restore
c.loop_stop()
sys.exit(1 if fails else 0)
