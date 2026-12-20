#include <WiFi.h>
#include <HTTPClient.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// Hardware pins
const int CURRENT_SENSOR_PIN = 34; // ADC1_CH6 (safe with Wi-Fi)
const int OVERLOAD_LED_PIN = 2;
const int BUZZER_PIN = 15;

// Wokwi virtual Wi-Fi
const char* WIFI_SSID = "Wokwi-GUEST";
const char* WIFI_PASS = "";
const int WIFI_CHANNEL = 6;

// ThingSpeak config — restore placeholder before making links public!
const char* THINGSPEAK_URL = "http://api.thingspeak.com/update";
const char* THINGSPEAK_API_KEY = "0OJXE06DH1CCOZYS";

// Electrical & threshold constants
const float MAINS_VOLTAGE = 230.0;        // Nominal 230V AC
const float MAX_CURRENT_AMPS = 15.0;      // Full knob turn = 15A load
const float OVERLOAD_WATTS = 2500.0;      // Alert above 2.5 kW (~10.87A)
const float TARIFF_PER_KWH = 6.50;        // Estimated INR per kWh

const unsigned long SAMPLE_INTERVAL_MS = 1000;
const unsigned long UPLOAD_INTERVAL_MS = 16000; // ThingSpeak free tier >= 15s

LiquidCrystal_I2C lcd(0x27, 16, 2);

float energyKWh = 0.0;
unsigned long lastSampleTime = 0;
unsigned long lastUploadTime = 0;
int displayPage = 0;

void connectWiFi() {
  if (WiFi.status() == WL_CONNECTED) return;

  Serial.print("Connecting to Wi-Fi");
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS, WIFI_CHANNEL);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWi-Fi connected.");
}

float readCurrentAmps() {
  long adcSum = 0;
  const int samples = 20;
  for (int i = 0; i < samples; i++) {
    adcSum += analogRead(CURRENT_SENSOR_PIN);
    delay(2);
  }
  float avgAdc = adcSum / (float)samples;
  return (avgAdc / 4095.0) * MAX_CURRENT_AMPS;
}

void uploadToThingSpeak(float voltage, float current, float power, float energy, bool overload) {
  connectWiFi();

  HTTPClient http;
  String url = String(THINGSPEAK_URL) +
               "?api_key=" + String(THINGSPEAK_API_KEY) +
               "&field1=" + String(voltage, 1) +
               "&field2=" + String(current, 2) +
               "&field3=" + String(power, 1) +
               "&field4=" + String(energy, 4) +
               "&field5=" + String(overload ? 1 : 0);

  http.begin(url);
  int httpCode = http.GET();
  Serial.print("ThingSpeak HTTP Status: ");
  Serial.print(httpCode);
  if (httpCode > 0) {
    Serial.print(" | Entry ID: ");
    Serial.println(http.getString());
  } else {
    Serial.println(" | Upload failed");
  }
  http.end();
}

void updateDisplay(float voltage, float current, float power, float energy, bool overload) {
  lcd.clear();
  if (overload) {
    lcd.setCursor(0, 0);
    lcd.print("!! OVERLOAD !!");
    lcd.setCursor(0, 1);
    lcd.print("P:");
    lcd.print(power, 0);
    lcd.print("W I:");
    lcd.print(current, 1);
    lcd.print("A");
    return;
  }

  if (displayPage == 0) {
    lcd.setCursor(0, 0);
    lcd.print("V:");
    lcd.print(voltage, 0);
    lcd.print("V  I:");
    lcd.print(current, 2);
    lcd.print("A");

    lcd.setCursor(0, 1);
    lcd.print("Power: ");
    lcd.print(power, 1);
    lcd.print(" W");
  } else {
    lcd.setCursor(0, 0);
    lcd.print("Energy:");
    lcd.print(energy, 4);
    lcd.print("kWh");

    lcd.setCursor(0, 1);
    lcd.print("Est Cost: Rs");
    lcd.print(energy * TARIFF_PER_KWH, 2);
  }
  displayPage = (displayPage + 1) % 2;
}

void setup() {
  Serial.begin(115200);
  pinMode(OVERLOAD_LED_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(OVERLOAD_LED_PIN, LOW);

  Wire.begin(21, 22);
  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("Smart Energy");
  lcd.setCursor(0, 1);
  lcd.print("Meter Booting...");

  connectWiFi();
  lastSampleTime = millis();
  lastUploadTime = millis();
}

void loop() {
  unsigned long now = millis();

  if (now - lastSampleTime >= SAMPLE_INTERVAL_MS) {
    float dtHours = (now - lastSampleTime) / 3600000.0;
    lastSampleTime = now;

    float current = readCurrentAmps();
    float power = MAINS_VOLTAGE * current;
    energyKWh += (power / 1000.0) * dtHours;

    bool overload = (power > OVERLOAD_WATTS);
    if (overload) {
      digitalWrite(OVERLOAD_LED_PIN, HIGH);
      tone(BUZZER_PIN, 2000);
    } else {
      digitalWrite(OVERLOAD_LED_PIN, LOW);
      noTone(BUZZER_PIN);
    }

    Serial.printf("V: %.1fV | I: %.2fA | P: %.1fW | E: %.4fkWh | Overload: %s\n",
                  MAINS_VOLTAGE, current, power, energyKWh, overload ? "YES" : "NO");

    updateDisplay(MAINS_VOLTAGE, current, power, energyKWh, overload);
  }

  if (now - lastUploadTime >= UPLOAD_INTERVAL_MS) {
    lastUploadTime = now;
    float current = readCurrentAmps();
    float power = MAINS_VOLTAGE * current;
    bool overload = (power > OVERLOAD_WATTS);
    uploadToThingSpeak(MAINS_VOLTAGE, current, power, energyKWh, overload);
  }
}