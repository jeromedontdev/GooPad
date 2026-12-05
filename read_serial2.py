#!/usr/bin/env python3
import serial
import time

ser = serial.Serial('COM32', 115200, timeout=1)
print("Waiting for boot output...", flush=True)
time.sleep(3)

data = ""
for i in range(100):
    try:
        chunk = ser.read(256)
        if chunk:
            data += chunk.decode('utf-8', errors='ignore')
            print(f"Read chunk {i}: {len(chunk)} bytes", flush=True)
    except Exception as e:
        print(f"Error: {e}", flush=True)
    time.sleep(0.1)

if data:
    print("\n=== Received Output ===")
    print(data)
else:
    print("No data received")

ser.close()
