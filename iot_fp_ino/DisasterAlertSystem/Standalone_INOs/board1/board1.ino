/*
  Fire & Air Hazard Node (Board 1) – IoT Disaster Alert System

  This sketch runs on ESP32-S3 and monitors fire-related and air quality hazards. 
  It collects data from flame, gas/smoke, and temperature/humidity sensors, then 
  sends encrypted readings and alerts over LoRa to the base station.

  Key Features:
  - KY-026 Flame sensor → detects visible flames
  - MQ-2 gas/smoke sensor → detects LPG, CO, and smoke
  - DHT11 → measures temperature and humidity for fire verification
  - AES + Base64 encryption for secure LoRa transmission
  - Processes alerts for fire, gas, smoke, and abnormal temperature
  - Reports node status and battery percentage
*/

#include <ArduinoJson.h>
#include <SPI.h>
#include <LoRa.h>
#include <DHT.h>
#include <math.h>

#include <Crypto.h>
#include <AES.h>
#include <Base64.h>

#include <vector>
#include <string>
#include <algorithm>
#include <deque>

// ~~~~~~~~~~~~~~~~~~~~ POWER / BATTERY CONFIG ~~~~~~~~~~~~~~~~~~~~
// measure battery level with ADC
const int batteryPin = 35;
const float BATTERY_DIVIDER_RATIO = 2.0;  // resistor divider halves voltage
const float BATTERY_MIN = 3.2;            // min voltage (empty)
const float BATTERY_MAX = 4.2;            // max voltage (full)

// ESP32 ADC details
const float ADC_REF_VOLTAGE = 3.3;
const int ADC_MAX = 4095;  // 12-bit ADC

// ~~~~~~~~~~~~~~~~~~~~ ENCRYPTION CONFIG ~~~~~~~~~~~~~~~~~~~~
// AES128 setup, key is "Arduino_Secret12"
AES128 aes;
byte aes_key[16] = {
  0x41, 0x72, 0x64, 0x75, 0x69, 0x6E, 0x6F, 0x5F,
  0x53, 0x65, 0x63, 0x72, 0x65, 0x74, 0x31, 0x32
};
byte aes_iv[16] = { 0 };  // IV fixed for now (could randomize later)

// ~~~~~~~~~~~~~~~~~~~~ LORA CONFIG ~~~~~~~~~~~~~~~~~~~~
#define LORA_SCK 12
#define LORA_MISO 13
#define LORA_MOSI 11
#define LORA_CS 10
#define LORA_RST 9
#define LORA_DIO0 2
#define LORA_FREQ 433E6

// ~~~~~~~~~~~~~~~~~~~~ BOARD INFO ~~~~~~~~~~~~~~~~~~~~
int boardId = 1;
String boardName = "Fire and Gas Board";
const int SAMPLE_DELAY_MS = 3000;  // sample every 3s

// ~~~~~~~~~~~~~~~~~~~~ DHT11 CONFIG ~~~~~~~~~~~~~~~~~~~~
#define DHTPIN 4
#define DHTTYPE DHT11
DHT dht(DHTPIN, DHTTYPE);

// ~~~~~~~~~~~~~~~~~~~~ SENSORS ~~~~~~~~~~~~~~~~~~~~
// flame sensor (digital pin)
const int flameDigitalPin = 5;

// MQ-2 gas sensor analog pin
const int mq2AnalogPin = 1;

// MQ-2 calibration
const int calibrationSamples = 10;
const int calibrationInterval = 100;  // ms between calibration reads
const float RoCleanAirFactor = 9.83;
float Ro = 0.5;                     // will get calibrated
const float loadResistance = 10.0;  // kOhm load resistor

// thresholds to trigger alerts
const float CO_THRESHOLD = 0.2;
const float SMOKE_THRESHOLD = 0.1;
const float LPG_THRESHOLD = 0.1;

// --- Dynamic thresholds (can be updated via LoRa) ---
float tempHighThreshold = 50.0f;
float tempLowThreshold = 5.0f;
float humidityHighThreshold = 85.0f;
float humidityLowThreshold = 10.0f;

// ~~~~~~~~~~~~~~~~~~~~ ALERT OUTPUTS ~~~~~~~~~~~~~~~~~~~~
const int buzzerPin = 6;       // KY-006 buzzer
const int ledRedPin = 7;       // KY-016 red channel

// ~~~~~~~~~~~~~~~~~~~~ ALERT STRUCT ~~~~~~~~~~~~~~~~~~~~
struct Alert {
  String type;
  String msg;
  String sev;
  float val;

  Alert(String _type, String _msg, String _sev, float _val)
    : type(_type), msg(_msg), sev(_sev), val(_val) {}
};

// ~~~~~~~~~~~~~~~~~~~~ SETUP ~~~~~~~~~~~~~~~~~~~~
void setup() {
  Serial.begin(115200);

  // for buzzer and red alert led
  pinMode(buzzerPin, OUTPUT);
  pinMode(ledRedPin, OUTPUT);
  digitalWrite(buzzerPin, LOW);
  digitalWrite(ledRedPin, LOW);

  pinMode(flameDigitalPin, INPUT);
  dht.begin();

  // MQ-2 calibration
  Serial.println("Calibrating MQ-2 sensor... Please keep in clean air");
  Ro = calibrateSensor();
  Serial.print("Calibrated Ro = ");
  Serial.println(Ro);

  // init LoRa
  SPI.begin(LORA_SCK, LORA_MISO, LORA_MOSI, LORA_CS);
  LoRa.setPins(LORA_CS, LORA_RST, LORA_DIO0);
  if (!LoRa.begin(LORA_FREQ)) {
    Serial.println("LoRa init failed!");
    while (1) delay(100);
  }
  Serial.println("LoRa OK");
}

// ~~~~~~~~~~~~~~~~~~~~ MAIN LOOP ~~~~~~~~~~~~~~~~~~~~
void loop() {
  // checks for any custom alert threshold changes
  receiveLoRaUpdate();

  // flame sensor read
  int flameVal = digitalRead(flameDigitalPin);
  bool flameDetected = (flameVal == HIGH);

  // DHT11 temp + humidity
  float temperature = dht.readTemperature();
  float humidity = dht.readHumidity();

  // MQ-2 readings
  float Rs = getSensorResistance();
  float ratio = Rs / Ro;
  float lpg_ppm = getLPGppm(ratio);
  float co_ppm = getCOppm(ratio);
  float smoke_ppm = getSmokeppm(ratio);

  // check if anything crosses thresholds
  bool alert = false;
  if (flameDetected) alert = true;
  if (lpg_ppm > LPG_THRESHOLD) alert = true;
  if (co_ppm > CO_THRESHOLD) alert = true;
  if (smoke_ppm > SMOKE_THRESHOLD) alert = true;

  // print readings for debugging
  Serial.println("------ Sensor Readings ------");
  Serial.print("Flame: ");
  Serial.println(flameDetected ? "🔥 Detected" : "No flame");

  if (isnan(temperature) || isnan(humidity)) {
    Serial.println("DHT11 failed to read!");
  } else {
    Serial.print("Temp: ");
    Serial.print(temperature);
    Serial.print(" °C, Humidity: ");
    Serial.print(humidity);
    Serial.println(" %");
  }

  Serial.print("LPG ppm: ");
  Serial.print(lpg_ppm);
  Serial.print(" | CO ppm: ");
  Serial.print(co_ppm);
  Serial.print(" | Smoke ppm: ");
  Serial.println(smoke_ppm);

  // battery percentage
  float battery = getBatteryLevel();

  // send everything over LoRa
  sendLoRaEvent(flameDetected, temperature, humidity, lpg_ppm, co_ppm, smoke_ppm, battery);

  delay(SAMPLE_DELAY_MS);
}

// ~~~~~~~~~~~~~~~~~~~~ BATTERY ~~~~~~~~~~~~~~~~~~~~
float getBatteryLevel() {
  int raw = analogRead(batteryPin);
  float voltage = (raw * ADC_REF_VOLTAGE / ADC_MAX) * BATTERY_DIVIDER_RATIO;

  // quick linear % mapping
  float percentage = (voltage - BATTERY_MIN) / (BATTERY_MAX - BATTERY_MIN) * 100.0;

  if (percentage > 100.0) percentage = 100.0;
  if (percentage < 0.0) percentage = 0.0;

  return percentage;
}

// ~~~~~~~~~~~~~~~~~~~~ MQ-2 FUNCTIONS ~~~~~~~~~~~~~~~~~~~~
// calibrate MQ-2 in clean air
float calibrateSensor() {
  float val = 0.0;
  for (int i = 0; i < calibrationSamples; i++) {  // 10 readings to reduce noise.
    int raw_adc = analogRead(mq2AnalogPin);
    float Rs = calculateResistance(raw_adc);
    val += Rs;
    delay(calibrationInterval);
  }
  val = val / calibrationSamples;
  return val / RoCleanAirFactor;
}

// get current Rs
float getSensorResistance() {  // read current ADC, converts to sensor resistance Rs
  int raw_adc = analogRead(mq2AnalogPin);
  return calculateResistance(raw_adc);
}

// convert ADC to resistance
float calculateResistance(int raw_adc) {
  float voltage = (raw_adc * 3.3) / 4095.0;
  float Rs = ((3.3 - voltage) * loadResistance) / voltage;
  return Rs;
}

// ppm conversion formulas from datasheet graphs
float getLPGppm(float ratio) {
  float ppm_log = (log10(ratio) - 0.21) / -0.47;
  return pow(10, ppm_log);
}

float getCOppm(float ratio) {
  float ppm_log = (log10(ratio) - 0.72) / -0.34;
  return pow(10, ppm_log);
}

float getSmokeppm(float ratio) {
  float ppm_log = (log10(ratio) - 0.59) / -0.38;
  return pow(10, ppm_log);
}

// ~~~~~~~~~~~~~~~~~~~~ HISTORY + ALERT LOGIC ~~~~~~~~~~~~~~~~~~~~
// keep history of last few readings (for trends)
struct SensorHistory {
  std::deque<float> temp;
  std::deque<float> lpg;
  std::deque<float> co;
  std::deque<float> smoke;
  std::deque<bool> flame;

  size_t maxLength = 5;  // keep 5 readings

  void add(float t, float l, float c, float s, bool f) {
    if (temp.size() >= maxLength) temp.pop_front();
    if (lpg.size() >= maxLength) lpg.pop_front();
    if (co.size() >= maxLength) co.pop_front();
    if (smoke.size() >= maxLength) smoke.pop_front();
    if (flame.size() >= maxLength) flame.pop_front();

    temp.push_back(t);
    lpg.push_back(l);
    co.push_back(c);
    smoke.push_back(s);
    flame.push_back(f);
  }
};
SensorHistory sensorHistory;

// normalize values into 0–1
float normalize(float value, float minVal, float maxVal) {
  return std::clamp((value - minVal) / (maxVal - minVal), 0.0f, 1.0f);
}

// calculate trend across history
float calcTrend(const std::deque<float> &data) {
  if (data.size() < 2) return 0.0f;
  return data.back() - data.front();
}

// trigger buzzer and red alert led
void triggerAlertSignal() {
  // flash red + buzz briefly
  for (int i = 0; i < 3; i++) {
    digitalWrite(ledRedPin, HIGH);
    digitalWrite(buzzerPin, HIGH);
    delay(200);
    digitalWrite(ledRedPin, LOW);
    digitalWrite(buzzerPin, LOW);
    delay(200);
  }
}

std::vector<Alert> checkAlerts(SensorHistory &history,
                               float temp, float lpg,
                               float co, float smoke,
                               bool flame, float humidity,
                               float tempHigh, float tempLow,
                               float humHigh, float humLow) {
  std::vector<Alert> alerts;
  history.add(temp, lpg, co, smoke, flame);

  // quick noise filter
  if (lpg < 0.2f) lpg = 0.0f;
  if (co < 0.2f) co = 0.0f;
  if (smoke < 0.1f) smoke = 0.0f;

  // normalized values (0–1)
  float flameScore = flame ? 1.0f : 0.0f;
  float tempScore = normalize(temp, tempLow, tempHigh);
  float lpgScore = normalize(lpg, 0.0f, 5.0f);
  float coScore = normalize(co, 0.0f, 5.0f);
  float smokeScore = normalize(smoke, 0.0f, 5.0f);
  float humScore = normalize(humidity, humLow, humHigh);

  // trends
  float tempTrend = normalize(calcTrend(history.temp), 0.0f, 5.0f);
  float lpgTrend = normalize(calcTrend(history.lpg), 0.0f, 1.0f);
  float coTrend = normalize(calcTrend(history.co), 0.0f, 1.0f);
  float smokeTrend = normalize(calcTrend(history.smoke), 0.0f, 1.0f);
  float flameTrend = flameScore;

  // weights
  float wFlame = 0.4f;
  float wTemp = 0.2f;
  float wLPG = 0.15f;
  float wCO = 0.1f;
  float wSmoke = 0.05f;
  float wHum = 0.1f;

  // hazard index (weighted combo)
  float hazardIndex = flameScore * wFlame + flameTrend * wFlame + tempScore * wTemp + tempTrend * wTemp + lpgScore * wLPG + lpgTrend * wLPG + coScore * wCO + coTrend * wCO + smokeScore * wSmoke + smokeTrend * wSmoke + (1.0f - humScore) * wHum;  // low humidity = more fire risk

  // severity levels
  String severity;
  if (hazardIndex > 1.0f) severity = "High";
  else if (hazardIndex > 0.6f) severity = "Med";
  else if (hazardIndex > 0.2f) severity = "Low";
  else severity = "";

  // alerts
  if (flame) alerts.push_back({ "FLAME", "Flame detected!", severity, 1 });
  if (temp > 40.0f) alerts.push_back({ "TEMP_HIGH", "Dangerously high temperature!", "High", temp });
  else if (temp < 5.0f) alerts.push_back({ "TEMP_LOW", "Freezing temperature risk!", "Med", temp });
  else if (tempScore + tempTrend > 0.4f) alerts.push_back({ "TEMP", "Temperature rising!", severity, temp });

  if (humidity < 20.0f) alerts.push_back({ "HUM_LOW", "Very low humidity (fire risk)!", "Med", humidity });
  else if (humidity > 85.0f) alerts.push_back({ "HUM_HIGH", "High humidity (flood risk)!", "Med", humidity });

  if (lpgScore + lpgTrend > 0.3f) alerts.push_back({ "LPG", "LPG gas detected!", severity, lpg });
  if (coScore + coTrend > 0.3f) alerts.push_back({ "CO", "CO gas detected!", severity, co });
  if (smokeScore + smokeTrend > 0.3f) alerts.push_back({ "SMOKE", "Smoke detected!", severity, smoke });

  if (hazardIndex > 0.9f) {
    alerts.push_back({ "MULTI_HAZARD", "Multiple hazards detected!", "Critical", hazardIndex });
  }

  return alerts;
}

// ~~~~~~~~~~~~~~~~~~~~ AES + BASE64 ~~~~~~~~~~~~~~~~~~~~
// (not using IV chaining here, just ECB-ish)
String encryptPayload(String plainText) {
  int len = plainText.length();
  int paddedLen = ((len / 16) + 1) * 16;

  byte plain[paddedLen];
  memset(plain, paddedLen - len, paddedLen);  // PKCS7 padding
  memcpy(plain, plainText.c_str(), len);

  byte cipher[paddedLen];
  aes.setKey(aes_key, sizeof(aes_key));
  for (int i = 0; i < paddedLen; i += 16) {
    aes.encryptBlock(cipher + i, plain + i);
  }

  // encode to base64 for LoRa
  int encodedLen = ((paddedLen + 2) / 3) * 4;
  char encoded[encodedLen + 1];
  int actualLen = Base64.encode(encoded, (char *)cipher, paddedLen);
  encoded[actualLen] = '\0';

  return String(encoded);
}

// ~~~~~~~~~~~~~~~~~~~~ ALERTS + JSON ~~~~~~~~~~~~~~~~~~~~
// pack alerts into JSON
void fillJsonAlerts(JsonArray &arr, const std::vector<Alert> &alerts) {
  for (const auto &a : alerts) {
    JsonObject obj = arr.createNestedObject();
    obj["type"] = a.type;
    obj["msg"] = a.msg;
    obj["sev"] = a.sev;
    obj["val"] = a.val;
  }
}

// ~~~~~~~~~~~~~~~~~~~~ LORA TRANSMISSION ~~~~~~~~~~~~~~~~~~~~
void sendLoRaEvent(
  bool flame, float temp, float hum,
  float lpg, float co, float smoke, float battery) {

  StaticJsonDocument<1024> doc;

  // node info
  doc["id"] = boardId;
  doc["on"] = true;
  doc["up"] = millis() / 1000;
  doc["bat"] = battery;

  // sensor readings
  JsonObject sensors = doc.createNestedObject("sensors");
  sensors["fla"] = flame ? 1 : 0;
  sensors["t"] = temp;
  sensors["hum"] = hum;
  sensors["lpg"] = lpg;
  sensors["co"] = co;
  sensors["sm"] = smoke;

  // ~~~ SENSOR: encrypt, send data ~~~
  String sensorPayload;
  serializeJson(doc, sensorPayload);

  String encryptedSensor = encryptPayload(sensorPayload);

  LoRa.beginPacket();
  LoRa.print(encryptedSensor);
  LoRa.endPacket();
  Serial.println("LoRa SENT (sensors, encrypted): " + encryptedSensor);

  delay(100);

  // ~~~ ALERTS: encrypt, send data ~~~
  auto alertsVec = checkAlerts(sensorHistory, temp, lpg, co, smoke, flame, hum,
                               tempHighThreshold, tempLowThreshold,
                               humidityHighThreshold, humidityLowThreshold);
  if (!alertsVec.empty()) {
    StaticJsonDocument<1024> alertDoc;
    alertDoc["id"] = boardId;
    JsonArray alertsArr = alertDoc.createNestedArray("alerts");
    fillJsonAlerts(alertsArr, alertsVec);

    String alertsPayload;
    serializeJson(alertDoc, alertsPayload);

    String encryptedAlerts = encryptPayload(alertsPayload);

    LoRa.beginPacket();
    LoRa.print(encryptedAlerts);
    LoRa.endPacket();
    Serial.println("LoRa SENT (alerts, encrypted): " + encryptedAlerts);

    triggerAlertSignal(); // trigger local buzzer and LED
  }
}

void receiveLoRaUpdate() {
  int packetSize = LoRa.parsePacket();

  if (packetSize) {
    String incoming = "";
    while (LoRa.available()) {
      incoming += (char)LoRa.read();
    }

    Serial.println("LoRa received: " + incoming);

    // Parse JSON
    StaticJsonDocument<256> doc;
    DeserializationError err = deserializeJson(doc, incoming);
    if (err) {
      Serial.println("JSON parse error");
      return;
    }

    int id = doc["boardId"] | -1;
    String sensor = doc["sensor"] | "";
    float val = doc["val"] | NAN;
    String sev = doc["sev"] | "";

    if (id == boardId && sensor != "" && !isnan(val)) {
      if (sensor == "temp" && sev == "High") tempHighThreshold = val;
      else if (sensor == "temp" && sev == "Low") tempLowThreshold = val;
      else if (sensor == "hum" && sev == "Low") humidityLowThreshold = val;
      else if (sensor == "hum" && sev == "High") humidityHighThreshold = val;

      Serial.printf("Updated %s threshold to %.2f (sev=%s)\n",
                    sensor.c_str(), val, sev.c_str());
    }
  }
}
