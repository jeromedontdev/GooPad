#!/usr/bin/env python3
import serial
import time
import sys

try:
    ser = serial.Serial('COM32', 115200, timeout=5)
    print("Connected to COM32", flush=True)
    time.sleep(2)
    
    print("\n=== Boot Output ===\n", flush=True)
    start_time = time.time()
    output = ""
    
    while time.time() - start_time < 30:  # Read for 30 seconds
        try:
            line = ser.readline().decode('utf-8', errors='ignore')
            if line:
                print(line.rstrip(), flush=True)
                output += line
        except KeyboardInterrupt:
            break
        except Exception as e:
            print(f"Error reading: {e}", flush=True)
            break
    
    if not output:
        print("No output received", flush=True)
    
    ser.close()
except Exception as e:
    print(f"Error: {e}", flush=True)
    sys.exit(1)
