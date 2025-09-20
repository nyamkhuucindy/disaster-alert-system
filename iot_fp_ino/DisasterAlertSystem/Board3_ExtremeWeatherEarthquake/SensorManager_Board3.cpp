#include "SensorManager_Board3.h"
#include "Calibration_Board3.h"
#include "HazardCalc_Board3.h"
#include <DHT.h>
#include <Adafruit_BME280.h>

#define DHTPIN 7
#define DHTTYPE DHT11
DHT dht(DHTPIN, DHTTYPE);
Adafruit_BME280 bme;

float lastPressure = 0;
const int RAIN_ANALOG = 17;
const int BATTERY_PIN = 35;

void initSensors() {
  dht.begin();
  bme.begin(0x76);
}

SensorData readSensors() {
  SensorData d;

  d.temp = dht.readTemperature();
  d.humidity = dht.readHumidity();
  d.heatIndex = computeHeatIndex(d.temp, d.humidity);

  float currentPressure = bme.readPressure() / 100.0f;
  d.dp3h = currentPressure - lastPressure;
  d.pressure = currentPressure;
  lastPressure = currentPressure;

  d.rainVal = analogRead(RAIN_ANALOG);
  d.rainDetected = (d.rainVal < 1000);

  float gx, gy, gz;
  readAccel(gx, gy, gz);
  d.mag = computeMagnitude(gx, gy, gz);
  d.emaMag = applyEMA(d.mag);
  d.richter = computeRichter(d.mag);
  d.emaRichter = applyEMA(d.richter);

  d.battery = getBatteryLevel();

  return d;
}

float getBatteryLevel() {
  int raw = analogRead(BATTERY_PIN);
  return (raw / 4095.0f) * 2.0f * 3.3f; // divider ratio
}
