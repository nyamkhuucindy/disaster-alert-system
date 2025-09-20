#pragma once
#include <Arduino.h>
#include <Adafruit_BME280.h>

struct SensorReadings {
  int waterVal;
  int rainVal;
  int lightVal;
  int soundVal;
  float temp;
  float pressure;
  float humidity;
};

void initSensors();
SensorReadings readSensors();
float getBatteryLevel();
