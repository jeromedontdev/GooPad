#!/usr/bin/env python3
import serial
import time
import sys

try:
    ser = serial.Serial('COM32', 115200, timeout=0.1)
    print("Connected to COM32", flush=True)
    time.sleep(2)
    
    print("\n=== Boot Output ===\n", flush=True)
    
    for attempt in range(100):
        try:
            # Read all available data
            if ser.in_waiting:
                chunk = ser.read(ser.in_waiting)
                data = chunk.decode('utf-8', errors='ignore')
                print(data, end='', flush=True)
        except Exception as e:
            print(f"Error reading: {e}", flush=True)
        time.sleep(0.1)
    
    ser.close()
except Exception as e:
    print(f"Error: {e}", flush=True)
    sys.exit(1)
