/*
  Weather & Earthquake Node (Board 3) – IoT Disaster Alert System

  This sketch runs on ESP32-S3 and monitors extreme weather events 
  (storms, hurricanes, heatwaves) as well as earthquake activity. 
  It gathers readings from multiple sensors, processes hazards locally, 
  and sends encrypted data and alerts over LoRa to the base station.

  Key Features:
  - DHT11 → temperature and humidity for heatwave detection
  - BME280 → pressure and humidity for storm/hurricane prediction
  - YL-83 rain sensor → detects rainfall intensity
  - ADXL335 accelerometer → detects ground motion (earthquakes/landslides)
  - Battery monitoring for power status reporting
  - AES + Base64 encryption for secure LoRa transmission
  - Processes alerts for earthquakes, heatwaves, storms, hurricanes, and anomalies
  - Reports node health, sensor data, and alerts to the base station
*/

#include <Arduino.h>
#include <SPI.h>
#include <LoRa.h>
#include <ArduinoJson.h>
#include <DHT.h>
#include <Adafruit_BME280.h>
#include <Wire.h>
#include <math.h>
#include <vector>
#include <Crypto.h>
#include <AES.h>
#include <Base64.h>

// ~~~~~~~~~~~~~~~~~~~~ AES ENCRYPTION CONFIG ~~~~~~~~~~~~~~~~~~~~
AES128 aes;
byte aes_key[16] = {
  0x41, 0x72, 0x64, 0x75, 0x69, 0x6E, 0x6F, 0x5F,
  0x53, 0x65, 0x63, 0x72, 0x65, 0x74, 0x31, 0x32
};  // "Arduino_Secret12"
byte aes_iv[16] = { 0 };

// ~~~~~~~~~~~~~~~~~~~~ POWER / ADC ~~~~~~~~~~~~~~~~~~~~
const int batteryPin = 35;                // analog pin for battery voltage
const float BATTERY_DIVIDER_RATIO = 2.0;  // divider scaling factor
const float BATTERY_MIN = 3.2;            // fully drained (cutoff)
const float BATTERY_MAX = 4.2;            // fully charged
const float ADC_REF_VOLTAGE = 3.3;        // ESP32 ADC reference
const int ADC_MAX = 4095;                 // 12-bit ADC max value

// ~~~~~~~~~~~~~~~~~~~~ LORA CONFIG ~~~~~~~~~~~~~~~~~~~~
// LoRa SPI pin mapping
#define LORA_SCK 12
#define LORA_MISO 13
#define LORA_MOSI 11
#define LORA_CS 10
#define LORA_RST 9
#define LORA_DIO0 2
#define LORA_FREQ 433E6  // frequency band

// ~~~~~~~~~~~~~~~~~~~~ SENSORS ~~~~~~~~~~~~~~~~~~~~
// DHT11 (temperature & humidity)
#define DHTPIN 7
#define DHTTYPE DHT11
DHT dht(DHTPIN, DHTTYPE);

// BME280 (temp, humidity, pressure)
Adafruit_BME280 bme;
#define I2C_SDA 15
#define I2C_SCL 16

// Rain sensor (analog)
#define RAIN_ANALOG 17
const int RAIN_THRESHOLD = 1000;  // lower ADC = more water

// --- Dynamic thresholds (can be updated via LoRa) ---
float tempHighThreshold = 50.0f;
float tempLowThreshold = 5.0f;
float humidityHighThreshold = 85.0f;
float humidityLowThreshold = 10.0f;

// Node identity
const int boardId = 3;
const String boardName = "Extreme Weather, Earthquake Board";

// ADXL335 accelerometer (earthquake detection)
const int PIN_X = 4;
const int PIN_Y = 5;
const int PIN_Z = 6;
const float VREF = 3.3;  // reference voltage
const int SAMPLE_DELAY_MS = 1000;

// Heatwave thresholds (Celsius)
const float HI_MED_C = 35.0;
const float HI_HIGH_C = 40.0;

// Earthquake EMA baseline & sensitivity
float baselineX = 0, baselineY = 0, baselineZ = 0;
float emaMag = 0;
float emaRichter = 0;
const float ALPHA = 0.1;  // smoothing factor for EMA
const float MAG_SENSITIVITY = 1.5;
float prevRichterMag = 0.0;  // last recorded magnitude

// Pressure tracking for storm detection
float lastPressure = 0.0;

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
  dht.begin();
  Wire.begin(I2C_SDA, I2C_SCL);
  if (!bme.begin(0x76, &Wire)) {
    Serial.println("BME280 not found!");
    while (1)
      ;  // halt if missing
  }

  // calibrate accelerometer to establish baseline
  calibrateADXL();
  emaMag = 0;
  emaRichter = 0;

  // init LoRa
  SPI.begin(LORA_SCK, LORA_MISO, LORA_MOSI, LORA_CS);
  LoRa.setPins(LORA_CS, LORA_RST, LORA_DIO0);
  if (!LoRa.begin(LORA_FREQ)) {
    Serial.println("LoRa init failed!");
    while (1)
      ;
  }
  Serial.println("LoRa OK");
}

// ~~~~~~~~~~~~~~~~~~~~ MAIN LOOP ~~~~~~~~~~~~~~~~~~~~
void loop() {
  // checks for any custom alert threshold changes
  receiveLoRaUpdate();

  // rain sensor reading
  int rainAnalog = analogRead(RAIN_ANALOG);
  bool rainDetected = rainAnalog < RAIN_THRESHOLD;

  // temp, humidity reading
  float tempC = dht.readTemperature();
  float humidity = dht.readHumidity();
  float heatIndex = isnan(tempC) || isnan(humidity)
                      ? NAN
                      : heatIndexC(tempC, humidity);

  // earthquake sensor calculation
  int rawX = analogRead(PIN_X);
  int rawY = analogRead(PIN_Y);
  int rawZ = analogRead(PIN_Z);

  float gX = readAccelG(rawX, baselineX);
  float gY = readAccelG(rawY, baselineY);
  float gZ = readAccelG(rawZ, baselineZ);

  float mag = computeMagnitude(gX, gY, gZ);
  emaMag = applyEMA(emaMag, mag, ALPHA);

  float RichterMag = computeRichter(mag);
  emaRichter = applyEMA(emaRichter, RichterMag, ALPHA);

  // pressure (BME280)
  float currentPressure = bme.readPressure() / 100.0f;  // hPa
  float dp = currentPressure - lastPressure;            // pressure delta
  lastPressure = currentPressure;

  // battery percentage
  float battery = getBatteryLevel();

  // send everything over LoRa
  sendLoRaEvent(mag, emaMag, emaRichter, tempC, humidity,
                heatIndex, currentPressure, dp,
                rainAnalog, battery, rainDetected);

  delay(SAMPLE_DELAY_MS);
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

// ~~~~~~~~~~~~~~~~~~~~ CALIBRATION ~~~~~~~~~~~~~~~~~~~~
// calibrate accelerometer baselines by averaging readings
void calibrateADXL() {
  unsigned long start = millis();
  unsigned long count = 0;
  double sumX = 0, sumY = 0, sumZ = 0;
  while (millis() - start < 5000) {
    sumX += analogRead(PIN_X);
    sumY += analogRead(PIN_Y);
    sumZ += analogRead(PIN_Z);
    count++;
    delay(50);
  }
  baselineX = sumX / count;
  baselineY = sumY / count;
  baselineZ = sumZ / count;
}

// ~~~~~~~~~~~~~~~~~~~~ EARTHQUAKE CALCULATION ~~~~~~~~~~~~~~~~~~~~
// convert raw ADC → g-force
float readAccelG(int raw, float baseline) {
  return (raw - baseline) / (float)ADC_MAX * VREF / 0.3;
}

// compute magnitude from accelerometer axes
float computeMagnitude(float gX, float gY, float gZ) {
  return sqrt(gX * gX + gY * gY + gZ * gZ) * MAG_SENSITIVITY;
}

// apply exponential moving average smoothing
float applyEMA(float prev, float current, float alpha) {
  return prev + alpha * (current - prev);
}

// estimate richter magnitude from ground acceleration
float computeRichter(float mag) {
  float PGA_cm_s2 = mag * 980.0;         // g → cm/s²
  return log10(PGA_cm_s2 + 1e-6) + 0.7;  // avoid log(0)
}

// ~~~~~~~~~~~~~~~~~~~~ HEAT INDEX CALCULATION ~~~~~~~~~~~~~~~~~~~~
// calculate heat index (°C) from temp (°C) + humidity (%)
float heatIndexC(float tempC, float hum) {
  float tempF = tempC * 9 / 5 + 32;
  float HI = -42.379 + 2.04901523 * tempF + 10.14333127 * hum
             - 0.22475541 * tempF * hum - 0.00683783 * tempF * tempF
             - 0.05481717 * hum * hum + 0.00122874 * tempF * tempF * hum
             + 0.00085282 * tempF * hum * hum - 0.00000199 * tempF * tempF * hum * hum;
  return (HI - 32) * 5 / 9;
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

// ~~~~~~~~~~~~~~~~~~~~ ALERTS ~~~~~~~~~~~~~~~~~~~~
std::vector<Alert> checkAlerts(float emaMag, float RichterMag,
                               float tempC, float humidity,
                               float heatIndex, float pressure,
                               float dp3h, int rain, bool rainDetected) {
  std::vector<Alert> alerts;

  // rain detection
  if (rainDetected) {
    alerts.push_back(Alert("RAIN", "Rain detected!", "Low", (float)rain));
  }

  // temperature
  if (tempC > tempHighThreshold) alerts.push_back(Alert{ "TEMP", "High temperature", "High", tempC });
  else if (tempC < tempLowThreshold) alerts.push_back(Alert{ "TEMP", "Low temperature", "Low", tempC });

  //humidity
  if (humidity > humidityHighThreshold)
    alerts.push_back(Alert{ "HUMIDITY", "High humidity", "High", humidity });
  else if (humidity < humidityLowThreshold)
    alerts.push_back(Alert{ "HUMIDITY", "Low humidity", "Low", humidity });

  // earthquake thresholds
  if (RichterMag >= 2.5 && RichterMag < 3.5)
    alerts.push_back(Alert("EARTHQUAKE", "Light tremor detected", "Med", RichterMag));
  if (RichterMag >= 3.5)
    alerts.push_back(Alert("EARTHQUAKE", "Strong quake detected", "High", RichterMag));

  // heatwave thresholds
  if (!isnan(heatIndex)) {
    if (heatIndex >= HI_MED_C && heatIndex < HI_HIGH_C)
      alerts.push_back(Alert("HEATWAVE", "Rising heat detected", "Med", heatIndex));
    if (heatIndex >= HI_HIGH_C)
      alerts.push_back(Alert("HEATWAVE", "Extreme heat detected", "High", heatIndex));
  }

  // storm/hurricane from pressure drop + rain
  if (dp3h < -0.3 && rainDetected)
    alerts.push_back(Alert("STORM", "Storm risk detected", "Med", pressure));
  if (dp3h < -0.6 && rainDetected)
    alerts.push_back(Alert("HURRICANE", "Severe storm alert", "High", pressure));

  return alerts;
}

// ~~~~~~~~~~~~~~~~~~~~ ALERTS + JSON ~~~~~~~~~~~~~~~~~~~~
void fillJsonAlerts(JsonArray &arr, const std::vector<Alert> &alerts) {
  for (const auto &a : alerts) {
    JsonObject obj = arr.createNestedObject();
    obj["type"] = a.type;
    obj["msg"] = a.msg;
    obj["sev"] = a.sev;
    obj["val"] = a.val;
  }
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
  int encodedLen = ((paddedLen + 2) / 3) * 4;
  char encoded[encodedLen + 1];
  int actualLen = Base64.encode(encoded, (char *)cipher, paddedLen);
  encoded[actualLen] = '\0';
  return String(encoded);
}

// ~~~~~~~~~~~~~~~~~~~~ LORA TRANSMISSION ~~~~~~~~~~~~~~~~~~~~
void sendLoRaEvent(float mag, float emaMag, float RichterMag, float tempC,
                   float humidity, float heatIndex, float pressure,
                   float dp3h, int rain, float battery, bool rainDetected) {
  StaticJsonDocument<512> doc;

  // node info
  doc["id"] = boardId;
  doc["on"] = true;
  doc["up"] = millis() / 1000;  // uptime
  doc["bat"] = battery;

  // sensor readings
  JsonObject sensors = doc.createNestedObject("sensors");
  sensors["mag"] = mag;
  sensors["ema"] = emaMag;
  sensors["richter"] = RichterMag;
  sensors["t"] = tempC;
  sensors["hum"] = humidity;
  sensors["hi"] = heatIndex;
  sensors["p"] = pressure;
  sensors["dp"] = dp3h;
  sensors["r"] = rain;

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
  auto alertsVec = checkAlerts(emaMag, RichterMag, tempC, humidity,
                               heatIndex, pressure, dp3h, rain, rainDetected);
  if (!alertsVec.empty()) {
    StaticJsonDocument<1024> alertDoc;
    alertDoc["id"] = boardId;
    JsonArray arr = alertDoc.createNestedArray("alerts");
    fillJsonAlerts(arr, alertsVec);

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

  Serial.print("packetSize: ");
  Serial.println(packetSize);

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
