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

#include "Sensors_Board1.h"
#include "Alert_Board1.h"
#include "SensorHistory_Board1.h"
#include "AlertManager_Board1.h"
#include "LoRaHandler_Board1.h"

// ~~~~~~~~~~~~~~~~~~~~ CONFIG ~~~~~~~~~~~~~~~~~~~~
const int SAMPLE_DELAY_MS = 3000;
int boardId = 1;
String boardName = "Fire and Gas Board";

// Thresholds (dynamic updates via LoRa)
float tempHighThreshold = 50.0f;
float tempLowThreshold = 5.0f;
float humidityHighThreshold = 85.0f;
float humidityLowThreshold = 10.0f;

// Sensors
Battery battery(35);
FlameSensor flame(5);
MQ2Sensor mq2(1, 10.0, 9.83);
DHTSensor dht(4, DHT11);

// History + Alerts
SensorHistory history;
AlertManager alertMgr;

// LoRa Handler
LoRaHandler lora(10, 9, 2, 433E6, boardId);

// AES key (Arduino_Secret12)
byte aesKey[16] = {
  0x41,0x72,0x64,0x75,0x69,0x6E,0x6F,0x5F,
  0x53,0x65,0x63,0x72,0x65,0x74,0x31,0x32
};

void setup() {
  Serial.begin(115200);
  dht.begin();
  mq2.calibrate();

  lora.setAESKey(aesKey, sizeof(aesKey));
  lora.begin();
}

void loop() {
  lora.receiveUpdates(tempHighThreshold, tempLowThreshold,
                      humidityHighThreshold, humidityLowThreshold);

  bool flameDetected = flame.read();
  float temperature = dht.readTemperature();
  float humidity = dht.readHumidity();
  float lpg = mq2.readLPG();
  float co = mq2.readCO();
  float smoke = mq2.readSmoke();
  float battPct = battery.readLevel();

  lora.sendSensorData(flameDetected, temperature, humidity,
                      lpg, co, smoke, battPct,
                      history.temp, history.lpg,
                      history.co, history.smoke, history.flame,
                      tempHighThreshold, tempLowThreshold,
                      humidityHighThreshold, humidityLowThreshold);

  delay(SAMPLE_DELAY_MS);
}
