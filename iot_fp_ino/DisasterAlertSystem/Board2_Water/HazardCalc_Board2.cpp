#include "HazardCalc_Board2.h"

#define SHALLOW 800
#define RISING_WATER 1600

float computeHazardScore(int waterVal, bool rainDetected, bool lightningDetected,
                         bool thunderDetected, float temp, float pressure, float humidity) {
  float score = 0.0;

  if (waterVal >= SHALLOW) score += 20;
  if (waterVal >= RISING_WATER) score += 30;
  if (rainDetected) score += 10;
  if (lightningDetected || thunderDetected) score += 20;
  if (temp > 40) score += 10;
  if (humidity > 85) score += 10;
  if (pressure < 1000) score += 10;

  return min(score, 100.0f);
}
