#include "Calibration_Board3.h"
#include <Arduino.h>

const int PIN_X = 4, PIN_Y = 5, PIN_Z = 6;
float baselineX, baselineY, baselineZ;

void calibrateADXL() {
  unsigned long start = millis();
  double sumX = 0, sumY = 0, sumZ = 0;
  int count = 0;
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

void readAccel(float &gx, float &gy, float &gz) {
  int rawX = analogRead(PIN_X);
  int rawY = analogRead(PIN_Y);
  int rawZ = analogRead(PIN_Z);

  gx = (rawX - baselineX) / 4095.0 * 3.3 / 0.3;
  gy = (rawY - baselineY) / 4095.0 * 3.3 / 0.3;
  gz = (rawZ - baselineZ) / 4095.0 * 3.3 / 0.3;
}
