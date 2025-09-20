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

#include "SensorManager_Board2.h"
#include "Calibration_Board2.h"
#include "Filters_Board2.h"
#include "AlertManager_Board2.h"
#include "LoRaHandler_Board2.h"

void setup() {
  Serial.begin(115200);

  initSensors();         // sets up BME280, pins
  calibrateSensors();    // baseline calibration
  initLoRa();            // LoRa init
}

void loop() {
  SensorReadings readings = readSensors();   // all sensor values
  float battery = getBatteryLevel();         // battery %

  sendLoRaEvent(readings, battery);          // send sensor + alerts
  receiveLoRaUpdate();                       // threshold updates

  delay(3000);  // sampling rate
}
