/*
  Water & Storm Node (Board 2) – IoT Disaster Alert System

  This sketch runs on ESP32-S3 and handles detection of water-related disasters 
  and severe weather. It uses sensors to monitor flooding, rain, lightning, 
  thunder, temperature, pressure, and humidity. Data and alerts are encrypted 
  and sent over LoRa to the base station.

  Key Features:
  - Reads from water level, rain, light (lightning), and sound (thunder) sensors
  - Uses BME280 for temperature, pressure, and humidity
  - Calibrates sensors on startup and applies filtering to reduce noise
  - Detects anomalies (storms, flooding, pressure drops, unusual readings)
  - Computes hazard score (0–100) to represent overall risk
  - Encrypts sensor and alert payloads with AES + Base64
  - Sends data and alerts over LoRa, and listens for threshold updates
  - Tracks battery voltage and reports battery percentage
*/

#include <SPI.h>
#include <LoRa.h>
#include <ArduinoJson.h>
#include <Wire.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_BME280.h>

#include <Crypto.h>
#include <AES.h>
#include <Base64.h>

#include <vector>
#include <deque>

// ~~~~~~~~~~~~~~~~~~~~ POWER CONFIG ~~~~~~~~~~~~~~~~~~~~
const int batteryPin = 35;                // ADC pin for battery measurement
const float BATTERY_DIVIDER_RATIO = 2.0;  // divider scaling
const float BATTERY_MIN = 3.2;            // voltage considered empty
const float BATTERY_MAX = 4.2;            // voltage considered full
const float ADC_REF_VOLTAGE = 3.3;        // ESP32 ADC reference
const int ADC_MAX = 4095;                 // 12-bit ADC resolution

// ~~~~~~~~~~~~~~~~~~~~ AES ENCRYPTION CONFIG ~~~~~~~~~~~~~~~~~~~~
AES128 aes;
byte aes_key[16] = {
  0x41, 0x72, 0x64, 0x75, 0x69, 0x6E, 0x6F, 0x5F,
  0x53, 0x65, 0x63, 0x72, 0x65, 0x74, 0x31, 0x32
};  // "Arduino_Secret12"
byte aes_iv[16] = { 0 };

// ~~~~~~~~~~~~~~~~~~~~ LORA CONFIG ~~~~~~~~~~~~~~~~~~~~
#define LORA_SCK 12
#define LORA_MISO 13
#define LORA_MOSI 11
#define LORA_CS 10
#define LORA_RST 9
#define LORA_DIO0 2
#define LORA_FREQ 433E6  // frequency band

// ~~~~~~~~~~~~~~~~~~~~ SENSOR CONFIG ~~~~~~~~~~~~~~~~~~~~
#define WATER_LEVEL_PIN 5
#define RAIN_SENSOR_PIN 4
#define LIGHT_SENSOR_PIN 7
#define SOUND_ANALOG_PIN 6

#define I2C_SDA 15
#define I2C_SCL 16
Adafruit_BME280 bme;

// Water thresholds
const int DRY = 200;
const int SHALLOW = 800;
const int RISING_WATER = 1600;

// Calibrated thresholds
int rainThreshold = 1000;
int lightningThreshold = 50;
int thunderThreshold = 100;

// Calibration storage
int rainBaseline = 0, lightBaseline = 0, soundBaseline = 0;
const int CALIBRATION_SAMPLES = 100;

// Temporal filtering
const int DETECTION_COUNT_REQUIRED = 3;
int rainCounter = 0, thunderCounter = 0;

// Node identity
int boardId = 2;
String boardName = "Water Board";

// Sampling rate
const int SAMPLE_DELAY_MS = 3000;

// Dynamic thresholds (can be updated via LoRa)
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

  Alert(String _type, String _msg, String _sev, float _val = 0.0)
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

  while (!Serial);

  // init BME280
  Wire.begin(I2C_SDA, I2C_SCL);
  if (!bme.begin(0x76, &Wire)) {
    Serial.println("Could not find BME280!");
    while (1)
      ;
  }

  // sensor calibration
  calibrateSensors();
  Serial.printf("Calibrated → Rain=%d | Light=%d | Sound=%d\n",
                rainThreshold, lightningThreshold, thunderThreshold);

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

  // sensor readings
  int waterVal = analogRead(WATER_LEVEL_PIN);
  int rainVal = analogRead(RAIN_SENSOR_PIN);
  int lightVal = analogRead(LIGHT_SENSOR_PIN);
  int soundVal = analogRead(SOUND_ANALOG_PIN);

  float temp = bme.readTemperature();
  float pressure = bme.readPressure() / 100.0F;
  float humidity = bme.readHumidity();

  // state interpretation
  String waterStatus = (waterVal < DRY) ? "Dry" : (waterVal < SHALLOW)      ? "Shallow"
                                                : (waterVal < RISING_WATER) ? "Rising"
                                                                            : "Deep";

  bool rainDetected = stableRainDetected(rainVal);
  bool lightningDetected = (lightVal < lightningThreshold);
  bool thunderDetected = stableThunderDetected(soundVal);

  // print readings for debugging
  Serial.println("------ Sensor Readings ------");
  Serial.printf("Water Level: %d (%s)\n", waterVal, waterStatus.c_str());
  Serial.printf("Rain: %s | Lightning: %s | Thunder: %s\n",
                rainDetected ? "Yes" : "No",
                lightningDetected ? "Yes" : "No",
                thunderDetected ? "Yes" : "No");
  Serial.printf("BME280 → Temp: %.2f°C | Pressure: %.2f hPa | Humidity: %.2f%%\n",
                temp, pressure, humidity);

  // battery percentage
  float battery = getBatteryLevel();

  // send everything over LoRa
  sendLoRaEvent(waterVal, waterStatus, rainVal, lightVal, soundVal,
                temp, pressure, humidity, battery);

  delay(SAMPLE_DELAY_MS);
}

// ~~~~~~~~~~~~~~~~~~~~ CALIBRATION ~~~~~~~~~~~~~~~~~~~~
void calibrateSensors() {
  long rainSum = 0, lightSum = 0, soundSum = 0;
  for (int i = 0; i < CALIBRATION_SAMPLES; i++) {
    rainSum += analogRead(RAIN_SENSOR_PIN);
    lightSum += analogRead(LIGHT_SENSOR_PIN);
    soundSum += analogRead(SOUND_ANALOG_PIN);
    delay(20);
  }
  rainBaseline = rainSum / CALIBRATION_SAMPLES;
  lightBaseline = lightSum / CALIBRATION_SAMPLES;
  soundBaseline = soundSum / CALIBRATION_SAMPLES;

  // thresholds relative to baseline
  rainThreshold = rainBaseline - 200;      // wetter → lower
  lightningThreshold = lightBaseline / 3;  // flash
  thunderThreshold = soundBaseline + 50;   // loud
}

// ~~~~~~~~~~~~~~~~~~~~ TEMPORAL FILTERS ~~~~~~~~~~~~~~~~~~~~
bool stableRainDetected(int rainVal) {
  if (rainVal < rainThreshold) rainCounter++;
  else rainCounter = 0;
  return (rainCounter >= DETECTION_COUNT_REQUIRED);
}

bool stableThunderDetected(int soundVal) {
  if (soundVal > thunderThreshold) thunderCounter++;
  else thunderCounter = 0;
  return (thunderCounter >= DETECTION_COUNT_REQUIRED);
}

// ~~~~~~~~~~~~~~~~~~~~ BATTERY ~~~~~~~~~~~~~~~~~~~~
float getBatteryLevel() {
  int raw = analogRead(batteryPin);
  float voltage = (raw * ADC_REF_VOLTAGE / ADC_MAX) * BATTERY_DIVIDER_RATIO;
  float percentage = (voltage - BATTERY_MIN) / (BATTERY_MAX - BATTERY_MIN) * 100.0;

  if (percentage > 100.0) percentage = 100.0;
  if (percentage < 0.0) percentage = 0.0;
  return percentage;
}

// ---------------- Pressure Anomaly Detection ----------------
std::vector<Alert> checkPressureAnomalies(float pressure) {
  static bool calibrated = false;
  static float pressureBaseline = 0;
  static std::deque<float> pressureHistory;
  std::vector<Alert> alerts;

  // Collect ~100 samples for initial baseline
  if (!calibrated) {
    pressureHistory.push_back(pressure);
    if (pressureHistory.size() >= 100) {
      float sum = 0;
      for (float p : pressureHistory) sum += p;
      pressureBaseline = sum / pressureHistory.size();
      calibrated = true;
      pressureHistory.clear();
      Serial.printf("Pressure baseline set: %.2f hPa\n", pressureBaseline);
    }
    return alerts;  // not calibrated yet, no alerts
  }

  // Maintain rolling history (up to ~30 mins if 1800 samples at 1 Hz)
  if (pressureHistory.size() > 1800) pressureHistory.pop_front();
  pressureHistory.push_back(pressure);

  // Relative drop detection
  if (pressure < pressureBaseline - 15.0) {
    alerts.push_back(Alert{ "PRESSURE", "Falling pressure (possible storm)", "Med", pressure });
  }

  // Short-term anomaly (compare recent avg vs current)
  float avgRecent = 0;
  int window = min((int)pressureHistory.size(), 30);  // last 30 samples (~30s)
  for (int i = pressureHistory.size() - window; i < pressureHistory.size(); i++) {
    avgRecent += pressureHistory[i];
  }
  avgRecent /= window;

  if (fabs(avgRecent - pressure) > 10.0) {
    alerts.push_back(Alert{ "ANOMALY", "Unusual pressure change detected", "Med", pressure });
  }

  return alerts;
}

// ~~~~~~~~~~~~~~~~~~~~ ALERTS ~~~~~~~~~~~~~~~~~~~~
// z-score anomaly detection
bool isAnomaly(float current, float baseline, float stdDev, float zThreshold = 3.0) {
  if (stdDev <= 0.01) return false;  // avoid div/0
  float z = (current - baseline) / stdDev;
  return fabs(z) > zThreshold;
}

// weighted hazard fusion (returns 0–100)
float computeHazardScore(int waterVal, bool rainDetected, bool lightningDetected, bool thunderDetected,
                         float temp, float pressure, float humidity) {
  float score = 0.0;

  if (waterVal >= SHALLOW) score += 20;
  if (waterVal >= RISING_WATER) score += 30;
  if (rainDetected) score += 10;
  if (lightningDetected || thunderDetected) score += 20;
  if (temp > 40) score += 10;
  if (humidity > 85) score += 10;
  if (pressure < 1000) score += 10;

  return min(score, 100.0f);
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

std::vector<Alert> checkAlerts(
  int waterVal, int rainVal, int lightVal, int soundVal,
  float temp, float pressure, float humidity) {
  std::vector<Alert> alerts;

  String waterStatus = (waterVal < DRY) ? "Dry" : (waterVal < SHALLOW)      ? "Shallow"
                                                : (waterVal < RISING_WATER) ? "Rising"
                                                                            : "Deep";

  bool rainDetected = stableRainDetected(rainVal);
  bool lightningDetected = (lightVal < lightningThreshold);
  bool thunderDetected = stableThunderDetected(soundVal);

  // water alerts
  if (waterStatus == "Shallow") alerts.push_back(Alert{ "WATER", "Shallow water", "Low", waterVal });
  else if (waterStatus == "Rising") alerts.push_back(Alert{ "WATER", "Water rising", "Med", waterVal });
  else if (waterStatus == "Deep") alerts.push_back(Alert{ "WATER", "Deep water", "High", waterVal });

  // rain/storm
  if (rainDetected)
    alerts.push_back(Alert{ "RAIN", "Rain detected", "Low", rainVal });
  if ((lightningDetected || thunderDetected) && humidity > 75.0)
    alerts.push_back(Alert{ "STORM", "Storm risk", "High" });

  // temperature
  if (temp > tempHighThreshold) alerts.push_back(Alert{ "TEMP", "High temperature", "High", temp });
  else if (temp < tempLowThreshold) alerts.push_back(Alert{ "TEMP", "Low temperature", "Low", temp });

  //humidity
  if (humidity > humidityHighThreshold)
    alerts.push_back(Alert{ "HUMIDITY", "High humidity", "High", humidity });
  else if (humidity < humidityLowThreshold)
    alerts.push_back(Alert{ "HUMIDITY", "Low humidity", "Low", humidity });

  // anomalies
  if (isAnomaly(temp, 25.0, 2.0))
    alerts.push_back(Alert{ "ANOMALY", "Temp anomaly", "Med", temp });

  auto pressureAlerts = checkPressureAnomalies(pressure);
  alerts.insert(alerts.end(), pressureAlerts.begin(), pressureAlerts.end());

  // composite hazard score
  float hazardScore = computeHazardScore(waterVal, rainDetected, lightningDetected, thunderDetected,
                                         temp, pressure, humidity);
  if (hazardScore >= 60.0) {
    String sev = (hazardScore > 85.0) ? "Critical" : "High";
    alerts.push_back(Alert{ "HAZARD_SCORE", "Composite hazard risk", sev, hazardScore });
  }

  return alerts;
}

// ~~~~~~~~~~~~~~~~~~~~ AES + BASE64 ~~~~~~~~~~~~~~~~~~~~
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
  char encoded[((paddedLen + 2) / 3) * 4 + 1];
  int actualLen = Base64.encode(encoded, (char*)cipher, paddedLen);
  encoded[actualLen] = '\0';

  return String(encoded);
}

// ~~~~~~~~~~~~~~~~~~~~ ALERTS + JSON ~~~~~~~~~~~~~~~~~~~~
void fillJsonAlerts(JsonArray& arr, const std::vector<Alert>& alerts) {
  for (const auto& a : alerts) {
    JsonObject obj = arr.createNestedObject();
    obj["type"] = a.type;
    obj["msg"] = a.msg;
    obj["sev"] = a.sev;
    obj["val"] = a.val;
  }
}

// ~~~~~~~~~~~~~~~~~~~~ LORA TRANSMISSION ~~~~~~~~~~~~~~~~~~~~
void sendLoRaEvent(int waterVal, String waterStatus,
                   int rainVal, int lightVal, int soundVal,
                   float temp, float pressure, float humidity, float battery) {
  StaticJsonDocument<512> doc;

  // node info
  doc["id"] = boardId;
  doc["on"] = true;
  doc["up"] = millis() / 1000;
  doc["bat"] = battery;

  // sensor readings
  JsonObject sensors = doc.createNestedObject("sensors");
  sensors["wat"] = waterVal;
  sensors["watSt"] = waterStatus;
  sensors["r"] = rainVal;
  sensors["li"] = lightVal;
  sensors["th"] = soundVal;
  sensors["t"] = temp;
  sensors["p"] = pressure;
  sensors["hum"] = humidity;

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
  auto alertsVec = checkAlerts(waterVal, rainVal, lightVal, soundVal, temp, pressure, humidity);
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
