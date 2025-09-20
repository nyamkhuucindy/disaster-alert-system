#include "SensorManager_Board2.h"

#define WATER_LEVEL_PIN 5
#define RAIN_SENSOR_PIN 4
#define LIGHT_SENSOR_PIN 7
#define SOUND_ANALOG_PIN 6
#define I2C_SDA 15
#define I2C_SCL 16
#define BATTERY_PIN 35

static Adafruit_BME280 bme;

const float BATTERY_DIVIDER_RATIO = 2.0;
const float BATTERY_MIN = 3.2;
const float BATTERY_MAX = 4.2;
const float ADC_REF_VOLTAGE = 3.3;
const int ADC_MAX = 4095;

void initSensors() {
  Wire.begin(I2C_SDA, I2C_SCL);
  if (!bme.begin(0x76, &Wire)) {
    Serial.println("Could not find BME280!");
    while (1);
  }
}

SensorReadings readSensors() {
  SensorReadings s;
  s.waterVal = analogRead(WATER_LEVEL_PIN);
  s.rainVal  = analogRead(RAIN_SENSOR_PIN);
  s.lightVal = analogRead(LIGHT_SENSOR_PIN);
  s.soundVal = analogRead(SOUND_ANALOG_PIN);
  s.temp     = bme.readTemperature();
  s.pressure = bme.readPressure() / 100.0F;
  s.humidity = bme.readHumidity();
  return s;
}

float getBatteryLevel() {
  int raw = analogRead(BATTERY_PIN);
  float voltage = (raw * ADC_REF_VOLTAGE / ADC_MAX) * BATTERY_DIVIDER_RATIO;
  float percentage = (voltage - BATTERY_MIN) / (BATTERY_MAX - BATTERY_MIN) * 100.0;

  if (percentage > 100.0) percentage = 100.0;
  if (percentage < 0.0) percentage = 0.0;
  return percentage;
}
