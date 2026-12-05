#!/usr/bin/env python3
import serial
import time
import sys

for port in ['COM5', 'COM32']:
    try:
        ser = serial.Serial(port, 115200, timeout=0.1)
        print(f"Testing {port}...", flush=True)
        time.sleep(2)
        
        for attempt in range(50):
            try:
                if ser.in_waiting:
                    chunk = ser.read(ser.in_waiting)
                    data = chunk.decode('utf-8', errors='ignore')
                    if data:
                        print(f"Found output on {port}:")
                        print(data, end='', flush=True)
            except Exception as e:
                pass
            time.sleep(0.1)
        
        ser.close()
    except Exception as e:
        print(f"Cannot open {port}: {e}", flush=True)

print("\nDone testing all ports", flush=True)
