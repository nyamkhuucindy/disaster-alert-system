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
#include "SensorManager_Board3.h"
#include "Calibration_Board3.h"
#include "AlertManager_Board3.h"
#include "LoRaHandler_Board3.h"

void setup() {
  Serial.begin(115200);
  initSensors();
  calibrateADXL();
  initLoRa();
}

void loop() {
  SensorData data = readSensors();
  auto alerts = checkAlerts(data);
  sendLoRaEvent(data, alerts);
  receiveLoRaUpdate();
  delay(1000);
}
