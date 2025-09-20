#include "Calibration_Board2.h"

#define RAIN_SENSOR_PIN 4
#define LIGHT_SENSOR_PIN 7
#define SOUND_ANALOG_PIN 6

const int CALIBRATION_SAMPLES = 100;
int rainThreshold = 1000;
int lightningThreshold = 50;
int thunderThreshold = 100;

void calibrateSensors() {
  long rainSum = 0, lightSum = 0, soundSum = 0;
  for (int i = 0; i < CALIBRATION_SAMPLES; i++) {
    rainSum += analogRead(RAIN_SENSOR_PIN);
    lightSum += analogRead(LIGHT_SENSOR_PIN);
    soundSum += analogRead(SOUND_ANALOG_PIN);
    delay(20);
  }
  int rainBaseline = rainSum / CALIBRATION_SAMPLES;
  int lightBaseline = lightSum / CALIBRATION_SAMPLES;
  int soundBaseline = soundSum / CALIBRATION_SAMPLES;

  rainThreshold = rainBaseline - 200;
  lightningThreshold = lightBaseline / 3;
  thunderThreshold = soundBaseline + 50;

  Serial.printf("Calibrated → Rain=%d | Light=%d | Sound=%d\n",
                rainThreshold, lightningThreshold, thunderThreshold);
}
