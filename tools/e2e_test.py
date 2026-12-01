#!/usr/bin/env python3
"""End-to-end check: run with ESP32 powered on; verifies messages arrive.

  pip install paho-mqtt
  MQTT_HOSTNAME=mqtt.server MQTT_USERNAME=u MQTT_PASSWORD=p \
  [MQTT_CACERTS=path/to/ca.pem]   # omit to use system trust store
  python tools/e2e_test.py

Checks: status=online and valid train payloads, then asks you to put an
object in front of the sensor and remove it, expecting detected true -> false.
Exit code 0 = pass.
"""
import json, os, sys, time
import paho.mqtt.client as mqtt

E = os.environ
TOP_D, TOP_S = "train", "esp32/hcsr04/status"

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

def valid(p):
    try:
        d = json.loads(p)
        return (set(d) == {"device", "detected", "timestamp"}
                and isinstance(d["detected"], bool)
                and isinstance(d["timestamp"], int)
                and abs(d["timestamp"] / 1e9 - time.time()) < 300)
    except Exception:
        return False

time.sleep(5)
check("status online", "online" in status, str(status))
bad = [p for _, p in msgs if not valid(p)]
check("payloads valid", not bad, str(bad))

for want in (True, False):
    print(f"--> {'PLACE an object close to' if want else 'REMOVE the object from'} the sensor (30 s)")
    msgs.clear()
    end, got = time.time() + 30, None
    while time.time() < end and got is None:
        for _, p in list(msgs):
            if valid(p) and json.loads(p)["detected"] is want:
                got = p
        time.sleep(0.2)
    check(f"detected={want}", got is not None, got or "")

c.loop_stop()
sys.exit(1 if fails else 0)
