#include "Filters_Board2.h"
#include "Calibration_Board2.h"

const int DETECTION_COUNT_REQUIRED = 3;
static int rainCounter = 0, thunderCounter = 0;

bool stableRainDetected(int rainVal) {
  if (rainVal < rainThreshold) rainCounter++;
  else rainCounter = 0;
  return (rainCounter >= DETECTION_COUNT_REQUIRED);
}

bool stableThunderDetected(int soundVal) {
  if (soundVal > thunderThreshold) thunderCounter++;
  else thunderCounter = 0;
  return (thunderCounter >= DETECTION_COUNT_REQUIRED);
}
