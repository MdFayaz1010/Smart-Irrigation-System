# Smart Irrigation System (Automated Soil Moisture Control)

An embedded automated irrigation system built using an **Arduino Uno**, **Capacitive Soil Moisture Sensor**, **5V Single-Channel Relay**, **Submersible Water Pump**, **DHT11 Temp/Humidity Sensor**, **16x2 I2C LCD**, and a **Python CSV Telemetry Logger**.

## Key Features
- **Closed-Loop Hysteresis Control:** Turns the pump **ON** when soil moisture drops below `35%` and turns it **OFF** once moisture reaches `65%`, preventing rapid relay chatter.
- **Hardware Interrupt Manual Override:** Pressing the push button on `D3` (`INT1`) toggles manual watering mode instantaneously with software debouncing.
- **Dry-Run & Overflow Fail-Safe:** Automatically shuts off the pump and triggers a safety lockout if continuous watering exceeds `30 seconds`.
- **Real-Time Telemetry Logging:** Streams soil moisture, ambient temperature, humidity, and pump status over UART to `irrigation_telemetry.csv`.

## Bill of Materials (Components)
- Arduino Uno R3 (ATmega328P)
- Capacitive Soil Moisture Sensor v1.2 (corrosion-resistant)
- 5V Single-Channel Relay Module (Optocoupler isolated)
- Mini Submersible DC Water Pump (5V–9V) + 1N4007 Flyback Diode
- DHT11 Temperature & Humidity Sensor
- 16x2 LCD Display with I2C Backpack (`0x27`)
- Push Button (Manual Override), Green LED, Red LED, 220Ω Resistors (x2), 5V Active Buzzer

## Circuit & Pin Connections
![Circuit Diagram](hardware/circuit_diagram.png)

| Component | Module Pin | Arduino Uno Pin | Notes |
| :--- | :--- | :--- | :--- |
| **Soil Moisture Sensor** | AOUT | `A0` | Analog moisture voltage |
| **DHT11 Sensor** | DATA | `D2` | Ambient temperature & humidity |
| **Manual Override Button** | Signal | `D3` (`INT1`) | Configured with `INPUT_PULLUP` |
| **16x2 I2C LCD** | SDA / SCL | `A4` / `A5` | I2C display bus (`0x27`) |
| **5V Relay Module** | IN | `D7` | Active-LOW relay control |
| **Green LED / Red LED** | Anode (+) | `D5` / `D6` | Via 220Ω current-limiting resistors |
| **Active Buzzer** | Positive (+) | `D8` | Audio feedback & lockout alarm |

## Setup & Execution
1. **Firmware Setup:**
   - Open `firmware/smart_irrigation/smart_irrigation.ino` in **Arduino IDE 2**.
   - Install `LiquidCrystal_I2C` and `DHT sensor library` (by Adafruit) via Library Manager.
   - Upload the code to your **Arduino Uno**.
2. **Sensor Calibration (Optional):**
   - Check raw ADC values in Serial Monitor (`9600` baud) in dry air (`AIR_VALUE`) and submerged in water (`WATER_VALUE`) and update constants if needed.
3. **Run Telemetry Logger:**
   ```bash
   pip install pyserial
   python software/irrigation_logger.py
   ```
   *(Update `SERIAL_PORT` inside `irrigation_logger.py` to match your board's port, e.g., `COM3` or `/dev/ttyUSB0`.)*

## Testing & Verification Results
| Test ID | Scenario | Input / Condition | Expected Output | Result |
| :--- | :--- | :--- | :--- | :--- |
| **TC-01** | Dry Soil Trigger | Sensor in dry soil (`< 35%`) | Relay activates, Pump ON, Red LED ON, LCD updates | **PASS** |
| **TC-02** | Hysteresis Cutoff | Water added until moisture `>= 65%` | Relay deactivates, Pump OFF, Green LED ON | **PASS** |
| **TC-03** | Hardware Interrupt | Press manual override button (`D3`) | Mode switches `[AUT]` -> `[MAN]`, Pump forces ON | **PASS** |
| **TC-04** | Fail-Safe Timeout | Sensor kept out of soil > 30s while ON | Pump shuts off, `ERR: PUMP TIMEOUT` displayed | **PASS** |
| **TC-05** | Serial CSV Logging | Run `irrigation_logger.py` | Live telemetry rows appended to `irrigation_telemetry.csv` | **PASS** |

## Sample Logged Telemetry (`software/sample_irrigation_telemetry.csv`)
```csv
Timestamp,Raw ADC,Soil Moisture (%),Temp (C),Humidity (%),Pump State,Control Mode
2026-12-14 08:00:00,745,22,28.4,64.0,ON,AUTO
2026-12-14 08:00:08,610,51,28.4,64.0,ON,AUTO
2026-12-14 08:00:14,530,68,28.5,65.0,OFF,AUTO
2026-12-14 08:05:00,542,65,29.1,62.0,OFF,AUTO
```
