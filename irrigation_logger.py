import serial
import csv
import os
from datetime import datetime

# Update COM port (e.g., 'COM3' on Windows or '/dev/ttyUSB0' / '/dev/ttyACM0' on Linux/Mac)
SERIAL_PORT = 'COM3'
BAUD_RATE = 9600
CSV_FILE = 'irrigation_telemetry.csv'

def init_csv():
    if not os.path.exists(CSV_FILE):
        with open(CSV_FILE, mode='w', newline='') as f:
            writer = csv.writer(f)
            writer.writerow(['Timestamp', 'Raw ADC', 'Soil Moisture (%)', 'Temp (C)', 'Humidity (%)', 'Pump State', 'Control Mode'])

def main():
    init_csv()
    print(f"Logging Smart Irrigation telemetry from {SERIAL_PORT}...")
    try:
        ser = serial.Serial(SERIAL_PORT, BAUD_RATE, timeout=1)
        while True:
            if ser.in_waiting > 0:
                line = ser.readline().decode('utf-8', errors='ignore').strip()
                if line.startswith("DATA,"):
                    parts = line.split(',')
                    if len(parts) == 7:
                        _, raw_adc, moisture, temp, hum, pump, mode = parts
                        ts = datetime.now().strftime('%Y-%m-%d %H:%M:%S')
                        with open(CSV_FILE, mode='a', newline='') as f:
                            writer = csv.writer(f)
                            writer.writerow([ts, raw_adc, moisture, temp, hum, pump, mode])
                        print(f"[{ts}] Moisture: {moisture}% (ADC:{raw_adc}) | Temp: {temp}C | Pump: {pump} | Mode: {mode}")
                elif line:
                    print(f"[SYSTEM] {line}")
    except serial.SerialException as e:
        print(f"Serial Error: {e}. Check COM port and close Arduino Serial Monitor.")
    except KeyboardInterrupt:
        print("\nTelemetry logger stopped safely.")

if __name__ == "__main__":
    main()
