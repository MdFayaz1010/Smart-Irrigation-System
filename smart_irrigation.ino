#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <DHT.h>

// Pin Definitions
#define SOIL_PIN A0
#define DHT_PIN 2
#define DHT_TYPE DHT11
#define RELAY_PIN 7
#define MODE_BTN_PIN 3      // Hardware Interrupt Pin (INT1)
#define GREEN_LED 5         // Soil Moist / Pump OFF
#define RED_LED 6           // Soil Dry / Pump ON
#define BUZZER 8

// Moisture Calibration Thresholds (Adjust based on sensor calibration)
const int AIR_VALUE = 850;      // Raw ADC value in dry air (0% moisture)
const int WATER_VALUE = 380;    // Raw ADC value in pure water (100% moisture)
const int DRY_THRESHOLD = 35;   // Turn pump ON below 35% moisture
const int WET_THRESHOLD = 65;   // Turn pump OFF above 65% moisture (Hysteresis)

// Safety Fail-safe Timer
const unsigned long MAX_PUMP_RUNTIME = 30000UL; // 30 seconds max continuous watering
unsigned long pumpStartTime = 0;

// Interrupt-driven Mode Toggle (Auto vs Manual Override)
volatile bool manualOverride = false;
volatile unsigned long lastInterruptTime = 0;

// Initialize Peripherals
LiquidCrystal_I2C lcd(0x27, 16, 2); // Use 0x3F if 0x27 does not display
DHT dht(DHT_PIN, DHT_TYPE);

bool pumpState = false;
bool safetyLockout = false;

void handleModeButton() {
  unsigned long currentTime = millis();
  if (currentTime - lastInterruptTime > 250) { // 250ms debounce
    manualOverride = !manualOverride;
    lastInterruptTime = currentTime;
  }
}

void setup() {
  Serial.begin(9600);

  pinMode(SOIL_PIN, INPUT);
  pinMode(RELAY_PIN, OUTPUT);
  pinMode(GREEN_LED, OUTPUT);
  pinMode(RED_LED, OUTPUT);
  pinMode(BUZZER, OUTPUT);
  pinMode(MODE_BTN_PIN, INPUT_PULLUP);

  // Active-LOW relay initialization (HIGH = Relay OFF)
  digitalWrite(RELAY_PIN, HIGH);

  // Attach External Interrupt on D3
  attachInterrupt(digitalPinToInterrupt(MODE_BTN_PIN), handleModeButton, FALLING);

  // Initialize LCD & DHT
  lcd.init();
  lcd.backlight();
  dht.begin();

  lcd.setCursor(0, 0);
  lcd.print("Smart Irrigation");
  lcd.setCursor(0, 1);
  lcd.print("Initializing...");
  Serial.println("STATUS: Smart Irrigation System Ready");
  delay(1500);
  lcd.clear();
}

void loop() {
  // 1. Read Soil Moisture & Map to Percentage
  int rawSoil = analogRead(SOIL_PIN);
  int moisturePercent = map(rawSoil, AIR_VALUE, WATER_VALUE, 0, 100);
  moisturePercent = constrain(moisturePercent, 0, 100);

  // 2. Read Ambient Temperature & Humidity
  float temp = dht.readTemperature();
  float hum = dht.readHumidity();
  if (isnan(temp)) temp = 0.0;
  if (isnan(hum)) hum = 0.0;

  // 3. Serial Command Override ('P' toggles manual mode, 'R' resets lockout)
  if (Serial.available() > 0) {
    char cmd = Serial.read();
    if (cmd == 'M' || cmd == 'm') manualOverride = !manualOverride;
    if (cmd == 'R' || cmd == 'r') {
      safetyLockout = false;
      Serial.println("STATUS: Safety lockout reset");
    }
  }

  // 4. Irrigation Control Logic with Hysteresis & Fail-Safe
  if (safetyLockout) {
    setPump(false);
  } else if (manualOverride) {
    setPump(true);
  } else {
    if (!pumpState && moisturePercent < DRY_THRESHOLD) {
      setPump(true);
      pumpStartTime = millis();
    } else if (pumpState && moisturePercent >= WET_THRESHOLD) {
      setPump(false);
    }
  }

  // 5. Check Fail-safe Max Runtime (prevents tank overflow if sensor dislodges)
  if (pumpState && !manualOverride && (millis() - pumpStartTime > MAX_PUMP_RUNTIME)) {
    setPump(false);
    safetyLockout = true;
    tone(BUZZER, 1000, 800);
    Serial.println("ALERT: Pump max runtime exceeded! Safety lockout engaged.");
  }

  // 6. Update 16x2 LCD
  updateLCD(moisturePercent, temp, hum);

  // 7. Stream Telemetry to Serial Logger
  // Format: DATA,<RawADC>,<Moisture%>,<TempC>,<Humidity%>,<PumpState>,<Mode>
  Serial.print("DATA,");
  Serial.print(rawSoil);
  Serial.print(",");
  Serial.print(moisturePercent);
  Serial.print(",");
  Serial.print(temp, 1);
  Serial.print(",");
  Serial.print(hum, 1);
  Serial.print(",");
  Serial.print(pumpState ? "ON" : "OFF");
  Serial.print(",");
  Serial.println(safetyLockout ? "LOCKOUT" : (manualOverride ? "MANUAL" : "AUTO"));

  delay(2000);
}

void setPump(bool state) {
  if (state && !pumpState) {
    digitalWrite(RELAY_PIN, LOW); // Active-LOW Relay ON
    digitalWrite(RED_LED, HIGH);
    digitalWrite(GREEN_LED, LOW);
    tone(BUZZER, 2000, 120);
    pumpState = true;
  } else if (!state && pumpState) {
    digitalWrite(RELAY_PIN, HIGH); // Active-LOW Relay OFF
    digitalWrite(RED_LED, LOW);
    digitalWrite(GREEN_LED, HIGH);
    pumpState = false;
  } else if (!state) {
    digitalWrite(RELAY_PIN, HIGH);
    digitalWrite(RED_LED, LOW);
    digitalWrite(GREEN_LED, HIGH);
  }
}

void updateLCD(int moisture, float temp, float hum) {
  lcd.setCursor(0, 0);
  lcd.print("Moist:");
  lcd.print(moisture);
  lcd.print("% ");
  lcd.print("T:");
  lcd.print((int)temp);
  lcd.print("C   ");

  lcd.setCursor(0, 1);
  if (safetyLockout) {
    lcd.print("ERR: PUMP TIMEOUT");
  } else {
    lcd.print("Pump:");
    lcd.print(pumpState ? "ON " : "OFF");
    lcd.print(" [");
    lcd.print(manualOverride ? "MAN" : "AUT");
    lcd.print("] ");
  }
}
