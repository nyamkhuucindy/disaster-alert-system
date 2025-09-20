#include "HazardCalc_Board3.h"
#include <math.h>

static float prevEMA = 0;

float computeMagnitude(float gx, float gy, float gz) {
  return sqrt(gx * gx + gy * gy + gz * gz);
}

float computeRichter(float mag) {
  return (mag > 0) ? log10(mag) + 1.0 : 0.0;
}

float applyEMA(float current) {
  prevEMA = 0.2 * current + 0.8 * prevEMA;
  return prevEMA;
}

float computeHeatIndex(float tempC, float hum) {
  float T = tempC * 9 / 5 + 32;
  float HI = -42.379 + 2.04901523 * T + 10.14333127 * hum
    - 0.22475541 * T * hum - 6.83783e-3 * T * T
    - 5.481717e-2 * hum * hum + 1.22874e-3 * T * T * hum
    + 8.5282e-4 * T * hum * hum - 1.99e-6 * T * T * hum * hum;
  return (HI - 32) * 5 / 9;
}

bool detectStorm(float pressure, float dp) {
  return (pressure < 1000 && dp < -2.0);
}

bool detectHurricane(float windSpeed, float pressure) {
  return (windSpeed > 33.0 && pressure < 980);
}
