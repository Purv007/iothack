// ============================================================================
//  GRAINAGE SYSTEM — ESP32 Grain Spoilage Monitoring Firmware
//  Sensors: DHT22, MQ-135, MQ-9, FSR, Load Cell, Moisture, Flame, Vibration
//  Actuators: Red LED, Green LED, Buzzer, Relay (DC Fan)
//  Output: JSON via HTTP POST to Node.js backend + LCD 16x2 display
// ============================================================================

#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <DHT.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// ========================== PIN CONFIGURATION ================================

// Sensor Pins (Analog — ADC1 only, safe with WiFi)
#define DHTPIN        15
#define MQ135_PIN     34
#define MQ9_PIN       35
#define FSR_PIN       32
#define LOADCELL_PIN  33
#define MOISTURE_PIN  36   // VP pin — ADC1, avoids ADC2/WiFi conflict

// Sensor Pins (Digital)
#define VIBRATION_PIN 25
#define FLAME_PIN     26

// Actuator Pins
#define RED_LED       14
#define GREEN_LED     12
#define BUZZER        27
#define RELAY_PIN     13   // Controls DC ventilation fan via relay

// ========================== THRESHOLD CONFIG =================================
// All thresholds are centralized here for easy tuning.

// Temperature (°C)
#define TEMP_WARN       25.0
#define TEMP_CRITICAL   35.0
#define TEMP_FAN        30.0

// Humidity (%)
#define HUM_WARN        60.0
#define HUM_CRITICAL    75.0
#define HUM_FAN         65.0

// Air Quality — MQ-135 (0–1000 index)
#define MQ135_WARN      300
#define MQ135_CRITICAL  600
#define MQ135_FAN       400

// Combustible Gas — MQ-9 (0–1000 index)
#define MQ9_WARN        300
#define MQ9_CRITICAL    600
#define MQ9_FAN         400

// Moisture (0–100 %)
#define MOIST_WARN      60
#define MOIST_CRITICAL  80
#define MOIST_FAN       70

// Force / Weight
#define FORCE_WARN      80    // Newtons
#define WEIGHT_LOW_WARN 20    // Kg — warns if grain level drops below this

// Minimum warnings needed to trigger WARNING status
#define WARNING_THRESHOLD 2

// ========================== SYSTEM STATUS ENUM ===============================

enum SystemStatus {
  STATUS_SAFE,
  STATUS_WARNING,
  STATUS_CRITICAL
};

const char* statusToString(SystemStatus s) {
  switch (s) {
    case STATUS_CRITICAL: return "CRITICAL";
    case STATUS_WARNING:  return "WARNING";
    default:              return "SAFE";
  }
}

// ========================== LCD 16x2 CONFIGURATION ===========================

#define LCD_ADDR  0x27
#define LCD_COLS  16
#define LCD_ROWS  2
LiquidCrystal_I2C lcd(LCD_ADDR, LCD_COLS, LCD_ROWS);

int lcdPage = 0;
unsigned long lastPageSwitch = 0;
const unsigned long LCD_PAGE_INTERVAL = 2500;  // ms between page rotations

// ========================== DHT SENSOR =======================================

#define DHTTYPE DHT22
DHT dht(DHTPIN, DHTTYPE);

// ========================== NETWORK CONFIG ===================================

const char* WIFI_SSID     = "Wokwi-GUEST";
const char* WIFI_PASSWORD = "";
const char* SERVER_URL    = "http://host.wokwi.internal:4000/api/data";

// ========================== TIMING ===========================================

const unsigned long LOOP_INTERVAL = 2000;
unsigned int dhtFailCount = 0;

// ========================== UTILITY FUNCTIONS ================================

/**
 * Reads an analog pin multiple times and returns the average.
 * @param pin     GPIO pin number
 * @param samples Number of samples to average (default 10)
 */
int readStableAnalog(int pin, int samples = 10) {
  long total = 0;
  for (int i = 0; i < samples; i++) {
    total += analogRead(pin);
    delay(5);
  }
  return (int)(total / samples);
}

/**
 * Ensures WiFi stays connected. Attempts reconnection if dropped.
 */
bool ensureWiFi() {
  if (WiFi.status() == WL_CONNECTED) return true;

  Serial.println("[WIFI] Connection lost. Reconnecting...");
  WiFi.disconnect();
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 20) {
    delay(500);
    Serial.print(".");
    attempts++;
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\n[WIFI] Reconnected successfully.");
    return true;
  } else {
    Serial.println("\n[WIFI] Reconnection failed. Will retry next loop.");
    return false;
  }
}

// ========================== LCD DISPLAY ======================================

void updateLCD(float temp, float hum, int mq135, int mq9, int moisture,
               int force, int weight, bool flame, bool vibration,
               SystemStatus status, bool fanOn) {

  if (millis() - lastPageSwitch > LCD_PAGE_INTERVAL) {
    lcdPage = (lcdPage + 1) % 4;
    lastPageSwitch = millis();
  }

  lcd.clear();

  switch (lcdPage) {
    case 0:  // Temperature & Humidity
      lcd.setCursor(0, 0);
      lcd.printf("Temp: %.1f C", temp);
      lcd.setCursor(0, 1);
      lcd.printf("Hum:  %.1f %%", hum);
      break;

    case 1:  // Gas sensors
      lcd.setCursor(0, 0);
      lcd.printf("MQ135: %d", mq135);
      lcd.setCursor(0, 1);
      lcd.printf("MQ9  : %d", mq9);
      break;

    case 2:  // Physical readings
      lcd.setCursor(0, 0);
      lcd.printf("Moist:%d F:%dN", moisture, force);
      lcd.setCursor(0, 1);
      lcd.printf("Wt:%dKg", weight);
      if (flame) lcd.print(" FIRE!");
      break;

    case 3:  // System status overview
      lcd.setCursor(0, 0);
      lcd.printf("Fan:%s  %s", fanOn ? "ON" : "OFF", statusToString(status));
      lcd.setCursor(0, 1);
      lcd.printf("Vib:%s Flm:%s", vibration ? "Y" : "N", flame ? "Y" : "N");
      break;
  }
}

// ========================== SETUP ============================================

void setup() {
  Serial.begin(115200);
  Serial.println("\n[BOOT] Grainage System v2.2 starting...");

  // Initialize DHT sensor
  dht.begin();

  // Configure digital input pins
  pinMode(VIBRATION_PIN, INPUT_PULLUP);
  pinMode(FLAME_PIN,     INPUT_PULLDOWN);

  // Configure actuator output pins
  pinMode(RED_LED,   OUTPUT);
  pinMode(GREEN_LED, OUTPUT);
  pinMode(BUZZER,    OUTPUT);
  pinMode(RELAY_PIN, OUTPUT);

  // Ensure all actuators start in safe state
  digitalWrite(RED_LED,   LOW);
  digitalWrite(GREEN_LED, HIGH);
  digitalWrite(BUZZER,    LOW);
  digitalWrite(RELAY_PIN, LOW);

  // Initialize LCD display
  Wire.begin(21, 22);
  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("GRAINAGE v2.2");
  lcd.setCursor(0, 1);
  lcd.print("Booting...");
  Serial.println("[LCD] Display initialized.");

  // Connect to WiFi
  Serial.printf("[WIFI] Connecting to %s", WIFI_SSID);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 40) {
    delay(500);
    Serial.print(".");
    attempts++;
  }
  if (WiFi.status() == WL_CONNECTED) {
    Serial.printf("\n[WIFI] Connected! IP: %s\n", WiFi.localIP().toString().c_str());
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("WiFi Connected!");
    lcd.setCursor(0, 1);
    lcd.print(WiFi.localIP());
    delay(1500);
  } else {
    Serial.println("\n[WIFI] Initial connection failed.");
  }

  Serial.println("[BOOT] Setup complete. Entering monitoring loop.\n");
}

// ========================== MAIN LOOP ========================================

void loop() {
  // ---- WiFi Health Check ----
  bool isOnline = ensureWiFi();

  // ---- Read DHT22 (Temperature & Humidity) ----
  float temp = dht.readTemperature();
  float hum  = dht.readHumidity();

  if (isnan(temp) || isnan(hum)) {
    dhtFailCount++;
    Serial.printf("[DHT] Read failed (attempt %d). Skipping cycle.\n", dhtFailCount);
    delay(LOOP_INTERVAL);
    return;
  }
  dhtFailCount = 0;

  // ---- Read Analog Sensors ----
  int mq135    = map(readStableAnalog(MQ135_PIN),    0, 4095, 0, 1000);
  int mq9      = map(readStableAnalog(MQ9_PIN),      0, 4095, 0, 1000);
  int force    = map(readStableAnalog(FSR_PIN),       0, 4095, 0, 100);
  int weight   = map(readStableAnalog(LOADCELL_PIN),  0, 4095, 0, 100);
  int moisture = map(readStableAnalog(MOISTURE_PIN, 20), 0, 4095, 0, 100);

  // ---- Read Digital Sensors ----
  bool vibration = (digitalRead(VIBRATION_PIN) == LOW);
  bool flame     = (digitalRead(FLAME_PIN) == HIGH);

  // ---- Evaluate Thresholds ----
  int warnings = 0;
  bool isCritical = false;

  if (temp > TEMP_CRITICAL)       isCritical = true;
  else if (temp >= TEMP_WARN)     warnings++;

  if (hum > HUM_CRITICAL)        isCritical = true;
  else if (hum >= HUM_WARN)      warnings++;

  if (mq135 > MQ135_CRITICAL)    isCritical = true;
  else if (mq135 > MQ135_WARN)   warnings++;

  if (mq9 > MQ9_CRITICAL)        isCritical = true;
  else if (mq9 > MQ9_WARN)       warnings++;

  if (moisture > MOIST_CRITICAL)  isCritical = true;
  else if (moisture > MOIST_WARN) warnings++;

  if (flame)     isCritical = true;
  if (vibration) warnings++;

  if (force > FORCE_WARN)         warnings++;
  if (weight < WEIGHT_LOW_WARN)   warnings++;

  // ---- Determine System Status ----
  SystemStatus status;
  if (isCritical)                        status = STATUS_CRITICAL;
  else if (warnings > WARNING_THRESHOLD) status = STATUS_WARNING;
  else                                   status = STATUS_SAFE;

  // ---- Fan Control (Relay) ----
  bool fanOn = (isCritical
    || temp     > TEMP_FAN
    || hum      > HUM_FAN
    || mq135    > MQ135_FAN
    || mq9      > MQ9_FAN
    || moisture > MOIST_FAN);
  digitalWrite(RELAY_PIN, fanOn ? HIGH : LOW);

  // ---- LED & Buzzer Control ----
  switch (status) {
    case STATUS_CRITICAL:
      digitalWrite(RED_LED,   HIGH);
      digitalWrite(GREEN_LED, LOW);
      digitalWrite(BUZZER,    HIGH);
      break;
    case STATUS_WARNING:
      digitalWrite(RED_LED,   HIGH);
      digitalWrite(GREEN_LED, HIGH);
      digitalWrite(BUZZER,    LOW);
      break;
    default:
      digitalWrite(RED_LED,   LOW);
      digitalWrite(GREEN_LED, HIGH);
      digitalWrite(BUZZER,    LOW);
      break;
  }

  // ---- Update LCD Display ----
  updateLCD(temp, hum, mq135, mq9, moisture, force, weight,
            flame, vibration, status, fanOn);

  // ---- Serial Diagnostics ----
  Serial.printf("[DATA] T:%.1f H:%.1f MQ135:%d MQ9:%d Moist:%d "
                "Force:%d Wt:%d Flame:%d Vib:%d Fan:%d -> %s\n",
                temp, hum, mq135, mq9, moisture,
                force, weight, flame, vibration, fanOn,
                statusToString(status));

  // ---- Build & Send JSON Payload ----
  if (isOnline) {
    JsonDocument doc;
    doc["temperature"] = temp;
    doc["humidity"]    = hum;
    doc["mq135"]       = mq135;
    doc["mq9"]         = mq9;
    doc["moisture"]    = moisture;
    doc["force"]       = force;
    doc["weight"]      = weight;
    doc["flame"]       = flame;
    doc["vibration"]   = vibration;
    doc["fan"]         = fanOn;
    doc["status"]      = statusToString(status);

    String payload;
    serializeJson(doc, payload);

    HTTPClient http;
    http.begin(SERVER_URL);
    http.addHeader("Content-Type", "application/json");
    int httpCode = http.POST(payload);

    if (httpCode > 0) {
      Serial.printf("[HTTP] POST success (code %d)\n", httpCode);
    } else {
      Serial.printf("[HTTP] POST failed: %s\n", http.errorToString(httpCode).c_str());
    }
    http.end();
  } else {
    Serial.println("[HTTP] Skipped — WiFi offline.");
  }

  delay(LOOP_INTERVAL);
}