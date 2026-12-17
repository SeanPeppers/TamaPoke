#!/usr/bin/env python3
"""Show what the board prints over USB: tools/touch_log.py (Ctrl-C to stop)."""

import glob

import serial

port = (glob.glob("/dev/cu.usbmodem*") + glob.glob("/dev/ttyACM*"))[0]
ser = serial.Serial(port, 115200, timeout=1)
print(f"listening on {port}... (Ctrl-C to stop)")
try:
    while True:
        line = ser.readline().decode(errors="replace").strip()
        if line:
            print(line)
except KeyboardInterrupt:
    pass
