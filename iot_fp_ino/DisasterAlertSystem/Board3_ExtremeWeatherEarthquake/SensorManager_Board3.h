#pragma once
#include <Arduino.h>

struct SensorData {
  float temp;
  float humidity;
  float heatIndex;
  float pressure;
  float dp;
  int rainVal;
  bool rainDetected;
  float mag;
  float emaMag;
  float richter;
  float emaRichter;
  float battery;
};

void initSensors();
SensorData readSensors();
float getBatteryLevel();
