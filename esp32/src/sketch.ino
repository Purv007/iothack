#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <DHT.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// ---------------- OLED ----------------
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

// ---------------- Pins ----------------
#define DHTPIN 15
#define DHTTYPE DHT22

#define MQ135_PIN 34
#define MQ9_PIN 35
#define FSR_PIN 32
#define LOADCELL_PIN 33
#define MOISTURE_PIN 36

#define VIBRATION_PIN 25
#define FLAME_PIN 26

#define RED_LED 14
#define GREEN_LED 12
#define BUZZER 27
#define RELAY_PIN 13

// ---------------- Objects ----------------
DHT dht(DHTPIN, DHTTYPE);

// ---------------- WiFi ----------------
const char* ssid = "Wokwi-GUEST";
const char* password = "";
const char* serverUrl = "http://host.wokwi.internal:4000/api/data";

// ---------------- Utility ----------------
int readStableAnalog(int pin) {
  int total = 0;
  for (int i = 0; i < 5; i++) {
    total += analogRead(pin);
    delay(5);
  }
  return total / 5;
}

String classify(float value, float warn, float critical) {
  if (value > critical) return "CRITICAL";
  if (value > warn) return "WARNING";
  return "SAFE";
}

// ---------------- OLED Pages ----------------
int page = 0;
unsigned long lastSwitch = 0;

void updateOLED(float temp, float hum, int mq135, int mq9, int moisture,
                int force, int weight, bool flame, bool vibration,
                String status, bool fanOn) {

  if (millis() - lastSwitch > 2000) {
    page = (page + 1) % 3;
    lastSwitch = millis();
  }

  display.clearDisplay();
  display.setCursor(0, 0);

  if (page == 0) {
    display.println("ENV");
    display.printf("T:%.1f H:%.1f\n", temp, hum);
    display.printf("MQ135:%d\n", mq135);
    display.printf("MQ9  :%d\n", mq9);
  } 
  else if (page == 1) {
    display.println("PHYS");
    display.printf("Moist:%d\n", moisture);
    display.printf("Force:%d\n", force);
    display.printf("Weight:%d\n", weight);
  } 
  else {
    display.println("SYSTEM");
    display.printf("Flame:%d Vib:%d\n", flame, vibration);
    display.printf("Fan:%s\n", fanOn ? "ON" : "OFF");
    display.printf("Status:%s\n", status.c_str());
  }

  display.display();
}

// ---------------- Setup ----------------
void setup() {
  Serial.begin(115200);
  dht.begin();

  pinMode(VIBRATION_PIN, INPUT_PULLUP);
  pinMode(FLAME_PIN, INPUT_PULLDOWN);

  pinMode(RED_LED, OUTPUT);
  pinMode(GREEN_LED, OUTPUT);
  pinMode(BUZZER, OUTPUT);
  pinMode(RELAY_PIN, OUTPUT);

  digitalWrite(RELAY_PIN, LOW);

  // OLED
  Wire.begin(21, 22);
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("OLED FAILED");
    while (1);
  }
  display.setTextSize(1);
  display.setTextColor(WHITE);

  // WiFi
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) delay(500);
}

// ---------------- Loop ----------------
void loop() {
  float temp = dht.readTemperature();
  float hum = dht.readHumidity();

  if (isnan(temp) || isnan(hum)) return;

  int mq135 = map(readStableAnalog(MQ135_PIN), 0, 4095, 0, 1000);
  int mq9 = map(readStableAnalog(MQ9_PIN), 0, 4095, 0, 1000);
  int force = map(readStableAnalog(FSR_PIN), 0, 4095, 0, 100);
  int weight = map(readStableAnalog(LOADCELL_PIN), 0, 4095, 0, 100);
  int moisture = map(readStableAnalog(MOISTURE_PIN), 0, 4095, 0, 100);

  bool vibration = digitalRead(VIBRATION_PIN) == LOW;
  bool flame = digitalRead(FLAME_PIN) == HIGH;

  int warnings = 0;
  bool critical = false;

  // ---- Threshold Logic ----
  if (temp > 35) critical = true;
  else if (temp >= 25) warnings++;

  if (hum > 75) critical = true;
  else if (hum >= 60) warnings++;

  if (mq135 > 600) critical = true;
  else if (mq135 > 300) warnings++;

  if (mq9 > 600) critical = true;
  else if (mq9 > 300) warnings++;

  if (moisture > 80) critical = true;
  else if (moisture > 60) warnings++;

  if (flame) critical = true;
  if (vibration) warnings++;

  if (force > 80) warnings++;
  if (weight < 20) warnings++;

  // ---- Status ----
  String status;
  if (critical) status = "CRITICAL";
  else if (warnings > 2) status = "WARNING";
  else status = "SAFE";

  // ---- Fan ----
  bool fanOn = (critical || temp > 30 || hum > 65 || mq135 > 400 || mq9 > 400 || moisture > 70);
  digitalWrite(RELAY_PIN, fanOn);

  // ---- LED + Buzzer ----
  if (status == "CRITICAL") {
    digitalWrite(RED_LED, HIGH);
    digitalWrite(GREEN_LED, LOW);
    digitalWrite(BUZZER, HIGH);
  } 
  else if (status == "WARNING") {
    digitalWrite(RED_LED, HIGH);
    digitalWrite(GREEN_LED, HIGH);
    digitalWrite(BUZZER, LOW);
  } 
  else {
    digitalWrite(RED_LED, LOW);
    digitalWrite(GREEN_LED, HIGH);
    digitalWrite(BUZZER, LOW);
  }

  // ---- OLED ----
  updateOLED(temp, hum, mq135, mq9, moisture, force, weight, flame, vibration, status, fanOn);

  // ---- Serial Debug ----
  Serial.printf("T:%.1f H:%.1f MQ135:%d MQ9:%d Moist:%d Fan:%d Status:%s\n",
                temp, hum, mq135, mq9, moisture, fanOn, status.c_str());

  // ---- JSON ----
  JsonDocument doc;
  doc["temperature"] = temp;
  doc["humidity"] = hum;
  doc["mq135"] = mq135;
  doc["mq9"] = mq9;
  doc["moisture"] = moisture;
  doc["force"] = force;
  doc["weight"] = weight;
  doc["flame"] = flame;
  doc["vibration"] = vibration;
  doc["fan"] = fanOn;
  doc["status"] = status;

  String payload;
  serializeJson(doc, payload);

  if (WiFi.status() == WL_CONNECTED) {
    HTTPClient http;
    http.begin(serverUrl);
    http.addHeader("Content-Type", "application/json");
    http.POST(payload);
    http.end();
  }

  delay(2000);
}