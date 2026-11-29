#!/usr/bin/env python3
"""Print lightsensed samples from the USB serial port.

Usage: read_samples.py [port]   (default: first /dev/cu.usbmodem*)
Needs pyserial (it ships in the ESP-IDF python env).
Lines not starting with '{' (ESP_LOG output) are ignored.
"""
import glob, json, sys
import serial

port = sys.argv[1] if len(sys.argv) > 1 else (glob.glob("/dev/cu.usbmodem*") or [None])[0]
if not port:
    sys.exit("no /dev/cu.usbmodem* found")
with serial.Serial(port, 115200, timeout=1) as s:
    while True:
        line = s.readline().decode("utf-8", "replace").strip()
        if not line.startswith("{"):
            continue
        try:
            m = json.loads(line)
        except ValueError:
            continue
        if m.get("type") == "sample":
            print(f'{m["t"]/1000:8.1f}s  {m["lux"]:9.2f} lux  {m["cct"]:6.0f} K  '
                  f'rgbc=({m["r"]},{m["g"]},{m["b"]},{m["c"]})  {m["gain"]}x {m["it"]}ms')
        else:
            print(line)
